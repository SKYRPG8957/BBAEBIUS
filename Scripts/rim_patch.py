"""Match the shield drawing, impact sound and hot fragments to the actual struck surface."""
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
patch('Performer.inl','            Dye(TEXT("Weave"),','''            // The hidden head also leaves vertices blended with the neck.
            // Use the same body surface on the exposed neck and shoulders.
            int32 FaceSlot=Skin->GetMaterialIndex(TEXT("Face"));
            int32 BodySlot=Skin->GetMaterialIndex(TEXT("Skin"));
            if(FaceSlot!=INDEX_NONE&&BodySlot!=INDEX_NONE)
                Skin->SetMaterial(FaceSlot,Skin->GetMaterial(BodySlot));
            Dye(TEXT("Weave"),''')
patch('Contact.h','struct Contact {','''// Arms.h draws a 35 cm radius buckler. Eight raised metal leaves taper
// from the boss to the rivets. Points are in shield-local metres.
inline bool metalOnBuckler(float x,float y){
    float r=sqrtf(x*x+y*y);
    if(r>.375f)return false;
    if(r<=.128f||r>=.311f)return true;
    float angle=remainderf(atan2f(y,x),.7853981634f);
    float radial=r*cosf(angle),offset=fabsf(r*sinf(angle));
    float halfWidth=.032f*cap(fminf((radial-.127f)/.043f,(.303f-radial)/.133f));
    return halfWidth>0&&offset<=halfWidth;
}
struct Contact {''')
patch('Contact.h','    V point,normal;', '''    V point,normal,slide;
    bool wood=false;''')
patch('Contact.h','        best.velocity=relative.len();','''        best.slide=relative-best.normal*dot(relative,best.normal);
        best.velocity=relative.len();''')
patch('EdgeRig.inl','        bool Blocking=false;', '''        FTransform ShieldPose=FTransform::Identity;
        bool Blocking=false;''')
patch('EdgeRig.inl','            auto Frame=Target.Shield->GetComponentTransform();','''            ShieldPose=Target.Shield->GetComponentTransform();
            const auto& Frame=ShieldPose;''')
patch('EdgeRig.inl','                G.resolve(A,B,&Hit);','''                if(Hit.shield){
                    auto ShieldAtHit=Now.ShieldPose;
                    if(Same&&Last.Blocking)ShieldAtHit.Blend(Last.ShieldPose,Now.ShieldPose,Hit.time);
                    const auto P=ShieldAtHit.InverseTransformPosition(WorldPoint(Hit.point));
                    Hit.wood=!Sand::metalOnBuckler(float(P.X*.01),float(P.Y*.01));
                    UE_LOG(LogTemp,Display,TEXT("GUARD_MATERIAL wood=%d radius=%.2f speed=%.2f slide=%.2f"),
                        int(Hit.wood),P.Size2D(),Hit.velocity,Hit.slide.len());
                }
                G.resolve(A,B,&Hit);''')
patch('Duel.h','    unsigned hoofBeats=0;', '    int woodBlocks=0;\n    unsigned hoofBeats=0;')
patch('Duel.h','hoofBeats=0;sounds=steps=','woodBlocks=0;hoofBeats=0;sounds=steps=')
patch('Duel.h','            burst(hit,d>0?1:2,27);burst(t.p,0,18);','''            const int begin=count;
            burst(hit,d>0?1:2,27);
            if(sample&&sample->shield&&d==0){
                if(sample->wood)woodBlocks|=ear;
                // Keep battle randomness invariant. Retune only the particles
                // emitted by this particular contact, including simultaneous hits.
                const float energy=cap((sample->velocity-2.f)/11.f);
                const float shear=cap(sample->slide.len()/8.f);
                const int active=sample->wood?0:int(1.f+energy*(4+6*shear));
                for(int i=0;i<27;++i){
                    auto& p=dust[(begin+i)%360];
                    if(i>=active){p.life=0;continue;}
                    float heat=cap(p.size/.009f-1);
                    p.life=.065f+.094f*heat+.045f*energy;
                    p.v=p.v*.39f+sample->slide.unit()*(.5f+2.f*shear)+
                        sample->normal*(.65f+1.35f*heat);
                    p.size=.002f+.0032f*energy*heat;
                }
            }
            burst(t.p,0,18);''')
patch('Afterglow.inl','''                FVector Streak=WorldPoint(D.v)*.034;
                Quad(Center,(Streak^View).GetSafeNormal()*(1.36*Fade),Streak,FColor(255,145,37,uint8(235*Fade)));''','''                Fade=Sand::cap(D.life*11.f);
                FVector Streak=WorldPoint(D.v)*.0105;
                Quad(Center-Streak,(Streak^View).GetSafeNormal()*(D.size*62.f*Fade),
                    Streak,FColor(255,uint8(92+74*Fade),uint8(28+31*Fade),uint8(204*Fade)));''')
patch('CloseFoley.h','''                    play(18,3,weight*(hard?.55f:.32f),hitPan,hard?1.05f:.79f);
                    play(21,3,weight*(hard?.30f:.18f),hitPan,.84f,.002f,.73f);''','''                    if(g.woodBlocks&(1<<i)){
                        play(24,1,weight*.41f,hitPan,.91f);
                        play(18,3,weight*(hard?.23f:.11f),hitPan,.88f,.009f,.46f);
                    }else{
                        play(18,3,weight*(hard?.55f:.32f),hitPan,hard?1.05f:.79f);
                        play(21,3,weight*(hard?.41f:.29f),hitPan,.96f,.002f,.87f);
                    }''')
