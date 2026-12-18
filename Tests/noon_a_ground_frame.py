"""Compile the actual animation input frame in isolation, with no UObject stubs."""
from pathlib import Path
import os
import shlex
import subprocess as sp
import tempfile

root=Path(__file__).resolve().parents[1]
src=root/'Source/BBAEBIUS'
frame=(src/'CastMotion.h').read_text('utf-8-sig').split('struct FArenaGroundFrame {',1)[1].split('\n};',1)[0]
code='#include "Footing.h"\n#include "Duel.h"\n#include <cassert>\n#include <type_traits>\nstruct Frame {'+frame+r"""
};
int main(){
    static_assert(std::is_trivially_copyable<Frame>::value);
    Sand::Fighter hero{};
    hero.speed=3.5f;
    Frame frame{};
    frame.Active=true;
    hero.posture.pose.duck=1;
    frame.Observe(hero);
    assert(frame.Shuffle&&frame.Speed==3.5f&&frame.Stance.drop()==32);
    hero.posture.pose.duck=0;
    assert(frame.Stance.duck==1);
    hero.held=1; frame.Observe(hero);assert(!frame.Shuffle);
    hero.held=0;hero.swing=1;frame.Observe(hero);assert(!frame.Shuffle);
    hero.swing=0;
    hero.posture.phase=Sand::CombatStep::Phase::Air;
    hero.posture.pose.jump=1;
    frame.Observe(hero);assert(!frame.Shuffle&&frame.InAir&&frame.Stance.jump==1);
    frame.Active=false;
    frame.Observe(hero);
    assert(frame.Stance.jump==0&&!frame.InAir&&!frame.Speed&&!frame.Shuffle);
}
"""
with tempfile.TemporaryDirectory() as folder:
    p=Path(folder)
    (p/'frame.cpp').write_text(code,encoding='utf8')
    exe=p/('frame.exe' if os.name=='nt' else 'frame')
    sp.run(shlex.split(os.getenv('CXX','c++'))+['-std=c++17','-UNDEBUG','-Wall','-Wextra','-Werror','-I',str(src),str(p/'frame.cpp'),'-o',str(exe)],check=True)
    sp.run([str(exe)],check=True)
print('PASS posture snapshot, air, held and inactive reset')
