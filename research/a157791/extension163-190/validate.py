"""Verify saved certificates, six-observer coverage, and finite controls."""
import hashlib,json,math,subprocess
from pathlib import Path

ROOT=Path(__file__).resolve().parent
WITNESS=[(1,1),(1,68),(1,72),(68,1),(72,1),(1,11)]

def holes(n):
 return [(x,y) for x in range(1,n+1) for y in range(1,n+1)
         if not any(math.gcd(x-u,y-v)<=1 for u,v in WITNESS)]

def main():
 first,last=163,190
 a=json.loads((ROOT/'prefix-result.json').read_text())
 b=json.loads((ROOT/'independent-result.json').read_text())
 assert a['firstN']==b['firstN']==first and a['maxN']==b['maxN']==last
 assert a['five_cover_exists'] is False and b['five_cover_exists'] is False
 assert a['histogram']==b['histogram']
 total=0
 for n in range(first,last+1):
  total+=a['histogram'][n]
  assert total==math.comb(2*n-1,5),n
 assert total==a['tested']==b['tested']==63461484450
 assert a['histogram'][163]==29296150065
 assert len(set(WITNESS))==6
 assert all(1<=x<=first and 1<=y<=first and (x==1 or y==1) for x,y in WITNESS)
 assert not holes(last)
 assert holes(last+1)==[(106,191),(191,106)]
 # Compile and run positive controls: these squares DO have five-covers.
 prefix='/tmp/a157791-prefix-control';independent='/tmp/a157791-row-control'
 for source,binary in [('prefix_five.cpp',prefix),('independent_range.cpp',independent)]:
  subprocess.run(['g++','-O3','-std=c++17',str(ROOT/source),'-o',binary],check=True)
 p=subprocess.run([prefix,'106','106'],capture_output=True,text=True,check=True)
 cover=json.loads(p.stdout)
 assert cover['five_cover_exists'] is True
 s=cover['witness']
 assert len(set(map(tuple,s)))==5
 assert all(any(math.gcd(x-u,y-v)<=1 for u,v in s) for x in range(1,107) for y in range(1,107))
 p=subprocess.run([independent,'106','106'],capture_output=True,text=True)
 assert p.returncode==1 and 'Possible five-cover' in p.stderr
 result={'firstN':first,'maxN':last,'new_terms':last-first+1,'value':6,
         'five_subsets_rejected':total,'six_observers':WITNESS,
         'witness_failure_at_191':holes(191),'positive_controls_passed':True,
         'source_sha256':{name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest()
                          for name in ['prefix_five.cpp','independent_range.cpp']}}
 (ROOT/'validation.json').write_text(json.dumps(result,indent=2)+'\n')
 print(json.dumps(result))

if __name__=='__main__':main()
