"""Treasury and camp foley. Stage and check before importing."""
import numpy as np, wave, hashlib, sys, json
from pathlib import Path
data = Path(__file__).resolve().parents[1]/'data'
stage = data.parents[1]/'.tools'/'spoils-takes'
stage.mkdir(parents=True,exist_ok=True)
pools={}
rate=24000
rng=np.random.default_rng(17622)
def noise(lo,hi):
    f=np.fft.rfftfreq(len(t),1/rate)
    n=np.fft.irfft(np.fft.rfft(rng.normal(size=len(t)))*np.exp(-(f/hi)**4)*(1-np.exp(-(f/lo)**4)))
    return n/n.std()
def burst(at,attack,decay):
    u=np.maximum(0,t-at)
    return (1-np.exp(-u/attack))*np.exp(-u/decay)
def tone(f):
    return np.sin(t*2*np.pi*f)
unique=set()
for event,seconds,peak in [('Lift gold',.24,.3),('Drop gold',.46,.35),('Open chest',1,.42),('Loot pop',.19,.29),('Campfire',8,.12)]:
    names=pools[event]=[]
    for i in range(3 if event=='Campfire' else 5):
        t=np.arange(round(rate*seconds))/rate
        f=rng.uniform(955,1360)
        y=t*0
        if 'gold' in event:
            drop=event.startswith('Drop')
            for j in range(4 if drop else 2):
                at=.003+j*rng.uniform(.024,.048)
                hz=f*(1-.09*j if drop else 1+.26*j)
                y+=(tone(hz)+.65*tone(hz*2.44)+.23*tone(hz*4.16))*burst(at,.0008,.049)/(1+j*.55)
                y+=noise(700,6700)*burst(at,.0002,.006)*.49
                y+=tone(295)*burst(at,.001,.018)
        elif event=='Loot pop':
            y=np.sin(6.283*(t*f*.62-13*(1-np.exp(-t*31))))*burst(0,.004,.028)
            y+=.24*noise(250,2300)*burst(.004,.001,.008)+.35*tone(f*1.2)*burst(.017,.001,.031)
        elif event=='Open chest':
            y=(tone(f*.49)+tone(f*1.34)+noise(760,4400))*burst(.01,.001,.03)
            for at in [.07,.55]:
                y+=(tone(f*.103)+.5*tone(230)+noise(78,800)*.6)*burst(at,.002,.067)
            for at in np.linspace(.11,.51,31)**1.1:
                y+=(tone(f*(.15+at*.38))+.41*noise(400,1300))*burst(at,.001,.009)*.54
            for j in range(3): y+=tone(654*1.25**j)*burst(.46+.069*j,.009,.11)*.45
        else:
            y=(noise(95,540)*.24+noise(580,3600)*.053)*(1+.2*tone(.75)+.12*tone(1.625))
            for at in rng.uniform(.03,7.88,185):
                a=int(at*rate)
                u=np.arange(2400)/rate
                y[a:a+2400]+=rng.normal(size=len(u))*np.exp(-u*rng.uniform(75,850))*rng.uniform(.05,1.4)
            y*=np.clip(t*20,0,1)
        y=np.fft.irfft(np.fft.rfft(y)*np.exp(-(np.fft.rfftfreq(len(y),1/rate)/7850)**8))
        y*=np.clip(t*2200,0,1)
        y*=np.clip((seconds-t-.002)*24,0,1)
        y*=peak/max(abs(y))
        pcm=np.round(y*32767).astype('<i2')
        assert .002<y.std()<.2 and pcm[0]==pcm[-1]==0
        unique.add(hashlib.sha256(pcm).digest())
        name=f'TD {event} {i+1:02d}'
        names.append(name)
        with wave.open(str(stage/(name+'.wav')),'wb') as w:
            w.setparams((1,2,rate,0,'NONE',''))
            w.writeframes(pcm.tobytes())
assert len(unique)==23
print('23 unique takes validated')
if '--import'   in sys.argv:
    manifest = data/'sounds.json'
    bank = json.loads(manifest.read_text(encoding='utf-8-sig'))
    assert all(e not in bank['pools'] for e in pools)
    for names in pools.values():
        for name in names:
            assert name not in bank['edits'] and not (data/'Sounds'/(name+'.wav')).exists()
    backup = data.parent/'SoundHistory'/'sounds.json.before-spoils'
    with backup.open('xb') as b:
        b.write(manifest.read_bytes())
    for names in pools.values():
        for name in names:
            wav = name+'.wav'
            (data/'Sounds'/wav).write_bytes((stage/wav).read_bytes())
            bank['edits'][name] = dict(start=0,end=1,high=0,low=12000,intensity=0,wet=.25,
                pitch=0,jitter=5,speed=1,volume=0,points=[[0,1],[1,1]])
    bank['pools'].update(pools)
    tmp = manifest.with_suffix('.tmp')
    tmp.write_text(json.dumps(bank,indent=2,ensure_ascii=False)+'\n', encoding='utf8')
    tmp.replace(manifest)


