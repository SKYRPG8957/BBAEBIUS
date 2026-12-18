"""Offscreen wall-clock samples. Simulation steps and presentation latency are separate."""
from pathlib import Path
import csv,math,re,sys,statistics,json
def stats(values):
    n=len(values)
    ordered=sorted(values)
    def q(p):return round(ordered[max(0,math.ceil(p*n)-1)],3)
    return dict(samples=n,p50=q(.50),p95=q(.95),p99=q(.99),worst=q(1),
        over33=sum(x>1000/30 for x in values),over50=sum(x>50 for x in values),
        mean_ms=round(statistics.mean(values),3))
def check(folder):
    log=(folder/'Profile.log').read_text(encoding='utf8',errors='replace')
    csv.field_size_limit(8*1024*1024)
    files=list(folder.rglob('*.csv'))
    if not files:
        samples=[{k:float(v) for k,v in re.findall(r'(\w+)=([\d.]+)',line)} for line in log.splitlines() if 'ARENA_COST n=' in line]
        if len(samples)<1750 or any(x['n']!=i for i,x in enumerate(samples,1)):raise ValueError('missing timestamps')
        groups={k:stats([r[k] for r in samples[250:1750]]) for k in ('frame','mob','cast','flags','dress','rain')}
        renderer=re.findall(r'ARENA_UPSCALER .+',log)
        summary={'render':renderer[-1],'discarded_start':250,'shadow_warnings':log.count('[VSM]'),
                 'wall_fps':round(1000/groups['frame']['mean_ms'],2),'ms':groups}
        print(json.dumps(summary,indent=2))
        (folder/'FrameSummary.json').write_text(json.dumps(summary,indent=2),encoding='utf8')
        return
    if len(files)!=1:raise ValueError(files)
    with files[0].open(encoding='utf-8-sig',errors='replace',newline='') as file:
        reader=csv.reader(file)
        fields=next(reader)
        idx=fields.index('FrameTime')
        rows=[]
        for row in reader:
            if len(row)<=idx or row[0].startswith('[') or row[idx]=='FrameTime':continue
            try:ms=float(row[idx])
            except ValueError:continue
            if ms>0 and math.isfinite(ms):rows.append(row)
    if len(rows)<1650:raise ValueError(('truncated capture',len(rows)))
    # Exclude startup. Keep transitions between opponents, impacts and weather.
    groups={}
    for field in ('FrameTime','GameThreadTime','RenderThreadTime','GPUTime','GPUFrameTime','GPU/Frame','RHIThreadTime'):
        if field not in fields:continue
        i=fields.index(field)
        values=[float(row[i]) for row in rows[250:] if len(row)>i and row[i]]
        if values:groups[field]=stats(values)
    renderer=re.findall(r'ARENA_UPSCALER .+',log)
    if not renderer:raise ValueError('no resolution')
    summary={'render':renderer[-1],'discarded_start':250,'shadow_warnings':log.count('[VSM]'),
             'wall_fps':round(1000/groups['FrameTime']['mean_ms'],2),'ms':groups}
    print(json.dumps(summary,indent=2))
    (folder/'FrameSummary.json').write_text(json.dumps(summary,indent=2),encoding='utf8')
if __name__=='__main__':check(Path(sys.argv[1]))
