"""Check recordings captured at 60 fps by the UE combat mixer."""
from pathlib import Path
import sys
import re
import wave
import hashlib
import numpy as np

bank_hash='62984d4deeec3c8f86148bfa1e65fd18c9fbeeecae1bf1d09e60f2ee01c0c215'

steel_hash='b3903b005cc874691c19b1b864072289dc7bf777d529df49ae079b4596f77dbd'

def check(folder,gate=False,steel=False,install=None):
    root=Path(folder)
    bank=(root if install is None else Path(install))/'Windows/BBAEBIUS/Close.fol'
    if hashlib.sha256(bank.read_bytes()).hexdigest()!=(steel_hash if steel else bank_hash):raise ValueError(bank)
    mode='Gate' if gate else 'ArenaVerify'
    log=(root/(mode+'.log')).read_text(encoding='utf8',errors='replace')
    if 'CLOSE_FOLEY ready=1 takes=34 rate=48000 channels=2 bytes=1331202' not in log:raise ValueError('Missing bank')
    pcm=root/('Test' if gate else mode)/'Saved/Close.pcm'
    sound=np.fromfile(pcm,'<i2').reshape(-1,2).astype(float)/32768.
    if len(sound)<(334 if gate else 540)*800:raise ValueError('Short trace')
    events=[dict((k,int(v)) for k,v in re.findall(r'(\w+)=(\d+)',line)) for line in log.splitlines() if 'FOL frame=' in line]
    events=[e for e in events if e['frame']*800<=len(sound)]
    if not events or not all(e['issued']>0 for e in events):raise ValueError('No sounds')
    peak=np.abs(sound).max()
    width=np.sqrt(np.mean(np.square(sound[:,0]-sound[:,1])))
    if not (.06<peak<.99 and width>.0008):raise ValueError((peak,width))
    print(mode, 'frames',len(sound)//800,'peak %.2f dBFS'%(20*np.log10(peak)),'L-R RMS %.5f'%width)
    for kind in ('steps',) if gate else ('steps','cut','contact','block'):
        frames=[e['frame'] for e in events if e[kind]]
        if len(frames)<1:raise ValueError('No '+kind)
        levels=[np.abs(sound[(i-1)*800:(i+5)*800]).max() for i in frames]
        print(kind,len(frames),'max',round(max(levels),3))
        if max(levels)<.04:raise ValueError('Silent '+kind)
    if any('right' in e for e in events):
        if gate:
            hero=[e for e in events if e['steps']&1]
            if not 9<=len(hero)<=22 or {e['right']&1 for e in hero}!={0,1}:
                raise ValueError('Check footfall spacing and both soles')
            print('hero steps',len(hero),'opponent steps',sum(bool(e['steps']&2) for e in events))
        else:
            for bit,name in ((1,'hero'),(2,'opponent')):
                hits=[e['frame'] for e in events if e['contact']&(3-bit)]
                if not hits:continue
                cuts=[e['frame'] for e in events if e['cut']&bit and e['frame']<=hits[0]]
                if not cuts or not 1<=hits[0]-cuts[-1]<=25:
                    raise ValueError(f'{name} first contact without preceding swing')
                print(name,'first swing lead',hits[0]-cuts[-1],'frames')
    target=root/(mode+'.wav')
    with wave.open(str(target),'wb') as wav:
        wav.setparams((2,2,48000,0,'NONE','not compressed'))
        wav.writeframes(pcm.read_bytes())
    return target

if __name__=='__main__':
    check(sys.argv[1],'--gate' in sys.argv)
