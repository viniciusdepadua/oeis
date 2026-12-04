// Every cover sees (1,1), so it includes (1,1),(1,2) or (2,1).
// Reflection reduces the non-corner case to one with (1,2).
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <numeric>
#include <vector>
uint64_t choose5(uint64_t m){return m*(m-1)*(m-2)*(m-3)*(m-4)/120;}
int main(int argc,char**argv){
 int n=argc>1?std::atoi(argv[1]):191;
 if(n<3||n>1000)return 2;
 auto start=std::chrono::steady_clock::now();
 std::vector<std::pair<int,int>>o{{1,1}};
 for(int i=2;i<=n;i++){o.emplace_back(1,i);o.emplace_back(i,1);}
 std::vector<uint64_t>counts;
 for(int anchor=0;anchor<=1;anchor++){
  std::vector<std::array<int,3>>p;auto[au,av]=o[anchor];
  for(int x=1;x<=n;x++)for(int y=1;y<=n;y++){
   if(std::gcd(std::abs(x-au),std::abs(y-av))<=1)continue;
   int score=0;for(auto[u,v]:o)score+=std::gcd(std::abs(x-u),std::abs(y-v))>1;
   p.push_back({score,x,y});
  }
  std::sort(p.begin(),p.end(),[](auto a,auto b){return a[0]>b[0];});
  int words=(p.size()+63)/64,m=o.size();
  std::vector<std::vector<uint64_t>>mask(m,std::vector<uint64_t>(words));
  for(int i=anchor+1;i<m;i++){auto[u,v]=o[i];for(size_t j=0;j<p.size();j++)
   if(std::gcd(std::abs(p[j][1]-u),std::abs(p[j][2]-v))>1)mask[i][j/64]|=uint64_t(1)<<(j%64);
  }
  uint64_t tested=0;
  for(int e=anchor+5;e<m;e++){
   const auto&em=mask[e];
   for(int d=anchor+4;d<e;d++){
    const auto&dm=mask[d];auto ed=em[0]&dm[0];
    for(int c=anchor+3;c<d;c++){
     const auto&cm=mask[c];auto edc=ed&cm[0];
     for(int b=anchor+2;b<c;b++){
      const auto&bm=mask[b];auto first=edc&bm[0];
      for(int a=anchor+1;a<b;a++){
       const auto&am=mask[a];tested++;
       if(first&am[0])continue;
       bool hidden=false;
       for(int w=1;w<words;w++)if(em[w]&dm[w]&cm[w]&bm[w]&am[w]){hidden=true;break;}
       if(!hidden){
        std::cout<<"{\"n\":"<<n<<",\"six_cover_exists\":true,\"anchor\":"<<anchor<<",\"tested\":"<<tested<<",\"witness\":[";
        bool sep=false;for(int i:{anchor,a,b,c,d,e}){if(sep)std::cout<<',';sep=true;std::cout<<'['<<o[i].first<<','<<o[i].second<<']';}
        std::cout<<"]}\n";return 0;
       }
      }
     }
    }
   }
   if(tested!=choose5(e-anchor))return 3;
   if(e%64==0)std::cerr<<"anchor "<<anchor<<" checked "<<tested<<" of "<<choose5(m-anchor-1)<<" in "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<"s\n";
  }
  counts.push_back(tested);std::cerr<<"anchor "<<anchor<<" complete\n";
 }
 std::cout<<"{\"n\":"<<n<<",\"six_cover_exists\":false,\"anchor_counts\":["<<counts[0]<<','<<counts[1]<<"],\"seconds\":"<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<"}\n";
}
