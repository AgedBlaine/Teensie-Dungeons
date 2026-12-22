const paths={
 door:'M3 21V10a9 9 0 1 1 18 0v11h-5V10a4 4 0 1 0-8 0v11ZM12 2v4M4 7l4 2m12-2-4 2M3 15h5m8 0h5M1 22h22',
 party:'M15 21v-2a6 6 0 0 0-6-6H8a6 6 0 0 0-6 6v2M12.5 7a4 4 0 1 1-8 0 4 4 0 1 1 8 0M16 4a4 4 0 0 1 0 7m1 3a6 6 0 0 1 5 6v1',
 gear:'M9 4l1-2h4l1 2 2 1 2-.3 2 3.5-1.3 2v3.6l1.3 2-2 3.5-2-.3-2 1-1 2h-4l-1-2-2-1-2 .3-2-3.5 1.3-2v-3.6L3 8.2l2-3.5L7 5ZM15.5 12a3.5 3.5 0 1 1-7 0 3.5 3.5 0 1 1 7 0',
 roll:'M21 4v6h-6M3 20v-6h6M5 8a8 8 0 0 1 14-1l2 3M3 14l2 3a8 8 0 0 0 14-1',
 end:'M5 5l6 7-6 7m9-14 6 7-6 7',
 check:'M4 12l5 5L20 6',
 close:'M5 5l14 14M5 19 19 5',
 arrow:'M2 6h20L12 18Z'
}
export const svg=name=>`<svg aria-hidden="true" viewBox="0 0 24 24" stroke="currentColor" stroke-linecap="round" stroke-linejoin="round" stroke-width="2.3" fill="${name==='arrow'?'currentColor':'none'}"><path d="${paths[name]}"/></svg>`
export const art=(i,s=false)=>`<i class="${s?'sprite':'icon'}" style="--x:${i%4*100/3}%;--y:${Math.floor(i/4)*(s?100:50)}%"></i>`
export const $=q=>document.querySelector(q)
let timer
export function toast(message){
  $('#toast').textContent=message
  clearTimeout(timer)
  timer=setTimeout(()=>$('#toast').textContent='',2100)
}
let audio
export let muted=localStorage.quiet==='yes'
export function toggle(){muted=!muted;localStorage.quiet=muted?'yes':'no';sound('pick')}
addEventListener('pointerdown',()=>{
  if(!audio&&window.AudioContext)audio=new AudioContext()
  audio?.resume()
})
export function sound(type){
  if(muted||!audio)return
  const notes={pick:[490,740],tap:[290,850,1510],hit:[140,65,48],miss:[180,125],heal:[490,660,980],slot:[420,240,940],roll:[220,345,400,610]}
  notes[type].forEach((hz,i)=>{
    const o=audio.createOscillator(),v=audio.createGain()
    const t=audio.currentTime+i*({tap:.001,hit:.012,slot:.014}[type]??.052)
    const duration={tap:.037,slot:.068,hit:.16,heal:.2}[type]??.085
    o.type=type==='heal'?'sine':'triangle'
    o.frequency.value=hz*(type==='tap'?.78+Math.random()*.5:1)
    o.frequency.exponentialRampToValueAtTime(hz*(type==='hit'?.22:.9),t+duration)
    v.gain.setValueAtTime(.105,t)
    v.gain.exponentialRampToValueAtTime(.0001,t+duration)
    o.connect(v).connect(audio.destination)
    o.start(t)
    o.stop(t+duration)
  })
}
