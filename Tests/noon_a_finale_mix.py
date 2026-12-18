from pathlib import Path
import re
import sys

def read(name):
    return (Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'/name).read_text('utf-8-sig')
code=read('StoryEpilogueAudio.inl')
keys=['if(!Film.active()){Stop(Wave);return;'.replace('return;', 'return false;'), 'Film.render(Samples,Count,Cursor', 'if(!Paused){', 'Bus.finale(Film.won,double(Cursor)/Story::Rate)', 'Bus.voices.mix(Samples,Count,Bus.dialogue,Muted,false)', 'Wave->QueueAudio(', 'if(!Paused)Cursor+=Count;']
assert [code.index(q) for q in keys]==sorted(code.index(q) for q in keys)
assert 'Cursor=Now' in code and 'Wave->ResetAudio()' in code
print("PASS noon_a_finale_mix")
