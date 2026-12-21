"""Use the field team's instanced crowd on an integrated copy only."""
from pathlib import Path
from difflib import unified_diff
import sys

root=Path(__file__).resolve().parents[1]
folder=Path(sys.argv[1]).resolve()
module=Path("Source/BBAEBIUS")
edits=[]


def change(filename,*pairs):
    path=module/filename
    old=(folder/path).read_text(encoding="utf8")
    new=old
    for a,b in pairs:
        if new.count(a)!=1:
            raise ValueError(f"Check {filename}: {a}")
        new=new.replace(a,b)
    edits.extend(unified_diff(old.splitlines(True),new.splitlines(True),
                              "a/"+path.as_posix(),"b/"+path.as_posix()))


if "LancePlane.inl" not in (folder/module/"ArenaMode.cpp").read_text(encoding="utf8"):
    raise RuntimeError("Use the prepared field snapshot after the dress and blade patches")
change("ArenaMode.cpp",
       ('#include "Gallery.inl"','#include "Audience.inl"'),
       ('    FGallery Gallery;','    FAudience Gallery;'),
       ('Runtime->Gallery.React(Runtime->Clock,Runtime->Spectators);',
        'Runtime->Gallery.React(Runtime->Clock,Runtime->Spectators,Game.climate.water);'))
change("Audience.inl",
       ('if(!Read(Stage))UE_LOG(LogTemp,Error,TEXT("AUDIENCE could not load converted crowd. Check generated content before packaging."));','if(!Read(Stage)){UE_LOG(LogTemp,Error,TEXT("AUDIENCE could not load converted crowd. Check generated content before packaging."));}'),
       ('if(Bay%6==2&&FMath::Abs(Y)<121.)continue;',
        '''if(Tier==0){
                            if(Bay%5==0&&FMath::Abs(Y)<.3*Length+27.)continue;
                        }else if(Bay%6==2&&FMath::Abs(Y)<121.)continue;'''),
       ('#include "Engine/Texture2D.h"','#include "Engine/Texture2D.h"\n#include "Serialization/MemoryReader.h"'))
(root/"Saved/Field-Seats.patch").write_text("".join(edits),encoding="utf8",newline="\n")
