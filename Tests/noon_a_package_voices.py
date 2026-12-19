"""Check private CP07 speech files in a staging or extracted Win64 directory."""
from pathlib import Path
import struct
import sys


def verify(folder):
    data=(folder / 'Arena.vox').read_bytes()
    code,rate,count,total=struct.unpack_from('<4sIII',data)
    assert (code,rate)==(b'BVO1',48000) and count>=273
    names={}
    pos=16
    frames=0
    for _ in range(count):
        uid,priority,cooldown,n,a,b,c=struct.unpack_from('<IIfIHHH',data,pos)
        pos+=22
        assert n>0 and uid not in names and 0<priority<=100 and cooldown>=0
        key=data[pos:pos+a].decode()
        labels=data[pos+a:pos+a+b+c].decode()
        assert '민우' not in labels
        names[uid]=key
        pos+=a+b+c
        assert any(data[pos:pos+2*n])
        pos+=2*n
        frames+=n
    assert frames==total and pos==len(data)
    assert [names[i] for i in (402,403,404)]==['intro.king','intro.oath','gate.call']
    assert all(names[i]=='king.urge' for i in range(410,414))
    assert names[420]=='shop.arrive' and names[421]=='shop.ask'
    for n in (0,1,2,4,5):
        assert names[430+n]=='shop.pitch.'+str(n)
        assert names[440+n]=='shop.sale.'+str(n)
    for n in (1,2,5,11,12,22,32,35,45):
        assert names[450+n]=='shop.short.'+str(n)
    for file,limit in [('Death.pcm',314400),('Plea.pcm',187680)]:
        audio=(folder/file).read_bytes()
        assert not audio.startswith(b'RIFF') and len(audio)%2==0
        assert 48000<len(audio)<=limit*2 and any(audio)
    print(count,'runtime takes,',len(set(names.values())),'events, two ending tracks OK')


if __name__=='__main__':
    source=(Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/SoundStage.inl').read_text(encoding='utf8')
    assert 'Track.merchant(Visit,&Duel.purse)' in source
    assert source.index("Track.introduce(Duel.level)")<source.index("Boss.speech(Track.voices.caption().duration)")
    assert 'Track.audience(' in source and 'Track.entrance(' in source
    if len(sys.argv)>1:
        verify(Path(sys.argv[1]))
    else:
        print('PASS speech routes only. Provide a runtime bank folder for media inspection.')
