"""Build the 48 kHz close combat bank from locally held, hash-checked recordings."""
import hashlib
import json
from pathlib import Path
import struct
import sys
import numpy as np
from scipy import signal
import soundfile as sf

def bank(project, dest):
    sources=json.loads((project/'unreal/Tools/EstuaryAudio/sources.json').read_text(encoding='utf8'))['sources']
    clips=[]
    def take(name,hp,lp,limit=1.6,start=0,end=None):
        if name=='winded':
            info=dict(path='samples/winded.wav',sha256='08d9c9e15426f0cd889b63867a3bc68bafd985e8d39fd57f805d4372b23aeeca')
        else:
            info=sources[name]
            assert info['license']=='CC0-1.0'
        path=project/'work'/info['path']
        if hashlib.sha256(path.read_bytes()).hexdigest()!=info['sha256']:
            raise ValueError(path)
        y,sr=sf.read(path,always_2d=True)
        x=y[round(sr*start):round(sr*end) if end else None].mean(axis=1)
        x=signal.resample_poly(x,48000,sr)
        x=signal.sosfilt(signal.butter(2,[hp,lp],btype='bandpass',fs=48000,output='sos'),x)
        active=np.flatnonzero(np.abs(x)>.018*np.max(np.abs(x)))
        x=x[max(0,active[0]-125):active[-1]+1300][:int(limit*48000)]
        a=640 if name=='winded' else 36
        tail=min(len(x)//3,3700 if name=='winded' else 1400)
        x[:a]*=np.linspace(0,1,a)**1.5
        x[-tail:]*=np.linspace(1,0,tail)**1.5
        rms=np.max(np.sqrt(np.convolve(x*x,np.ones(1152)/1152,'valid')))
        x*=min(.94/np.max(np.abs(x)),.225/max(.0001,rms))
        clips.append((name,np.rint(x*32767).astype('<i2')))
    for ground in ('Sand','Stone'):
        for foot in 'LR':
            for i in range(1,4):
                take(ground+foot+str(i),68,11900)
    for i in range(1,5):take('cloth'+str(i),170,13000,.38)
    for name in ('knifeSlice','knifeSlice2'):take(name,174,14800,.47)
    for i in range(1,4):take('drawKnife'+str(i),490,15800,.46)
    for i in range(1,4):take('metalPot'+str(i),280,13200,.65)
    take('chop',63,8900)
    take('dropLeather',52,4000)
    take('metalLatch',185,12700)
    take('metalClick',160,14400)
    for start,end in [(0,.806),(.998,1.767),(2.048,3.19)]:
        take('winded',159,8370,start=start,end=end)
    take('doorClose_2',45,2450)
    take('beltHandle1',140,8800)
    take('beltHandle2',140,8800)
    assert len(clips)==34
    dest.parent.mkdir(exist_ok=True,parents=True)
    with dest.open('wb') as f:
        f.write(struct.pack('<4sII',b'BFO1',48000,len(clips)))
        for name,x in clips:
            f.write(struct.pack('<I',len(x)))
            f.write(x.tobytes())
    print(len(clips),'takes',dest.stat().st_size,hashlib.sha256(dest.read_bytes()).hexdigest())

if __name__=='__main__':
    bank(Path(sys.argv[1]),Path(sys.argv[2]))
