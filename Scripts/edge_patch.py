"""Export an optional continuous-contact refinement for the field module."""
from pathlib import Path
from difflib import unified_diff
import sys

root=Path(__file__).resolve().parents[1]
name="Source/BBAEBIUS/Contact.h"
(root/"Saved").mkdir(exist_ok=True)
source=(Path(sys.argv[1])/name).read_text(encoding="utf8")
start=source.index("    for(int i=0;i<=steps;++i){",source.index("inline bool sweepPair("))
end=source.index("        for(int k=0;k<7 && i;++k){",start)
if "Separation hit=query(hi);" not in source[start:end]:
    raise ValueError("Review latest contact loop")
replacement="""    // For any fixed pair of material points the squared separation is
    // quadratic. Its dip below the chord on [lo,hi] is at most
    // (span*(hi-lo))^2/4. The endpoints' closest distances are lower
    // bounds for that same pair. This rules out distant intervals cheaply.
    const float rr=radius*radius;
    auto query=[&](float t){return closest(edge.blend(before,t),body.blend(oldBody,t));};
    auto bracket=[&](auto&& self,float& lo,float& hi,Separation left,Separation& right,int depth)->bool{
        if(right.dist2<=rr)return true;
        const float chord=(hi-lo)*span;
        if(!depth||lo>=best.time||fminf(left.dist2,right.dist2)>rr+.25f*chord*chord)return false;
        float mid=(lo+hi)*.5f;
        Separation sample=query(mid);
        float lower=lo,upper=mid;
        if(self(self,lower,upper,left,sample,depth-1)){
            lo=lower;hi=upper;right=sample;
            return true;
        }
        lo=mid;
        return self(self,lo,hi,sample,right,depth-1);
    };
    Separation previous=query(0.f);
    for(int i=0;i<=steps;++i){
        float hi=float(i)/steps;
        float lo=i?float(i-1)/steps:0.f;
        if(lo>=best.time)break;
        Separation hit=i?query(hi):previous;
        if(!bracket(bracket,lo,hi,previous,hit,5)){
            previous=hit;
            continue;
        }
"""
result=source[:start]+replacement+source[end:]
patch=unified_diff(source.splitlines(True),result.splitlines(True),"a/"+name,"b/"+name)
(root/"Saved/Field-Edge.patch").write_text("".join(patch),encoding="utf8",newline="\n")
