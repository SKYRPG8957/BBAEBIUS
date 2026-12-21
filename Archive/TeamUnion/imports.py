import json,subprocess as sp, pathlib
P=pathlib.Path
def git(*args):return sp.check_output(['git',*args]).decode('utf8').strip()
j=json.loads(P('../TeamUnionQ.json').read_text(encoding='utf-8-sig'))
peer=P('../UnionPeer1430/Source/BBAEBIUS')
for k,v in [('claims','Jobs'),('backlog','Jobs'),('workshop','Workshop'),('production','Production')]:
 jobs=json.loads(P('Docs/'+v+'.json').read_text(encoding='utf8'))['jobs' if k=='claims' else k]
 for name,rec in j.get(k,{}).items():
  if rec['state']!='review':print(name,rec['state']); continue
  m=jobs[name]['module']; t=jobs[name]['test']
  sha=rec['revision']
  tip=git('rev-parse','origin/'+rec['branch'])
  assert sha==tip,(tip,sha)
  paths=git('diff','--name-only',rec['base'],sha).splitlines()
  expected=['Docs/Jobs/'+m+'.md','Source/BBAEBIUS/'+m+'.h','Tests/'+t+'.cpp']
  if paths!=expected:print(name,paths); continue
  git('restore','--source='+sha,'--worktree','--',*paths)
  header=peer/(m+'.h')
  print(name,m,'same' if header.exists() and header.read_text(encoding='utf8')==P(paths[1]).read_text(encoding='utf8') else 'edited' if header.exists() else 'absent')

