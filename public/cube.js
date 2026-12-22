import {Quaternion,Vec3} from './vendor/cannon-es.js'
import {normals,facing} from './physics.js'
const pips=[[5],[1,9],[1,5,9],[1,3,7,9],[1,3,5,7,9],[1,3,4,6,7,9]]
const basis=normals.map(n=>{
  const x=n.x?new Vec3(0,0,-n.x):new Vec3(1,0,0)
  return [x,n.cross(x)]
})
export function orient(value,x,y,z){
  const rad=Math.PI/180
  return new Quaternion().setFromEuler(x*rad,y*rad,z*rad).mult(facing(value))
}

// Orthographic projection of a beveled die. The rounded strokes along the
// exposed edges overlap, keeping the bevel continuous during a tumble.
export function draw(canvas,q){
  const ctx=canvas.getContext('2d')
  ctx.setTransform(152,0,0,152,128,128)
  ctx.clearRect(-1,-1,2,2)
  ctx.lineCap=ctx.lineJoin='round'
  const faces=normals.map((n,i)=>({n:q.vmult(n),i})).filter(f=>f.n.z>0).sort((a,b)=>a.n.z-b.n.z)
  const polygons=faces.map(({n,i})=>{
    const [u,v]=basis[i].map(b=>q.vmult(b))
    const path=new Path2D()
    for(const [a,b] of [[-1,-1],[1,-1],[1,1],[-1,1]]){
      path.lineTo(.41*(n.x+u.x*a+v.x*b),.41*(n.y+u.y*a+v.y*b))
    }
    path.closePath()
    return {n,i,u,v,path}
  })
  for(const {path} of polygons){
    ctx.strokeStyle='#542f31'
    ctx.lineWidth=.21
    ctx.stroke(path)
  }
  for(const {n,i,u,v,path} of polygons){
    const l=Math.max(0,Math.min(1,n.z*.98-n.y*.26-n.x*.14))
    const shade=(r,g,b)=>'rgb('+[r-44*(1-l),g-72*(1-l),b-78*(1-l)].join(',')+')'
    const grad=ctx.createLinearGradient(-.16,-.45,.15,.5)
    grad.addColorStop(0,shade(255,255,251))
    grad.addColorStop(.75,shade(255,241,213))
    grad.addColorStop(1,shade(231,188,143))
    ctx.lineWidth=.185
    ctx.strokeStyle=ctx.fillStyle=grad
    ctx.stroke(path)
    ctx.fill(path)
    ctx.save()
    ctx.transform(u.x,u.y,v.x,v.y,.49*n.x,.49*n.y)
    for(const p of pips[i]){
      const x=((p-1)%3-1)*.256,y=(Math.floor((p-1)/3)-1)*.256
      const radius=i===0?.144:.101
      for(const [off,color] of [[.012,'#fff6de'],[0,i===0?'#ca2524':'#201427'],[-.018,i===0?'#ef4932':'#382638']]){
        ctx.beginPath()
        ctx.arc(x,y+off,radius*(off<0?.75:1),0,Math.PI*2)
        ctx.fillStyle=color
        ctx.fill()
      }
    }
    ctx.restore()
  }
}
