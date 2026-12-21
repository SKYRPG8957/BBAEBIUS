"""Build and run the submitted C++17 tests without requiring a UE installation."""
from pathlib import Path
import concurrent.futures, json, os, subprocess, sys

ROOT=Path(__file__).resolve().parents[1]
def run(test):
    out=ROOT/'Saved'/'UnionTests'
    out.mkdir(parents=True,exist_ok=True)
    exe=out/(test+('.exe' if os.name=='nt' else ''))
    log=out/(test+'.txt')
    with log.open('wb') as f:
        for cmd in ([os.getenv('CXX','g++'),'-std=c++17','-O1','-I','Source/BBAEBIUS','Tests/'+test+'.cpp','-o',str(exe)], [str(exe)]):
            if subprocess.run(cmd,cwd=ROOT,stdout=f,stderr=subprocess.STDOUT,timeout=180).returncode:
                print('FAILED',test,log,flush=True)
                return False
    print('PASS',test,flush=True)
    return True

if __name__=='__main__':
    jobs={}
    for name,key in [('Jobs','jobs'),('Jobs','backlog'),('Workshop','workshop'),('Production','production')]:
        jobs.update(json.loads((ROOT/'Docs'/(name+'.json')).read_text(encoding='utf8'))[key])
    tests=sys.argv[1:] or [job['test'] for job in jobs.values() if (ROOT/'Tests'/(job['test']+'.cpp')).exists()]
    with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
        ok=sum(pool.map(run,tests))
    print('Passed',ok,'of',len(tests))
    sys.exit(int(not tests or ok!=len(tests)))
