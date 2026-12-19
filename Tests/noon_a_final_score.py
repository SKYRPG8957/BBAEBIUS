from pathlib import Path
p=Path(__file__).resolve().parents[1]/'Source'/'BBAEBIUS'
s=(p/'StoryEpilogueAudio.inl').read_text('utf8')
a=s.index('Film.render(Samples,Count')
b=s.index('Bus.finale(',a)
c=s.index('Bus.mix(Samples,Count,Muted)',b)
assert a<b<c<s.index('Wave->QueueAudio(',c)
assert 'Bus.voices.mix(' not in s
bus=(p/'ArenaBus.h').read_text('utf8')
assert bus.index('score.render(dry')<bus.index('voices.mix(stereo')
print('ending ambience followed by one sample clock for music and speech')
