"""Generate isolated one-shot impacts. Verify all takes before importing them."""
from pathlib import Path
import hashlib, json, wave, sys
import numpy as np

stage = Path(__file__).resolve().parents[2]/'.tools'/'impact-takes'
stage.mkdir(parents=True,exist_ok=True)
data = Path(__file__).resolve().parents[1]/'data'
pools = {}
unique = set()
for hard, event in enumerate(('Die on tray','Die on die')):
    names = pools[event] = []
    stats = []
    for i in range(12):
        rng = np.random.default_rng(42711 + i + hard*100)
        rand = rng.uniform
        n = 3456 if hard else 5760
        t = np.arange(n)/48000
        f = np.fft.rfftfreq(n,1/48000)
        # One contact only. Wood modes decay slowly under the shell's edge click.
        modes = ([(805,.23,115),(1443,.62,146),(2240,.48,216),(3664,.39,301),(5241,.32,415)]
                 if hard else [(193,.29,58),(355,.52,75),(571,.46,109),(968,.31,134),
                               (1586,.24,192),(2631,.22,310),(4089,.14,397)])
        tuning = rand(.91,1.09)
        x = np.zeros(n)
        for hz,amp,fall in modes:
            freq = hz*tuning*rand(.963,1.037)
            phase = freq*(t+.00013*(1-np.exp(-t*975)))
            x += rand(.8,1.2)*amp*np.sin(2*np.pi*phase)*np.exp(-t*fall*rand(.86,1.17))
        x += rng.standard_normal(n)*(.42*np.exp(-t*1240)+.064*np.exp(-t*243))
        x = np.tanh(x*(1-np.exp(-t*16000)))
        eq = (1-np.exp(-(f/115)**4))*np.cos(np.clip((f-5100)/3700,0,1)*np.pi/2)**2
        y = np.fft.irfft(np.fft.rfft(x)*eq,n=n)[::2]
        y[:14] *= np.sin(np.linspace(0,np.pi/2,14))**2
        y[-96:] *= np.linspace(1,0,96)
        # Match energy within each family so velocity controls perceived strength.
        y *= min(.72/max(abs(y)),(.081 if hard else .092)/np.std(y))
        name = f'TD {event} {i+1:02}'
        names.append(name)
        path = stage/(name+'.wav')
        with wave.open(str(path),'wb') as w:
            w.setparams((1,2,24000,0,'NONE',''))
            w.writeframes(np.round(y*32767).astype('<i2').tobytes())
        with wave.open(str(path),'rb') as w:
            pcm = np.frombuffer(w.readframes(w.getnframes()),dtype='<i2')/32768.
        unique.add(hashlib.sha256(path.read_bytes()).digest())
        p = abs(np.fft.rfft(pcm))**2
        p /= p.sum()
        hz = np.fft.rfftfreq(len(pcm),1/24000)
        top = p[hz>=10000/1.05].sum()
        assert top<1e-5 and max(abs(pcm))<.73 and pcm[0]==pcm[-1]==0 and np.std(pcm)>.055
        stats.append((np.std(pcm),sum(hz*p),10*np.log10(top)))
    print(event, 'RMS, centroid Hz, upper band dB: min/max',np.min(stats,axis=0),np.max(stats,axis=0))
assert len(unique)==24
if '--import' in sys.argv:
    manifest = data/'sounds.json'
    bank = json.loads(manifest.read_text(encoding='utf-8-sig'))
    assert all(e not in bank['pools'] for e in pools)
    for names in pools.values():
        for name in names:
            assert name not in bank['edits'] and not (data/'Sounds'/(name+'.wav')).exists()
    backup = data.parent/'SoundHistory'/'sounds.json.before-impacts'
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


