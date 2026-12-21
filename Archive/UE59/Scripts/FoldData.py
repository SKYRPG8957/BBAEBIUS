"""Pose-only statistics from Tresor Koffi's 3D skeletons UP-Fall, CC BY 4.0.

Treat the views as nonmetric posture samples. Do not use row order or impact
labels for timing. Collapse cameras and trials within each participant first.
"""
from collections import defaultdict
from pathlib import Path
import argparse
import hashlib
import re
import zipfile
import numpy as np

DIGESTS = ['6c34ff6e898b42ecead633836206a5b0','4db506e5a541ad2de84bf5009d440f13',
           '5f3d6b4a675491904afb002b7e75502b','76a641d4bb79488a0563dde1041f95c8',
           '2676346b213d6e0f4da6fda09f0b2b92']


def span(p):
    return np.linalg.norm(p,axis=-1)


def shortening(p,chain):
    base,bend,tip = [p[:,[i,i+1]] for i in chain]
    a,b = span(base-bend),span(tip-bend)
    ratio = span(base-tip)/np.maximum(a+b,1.e-6)
    good = (np.minimum(a,b)>.025)&(np.maximum(a,b)<.7)&(np.minimum(a,b)>.36*np.maximum(a,b))
    return np.where(good,1.-np.clip(ratio,0,1),np.nan)


def measure(data):
    if data.shape[1]!=100 or len(data)<70:
        return
    p = data[:,:99].reshape(-1,33,3)
    # Image-normalized MediaPipe landmarks. No centimetres or true joint angles.
    # Estimate relative folding only, with no correction for camera perspective.
    nose = p[:,0,1]
    high,low = np.percentile(nose,[8,90])
    if low-high<.12:
        return
    drop = (nose-high)/(low-high)
    reliable = np.isfinite(p).all(axis=(1,2))&(drop>.22)&(drop<1.13)
    if reliable.sum()<10:
        return
    values = []
    for joints in ((23,25,27),(11,13,15)):
        sample = shortening(p[reliable],joints)
        sample = sample[np.isfinite(sample)]
        if len(sample)<12:
            return
        values.append(np.percentile(sample,75))
    return values


def build(folder):
    examples = defaultdict(list)
    total=kept=0
    for n,digest in enumerate(DIGESTS,1):
        archive = folder/f'SUBJECT{n}.zip'
        with archive.open('rb') as f:
            if hashlib.file_digest(f,'md5').hexdigest()!=digest:
                raise ValueError(f'Check {archive}')
        with zipfile.ZipFile(archive) as z:
            for key in z.namelist():
                total+=1
                m = re.fullmatch(r'C[12]S(\d)_?A([1-4])_?T([1-3])\.csv',key)
                if not m or int(m[1])!=n:
                    continue
                values = measure(np.loadtxt(z.open(key),delimiter=',',skiprows=1))
                if values:
                    examples[n,int(m[2]),int(m[3])].append(values)
                    kept+=1
    print('Archived CSV, used views and distinct trials',total,kept,len(examples))
    subjects = defaultdict(list)
    for (n,activity,_),views in examples.items():
        subjects[n,activity].append(np.median(views,axis=0))
    out = ['// UP-Fall 3D CC BY 4.0, Scripts/FoldData.py. Relative limb shortening.',
           '// A1 front/hands, A2 front/knees, A3 back, A4 side. Columns leg and arm.',
           'constexpr float PostureFold[4][2]={']
    for a in range(1,5):
        rows = [np.median(group,axis=0) for (n,b),group in subjects.items() if a==b]
        assert len(rows)>=2
        line = '    {'+','.join(f'{v:.5f}f' for v in np.median(rows,axis=0))+'}, // subjects '+str(len(rows))
        print(a,line)
        out.append(line)
    out.append('};')
    file = Path(__file__).resolve().parents[1]/'Source/BBAEBIUS/Fold.inl'
    file.write_text('\n'.join(out)+'\n',encoding='utf8',newline='\n')


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('folder',type=Path)
    build(parser.parse_args().folder)

