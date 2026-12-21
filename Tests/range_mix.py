"""Inspect the range-study mixer at the exact ticks where a shield was struck."""
from pathlib import Path
import re,sys,wave
import numpy as np
def check(folder):
    log=(folder/'Range.log').read_text(encoding='utf8',errors='replace')
    pcm=folder/'Test/Saved/Close.pcm'
    if pcm.stat().st_size!=735*800*4:raise ValueError('truncated mix')
    samples=np.fromfile(pcm,dtype='<i2').reshape(-1,2)
    peak=np.abs(samples.astype('i4')).max()
    if not 500<peak<32500:raise ValueError(('clipping or silence',peak))
    cases=re.split(r'GUARD_BEGIN id=\d+',log)[1:]
    events=[]
    for i,case in enumerate(cases):
        contact=re.findall(r'GUARD_MATERIAL wood=(\d) radius=([.\d]+)',case)
        if not contact:continue
        triggers=re.findall(r'FOL frame=(\d+) .+contact=1 block=1 issued=(\d+)',case)
        if len(triggers)!=1 or len(contact)!=1:raise ValueError(('missing sound',i))
        frame,issued=map(int,triggers[0])
        at=800*(frame-1)
        pulse=samples[at:at+8000].astype(float)/32768.
        if not issued or np.max(np.abs(pulse))<.02:raise ValueError(('missing mix',frame))
        wood,radius=contact[0]
        events.append((wood,frame,float(radius)))
    if len(events)<2:raise ValueError('too few events')
    print('Shield mix events',events,'peak',peak)
    with wave.open(str(folder/'Range.wav'),'wb') as audio:
        audio.setparams((2,2,48000,0,'NONE','NONE'))
        audio.writeframes(samples.tobytes())
if __name__=='__main__':check(Path(sys.argv[1]))
