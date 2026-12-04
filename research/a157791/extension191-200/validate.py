"""Validate the dependency chain of two independent five-subset certificates."""
import hashlib,json,math,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parent
WITNESS=[(1,2),(11,1),(1,18),(45,1),(48,1),(82,1)]

def read(name):return json.loads((ROOT/name).read_text())
def main():
 bases=[read('prefix-base.json'),read('independent-base.json')]
 extensions=[read('prefix-extension.json'),read('independent-extension.json')]
 assert bases[0]['histogram']==bases[1]['histogram']
 assert extensions[0]['histogram']==extensions[1]['histogram']
 for b,e in zip(bases,extensions):
  assert (b['firstN'],b['maxN'])==(191,192)
  assert b['five_cover_exists'] is False
  assert b['tested']==math.comb(383,5)==66900393631
  total=0
  for n in range(191,193):
   total+=b['histogram'][n];assert total==math.comb(2*n-1,5)
  assert (e['firstN'],e['maxN'],e['seedN'])==(193,200,192)
  assert e['five_cover_exists'] is False
  assert e['inheritedSubsets']==b['tested']
  assert e['enumeratedSubsets']==math.comb(399,5)-b['tested']
  assert e['histogram'][192]==b['tested']
  total=b['tested']
  for n in range(193,201):
   total+=e['histogram'][n];assert total==math.comb(2*n-1,5)
  assert total==e['tested']==82178367579
 assert len(set(WITNESS))==6
 assert all(1<=x<=191 and 1<=y<=191 and (x==1 or y==1) for x,y in WITNESS)
 def hidden(n):
  return [(x,y) for x in range(1,n+1) for y in range(1,n+1)
          if not any(math.gcd(x-u,y-v)<=1 for u,v in WITNESS)]
 assert not hidden(200)
 next_holes=hidden(201)
 assert next_holes==[(201,106)]
 result={'firstN':191,'maxN':200,'new_terms':10,'value':6,
         'witness':WITNESS,'next_square_hidden_points':next_holes,
         'base_subsets_per_implementation':bases[0]['tested'],
         'new_subsets_per_implementation':extensions[0]['enumeratedSubsets'],
         'total_certified_subsets_per_implementation':extensions[0]['tested'],
         'source_sha256':{name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest()
                          for name in ['prefix_five.cpp','independent_range.cpp','search_six.cpp']}}
 (ROOT/'validation.json').write_text(json.dumps(result,indent=2)+'\n')
 print(json.dumps(result))
if __name__=='__main__':main()
