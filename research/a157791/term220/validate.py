"""Validate the anchored certificate counts and independent seven-cover."""
import hashlib,json,math
from pathlib import Path
ROOT=Path(__file__).resolve().parent

def main():
 r=json.loads((ROOT/'exclusion-result.json').read_text())
 w=json.loads((ROOT/'witness.json').read_text());s=w['witness']
 assert r['n']==w['n']==220 and r['six_cover_exists'] is False
 assert r['anchor_counts']==[math.comb(438,5),math.comb(437,5)]
 assert len(set(map(tuple,s)))==7
 assert all(1<=x<=220 and 1<=y<=220 and (x==1 or y==1) for x,y in s)
 for x in range(1,221):
  for y in range(1,221):
   assert any(math.gcd(x-u,y-v)<=1 for u,v in s),(x,y)
 source=ROOT.parent/'extension191-200/search_six.cpp'
 result={'n':220,'value':7,'seven_observers':s,
         'anchored_subsets_enumerated':sum(r['anchor_counts']),
         'source_sha256':hashlib.sha256(source.read_bytes()).hexdigest(),
         'note':'Six-observer lower bound uses the anchored enumeration and reflection argument in README.md; it was not rerun with a separate exhaustive implementation.'}
 (ROOT/'validation.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result))
if __name__=='__main__':main()
