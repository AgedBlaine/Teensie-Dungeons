import {simulate} from './physics.js'

export const knights=['Violet','Clover','Pip','Rowan']
export const skills=[
  {name:'Sword Slash',needs:['Any'],side:'foe'},
  {name:'Guard',needs:['Even'],side:'ally'},
  {name:'First Aid',needs:['Odd'],side:'ally'},
  {name:'Smash',needs:['4+','Any'],side:'foe'}
]
export const items=[
  ['Iron shield',2,2,1,'Gain 2 armor at the start of each fight.'],
  ['Carrot',1,2,5,'Eat to heal yourself for 4 HP.'],
  ['Ruby tonic',1,1,4,'Drink to heal yourself for 8 HP.'],
  ['Storm scroll',2,1,6,'Deal 3 damage to every enemy.'],
  ['Sapphire ring',1,1,7,'First Aid restores 1 extra HP.'],
  ['Longsword',1,3,0,'Sword Slash deals 1 extra damage.']
]
export function fits(bag,o){
  const [w,h]=size(o)
  return Number.isInteger(o.x)&&Number.isInteger(o.y)&&Number.isInteger(o.r)&&o.r>=0&&o.r<4&&
    o.x>=0&&o.y>=0&&o.x+w<=4&&o.y+h<=4&&bag.every(t=>{
      const [a,b]=size(t)
      return o.id===t.id||o.x>=t.x+a||o.y>=t.y+b||o.x+w<=t.x||o.y+h<=t.y
    })
}
export function size(o){
  const dims=items[o.id].slice(1,3)
  return o.r%2?dims.reverse():dims
}
export function matches(n,need){
  return !!n && (need==='Any'||(need==='4+'?n>=4:need==='Even'?n%2===0:n%2===1))
}
export function bonus(g,k){
  const has=id=>Number(g.heroes[g.active].bag.some(t=>t.id===id))
  return [(g.order.filter(i=>g.heroes[i].hp).slice(-2).includes(g.active)?2:0)+has(5),0,1+has(4),2][k]
}
const pick=arr=>arr[Math.floor(Math.random()*arr.length)]
function deck(){
  const events=['Shopkeeper','Camping Site','Lost Cache']
  const mid=['Major Encounter',events.splice(events.indexOf(pick(events)),1)[0],pick(events)]
  return ['Minor Encounter',...Array.from({length:3},()=>mid.splice(mid.indexOf(pick(mid)),1)[0]),'Goblin King']
}
export function fresh(){
  const heroes=knights.map((name,id)=>({id,name,hp:24,max:24,armor:0,
    bag:[[0,0],[2,0],[0,2],[1,2],[2,3],[3,0]].map(([x,y],id)=>({id,x,y,r:0}))}))
  const g={floor:1,step:0,deck:deck(),gold:30,order:[0,1,2,3],heroes,turn:0}
  battle(g)
  return g
}
function battle(g){
  const type=g.deck[g.step]
  const king=type==='Goblin King', major=type==='Major Encounter'
  g.foes=(king?[0,3,2]:[0,1,2]).map((kind,id)=>{
    const max=[26,20,16,50][kind]+(g.floor-1)*4+(major?8:0)
    return {id,kind,name:['Guard','Sneak','Shaman','Goblin King'][kind],max,hp:max,
      armor:[3,1,0,5][kind]+Number(major),power:[6,4,4,9][kind]+g.floor-1+Number(major)}
  })
  for(const h of g.heroes) h.armor=h.bag.some(t=>t.id===0)?2:0
  g.phase='battle'
  g.queue=[]
  g.round=0
  next(g)
}
function roll(g){
  g.seed=Math.floor(Math.random()*4294967296)
  g.rolled=g.dice.map((n,i)=>n?i:-1).filter(i=>i>=0&&!g.slots.flat().includes(i))
  const {values}=simulate(g.seed,g.rolled.length)
  g.rolled.forEach((idx,i)=>g.dice[idx]=values[i])
}
function next(g){
  if(!g.queue.length){
    g.round++
    g.queue=g.order.filter(i=>g.heroes[i].hp).reverse()
  }
  g.active=g.queue.shift()
  g.turn++
  g.reroll=g.swap=true
  g.used=[]
  g.dice=[1,1,1,1]
  g.slots=skills.map(s=>s.needs.map(()=>null))
  g.target=null
  roll(g)
}
export function aim(g,f){
  const alive=g.order.filter(i=>g.heroes[i].hp).reverse()
  return alive[Math.min(alive.length-1,[0,1,3,0][f.kind])]
}
function hurt(t,n){
  const hit=Math.max(0,n-t.armor)
  t.armor=Math.max(0,t.armor-n)
  t.hp=Math.max(0,t.hp-hit)
}
function heal(t,n){ t.hp=Math.min(t.hp+n,t.max) }
function victory(g){
  if(g.foes.some(f=>f.hp))return
  g.reward=g.step===4?25:12
  g.gold+=g.reward
  g.phase='won'
}
export function apply(g,a){
  const {type,i,k,s}=a
  const hero=g.heroes[g.active]
  if(type==='reset')return fresh()
  if(type==='move'){
    const obj=hero.bag.find(t=>t.id===i)
    if(obj){
      const o={id:i,x:a.x,y:a.y,r:a.r}
      if(fits(hero.bag,o))Object.assign(obj,o)
    }
    return g
  }
  if(type==='draw'&&g.phase==='won'){
    if(++g.step===5){
      g.step=0
      g.deck=deck()
      g.floor++
      g.heroes.forEach(h=>heal(h,12))
    }
    g.phase='event'
    return g
  }
  if(type==='continue'&&g.phase==='event'){
    const event=g.deck[g.step]
    if(event.includes('Encounter')||event==='Goblin King')battle(g)
    else {
      if(event==='Lost Cache')g.gold+=15
      if(event==='Camping Site')g.heroes.forEach(h=>heal(h,10))
      if(event==='Shopkeeper'&&a.buy&&g.gold>=15){
        g.gold-=15
        g.heroes.forEach(h=>heal(h,8))
      }
      g.step++
    }
    return g
  }
  if(g.phase!=='battle')return g
  const assigned=g.slots.flat()
  if(type==='end'){
    if(!g.queue.length){
      g.phase='enemy'
      g.enemy=0
      g.target=null
    }else next(g)
  }else if(type==='remove'&&Number.isInteger(i)&&assigned.includes(i)){
    g.slots=g.slots.map(row=>row.map(v=>v===i?null:v))
    g.target=null
  }else if(type==='cast'&&g.target!==null&&Number.isInteger(i)){
    const key=g.target
    const t=(skills[key].side==='foe'?g.foes:g.heroes)[i]
    if(t?.hp && !(key===2&&t.hp===t.max)){
      const n=g.slots[key].reduce((sum,idx)=>sum+g.dice[idx],bonus(g,key))
      const shown=key===2?Math.min(t.max-t.hp,n):n
      if(key===1)t.armor+=n
      else if(key===2)heal(t,n)
      else hurt(t,n)
      g.slots[key].forEach(idx=>g.dice[idx]=0)
      g.slots[key].fill(null)
      g.used.push(key)
      g.target=null
      g.fx={actor:g.active,side:skills[key].side,i,n:shown,key}
      victory(g)
    }
  }else if(g.target===null){
    if(type==='swap'&&g.swap&&g.heroes[i]?.hp&&i!==g.active&&Number.isInteger(i)){
      const p=g.order.indexOf(i),q=g.order.indexOf(g.active)
      g.order[p]=g.active
      g.order[q]=i
      g.swap=false
    }
    if(type==='use'&&[1,2,3].includes(i)&&hero.bag.some(t=>t.id===i)){
      if(i!==3&&hero.hp===hero.max)return g
      hero.bag=hero.bag.filter(t=>t.id!==i)
      if(i===3)g.foes.forEach(t=>hurt(t,3))
      else heal(hero,i===1?4:8)
      victory(g)
    }
    if(type==='reroll'&&g.reroll&&g.dice.some((d,i)=>d&&!assigned.includes(i))){
      g.reroll=false
      roll(g)
    }
    if(type==='slot'&&[k,s,i].every(Number.isInteger)&&g.slots[k]?.[s]===null&&!g.used.includes(k)&&
       !assigned.includes(i)&&matches(g.dice[i],skills[k].needs[s])){
      g.slots[k][s]=i
      if(!g.slots[k].includes(null))g.target=k
    }
  }
  return g
}
export function enemyStep(g){
  const f=g.foes.filter(t=>t.hp)[g.enemy++]
  if(!f){
    next(g)
    g.phase='battle'
    return
  }
  const i=aim(g,f)
  hurt(g.heroes[i],f.power)
  g.fx={actor:f.id,side:'ally',i,n:f.power,key:-1}
  if(!g.heroes.some(h=>h.hp))g.phase='lost'
}
