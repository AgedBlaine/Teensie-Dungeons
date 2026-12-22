"""Dungeon entry and card-turn foley. Stage and check before importing."""
import numpy as np, wave, hashlib, sys, json
from pathlib import Path
data = Path(__file__).resolve().parents[1]/'data'
stage = data.parents[1]/'.tools'/'entry-takes'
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
for event,seconds,peak in [('Light torch',1.36,.43),('Stone door',2.18,.44),('Dungeon overture',3.62,.4),('Turn page',.32,.19)]:
    names=pools[event]=[]
    for i in range(4 if event=='Turn page' else 3):
        t=np.arange(round(rate*seconds))/rate
        if event=='Light torch':
            y=noise(80,620)*burst(.02,.076,.32)+noise(600,3600)*burst(0,.006,.14)*.48
            for at in rng.uniform(.02,1.17,34):
                y+=noise(1250,6500)*burst(at,.0004,.005)*rng.uniform(.08,.64)
        elif event=='Stone door':
            scrape=np.minimum(1,t*6)*np.clip((1.88-t)*6,0,1)
            y=(noise(32,168)*.58+noise(280,1450)*.14)*scrape*(.9+.11*tone(9)+.12*tone(17))
            for at in [0,1.84]:
                y+=(noise(40,350)+tone(65)*.9)*burst(at,.008,.105)
            for at in rng.uniform(.05,1.98,42):
                y+=noise(420,3400)*burst(at,.001,.022)*rng.uniform(.09,.34)
        elif event=='Dungeon overture':
            y=tone(48)*burst(.03,.012,.52)
            for note,at,gain in [(38,0,1),(45,.08,.76),(50,.16,.67),(53,.55,.49),(57,.83,.39),(62,1.08,.25)]:
                f=440*2**((note-69)/12)
                for player in range(5):
                    phase=2*np.pi*f*rng.uniform(.996,1.004)*t+.13*tone(rng.uniform(4,6))+rng.uniform(0,6)
                    env=burst(at+rng.uniform(0,.07),.14,1.55)*np.clip((seconds-t)/1.3,0,1)**2
                    y+=env*gain*sum(np.sin(h*phase)/h**1.36 for h in range(1,10))
            y+=noise(500,3600)*burst(.06,.2,.75)*.046
        else:
            y=noise(320,3400)*burst(.01,.038,.065)+noise(110,850)*burst(.128,.005,.032)*.62
            y+=noise(800,5600)*burst(.222,.002,.018)*.34
        y*=np.clip((seconds-t-.002)*24,0,1)
        y*=peak/max(abs(y))
        pcm=np.round(y*32767).astype('<i2')
        assert .008<y.std()<.2 and pcm[0]==pcm[-1]==0
        unique.add(hashlib.sha256(pcm).digest())
        name=f'TD {event} {i+1:02d}'
        names.append(name)
        with wave.open(str(stage/(name+'.wav')),'wb') as w:
            w.setparams((1,2,rate,0,'NONE',''))
            w.writeframes(pcm.tobytes())
assert len(unique)==13
print('13 unique takes validated')
if '--import'   in sys.argv:
    manifest = data/'sounds.json'
    bank = json.loads(manifest.read_text(encoding='utf-8-sig'))
    assert all(e not in bank['pools'] for e in pools)
    for names in pools.values():
        for name in names:
            assert name not in bank['edits'] and not (data/'Sounds'/(name+'.wav')).exists()
    backup = data.parent/'SoundHistory'/'sounds.json.before-entry'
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


