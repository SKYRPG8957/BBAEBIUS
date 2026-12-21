"""Make a local retarget trial and export a small source-only patch."""
from pathlib import Path
from difflib import unified_diff
import shutil
import sys

root = Path(__file__).resolve().parents[1]
source = Path(sys.argv[1])/"Scripts"
trial = root/"Saved/FieldMotion/Scripts"
trial.mkdir(parents=True,exist_ok=True)
code = (source/"Retarget.py").read_text(encoding="utf8")
if code.count("def project_arm(")!=1 or "pole = gaussian_filter1d" in code:
    raise ValueError("Check the latest arm solver before patching")
at = code.index("    radius = np.sqrt",code.index("def project_arm("))
stable = """    # The floor target can pass through the original upper-arm axis when
    # the wrist plants. Estimate the pole from nearby samples while the
    # contact constraint is active, in the plane normal to the target.
    contact = np.clip((7.-c[:,2])/3.,0.,1.)[:,None]
    pole = gaussian_filter1d(bend,6.0,axis=0,mode='nearest')
    pole -= direction*(pole*direction).sum(axis=1,keepdims=True)
    stable = np.where(norm(pole)[:,None]>.05,unit(pole),bend)
    bend = unit((1.-contact)*bend+contact*stable)
"""
modified = code[:at]+stable+code[at:]
(trial/"Retarget.py").write_text(modified,encoding="utf8",newline="\n")
shutil.copyfile(source/"CMUTakes.json",trial/"CMUTakes.json")
name = "Scripts/Retarget.py"
patch = unified_diff(code.splitlines(True),modified.splitlines(True),"a/"+name,"b/"+name)
(root/"Saved/Field-Pole.patch").write_text("".join(patch),encoding="utf8",newline="\n")
