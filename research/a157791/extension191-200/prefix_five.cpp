// Exhaust every five-subset of the 2n-1 permissible boundary observers.
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <vector>
uint64_t choose(int n,int k){uint64_t r=1;for(int i=1;i<=k;i++)r=r*(n-i+1)/i;return r;}
int main(int argc,char**argv){
 const int firstN=argc>1?std::atoi(argv[1]):163;
 const int n=argc>2?std::atoi(argv[2]):190;
 const int seed=argc>3?std::atoi(argv[3]):0;
 if(firstN<8||n<firstN||n>1000||(seed!=0&&seed!=firstN-1))return 2;
 auto start=std::chrono::steady_clock::now();
 std::vector<std::pair<int,int>>o{{1,1}};
 for(int i=2;i<=n;i++){o.emplace_back(1,i);o.emplace_back(i,1);}
 std::vector<std::array<int,3>>p;
 for(int x=1;x<=firstN;x++)for(int y=1;y<=firstN;y++){
  int score=0;for(auto[u,v]:o)score+=std::gcd(std::abs(x-u),std::abs(y-v))>1;
  p.push_back({score,x,y});
 }
 std::sort(p.begin(),p.end(),[](auto a,auto b){return a[0]>b[0];});
 for(int side=firstN+1;side<=n;side++){
  for(int x=1;x<=side;x++)p.push_back({0,x,side});
  for(int y=1;y<side;y++)p.push_back({0,side,y});
 }
 // Each n*n prefix must be exactly the corresponding square.
 std::vector<bool>seen(n*n);size_t next=0;
 for(int side=firstN;side<=n;side++)for(;next<size_t(side*side);next++){
  int x=p[next][1],y=p[next][2];
  if(x<1||x>side||y<1||y>side)return 6;
  size_t key=(x-1)*n+y-1;if(seen[key])return 7;seen[key]=true;
 }
 const int words=(p.size()+63)/64,m=o.size();
 std::vector<std::vector<uint64_t>>mask(m,std::vector<uint64_t>(words));
 for(int i=0;i<m;i++){auto[u,v]=o[i];for(size_t j=0;j<p.size();j++)
  if(std::gcd(std::abs(p[j][1]-u),std::abs(p[j][2]-v))>1)mask[i][j/64]|=uint64_t(1)<<(j%64);
 }
 const uint64_t inherited=seed?choose(2*seed-1,5):0;
 uint64_t tested=inherited;std::vector<uint64_t> histogram(n+1);
 if(seed)histogram[seed]=inherited;
 for(int e=(seed?2*seed-1:4);e<m;e++){
  const auto &em=mask[e];
  int side=std::max({firstN,o[e].first,o[e].second});
  int full=side*side/64,rem=side*side%64;
  uint64_t tail=rem?((uint64_t(1)<<rem)-1):0;
  uint64_t batch=0;
  for(int d=3;d<e;d++){
   const auto &dm=mask[d];uint64_t ed=em[0]&dm[0];
   for(int c=2;c<d;c++){
    const auto&cm=mask[c];uint64_t edc=ed&cm[0];
    for(int b=1;b<c;b++){
     const auto&bm=mask[b];uint64_t first=edc&bm[0];
     for(int a=0;a<b;a++){
      const auto&am=mask[a];++tested;++batch;
      if(first&am[0])continue;
      bool hidden=false;
      for(int w=1;w<full;w++)if(em[w]&dm[w]&cm[w]&bm[w]&am[w]){hidden=true;break;}
      if(!hidden&&rem&&(em[full]&dm[full]&cm[full]&bm[full]&am[full]&tail))hidden=true;
      if(!hidden){
       std::cout<<"{\"n\":"<<side<<",\"five_cover_exists\":true,\"tested\":"<<tested<<",\"witness\":[";
       bool sep=false;for(int i:{a,b,c,d,e}){if(sep)std::cout<<',';sep=true;std::cout<<'['<<o[i].first<<','<<o[i].second<<']';}
       std::cout<<"]}\n";return 0;
      }
     }
    }
   }
  }
  histogram[side]+=batch;
  if(tested!=choose(e+1,5)){std::cerr<<"Count mismatch\n";return 2;}
  if(e%32==0)std::cerr<<"tested "<<tested<<" / "<<choose(m,5)<<" in "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<"s\n";
 }
 uint64_t cumulative=inherited;
 for(int side=firstN;side<=n;side++){
  cumulative+=histogram[side];if(cumulative!=choose(2*side-1,5))return 8;
 }
 std::cout<<"{\"seedN\":"<<seed<<",\"inheritedSubsets\":"<<inherited<<",\"enumeratedSubsets\":"<<tested-inherited<<",\"firstN\":"<<firstN<<",\"maxN\":"<<n<<",\"five_cover_exists\":false,\"tested\":"<<tested<<",\"histogram\":[";
 for(int i=0;i<=n;i++){if(i)std::cout<<',';std::cout<<histogram[i];}
 std::cout<<"],\"seconds\":"<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<"}\n";
}
