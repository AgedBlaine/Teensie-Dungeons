import {createServer} from 'node:http'
import {readFile} from 'node:fs/promises'
import {isIPv4} from 'node:net'
import {fresh,apply,enemyStep} from './public/game.js'

const rooms=new Map()
const ip=process.env.FOUNDRY_PUBLIC_IP
const proxyKey=process.env.TEENSIE_PROXY_KEY
if(!isIPv4(ip)||!proxyKey||!/^[a-f0-9]{64}$/.test(proxyKey))throw new Error('Start via Play.cmd to configure the HTTPS proxy.')
const budgets=new Map()
function withinLimit(address){
  const now=Date.now()
  if(!budgets.has(address)&&budgets.size>=2048)return false
  const entry=budgets.get(address)??{credit:60,time:now}
  entry.credit=Math.min(60,entry.credit+(now-entry.time)*.012)
  entry.time=now
  budgets.set(address,entry)
  if(entry.credit<1)return false
  entry.credit--
  return true
}
const mime={html:'text/html',js:'text/javascript',css:'text/css',png:'image/png',woff2:'font/woff2',txt:'text/plain'}
const owner=r=>r.clients.find(c=>c.seat===r.g.active)??r.clients.find(c=>c.seat!==null)

function publish(r,change=false){
  if(change)r.rev++
  const seats=r.clients.map(c=>c.seat).filter(v=>v!==null)
  for(const c of r.clients){
    if(c.res.writableLength>128*1024){c.res.destroy();continue}
    c.res.write('data: '+JSON.stringify({g:r.g,rev:r.rev,seats,seat:c.seat,control:c===owner(r)})+'\n\n')
  }
  r.g.fx=null
  if(r.g.phase==='enemy'&&!r.timer){
    r.timer=setTimeout(()=>{
      r.timer=null
      if(r.g.phase==='enemy'){
        enemyStep(r.g)
        publish(r,true)
      }
    },730)
  }
}
function join(id,token,res,local){
  if(!rooms.has(id)){
    if(!local)return res.writeHead(404).end()
    if(rooms.size>=64)return res.writeHead(503).end()
    rooms.set(id,{g:fresh(),clients:[],rev:0})
  }
  const r=rooms.get(id)
  const prev=r.clients.find(c=>c.token===token)
  if(!prev&&r.clients.length>=8)return res.writeHead(503).end()
  if(prev){
    r.clients.splice(r.clients.indexOf(prev),1)
    prev.res.end()
  }
  const seat=prev?.seat??[3,2,1,0].find(s=>!r.clients.some(c=>c.seat===s))??null
  const c={res,seat,token}
  r.clients.push(c)
  res.writeHead(200,{'Content-Type':'text/event-stream','Cache-Control':'no-store','X-Accel-Buffering':'no'})
  res.on('close',()=>{
    if(!r.clients.includes(c))return
    r.clients.splice(r.clients.indexOf(c),1)
    const watcher=r.clients.find(player=>player.seat===null)
    if(watcher)watcher.seat=c.seat
    if(!r.clients.length)r.empty=Date.now()
    publish(r)
  })
  publish(r)
}

setInterval(()=>{
  for(const [address,b] of budgets)if(Date.now()-b.time>60000)budgets.delete(address)
  for(const [id,r] of rooms){
    if(!r.clients.length&&Date.now()-r.empty>3600000)rooms.delete(id)
    for(const c of r.clients)c.res.write(': ping\n\n')
  }
},15000).unref()

createServer({headersTimeout:10000,requestTimeout:15000},async(req,res)=>{
  const fail=n=>res.writeHead(n).end()
  try{
    const h=req.headers
    if(h.authorization!=='Bearer '+proxyKey||h['x-forwarded-proto']!=='https'||h.host!==ip)return fail(403)
    if(req.url==='/join'||req.url==='/act'){
      if(req.method!=='POST')return fail(405)
      if(h.origin!=='https://'+ip||h['content-type']!=='application/json')return fail(403)
      const peer=h['x-teensie-peer']
      if(!withinLimit(peer))return fail(429)
      let data=''
      for await(const part of req){
        data+=part
        if(Buffer.byteLength(data)>1024)return fail(413)
      }
      const a=JSON.parse(data)
      const {room:id,token}=a
      if(typeof id!=='string'||typeof token!=='string'||!/^[a-f0-9]{32}$/.test(id)||!/^[a-f0-9]{48}$/.test(token))return fail(400)
      if(req.url==='/join')return join(id,token,res,peer==='127.0.0.1'||peer==='::1')
      const r=rooms.get(id)
      if(!r||owner(r)?.token!==token)return fail(403)
      if(a.rev!==r.rev)return fail(409)
      if(!['reset','move','draw','continue','end','remove','cast','swap','use','reroll','slot'].includes(a.type))return fail(400)
      r.g=apply(r.g,a)
      publish(r,true)
      return fail(204)
    }
    if(!['GET','HEAD'].includes(req.method))return fail(405)
    const path=req.url==='/'?'/index.html':req.url
    const type=mime[path.split('.').pop()]
    if(!/^\/(?:art\/|vendor\/)?[a-z0-9-]+\.[a-z0-9]+$/i.test(path)||!Object.hasOwn(mime,path.split('.').pop()))return fail(404)
    const body=await readFile(new URL('./public'+path,import.meta.url))
    res.writeHead(200,{'Content-Type':type,'Cache-Control':'no-cache'})
    res.end(body)
  }catch(error){fail(error.code==='ENOENT'?404:400)}
}).listen(34173,'127.0.0.1',()=>console.log('Teensie Dungeons HTTPS backend ready'))
