"""Replace the kettle layer in a closed BFO1 bank with three CC0 sword contacts."""
from pathlib import Path
import hashlib,struct,sys,urllib.request
import numpy as np
import soundfile as sf
from scipy import signal

hashes=[
'f5b9e764f8e132fe656879dc96395a246775fdb1634c175a086bd01c8c327a7d',
'86855e3020f2f718163de51ba2525323cf41f1a0265b89d73a13884b55fd568d',
'c4e61d70c81563755b1de5e9b14cc6ac1bfde27aad6faa803ad892b7433076e7']
digest=lambda b:hashlib.sha256(b).hexdigest()
def strike(cache,index,length):
    number=22425+index
    original=cache/f'{number}.mp3'
    if not original.is_file():
        url=f'https://cdn.freesound.org/previews/22/{number}_82960-hq.mp3'
        with urllib.request.urlopen(url,timeout=25) as response:
            data=response.read(1024*1024)
        if digest(data)!=hashes[index]:raise ValueError(url)
        original.write_bytes(data)
    if digest(original.read_bytes())!=hashes[index]:raise ValueError(original)
    raw,sr=sf.read(original,always_2d=True)
    if sr!=48000 or len(raw)<length:raise ValueError(original)
    # Leave the initial 1–2 ms strike in place. Preserve the ringing steel,
    # attenuating the extremely short pick transient with a soft knee.
    x=raw[:length].mean(axis=1)
    x=signal.sosfilt(signal.butter(2,[198,15700],btype='bandpass',fs=sr,output='sos'),x)
    x[:12]*=np.linspace(0,1,12)
    x[-3300:]*=np.cos(np.linspace(0,np.pi/2,3300))**2
    x=.88*np.tanh(2.8*x/max(abs(x)))
    return np.rint(x*32767).astype('<i2').tobytes()
def assemble(src,cache,dest):
    data=bytearray(src.read_bytes())
    if digest(data)!='62984d4deeec3c8f86148bfa1e65fd18c9fbeeecae1bf1d09e60f2ee01c0c215':raise ValueError(src)
    cache.mkdir(exist_ok=True,parents=True)
    pos=12
    for i in range(34):
        n,=struct.unpack_from('<I',data,pos)
        pos+=4
        if 21<=i<=23:data[pos:pos+2*n]=strike(cache,i-21,n)
        pos+=2*n
    if pos!=len(data):raise ValueError('bad bank')
    dest.parent.mkdir(exist_ok=True,parents=True)
    if dest.resolve()==src.resolve():raise ValueError('retain original bank')
    dest.write_bytes(data)
    print(digest(data))
if __name__=='__main__':assemble(*map(Path,sys.argv[1:]))
