"""Map procedural rival corneas to the original calibrated Portrait24 atlas."""
from pathlib import Path
import hashlib, json, shutil, sys
src=Path(sys.argv[1])/'Source/BBAEBIUS'
dst=Path(sys.argv[2])/'Source/BBAEBIUS'
folder=Path(sys.argv[3])
if src.resolve()==dst.resolve():raise ValueError('Need separate source snapshots')
cal=json.loads((folder/'iris.json').read_text(encoding='utf8'))
if cal['version']!=1 or cal['atlas']!='8d3410e51cd41eb2d4b3e65daf94cab8688d821eab4fd7ae745fad9ffee72a45' or hashlib.sha256((folder/'T_Minwoo_Complexion.png').read_bytes()).hexdigest()!=cal['atlas']:
    raise ValueError('Portrait24 calibration changed')
a,b=cal['charts']
def v(pair):return 'FVector2D(%.12f,%.12f)'%tuple(pair)
shutil.copytree(src,dst,dirs_exist_ok=True)
p=dst/'PortraitAct.inl'
s=p.read_text(encoding='utf8')
def change(old,new):
    global s
    assert old in s,old
    s=s.replace(old,new)
change('TArray<FVector2D> UV;', 'TArray<FVector2D> UV,Chart;')
change('UV.Reset();','UV.Reset();Chart.Reset();')
change('UV.Add(Coord);','''UV.Add(Coord);
                // The face material uses the sign of UV1.x to choose its eye chart.
                Chart.Emplace(Left?.03:-.03,0.);''')
change('Normals,UV,TArray<FColor>()','Normals,UV,Chart,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FColor>()')
change('Coord=FVector2D((P.y-E.iris.y)*.115,(E.iris.z-P.z)*.115);', f'''// Project into optical coordinates before applying each chart's
                // rotation and scale. Keep the tear ducts on the calibrated cap.
                double X=FMath::Clamp((E.iris.y-P.y)*58./E.width,-30.,30.);
                double Y=FMath::Clamp((E.iris.z-P.z)*58./E.width,-13.,13.);
                const auto Origin=Left?{v(b['uv'])}:{v(a['uv'])};
                const auto Right=Left?{v(b['j'][0])}:{v(a['j'][0])};
                const auto Down=Left?{v(b['j'][1])}:{v(a['j'][1])};
                Coord=Origin+Right*X+Down*Y;''')
p.write_text(s,encoding='utf8',newline='\n')
