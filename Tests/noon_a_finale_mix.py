"""Trace the ending voice once through the same bus as its score."""
from pathlib import Path

root = Path(__file__).resolve().parents[1] / 'Source/BBAEBIUS'
film = (root / 'StoryEpilogueAudio.inl').read_text('utf-8-sig')
stage = (root / 'SceneVoices.h').read_text('utf-8-sig')
bus = (root / 'ArenaBus.h').read_text('utf-8-sig')


def ordered(source, *calls):
    at = 0
    for call in calls:
        pos = source.find(call, at)
        assert pos >= 0, f'Missing or out of order: {call}'
        at = pos + len(call)


ordered(film, 'if(!Film.active()){Stop(Wave);return false;', 'Wave->ResetAudio()',
        'Cursor=Now', 'Film.render(Samples,Count,Cursor', 'if(!Paused){',
        'Bus.finale(Film.won,double(Cursor)/Story::Rate)', 'Bus.mix(Samples,Count,Muted)',
        'Wave->QueueAudio(', 'if(!Paused)Cursor+=Count;')
assert 'Bus.voices.mix(' not in film and film.count('Bus.mix(') == 1
assert 'struct SceneVoices : ArenaBus' in stage
assert 'voices.resetScene(initialized);' in bus
mix = bus.split('void mix(std::int16_t* stereo,int frames,bool muted)', 1)[1]
ordered(mix, 'if(frames<=0||input.paused)return;', 'while(frames>0)',
        'score.render(dry,n,input);', 'voices.mix(stereo,n,dialogue,muted,false);',
        'frames-=n;')
assert mix.count('voices.mix(') == 1
print('PASS noon_a_finale_mix')
