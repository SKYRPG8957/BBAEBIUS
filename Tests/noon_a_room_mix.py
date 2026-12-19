from pathlib import Path
p=Path(__file__).resolve().parents[1]/'Source'/'BBAEBIUS'
s=(p/'SoundStage.inl').read_text('utf-8-sig')
keys=['Track.score.bind(','Track.begin(Duel,Where','Mixer.bed.music=Track.ownsMusic()?0.f','if(Track.ownsMusic())Mixer.bed.musicLevel=0.f;','Stands.mix(Stereo,Frames,Muted);','Track.mix(Stereo,Frames,Muted);']
assert [s.index(k) for k in keys]==sorted(s.index(k) for k in keys)
assert s.count('Track.mix(')==1
assert 'Mixer.bed.effects=0' not in s
print('orchestra replaces the old theme from frame zero, crowd and horn separate')
