"""Reproduce directional bracing and crawling cadence from IPqM Fall 12760391.

Only aggregate dimensionless motion curves and cadence enter the game. Each
sensor has a different clock. Never join by local sampling id or wall time.
"""
from pathlib import Path
from argparse import ArgumentParser
import zipfile
import hashlib
import numpy as np
import pandas as pd

DEVICES = ('CHEST', 'RIGHT', 'LEFT')
LABELS = ('FALL_1','FALL_2','FALL_3','FALL_4','FALL_5','OM_9')


def read_device(z, participant, device):
    def table(name, columns=None):
        prefix = f'database/ID{participant}/{device}/ID{participant}_{device}'
        with z.open(f'{prefix}_{name}.csv') as f:
            return pd.read_csv(f, usecols=columns)
    trials = table('sampling')
    trials = trials[trials.exercise.isin(LABELS)].sort_values('beginning')
    streams = []
    for metric in ('angular_speed', 'acceleration'):
        values = table(metric, ['sampling', 'timestamp', 'Magnitude'])
        values = values[values.sampling.isin(trials.id)]
        streams.append({key: group[['timestamp','Magnitude']].dropna().sort_values(
            'timestamp').to_numpy() for key, group in values.groupby('sampling')})
    return [(row,*[m[row.id] for m in streams]) for row in trials.itertuples()
            if all(row.id in m and len(m[row.id]) >= 80 for m in streams)]


def cache(folder):
    with (folder/'falls.zip').open('rb') as f:
        if hashlib.file_digest(f, 'md5').hexdigest() != 'f12d75c6195759f32d5fcc31c23b7aa0':
            raise ValueError('Unrecognized IPqM Fall archive')
    with zipfile.ZipFile(folder/'falls.zip') as z:
        for person in range(1,16):
            output = folder/f'movement{person:02}.npz'
            items = {}
            for d in DEVICES:
                samples = read_device(z,person,d)
                items[d] = [[LABELS.index(row.exercise),row.withRifle,row.beginning,
                             row.ending] for row,g,a in samples]
                for j,(_,g,a) in enumerate(samples):
                    items[f'{d}{j}G'],items[f'{d}{j}A'] = g,a
            np.savez(output,**items)
            print(person, [len(items[d]) for d in DEVICES],flush=True)


if __name__ == '__main__':
    parser = ArgumentParser()
    parser.add_argument('folder', type=Path)
    parser.add_argument('--extract',action='store_true')
    args = parser.parse_args()
    if args.extract:
        cache(args.folder)



def match(chest, wrist):
    # A nonunique local time difference must not produce extra paired trials.
    delta = chest[:,None,2]-wrist[None,:,2]
    valid = (chest[:,None,0]<5) & (chest[:,None,:2] == wrist[None,:,:2]).all(axis=2)
    offsets = delta[valid]
    if not len(offsets):
        return {}
    vote = (np.abs(offsets[:,None]-offsets[None,:]) < 650).sum(axis=1)
    if vote.max() < 5:
        return {}
    same = abs(offsets-offsets[vote.argmax()]) < 650
    valid &= abs(delta-np.median(offsets[same])) < 650
    valid &= abs((chest[:,None,3]-chest[:,None,2])-(wrist[None,:,3]-wrist[None,:,2])) < 350
    return {i:j for i,j in zip(*np.where(valid))
            if valid[i].sum()==1 and valid[:,j].sum()==1}


def profile(data,joints,starts,duration,after):
    # Normalize clocks to recording start. These are movement intensity curves,
    # not synchronized force traces, measured poses, or exact contact instants.
    def stream(dev,suffix):
        frames = data[f'{dev}{joints[dev]}{suffix}'].copy()
        frames[:,0] -= starts[dev]
        return frames
    chest = stream('CHEST','A')
    peak = chest[chest[:,1].argmax(),0]
    ts = peak + np.linspace(-duration,after,65)*1000
    out = []
    for dev in DEVICES:
        g = stream(dev,'G')
        k = g[(g[:,0]>=ts[0]-100)&(g[:,0]<=ts[-1]+100)]
        if (len(k)<28 or k[0,0]>ts[0] or k[-1,0]<ts[-1] or
                np.diff(k[:,0]).max()>125):
            return None
        speeds = np.median([np.interp(ts+delta,*k.T) for delta in range(-30,31,10)],axis=0)
        weights = np.maximum(0.,speeds-.4)
        if np.percentile(weights,90)<.8:
            return None
        out.append(weights/np.percentile(weights,95))
    return np.array(out)


def crawl_period(g):
    # Isolate continuous 8 s intervals and find repeated peaks of wrist activity.
    ticks = np.arange(g[0,0],g[-1,0],20)
    trace = np.interp(ticks,*g.T)
    means = []
    for start in range(0,len(ticks)-400,200):
        window = trace[start:start+400]
        if window.mean()<.7 or np.std(window)<.25:
            continue
        centred = window-window.mean()
        ac = np.correlate(centred,centred,mode='full')[399:]
        ac /= ac[0]
        peaks = np.where((ac[1:-1]>ac[:-2])&(ac[1:-1]>ac[2:]))[0]+1
        peaks = peaks[(peaks>=32)&(peaks<=115)&(ac[peaks]>.23)]
        if len(peaks):
            means.append(peaks[np.argmax(ac[peaks])]*.02)
    if means:
        return np.median(means)


def compile_motion(folder):
    target = Path(__file__).resolve().parents[1]/'Source/BBAEBIUS'
    import re
    timing = (target/'Response.inl').read_text().split('Timing')[1]
    timings = [[float(x) for x in re.findall(r'([0-9]+\.[0-9]+)f',s)]
               for s in timing.splitlines() if 'n=' in s]
    assert len(timings)==5
    bank = [[] for _ in range(5)]
    strides = []
    paired = 0
    for person in range(1,16):
        with np.load(folder/f'movement{person:02}.npz') as data:
            c,r,l = [data[d] for d in DEVICES]
            right,left = match(c,r),match(c,l)
            for i in sorted(right.keys() & left.keys()):
                n = c[i,0]
                if n==5:
                    continue
                paired += 1
                joints = dict(zip(DEVICES,[i,right[i],left[i]]))
                starts = {d:int(data[d][j,2]) for d,j in joints.items()}
                shape = profile(data,joints,starts,*timings[n][:2])
                if shape is not None:
                    bank[n].append(shape)
            for dev in ('RIGHT','LEFT'):
                for j in np.where(data[dev][:,0]==5)[0]:
                    period = crawl_period(data[f'{dev}{j}G'])
                    if period:
                        strides.append(period)
    print('Matched, kept by direction, crawl periods',paired,list(map(len,bank)),len(strides))
    if not bank[3]:
        bank[3] = [row[[0,2,1]] for row in bank[4]]
    assert min(map(len,bank))>=12 and len(strides)>6
    code = ['// IPqM Fall, CC BY 4.0. Aggregated by Scripts/BraceMotion.py. See Docs/IMPACT.md.',
            f'constexpr float CrawlPeriod={np.median(strides):.4f}f;',
            '// Cumulative pre-contact rotation followed by post-contact angular activity.',
            '// Rows contain chest, sword wrist and shield wrist. Right fall is mirrored.',
            'constexpr unsigned char BraceTrace[5][3][25]={']
    for i,samples in enumerate(bank):
        angular = np.median(samples,axis=0)
        before,after,_ = timings[i]
        ts = np.linspace(-before,after,65)
        code.append('    {')
        for row in angular:
            energy = np.interp(np.linspace(-before,0,49),ts,row)
            travel = np.cumsum(np.r_[0,(energy[1:]+energy[:-1])*.5])[::3]
            tail = np.interp(np.linspace(0,after,9)[1:],ts,row)
            values = np.rint(255*np.clip(np.r_[travel/travel[-1],tail],0,1)).astype(int)
            code.append('        {'+','.join(map(str,values))+'},')
        code.append('    },')
    code.append('};')
    print('Crawl seconds per cycle quartiles',np.percentile(strides,[25,50,75]))
    (target/'BraceTrace.inl').write_text('\n'.join(code)+'\n',encoding='utf8',newline='\n')


if __name__ == '__main__':
    compile_motion(args.folder)

