"""Fetch the pinned CC0 Poly Haven scan maps used by BuildColiseum.py."""
import hashlib
import json
import concurrent.futures
from pathlib import Path
import urllib.request
import time

source = Path(__file__).with_name('Surfaces.json')
dest = source.resolve().parents[1]/'ArtSource'/'Surfaces'
dest.mkdir(parents=True,exist_ok=True)


def fetch(item):
    name,meta=item
    file=dest/name
    if file.exists():
        if hashlib.md5(file.read_bytes()).hexdigest()==meta['md5']:
            return
        raise ValueError('Existing texture has local edits: '+str(file))
    for attempt in range(4):
        try:
            req=urllib.request.Request(meta['url'],headers={'User-Agent':'BBAEBIUS local material authoring'})
            with urllib.request.urlopen(req,timeout=75) as response:
                raw=response.read()
            if len(raw)!=meta['size'] or hashlib.md5(raw).hexdigest()!=meta['md5']:
                raise ValueError('Unexpected texture digest '+name)
            file.write_bytes(raw)
            print(name,len(raw),flush=True)
            return
        except Exception:
            if attempt==3:
                raise
            time.sleep(2+attempt*3)


with concurrent.futures.ThreadPoolExecutor(3) as pool:
    list(pool.map(fetch,json.loads(source.read_text(encoding='utf8')).items()))

