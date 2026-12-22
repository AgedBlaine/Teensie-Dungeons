import {draw,orient} from './cube.js'
import {simulate} from './physics.js'
import {matches,skills} from './game.js'

const $=q=>document.querySelector(q)
const clamp=(x,n)=>Math.max(-n,Math.min(n,x))
export function createDice(send,sound,toast){
  let g,can,seed,drag,selected=null,start=0,frames=[],lastHit=0
  const dice=Array.from({length:4},(_,i)=>{
    const el=document.createElement('div')
    el.className='die'
    el.innerHTML='<canvas width=256 height=256></canvas>'
    $('#dice').append(el)
    el.onpointerdown=e=>grab(e,i)
    return {el,x:0,y:0,vx:0,vy:0,scale:1,angle:0}
  })
  function available(k,i){
    return g.slots[k].findIndex((v,s)=>v===null&&matches(g.dice[i],skills[k].needs[s]))
  }
  function highlight(i,over){
    dice.forEach(({el},j)=>el.classList.toggle('selected',i===j))
    document.querySelectorAll('.card').forEach((card,k)=>{
      const ok=i!=null&&available(k,i)>=0&&!g.used.includes(k)
      card.classList.toggle('good',ok)
      card.classList.toggle('over',ok&&over===k)
      card.querySelectorAll('.slot').forEach((el,s)=>el.classList.toggle('match',ok&&g.slots[k][s]===null&&matches(g.dice[i],skills[k].needs[s])))
    })
  }
  function grab(e,i){
    if(!can||drag||e.button!==0||frames.length)return
    if(g.slots.flat().includes(i))return send({type:'remove',i})
    if(g.target!==null)return toast('Pick a target or click the slotted die to undo')
    e.preventDefault()
    const d=dice[i]
    drag={i,x:e.clientX,y:e.clientY,x0:e.clientX,y0:e.clientY}
    d.el.classList.add('held')
    highlight(i)
    sound('pick')
  }
  function under(e){
    const el=document.elementFromPoint(e.clientX,e.clientY)
    const c=el?.closest('.card')
    return {k:c?Number(c.dataset.k):-1,s:Number(el?.closest('.slot')?.dataset.s)}
  }
  addEventListener('pointermove',e=>{
    if(!drag)return
    drag.x=e.clientX
    drag.y=e.clientY
    if(Math.hypot(drag.x-drag.x0,drag.y-drag.y0)>5)drag.moved=true
    highlight(drag.i,under(e).k)
  })
  function drop(k,s,i){
    if(!can||i==null||g.target!==null)return
    if(!matches(g.dice[i],skills[k].needs[s])||g.slots[k][s]!==null)s=available(k,i)
    if(g.used.includes(k)||s<0){
      sound('miss')
      return toast(g.used.includes(k)?'Already used this turn':'Needs '+skills[k].needs.filter((n,j)=>g.slots[k][j]===null).join(' + '))
    }
    send({type:'slot',k,s,i})
  }
  addEventListener('pointerup',e=>{
    if(!drag)return
    const {i,moved}=drag
    const {k,s}=under(e)
    dice[i].el.classList.remove('held')
    selected=moved||selected===i?null:i
    drag=null
    highlight(selected)
    if(moved&&k>=0)drop(k,s,i)
    else sound('tap')
  })
  function cancel(){
    drag=null
    selected=null
    for(const d of dice)d.el.classList.remove('held')
    highlight(null)
  }
  addEventListener('pointercancel',cancel)
  addEventListener('blur',cancel)
  function layout(){
    const p=$('#pool').getBoundingClientRect()
    const portrait=innerWidth<=innerHeight
    const size=portrait?Math.min(p.width*.181,p.height*.64):Math.min(p.width*.294,p.height*.366)
    dice.forEach((d,i)=>{
      const slot=$('[data-die="'+i+'"]')?.getBoundingClientRect()
      d.home=slot?{x:slot.x+slot.width/2,y:slot.y+slot.height/2,size:slot.width*.94}:
        portrait?{x:p.x+p.width*(i+.5)/4,y:p.y+p.height*.5,size}:
        {x:p.x+p.width/2+(i%2?1:-1)*Math.min(p.width*.206,size*.78),
        y:p.y+p.height*(i<2?.27:.73),size}
      d.slotted=!!slot
    })
  }
  new ResizeObserver(()=>{layout();wake()}).observe($('#pool'))
  let prev=0,active=false
  function tick(now){
    const dt=Math.min(2,(now-prev)/16.67)||1
    prev=now
    const index=Math.floor((now-start)/8.7)
    if(index>=frames.length)frames=[]
    const pool=frames.length&&$('#pool').getBoundingClientRect()
    let moving=!!drag||!!frames.length
    dice.forEach((d,i)=>{
      if(!g.dice[i])return
      const h=d.home
      const held=drag?.i===i
      const j=g.rolled.indexOf(i)
      const f=frames[index]?.[j]
      let rot
      if(f){
        const step=Math.min(pool.height,pool.width)*.232
        d.x=pool.x+pool.width/2+f.x*step
        d.y=pool.y+pool.height/2+f.y*step
        d.scale=.64+f.z*.14
        rot=f.q.clone()
        d.vx=d.vy=0
        if(now-lastHit>52&&frames[Math.max(0,index-3)][j].impact<-2&&f.impact>0){
          sound('tap')
          lastHit=now
        }
        d.angle=0
      }else{
        const dx=(held?drag.x:h.x)-d.x,dy=(held?drag.y:h.y)-d.y
        const a=1-Math.pow(.54,dt)
        d.vx=(d.vx+dx*.36*dt)*Math.pow(.55,dt)
        d.vy=(d.vy+dy*.36*dt)*Math.pow(.55,dt)
        d.x+=d.vx*dt
        d.y+=d.vy*dt
        const targetScale=held?1.14:selected===i?1.08:1
        d.scale+=(targetScale-d.scale)*a
        const angle=d.slotted?0:[-8,7,6,-5][i]
        d.angle+=(angle-d.angle)*a
        rot=orient(g.dice[i],d.slotted?0:12+clamp(d.vy*1.5,24),d.slotted?0:-10+clamp(-d.vx*1.5,24),d.angle)
        if(d.q)rot=d.q.slerp(rot,a)
        if(Math.abs(dx)+Math.abs(dy)+Math.abs(d.vx)+Math.abs(d.vy)>.1||Math.abs(d.scale-targetScale)>.002||Math.abs(d.angle-angle)>.01)moving=true
      }
      d.el.style.cssText='--d:'+h.size+'px;left:'+d.x+'px;top:'+d.y+'px;transform:translate(-50%,-50%) scale('+d.scale+');'
      d.q=rot; draw(d.el.firstChild,rot)
    })
    active=moving
    if(moving)requestAnimationFrame(tick)
  }
  function wake(){if(g&&!active){active=true;requestAnimationFrame(tick)}}
  addEventListener('pointerdown',wake)
  addEventListener('resize',()=>{layout();wake()})
  document.fonts.ready.then(()=>{layout();wake()})
  return {
    card(k,s){
      if(selected==null)return toast('Pick a die first')
      drop(k,s,selected)
    },
    update(state,control){
      g=state
      can=control
      cancel()
      layout()
      dice.forEach((d,i)=>{
        d.el.hidden=!g.dice[i]
        d.el.title='Die '+g.dice[i]+(d.slotted?' · Click to remove':'')
      })
      if(seed!==g.seed){
        seed=g.seed
        frames=simulate(seed,g.rolled.length,true).frames
        start=performance.now()
        sound('roll')
      }
      wake()
    }
  }
}

