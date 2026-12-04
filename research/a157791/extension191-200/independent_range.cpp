// Independent certificate: 64-bit masks per geometric row, no ranked prefixes.
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <utility>
#include <vector>
uint64_t choose5(uint64_t m){return m*(m-1)*(m-2)*(m-3)*(m-4)/120;}
int main(int argc,char**argv){
 const int first=argc>1?std::atoi(argv[1]):163, last=argc>2?std::atoi(argv[2]):190;
 const int seed=argc>3?std::atoi(argv[3]):0;
 if(first<64||last<first||last>1000||(seed!=0&&seed!=first-1))return 2;
 std::vector<std::pair<int,int>>obs{{1,1}};
 for(int i=2;i<=last;i++){obs.emplace_back(1,i);obs.emplace_back(i,1);}
 const int stride=(last+63)/64, count=obs.size();
 std::vector<std::vector<uint64_t>>mask(count,std::vector<uint64_t>(last*stride));
 for(int i=0;i<count;i++){
  auto[u,v]=obs[i];
  for(int x=1;x<=last;x++)for(int y=1;y<=last;y++)
   if(std::gcd(std::abs(x-u),std::abs(y-v))>1)
    mask[i][(x-1)*stride+(y-1)/64]|=uint64_t(1)<<((y-1)%64);
 }
 const uint64_t inherited=seed?choose5(2*seed-1):0;
 uint64_t total=inherited;std::vector<uint64_t>hist(last+1);
 if(seed)hist[seed]=inherited;
 for(int e=(seed?2*seed-1:4);e<count;e++){
  const int side=std::max({first,obs[e].first,obs[e].second});
  const int full=side/64,rem=side%64;
  const uint64_t tail=rem?(uint64_t(1)<<rem)-1:0;
  const auto&em=mask[e];uint64_t batch=0;
  for(int d=3;d<e;d++){
   const auto&dm=mask[d];uint64_t ed=em[0]&dm[0];
   for(int c=2;c<d;c++){
    const auto&cm=mask[c];uint64_t edc=ed&cm[0];
    for(int b=1;b<c;b++){
     const auto&bm=mask[b];uint64_t firstWord=edc&bm[0];
     for(int a=0;a<b;a++){
      const auto&am=mask[a];++batch;
      if(firstWord&am[0])continue;
      bool rejected=false;
      for(int x=0;x<side&&!rejected;x++){
       int base=x*stride;
       for(int w=(x==0?1:0);w<full;w++)
        if(em[base+w]&dm[base+w]&cm[base+w]&bm[base+w]&am[base+w]){rejected=true;break;}
       if(!rejected&&rem&&(em[base+full]&dm[base+full]&cm[base+full]&bm[base+full]&am[base+full]&tail))rejected=true;
      }
      if(!rejected){std::cerr<<"Possible five-cover at side "<<side<<'\n';return 1;}
     }
    }
   }
  }
  total+=batch;hist[side]+=batch;
  if(total!=choose5(e+1))return 3;
 }
 uint64_t cumulative=inherited;
 for(int side=first;side<=last;side++){
  cumulative+=hist[side];if(cumulative!=choose5(2*side-1))return 4;
 }
 std::cout<<"{\"seedN\":"<<seed<<",\"inheritedSubsets\":"<<inherited<<",\"enumeratedSubsets\":"<<total-inherited<<",\"firstN\":"<<first<<",\"maxN\":"<<last<<",\"five_cover_exists\":false,\"tested\":"<<total<<",\"histogram\":[";
 for(int side=0;side<=last;side++){if(side)std::cout<<',';std::cout<<hist[side];}
 std::cout<<"]}\n";
}
