"""Fetch or check the exact public inputs for the BBAEBIUS crowd.

The first positional argument is the data root. This creates crowd/ and cmu/
siblings. By default this runs offline and reports missing or mismatched files.
Neither the private actors nor the illustrated portrait sheets come from here.
"""
from argparse import ArgumentParser
from concurrent.futures import ThreadPoolExecutor
from contextlib import closing
import hashlib
import json
from pathlib import Path
import re
from tempfile import NamedTemporaryFile, SpooledTemporaryFile
from time import sleep
from urllib.parse import urlsplit
from urllib.request import Request, urlopen
from zipfile import ZipFile

ROOT=Path(__file__).resolve().parent
HOSTS={'raw.githubusercontent.com','zenodo.org','files.makehumancommunity.org'}
CHUNK=1024*1024


def entries(data):
    people=json.loads((ROOT/'People.json').read_text(encoding='utf8'))
    for key,(url,digest) in people.items():
        if not re.fullmatch(r'[a-zA-Z0-9_.-]+',key) or key in {'.','..'}:
            raise ValueError(key)
        yield data/'crowd'/key,url,digest,False
    takes=json.loads((ROOT/'CaveaTakes.json').read_text(encoding='utf8'))
    for path,digest in takes['files'].items():
        name=Path(path).stem
        if not re.fullmatch(r'[0-9]+_[0-9]+',name):raise ValueError(path)
        url='https://raw.githubusercontent.com/Shriinivas/cmubvh/'+takes['revision']+'/'+path
        yield data/'cmu'/(name+'.bvh'),url,digest,True


def copy_checked(source,dest,maximum):
    count=0
    while chunk:=source.read(CHUNK):
        count+=len(chunk)
        if count>maximum:raise ValueError('Unexpected source size')
        dest.write(chunk)


def digest_of(path):
    result=hashlib.sha256()
    with path.open('rb') as stream:
        while chunk:=stream.read(CHUNK):result.update(chunk)
    return result.hexdigest()


def fetch(entry,online=False):
    path,url,digest,zipped=entry
    ref=urlsplit(url)
    if ref.scheme!='https' or ref.hostname not in HOSTS:raise ValueError(url)
    if not re.fullmatch(r'[0-9a-f]{64}',digest):raise ValueError(path.name)
    if path.exists():
        if digest_of(path)!=digest:
            raise ValueError(f'Existing source differs. Kept unchanged at {path}')
        return path.stat().st_size
    if not online:raise FileNotFoundError(path)
    path.parent.mkdir(exist_ok=True,parents=True)
    for attempt in range(3):
        tmp=None
        try:
            with NamedTemporaryFile(dir=path.parent,delete=False,suffix='.part') as out:
                tmp=Path(out.name)
                request=Request(url,headers={'User-Agent':'BBAEBIUS/1.0 (asset preparation)'})
                with closing(urlopen(request,timeout=160)) as stream:
                    if zipped:
                        with SpooledTemporaryFile(max_size=8*CHUNK) as pack:
                            copy_checked(stream,pack,48*CHUNK)
                            pack.seek(0)
                            with ZipFile(pack) as archive:
                                name=next(n for n in archive.namelist() if n.lower().endswith('.bvh'))
                                with archive.open(name) as data:copy_checked(data,out,96*CHUNK)
                    else:
                        copy_checked(stream,out,384*CHUNK)
            if digest_of(tmp)!=digest:raise ValueError(f'Unexpected download for {path.name}')
            if path.exists():
                if digest_of(path)!=digest:raise ValueError(f'Concurrent write at {path}')
            else:
                tmp.replace(path)
            print('verified',path.name,flush=True)
            return path.stat().st_size
        except OSError:
            if attempt==2:raise
            sleep(1+attempt*2)
        finally:
            if tmp:tmp.unlink(missing_ok=True)


def verify(data,online=False):
    jobs=list(entries(data))
    if len({path for path,*_ in jobs})!=len(jobs):raise ValueError('Duplicate source')
    def check(job):
        try:return fetch(job,online)
        except Exception as e:return f'{job[0].name} {e}'
    with ThreadPoolExecutor(max_workers=4) as pool:
        results=list(pool.map(check,jobs))
    errors=[x for x in results if isinstance(x,str)]
    if errors:
        print(*errors,sep='\n')
        raise SystemExit(f'{len(errors)} crowd inputs failed verification')
    print(f'Audience sources verified with SHA-256, {len(jobs)} files, {sum(results)} bytes')
    return results


if __name__=='__main__':
    ap=ArgumentParser(description=__doc__)
    ap.add_argument('data',type=Path)
    ap.add_argument('--download',action='store_true',help='download missing files')
    opts=ap.parse_args()
    verify(opts.data,opts.download)
