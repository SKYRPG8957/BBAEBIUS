"""Keyboard bindings, compact HUD and UE render budget for view_patch.py."""
from pathlib import Path
import sys

root=Path(__file__).resolve().parents[1]
d=Path(sys.argv[1]).resolve()/'Source/BBAEBIUS'
if root/'Saved' not in d.parents and root/'MinwooBuild' not in d.parents:
    raise ValueError("Staged directory required")

def modify(name,*pairs):
    file=d/name
    src=file.read_text(encoding='utf-8-sig')
    for a,b in pairs:
        if src.count(a)!=1:raise ValueError((a,src.count(a)))
        src=src.replace(a,b)
    file.write_text(src,encoding="utf8",newline="\n")

modify("Duel.h",
  ('            if(a.prone())a.target=Leg;','''            if(playerView && !a.prone()&&!a.severed){
                a.guardZone=elevation>.34f?Leg:elevation<-.09f?Head:Chest;
            }
            if(a.prone())a.target=Leg;'''),
  ('float Clear=cap((dist-2.4f)/4.5f);','float Clear=playerView?1.f:cap((dist-2.4f)/4.5f);'),
  ('if(!a.freeToAct()&&!a.mounted)travel={};','if(!a.freeToAct()&&!a.mounted&&!(playerView&&a.swing))travel={};'),
  ('if(f.swing&&!f.mounted&&!f.prone())v=f.face*(f.swing>.38f && f.swing<.53f?2.7f:0);','''if(f.swing&&!f.mounted&&!f.prone()){
            if(playerView && &f==&a)v=v*(f.swing>.38f?.44f:.57f);
            else v=f.face*(f.swing>.38f && f.swing<.53f?2.7f:0);
        }'''))
modify("ArenaMode.cpp",
  ('Read(EKeys::F,Focus);','Read(EKeys::F,Guard);Read(EKeys::MiddleMouseButton,Focus);'),
  ('Director.Controls(Press(EKeys::V),Press(EKeys::C),','Director.Controls(Press(EKeys::V),'),
  ('Pulse(EKeys::C,55);','Pulse(EKeys::F,50,22);'),
  ('Pulse(EKeys::MouseScrollDown,180);','Pulse(EKeys::V,183);Pulse(EKeys::MouseScrollDown,188);Pulse(EKeys::V,201);'),
  ('CheckFrame==205','CheckFrame==225'),
  ('N==45||N==72||N==88||N==115||N==146||N==168||N==198','N==45||N==53||N==69||N==88||N==115||N==146||N==168||N==178||N==198||N==220'),
  ('lens=%.1f locked=%d"),','lens=%.1f locked=%d guard=%d parry=%.3f"),'),
  ('Game.elevation,Lens,int(Game.focused));','Game.elevation,Lens,int(Game.focused),int(Game.a.block),Game.a.parry);'),
  ('TEXT("F   방향")','TEXT("휠 클릭")'),
  ('TEXT("V   3인칭     C   어깨 전환")','TEXT("V   시점     휠   거리")'),
  ('TEXT("F   /   Q")','TEXT("휠 클릭   /   Q")'),
  ('TEXT("Space")','TEXT("F 또는 Space")'),
  ('     Space  방어','     F  방어'),
  ('V   1·3인칭     휠   거리     C   좌우 어깨     왼쪽 Alt   둘러보기','V   시점 순환     휠   거리     왼쪽 Alt   둘러보기     Tab   전투 정보'),
  ('상대의 공격 표시가 차오르는 순간 방패를 들어 빈틈을 만드세요.','칼날이 닿기 직전에 F를 눌러 받아치세요.'),
  ('    Runtime->Duel.field=true;', '''    // Leave fine contact shadows on. Avoid drawing non-Nanite props into the coarse pages.
    if(auto* Coarse=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.NonNanite.IncludeInCoarsePages")))
        Coarse->Set(0,ECVF_SetByCode);
    if(auto* DirectionalBias=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional")))
        DirectionalBias->Set(-.5f,ECVF_SetByCode);
    if(auto* MovingBias=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectionalMoving")))
        MovingBias->Set(-.5f,ECVF_SetByCode);
    Runtime->Duel.field=true;'''),
  ('    if(Runtime->Title){\n        float Clock=Runtime->Clock;', '''    if(Runtime->Title){
        float Clock=Runtime->Clock;'''),
  ('        for(int I=0;I<42;I++){','''        if(G.playerView&&G.phase==Sand::Fight&&!R.Paused&&!PlayerOwner->IsInputKeyDown(EKeys::Tab)){
            const auto& A=G.a;
            if(A.flash>0)DrawRect(C(.50f,.025f,.015f,A.flash*.40f),0,0,W,H);
            if(G.distance()>7){
                FVector2D Mark;
                if(PlayerOwner->ProjectWorldLocationToScreen(WorldPoint(G.b.p)+FVector(0,0,211),Mark)){
                    float X=(Mark.X-X0)/S,Y=(Mark.Y-Y0)/S;
                    for(int D:{-1,1})Line(X+6*D,Y-6,X,Y,Gold,1.8f);
                }
            }
            if(R.Intro>.15f){
                Text(TEXT("F  막기      V  시점      Tab  전투 정보"),720,746,14,Paper);
            }
            if(A.hp<A.maxHp||A.breath<90||A.guard<97||A.block||A.held){
                const float Values[]={A.hp/A.maxHp,A.guard*.01f,A.breath*.01f};
                const C Swatch[]={Red,Gold,Blue};
                for(int I=0;I<3;++I){
                    Box(49,731+10*I,190,5,Ink);
                    Box(50,732+10*I,188*Sand::cap(Values[I]),3,Swatch[I]);
                }
                FString Signs;
                if(A.bleed)Signs+=TEXT("출혈   ");
                if(A.prone())Signs+=TEXT("포복   ");
                else if(A.legLost||A.slow)Signs+=TEXT("다리 부상   ");
                if(A.severed)Signs+=TEXT("방패 상실   ");
                else if(A.trauma.grip>.4f)Signs+=TEXT("악력 저하   ");
                if(A.lung)Signs+=TEXT("호흡 곤란   ");
                if(A.broken)Signs+=TEXT("방어 무너짐");
                if(!Signs.IsEmpty())Text(Signs,50,710,13,Paper,false);
            }
            if(A.charging>0)Box(650,702,140*A.charging,3,Gold);
            if(A.held||A.swing||(G.prev&Sand::Aim))Text(Zones[A.target],720,682,13,Paper);
            if(G.perfect>.25f)Text(TEXT("받아치기"),720,612,14,Gold);
            return;
        }
        for(int I=0;I<42;I++){'''))
if (d/"FieldPilot.h").exists():modify("FieldPilot.h",('toHit<.115f','toHit<.202f'))
modify("Host.inl",('I<3?12.f+I*4:I<6?39.f:74.f','I<3?36.f+I*6:I<6?65.f:87.f'))
modify("Forum.inl",
    ('Sun->SetLightSourceAngle(2.5f);','Sun->SetLightSourceAngle(1.2f);'),
    ('Sun->SetLightColor(FLinearColor(1,.76f,.51f));','Sun->SetLightColor(FLinearColor(1,.83f,.66f));'),
    ('Mist->SetFogDensity(.025f);','Mist->SetFogDensity(.018f);'),
    ('Mist->SetStartDistance(240);','Mist->SetStartDistance(1100);'))
