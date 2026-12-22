"""Small metal links drawn tight, with the clasp closing at 240 ms."""
from pathlib import Path
import sys, wave, json, hashlib
import numpy as np

data = Path(__file__).resolve().parents[1]/'data'
stage = data.parents[1]/'.tools'/'chain-takes'
stage.mkdir(parents=True, exist_ok=True)
pools = {'Lock die': []}
unique = set()
for i in range(8):
    rng = np.random.default_rng(9127+i)
    rate = 24000
    t = np.arange(int(.52*rate))/rate
    y = np.zeros_like(t)
    for at, gain in [(0.012,.32),(.054,.45),(.098,.38),(.147,.55),(.183,.31),(.24,1),(.269,.33),(.303,.15)]:
        u = np.maximum(t-at-rng.uniform(-.005,.005),0)
        f = rng.uniform(1240,1790)
        ring = rng.normal(size=len(t))*.48*np.exp(-u/.0014)
        for ratio, amp in [(1,.48),(1.58,.55),(2.31,.38),(3.27,.24),(4.48,.12)]:
            ring += amp*np.sin(2*np.pi*f*ratio*u)*np.exp(-u/rng.uniform(.012,.043))
        if gain == 1:
            ring += 1.1*np.sin(2*np.pi*590*u)*np.exp(-u/.012)
        y += gain*ring*(1-np.exp(-u/.00023))
    hz = np.fft.rfftfreq(len(t),1/rate)
    y = np.fft.irfft(np.fft.rfft(y)*np.clip((9200-hz)/2700,0,1))
    y *= np.clip((.519-t)*100,0,1)
    y *= .32/max(abs(y))
    pcm = np.round(y*32767).astype('<i2')
    power = abs(np.fft.rfft(pcm))**2
    assert .012 < y.std() < .06 and power[hz>9500].sum()/power.sum() < 1e-5
    unique.add(hashlib.sha256(pcm).digest())
    name = f'TD Lock die {i+1:02d}'
    pools['Lock die'].append(name)
    with wave.open(str(stage/(name+'.wav')), 'wb') as w:
        w.setparams((1,2,rate,0,'NONE',''))
        w.writeframes(pcm.tobytes())
assert len(unique)==8
print('Verified eight chain takes')
if '--import'  in sys.argv:
    manifest = data/'sounds.json'
    bank = json.loads(manifest.read_text(encoding='utf-8-sig'))
    assert all(e not in bank['pools'] for e in pools)
    for names in pools.values():
        for name in names:
            assert name not in bank['edits'] and not (data/'Sounds'/(name+'.wav')).exists()
    backup = data.parent/'SoundHistory'/'sounds.json.before-chains'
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


