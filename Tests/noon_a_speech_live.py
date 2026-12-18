from pathlib import Path
import re
import sys

def read(name):
    return (Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'/name).read_text('utf-8-sig')
audio=read('SoundStage.inl')
assert audio.index('Track.contact(Duel);')<audio.index('Track.exchange(Duel);')
assert 'Track.voices.load(' in audio and 'Track.mix(Stereo,Frames,Muted)' in audio
if len(sys.argv)>1:
    log=Path(sys.argv[1]).read_text(encoding='utf8',errors='replace')
    assert re.search(r'ARENA_CUES instruments=23 voices=[1-9]\d* rate=48000',log)
    events=re.findall(r'ARENA_SPEECH frame=\d+ cue=([\w.]+) id=(\d+)',log)
    assert [k for k,_ in events if k.startswith('intro.')] == ['intro.prepare','intro.rival','intro.minwoo'], events
    assert 'ARENA_TEAM_END failures=0' in log
    assert len({i for k,i in events if k.startswith('intro.')})==3
print("PASS noon_a_speech_live")
