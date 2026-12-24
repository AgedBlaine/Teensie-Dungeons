import { World, Body, Plane, Box, Vec3, Quaternion } from './vendor/cannon-es.js'

// The six CSS cube normals, in face-value order. Z points toward the camera.
export const normals = [[0,0,1],[1,0,0],[0,-1,0],[0,1,0],[-1,0,0],[0,0,-1]].map(a=>new Vec3(...a))
export function simulate(seed,count=4,record=false) {
  const rand=()=> (seed=Math.imul(1664525,seed)+1013904223>>>0)/4294967296
  const world=new World({gravity:new Vec3(0,0,-35)})
  world.defaultContactMaterial.restitution=.39
  world.defaultContactMaterial.friction=.39
  for(const [x,y,rx,ry] of [[0,0,0,0],[-2,0,0,1],[2,0,0,-1],[0,-2,-1,0],[0,2,1,0]]){
    const wall=new Body({shape:new Plane(),position:new Vec3(x,y,0)})
    wall.quaternion.setFromEuler(rx*Math.PI/2,ry*Math.PI/2,0)
    world.addBody(wall)
  }
  const dice=Array.from({length:count},(_,i)=>{
    const b=new Body({mass:1,shape:new Box(new Vec3(.5,.5,.5)), angularDamping:.35})
    b.position.set(i%2?1:-1,i>1?1:-1,2+rand()*1.7)
    b.quaternion.setFromEuler(rand()*6.28,rand()*6.28,rand()*6.28)
    b.velocity.set(rand()*9-4.5,rand()*9-4.5,0)
    b.angularVelocity.set(rand()*32-16,rand()*32-16,rand()*32-16)
    world.addBody(b)
    return b
  })
  const frames=[]
  for(let i=0;i<210;i++){
    world.step(1/120)
    if(record && i%2===1) frames.push(dice.map(b=>({
      x:b.position.x,y:b.position.y,z:b.position.z,q:b.quaternion.clone(),impact:b.velocity.z
    })))
  }
  const values=dice.map(b=>{
    const heights=normals.map(n=>b.quaternion.vmult(n).z)
    return heights.indexOf(Math.max(...heights))+1
  })
  return {values,frames}
}
export const facing = value=>new Quaternion().setFromVectors(normals[value-1],normals[0])
