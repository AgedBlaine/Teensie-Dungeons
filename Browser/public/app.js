import {skills,bonus,aim,items,fits,size} from './game.js'
import {createDice} from './dice.js'
import {$,svg,art,sound,toast,toggle,muted} from './ui.js'

const random=n=>Array.from(crypto.getRandomValues(new Uint8Array(n)),v=>v.toString(16).padStart(2,'0')).join('')
if(!/^#[a-f0-9]{32}$/.test(location.hash))history.replaceState(null,'','#'+random(16))
const room=location.hash.slice(1),token=random(24)
addEventListener('hashchange',()=>location.reload())
function post(path,payload={}){
  return fetch('.'+path,{method:'POST',headers:{'Content-Type':'application/json'},credentials:'omit',
    redirect:'error',body:JSON.stringify({...payload,room,token})})
}
const modal=$('#modal')
let g,meta,control,hero,busy=false,panel='',picked=0,packDrag
let lastRev=-1
const dice=createDice(send,sound,toast)
async function send(a){
  if(!meta?.control||busy)return
  busy=true
  try{
    const res=await post('/act',{...a,rev:meta.rev})
    if(!res.ok)toast('Turn changed. Try again.')
  }catch{toast('Connection lost')}
  finally{busy=false}
}
async function connect(){
  try{
    const response=await post('/join')
    if(response.status===403||response.status===404||response.status===503){
      open('invite','Teensie Dungeons','<p>'+(response.status===503?'The room is full. Try again later.':'Open the full invite link from the host to join a private game.')+'</p>',true)
      return
    }
    if(!response.ok)throw new Error('Join failed')
    const reader=response.body.pipeThrough(new TextDecoderStream()).getReader()
    let buffer=''
    for(;;){
      const {done,value}=await reader.read()
      if(done)break
      buffer+=value
      const lines=buffer.split('\n')
      buffer=lines.pop()
      for(const line of lines)if(line.startsWith('data: '))receive(JSON.parse(line.slice(6)))
    }
  }catch(error){console.warn('Room disconnected',error.message)}
  toast('Reconnecting to dungeon…')
  setTimeout(connect,3000)
}
connect()
function receive(state){
  const before=g
  meta=state
  g=meta.g
  hero=g.heroes[g.active]
  control=meta.control&&g.phase==='battle'
  if(before&&lastRev!==meta.rev){
    if(before.turn!==g.turn||before.phase!==g.phase)close()
    if(g.fx)effects(g.fx)
    else if(before.slots.flat().join()!==g.slots.flat().join())sound('slot')
    else if(before.order.join()!==g.order.join())sound('pick')
  }
  lastRev=meta.rev
  render()
}
$('#door').innerHTML=svg('door')
$('#settings').innerHTML=svg('gear')
$('#bag').innerHTML=art(8)+'Backpack'
$('#end').innerHTML='End Turn '+svg('end')
$('#sparks').innerHTML=Array.from({length:30},(_,i)=>`<i style="left:${(i%2?81:17)+Math.random()*10-4}%;top:${25+Math.random()*66}%;animation-delay:-${Math.random()*4}s"></i>`).join('')
function render(){
  $('#floor').textContent='Floor '+g.floor
  $('#path').innerHTML=g.deck.map((event,i)=>`<div class="node ${i===g.step?'current':i<g.step?'done':i===4?'boss':''}" title="${i<=g.step||i===4?event:'Unknown encounter'}">${i<g.step?svg('check'):i===4?art(10):i===g.step?art(event.includes('Encounter')?11:event==='Shopkeeper'?9:8):'?'}</div>`).join('<i class="track"></i>')
  $('#gold').innerHTML=art(9)+g.gold
  $('#party').innerHTML=svg('party')+' '+meta.seats.length+'/4'
  $('#identity').innerHTML=`<div class="portrait">${art(g.active,true)}</div><div>Rabbit Knight<small>${hero.name} &nbsp; • &nbsp; Round ${g.round}</small></div>`
  const target=skills[g.target]?.side
  const free=g.dice.some((v,i)=>v&&!g.slots.flat().includes(i))
  const hint=$('#hint')
  hint.textContent=g.phase==='enemy'?'Goblins attack!':!control?hero.name+'’s turn':target?'Choose '+(target==='ally'?'an ally':'an enemy')+' · Esc to cancel':!free?'End your turn or remove a die':'Drag dice onto skill cards'
  if(control&&g.target===2&&!g.heroes.some(t=>t.hp&&t.hp<t.max))hint.textContent='Full health · Tap die to undo'
  if(control&&!free&&!target&&!g.slots.flat().some(i=>i!==null))hint.textContent='All dice used · End your turn'
  $('#end').disabled=!control
  $('#roll').disabled=!control||!g.reroll||!free||!!target
  $('#roll').innerHTML=svg('roll')+' Reroll <b>'+Number(g.reroll)+'</b>'
  field(target)
  cards()
  dice.update(g,control)
  if(g.phase==='event'||g.phase==='lost'||g.phase==='won'){
    if(!g.fx)encounter()
    else setTimeout(()=>{if(['lost','won'].includes(g.phase))encounter()},780)
  }else if(panel==='party')party()
  else if(panel==='bag')backpack()
}
function field(target){
  const units=[...g.heroes,...g.foes]
  if($('#field').childElementCount!==units.length){
    $('#field').innerHTML=units.map((u,i)=>'<button class="unit" id="unit'+i+'"></button>').join('')
  }
  units.forEach((t,i)=>{
    const foe=i>3,side=foe?'foe':'ally',pos=foe?t.id:g.order.indexOf(i)
    const active=!foe&&i===g.active&&g.phase==='battle'
    const el=$('#unit'+i)
    const valid=control&&target===side&&!!t.hp&&(g.target!==2||t.hp<t.max)
    const img=foe?4+t.kind:i
    const p=foe?56.2+pos*13.9:2.3+pos*11.38
    el.style.left=p+'%'
    el.className='unit '+side+(active?' active':'')+(valid?' valid':'')+(t.kind===3?' king':'')+(!t.hp?' dead':'')
    el.setAttribute('aria-label',t.name+' '+t.hp+' health '+t.armor+' armor')
    const spr=el.querySelector('.sprite')
    const html=`${active?'<i class="arrow">'+svg('arrow')+'</i>':''}
      ${foe&&t.hp?'<div class="intent">'+art(0)+t.power+'</div>':''}
      ${art(img,true)}
      <div class="stat"><b style="width:${100*t.hp/t.max}%"></b>
        <span class="armor"><svg viewBox="0 0 28 32"><path fill="#89b3da" stroke="#111122" stroke-width="2.5" d="M2 5L14 1 26 5V15Q26 24 14 30Q2 24 2 15Z"/><path fill="#436192" stroke="#cee8fe" d="M5 7L14 4 23 7V15Q23 22 14 26Q5 22 5 15Z"/></svg>${t.armor}</span>
        <span>${t.hp} / ${t.max}</span></div>`
    const scratch=document.createElement('div')
    scratch.innerHTML=html
    if(spr&&el.dataset.img===String(img))scratch.querySelector('.sprite').replaceWith(spr)
    el.dataset.img=img
    scratch.querySelector('.sprite').style.animationDelay=-i*.67+'s'
    const fx=el.querySelector('.float')
    el.replaceChildren(...scratch.childNodes)
    if(fx)el.append(fx)
    el.onpointerenter=()=>{
      if(!t.hp)return
      const r=el.getBoundingClientRect()
      const tip=$('#tip')
      tip.textContent=t.name+' · '+(foe?'Attacks '+(g.heroes[aim(g,t)]?.name||'party')+' for '+t.power:
        (g.order.filter(j=>g.heroes[j].hp).slice(-2).includes(i)?'Front (+2 Slash)':'Rear')+(!active&&!target&&control&&g.swap?' · Click to swap':''))
      tip.style.left=Math.max(innerWidth*.11,Math.min(innerWidth*.89,r.x+r.width/2))+'px'
      tip.style.top=(r.y-r.height*.18)+'px'
    }
    el.onpointerleave=()=>$('#tip').textContent=''
    el.onclick=()=>{
      $('#tip').textContent=''
      if(valid)send({type:'cast',i:t.id})
      else if(control&&!foe&&g.target===2&&t.hp===t.max)toast('Already at full health')
      else if(!target&&control&&!foe&&!active&&g.swap&&t.hp)send({type:'swap',i})
      else if(!target&&foe)el.onpointerenter()
    }
  })
}
function cards(){
  const act=['Deal','Give','Heal','Deal'],unit=['damage','armor','HP','damage']
  $('#cards').innerHTML=skills.map((s,k)=>{
    const val=bonus(g,k)
    const total=g.slots[k].reduce((n,i)=>n+(i===null?0:g.dice[i]),val)
    const ready=g.target===k,used=g.used.includes(k)
    const slots=s.needs.map((n,j)=>{
      const i=g.slots[k][j]
      return `<div class="slot ${i!==null?'filled':''}" data-s="${j}" data-die="${i}">${i!==null?'':n}</div>`
    }).join('')
    return `<div class="card ${ready?'ready':''} ${used?'used':''}" data-k="${k}">
      <h2>${s.name}</h2><div class="art">${art(k)}</div>
      <div class="desc">${act[k]} ${ready?'<strong>'+total+'</strong>':s.needs.map(()=>'<i class="mini" title="Die value"><svg viewBox="0 0 16 16" fill="white"><circle cx="4" cy="4" r="1.65"/><circle cx="8" cy="8" r="1.65"/><circle cx="12" cy="12" r="1.65"/></svg></i>').join(' + ')+(val?' + <strong>'+val+'</strong>':'')} ${unit[k]}</div>
      <div class="slots">${used?svg('check')+' Used':slots}</div></div>`
  }).join('')
  document.querySelectorAll('.card').forEach((el,k)=>el.onclick=e=>{
    if(g.target===k)cancelTarget()
    else if(control&&!g.used.includes(k))dice.card(k,Number(e.target.closest('.slot')?.dataset.s))
  })
}
function cancelTarget(){
  if(control&&g.target!==null)send({type:'remove',i:g.slots[g.target].at(-1)})
}
function effects({actor,side,i,n,key}){
  const t=$('#unit'+(i+(side==='foe'?4:0))),a=$('#unit'+(actor+(key<0?4:0)))
  if(!t||!a)return
  const heal=key===1||key===2
  sound(heal?'heal':'hit')
  const dir=key<0?-1:1
  a.animate([{transform:'none'},{transform:'scale(1.1,.8)'},{transform:'translate('+dir*32+'%,-18%) rotate('+dir*12+'deg) scale(1.12)'},{transform:'none'}],{duration:450,easing:'ease-out'})
  t.animate(heal?[{filter:'brightness(2)'},{filter:'none'}]:[{filter:'brightness(3)',translate:dir*16+'% 0'},{translate:-dir*6+'% 0'},{translate:'0 0'}],{duration:320,delay:150})
  const num=document.createElement('div')
  num.className='float'
  num.textContent=(heal?'+':'−')+n
  num.style.color=key===1?'#8adfff':heal?'#87fc8d':'#ffbe71'
  t.append(num)
  setTimeout(()=>num.remove(),940)
}
$('#end').onclick=()=>send({type:'end'})
$('#roll').onclick=()=>send({type:'reroll'})
$('#settings').onclick=settings
$('#bag').onclick=()=>{picked=0;backpack()}
$('#party').onclick=party
function close(){
  packDrag=null
  modal.close()
  panel=''
}
function open(name,title,body,lock=false){
  panel=name
  modal.innerHTML=(lock?'':'<button id="close">'+svg('close')+'</button>')+'<h1>'+title+'</h1>'+body
  modal.oncancel=e=>{e.preventDefault();if(!lock)close()}
  if(!lock)$('#close').onclick=close
  if(!modal.open)modal.showModal()
}
function settings(){
  open('settings','Dungeon Guide',`
    <p>Drag a die to a card, then choose a glowing target. The die symbol uses your roll’s value. You can also click a die and a card. Click a slotted die to undo. Each skill works once per turn.</p>
    <p>Reroll loose dice once. Click another knight to swap ranks once per turn. The front two get +2 Sword Slash. Hover over a goblin to see who it will hit after all four turns.</p>
    <p>Armor absorbs damage first. Supplies in your backpack can turn the tide. Defeat the Goblin King to descend.</p>
    <div class="row"><button class="btn" id="sound">Sound ${muted?'off':'on'}</button><button class="btn" id="reset" ${meta.control?'':'disabled'}>Restart run</button><button class="btn gold" id="ok">Got it</button></div>`)
  $('#sound').onclick=()=>{toggle();settings()}
  $('#ok').onclick=close
  $('#reset').onclick=()=>{
    open('reset','Restart for everyone?','<p>All progress in this room will be lost.</p><button class="btn gold" id="yes">Restart</button>')
    $('#yes').onclick=()=>{close();send({type:'reset'})}
  }
}
function party(){
  open('party','Your party',`<div class="seats">${g.heroes.map((t,i)=>`<div>${art(i,true)}${t.name}<small>${i===meta.seat?'You':meta.seats.includes(i)?'Online':'Open'}</small></div>`).join('')}</div>
    <p>Share this room with up to three friends. The first connected player controls open seats. ${meta.seat===null?'You are watching this run.':''}</p>
    <input readonly value="${location.origin+location.pathname+location.hash}">
    <button class="btn gold" id="copy">Copy invite link</button>
    <p>Anyone with this private link can join the room.</p>`)
  $('#copy').onclick=async()=>{
    const field=modal.querySelector('input')
    field.select()
    try{await navigator.clipboard.writeText(field.value);$('#copy').textContent='Copied!'}
    catch{$('#copy').textContent=document.execCommand('copy')?'Copied!':'Press Ctrl+C'}
  }
}
function encounter(){
  const event=g.deck[g.step],won=g.phase==='won',lost=g.phase==='lost',shop=event==='Shopkeeper'
  const title=lost?'Party defeated':won?g.step===4?'Floor cleared!':'Victory!':event
  const copy=lost?'The goblins held the keep. Gather the knights and try again.':won?'You earned '+g.reward+' gold.'+(g.step===4?' Descend and restore 12 HP per knight.':''):
    ({Shopkeeper:'Hot stew for everyone! Restore 8 HP per knight for 15 gold.', 'Lost Cache':'You found a forgotten purse with 15 gold.', 'Camping Site':'Rest by the fire and restore 10 HP per knight.'})[event]||'A goblin party blocks your way. Ready your dice!'
  const label=lost?'Try again':won?g.step===4?'Descend':'Draw encounter':shop?'Pass':event==='Camping Site'?'Rest':event==='Lost Cache'?'Take gold':'Fight!'
  open('encounter',title,`<div class="emblem">${art(lost?10:won||event==='Lost Cache'?9:shop?8:event==='Camping Site'?2:11)}</div><p>${copy}</p><div class="row">${meta.control?((shop&&!won&&!lost?'<button id="buy" class="btn" '+(g.gold<15?'disabled':'')+'>Buy stew</button>':'')+'<button class="btn gold" id="go">'+label+'</button>'):'Waiting for '+hero.name+'…'}</div>`,true)
  if($('#go'))$('#go').onclick=()=>send({type:lost?'reset':won?'draw':'continue'})
  if($('#buy'))$('#buy').onclick=()=>send({type:'continue',buy:true})
}
function backpack(){
  const bag=hero.bag
  const obj=bag.find(t=>t.id===picked)||bag[0]
  picked=obj.id
  const info=items[picked]
  open('bag',art(8)+' '+hero.name+'’s backpack',`
    <div class="pack"><div id="grid">${'<i></i>'.repeat(16)}
    ${bag.map(t=>{
      const [w,h]=size(t)
      return `<button data-id="${t.id}" class="item ${t.id===picked?'chosen':''}" style="left:${t.x*25}%;top:${t.y*25}%;width:${w*25}%;height:${h*25}%"><div style="width:${Math.min(w,h)/w*92}%;rotate:${90*t.r}deg">${art(items[t.id][3])}</div></button>`
    }).join('')}</div>
    <div id="detail">${art(info[3])}<h2>${info[0]}</h2><p>${info[4]}</p>
      <button id="rotate" class="btn" ${control?'':'disabled'}>${svg('roll')} Rotate (R)</button>
      ${[1,2,3].includes(picked)?'<button class="btn gold" id="consume" '+(!control||g.target!==null||(picked!==3&&hero.hp===hero.max)?'disabled':'')+'>Use item</button>':''}
    </div></div><p>Drag items to rearrange. Press R while dragging to rotate.</p>`)
  $('#rotate').onclick=()=>rotate(obj)
  if($('#consume'))$('#consume').onclick=()=>{close();send({type:'use',i:picked})}
  document.querySelectorAll('.item').forEach(el=>{
    el.onpointerdown=e=>{
      e.preventDefault()
      const o=bag.find(t=>t.id===Number(el.dataset.id))
      picked=o.id
      if(!control)return backpack()
      const rect=el.getBoundingClientRect()
      packDrag={o:{...o},el,dx:e.clientX-rect.x,dy:e.clientY-rect.y,x:e.clientX,y:e.clientY}
      el.classList.add('moving')
    }
  })
}
function move(o){send({type:'move',i:o.id,x:o.x,y:o.y,r:o.r});sound('slot')}
function rotate(o){
  const t={...o,r:(o.r+1)%4}
  const [w,h]=size(t)
  t.x=Math.min(4-w,t.x)
  t.y=Math.min(4-h,t.y)
  if(fits(hero.bag,t))move(t)
  else{
    $('#detail p').textContent='No space here. Drag and press R to rotate.'
    sound('miss')
  }
}
function preview(){
  const {o,el,x,y,dx,dy}=packDrag
  const rect=$('#grid').getBoundingClientRect(),unit=rect.width/4
  o.x=Math.round((x-dx-rect.x)/unit)
  o.y=Math.round((y-dy-rect.y)/unit)
  const [w,h]=size(o)
  Object.assign(el.style,{left:o.x*25+'%',top:o.y*25+'%',width:w*25+'%',height:h*25+'%'})
  el.firstChild.style.width=Math.min(w,h)/w*92+'%'
  el.firstChild.style.rotate=o.r*90+'deg'
  el.classList.toggle('invalid',!fits(hero.bag,o))
}
addEventListener('pointermove',e=>{
  if(packDrag){packDrag.x=e.clientX;packDrag.y=e.clientY;preview()}
})
addEventListener('pointerup',()=>{
  if(!packDrag)return
  const {o}=packDrag
  packDrag=null
  if(fits(hero.bag,o))move(o)
  else {sound('miss');backpack()}
})
addEventListener('pointercancel',()=>{if(packDrag){packDrag=null;backpack()}})
addEventListener('keydown',e=>{
  if(e.key==='Escape'&&!modal.open)cancelTarget()
  if(e.key.toLowerCase()==='r'&&panel==='bag'&&control){
    if(packDrag){
      const d=packDrag,unit=$('#grid').getBoundingClientRect().width/4
      ;[d.dx,d.dy]=[size(d.o)[1]*unit-d.dy,d.dx]
      d.o.r=(d.o.r+1)%4
      preview()
    }else $('#rotate').click()
  }
})
