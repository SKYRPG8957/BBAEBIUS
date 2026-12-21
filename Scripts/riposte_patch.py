"""Preserve one immediate player attack on a successful timed block."""
from pathlib import Path
import shutil,sys
src,dst=[Path(x)/'Source/BBAEBIUS' for x in sys.argv[1:]]
if src.resolve()==dst.resolve():raise ValueError('Need separate snapshots')
shutil.copytree(src,dst,dirs_exist_ok=True)
def patch(name,old,new):
    path=dst/name
    code=path.read_text(encoding='utf8')
    assert code.count(old)==1,old
    path.write_text(code.replace(old,new),encoding='utf8',newline='\n')
host='ArenaMode.cpp'
patch('Duel.h','float recoil=0,parry=0;', 'float recoil=0,parry=0,parryDelay=0;')
patch('Duel.h','&recoil,&parry,&bind','&recoil,&parry,&parryDelay,&bind')
patch('Duel.h','!a.held && !a.cool){\n                a.parry=.145f;a.cool=.33f;', '''!a.held && !a.cool && !a.parryDelay){
                a.parry=.145f;a.cool=.33f;a.parryDelay=.33f;''')
patch('Duel.h','if(&t==&a){perfect=.78f;parries++;opening=1.4f;}','''if(&t==&a){
                    perfect=.78f;parries++;opening=1.4f;
                    // Existing input queue accepts an immediate counter while the
                    // separate deflection lock still prevents a double parry.
                    if(playerView)a.cool=fminf(a.cool,.067f);
                }''')
patch(host,'if((Runtime->GateTest||(Runtime->Verify','if((Runtime->RangeStudy||Runtime->GateTest||(Runtime->Verify')
patch(host,'Runtime->CheckFrame==334||Runtime->CheckFrame==1200','Runtime->CheckFrame==334||Runtime->CheckFrame==735||Runtime->CheckFrame==1200')

