"""Prepare 48 kHz source recordings for the UE procedural stereo output.

Usage: python Scripts/ArenaRecordings.py PATH_TO_LOCAL_RECORDINGS [--download]
Use the checked-in manifest for provenance and never package the source files.
"""
from pathlib import Path
import argparse
import hashlib
import json
import struct
import urllib.request

import numpy as np
from scipy import signal
import soundfile as sf

RATE=48000
ROOT=Path(__file__).resolve().parents[1]
SOURCES=json.loads((ROOT/'Scripts/ArenaRecordings.json').read_text(encoding='utf8'))


def source(folder,key,download):
    row=SOURCES[key]
    assert row['license']=='CC0-1.0'
    filename=key+Path(row['source'].split('?')[0]).suffix
    file=folder/filename
    if not file.is_file() and download:
        with urllib.request.urlopen(row['source'],timeout=45) as request:
            raw=request.read(12*1024**2+1)
        if hashlib.sha256(raw).hexdigest()!=row['sha256']:
            raise ValueError('Unverified download of '+filename)
        file.parent.mkdir(exist_ok=True,parents=True)
        file.write_bytes(raw)
    if hashlib.sha256(file.read_bytes()).hexdigest()!=row['sha256']:
        raise ValueError('Recording hash changed: '+str(file))
    return file


def take(file,begin,end,high,low,repeat=False,spread=False):
    # Work in the source rate before conversion to reduce memory on laptops.
    with sf.SoundFile(file) as recording:
        sr=recording.samplerate
        # Decode in order. Random MP3 seeking can discard reservoir bits.
        audio=recording.read(round(sr*end),dtype='float32',always_2d=True)
        audio=audio[round(begin*sr):].copy()
    if len(audio)<round(sr*(end-begin))-2:
        raise ValueError(file)
    if sr!=RATE:
        audio=signal.resample_poly(audio,RATE,sr,axis=0)
    if audio.shape[1]==1:
        mono=audio[:,0]
        right=np.roll(mono,len(mono)//3) if spread else mono
        audio=np.stack((mono,right),axis=1)
    sos=signal.butter(2,(high,low),btype='bandpass',output='sos',fs=RATE)
    audio=signal.sosfilt(sos,audio,axis=0)
    if repeat:
        # The crossfade ends at the sample immediately preceding the new
        # first sample, so the loop boundary is an ordinary adjacent pair.
        width=round(RATE*1.29)
        fade=np.linspace(0,np.pi/2,width)[:,None]
        audio[-width:]=audio[-width:]*np.cos(fade)+audio[:width]*np.sin(fade)
        audio=audio[width:]
    else:
        rise=120 if len(audio)<RATE else 1980
        tail=min(round(.62*RATE),len(audio)//4)
        audio[:rise]*=np.sin(np.linspace(0,np.pi/2,rise)[:,None])**2
        audio[-tail:]*=np.cos(np.linspace(0,np.pi/2,tail)[:,None])**2
    rms=np.sqrt(np.mean(audio**2))
    if not np.isfinite(rms) or rms<1e-6:
        raise ValueError(file)
    # Preserve transients. Balance layers with per-take gain at playback.
    limit=.9
    target=.12 if repeat else .17
    audio*=min(target/rms,limit/np.max(np.abs(audio)))
    pcm=np.rint(audio*32767).astype('<i2')
    return pcm


def build(folder,destination,download=False):
    paths={k:source(folder,k,download) for k in SOURCES}
    clips=[
        take(paths['504621'],.9,20.85,115,10300,True),
        take(paths['160493'],8.23,31.87,140,15400,True),
        take(paths['130568'],.48,18.92,105,9600,True,True),
        take(paths['1290'],9.6,30.7,230,15400,True,True),
        take(paths['0908'],4.3,28.9,76,11100,True,True),
        take(paths['0124'],28.04,37.75,31,2850),
    ]
    for start,stop in [(.215,.323),(.323,.555),(.581,.92),(1.077,1.322),(1.56,1.77)]:
        clips.append(take(paths['684446'],start,stop,49,11200))
    if len(clips)!=11:
        raise ValueError('Stereo bank layout changed')
    destination.parent.mkdir(parents=True,exist_ok=True)
    with destination.open('wb') as f:
        f.write(struct.pack('<4sII',b'BSA2',RATE,len(clips)))
        for k,pcm in enumerate(clips):
            f.write(struct.pack('<I',len(pcm)))
            f.write(pcm.tobytes())
            print(k,round(len(pcm)/RATE,3),'s, peak',np.max(np.abs(pcm)),
                  'rms',round(20*np.log10(np.sqrt(np.mean((pcm/32768)**2))),1),'dBFS')
    print(destination.name,destination.stat().st_size,hashlib.sha256(destination.read_bytes()).hexdigest())


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('recordings',type=Path)
    parser.add_argument('--download',action='store_true')
    parser.add_argument('--out',type=Path,default=ROOT/'Content/Field/Stands.bin')
    args=parser.parse_args()
    build(args.recordings,args.out,args.download)
