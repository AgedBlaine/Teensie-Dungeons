import test from 'node:test'
import assert from 'node:assert/strict'
import {fresh,apply,enemyStep,bonus,aim,fits} from './public/game.js'
import {simulate,normals} from './public/physics.js'
import {orient} from './public/cube.js'

test('simulation replays on the client and rendered faces agree with the roll',()=>{
  const seen=new Set()
  for(let seed=0;seed<16;seed++){
    const {values,frames}=simulate(seed,4,true)
    assert.deepEqual(values,simulate(seed).values)
    values.forEach((v,i)=>{
      const q=frames.at(-1)[i].q
      const zs=normals.map(n=>q.vmult(n).z)
      assert.equal(v,zs.indexOf(Math.max(...zs))+1)
      assert.ok(orient(v,0,0,0).vmult(normals[v-1]).z>.9999)
      seen.add(v)
    })
  }
  assert.equal(seen.size,6)
})

test('armor, healing, invalid slots, undo and per-turn limits',()=>{
  const g=fresh()
  g.dice=[2,3,5,6]
  apply(g,{type:'slot',k:1,s:0,i:1})
  assert.equal(g.target,null)
  apply(g,{type:'slot',k:1,s:0,i:0})
  apply(g,{type:'remove',i:0})
  assert.equal(g.target,null)
  apply(g,{type:'slot',k:1,s:0,i:0})
  apply(g,{type:'cast',i:0})
  assert.equal(g.heroes[0].armor,4)
  apply(g,{type:'slot',k:1,s:0,i:3})
  assert.equal(g.target,null)
  apply(g,{type:'slot',k:2,s:0,i:1})
  apply(g,{type:'cast',i:1})
  assert.equal(g.dice[1],3)
  g.heroes[1].hp=16
  apply(g,{type:'cast',i:1})
  assert.equal(g.heroes[1].hp,21)
  assert.deepEqual(g.dice,[0,0,5,6])
})

test('two distinct dice required for Smash, slotted dice survive reroll',()=>{
  const g=fresh()
  g.dice=[6,2,3,1]
  apply(g,{type:'slot',k:3,s:0,i:0})
  apply(g,{type:'slot',k:3,s:1,i:0})
  assert.equal(g.target,null)
  apply(g,{type:'reroll'})
  assert.deepEqual(g.rolled,[1,2,3])
  assert.equal(g.dice[0],6)
  const n=g.dice[1]
  apply(g,{type:'slot',k:3,s:1,i:1})
  apply(g,{type:'cast',i:0})
  assert.equal(g.foes[0].hp,g.foes[0].max-6-n-2+3)
  assert.equal(g.foes[0].armor,0)
})

test('swaps change damage and incoming attacks without duplicating turns',()=>{
  const g=fresh()
  assert.equal(bonus(g,0),3)
  apply(g,{type:'swap',i:0})
  assert.equal(bonus(g,0),1)
  assert.equal(aim(g,g.foes[0]),0)
  for(let i=3;i>=0;i--){
    assert.equal(g.active,i)
    apply(g,{type:'end'})
  }
  while(g.phase==='enemy')enemyStep(g)
  assert.equal(g.round,2)
  assert.equal(g.heroes[0].hp,20)
  assert.equal(g.active,0)
})

test('inventory rejects overlaps, rotates and consumes',()=>{
  const g=fresh()
  const bag=g.heroes[g.active].bag
  for(const t of bag)assert.ok(fits(bag,t))
  apply(g,{type:'move',i:3,r:1,x:0,y:0})
  assert.equal(bag[3].r,0)
  apply(g,{type:'move',i:3,r:1,x:1,y:2})
  assert.equal(bag[3].r,1)
  apply(g,{type:'use',i:3})
  assert.equal(g.heroes[g.active].bag.length,5)
  assert.equal(g.foes[2].hp,g.foes[2].max-3)
})

test('complete a floor, draw events, beat the king and descend',()=>{
  const g=fresh()
  const encounters=new Set()
  for(let i=0;i<180&&g.floor===1;i++){
    if(g.phase==='won')apply(g,{type:'draw'})
    else if(g.phase==='event')apply(g,{type:'continue',buy:true})
    else if(g.phase==='enemy')enemyStep(g)
    else{
      encounters.add(g.deck[g.step])
      assert.equal(g.phase,'battle')
      g.dice=[6,6,6,6]
      for(const [k,indices] of [[0,[0]],[3,[1,2]]]){
        indices.forEach((i,s)=>apply(g,{type:'slot',i,k,s}))
        apply(g,{type:'cast',i:g.foes.findIndex(f=>f.hp)})
        if(g.phase==='won')break
      }
      if(g.phase==='battle')apply(g,{type:'end'})
    }
  }
  assert.deepEqual([...encounters],['Minor Encounter','Major Encounter','Goblin King'])
  assert.equal(g.floor,2)
  assert.equal(g.step,0)
  assert.equal(g.phase,'event')
})

test('defeat stops the run and restart restores all knights',()=>{
  const g=fresh()
  g.heroes.forEach(h=>{h.hp=1;h.armor=0})
  for(let i=0;i<16&&g.phase!=='lost';i++){
    if(g.phase==='enemy')enemyStep(g)
    else apply(g,{type:'end'})
  }
  assert.equal(g.phase,'lost')
  assert.ok(apply(g,{type:'reset'}).heroes.every(h=>h.hp===24))
})
