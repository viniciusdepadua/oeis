// Independent audit: row-major grid, 64-bit row masks, different observer order.
#include <array>
#include <vector>
#include <numeric>
#include <algorithm>
#include <iostream>
#include <cstdint>
#include <cstdlib>
using Row=std::array<uint64_t,3>;
int main(){
 constexpr int N=162, FIRST=106;
 std::vector<std::pair<int,int>> obs;
 for(int y=1;y<=N;y++)obs.emplace_back(1,y);
 for(int x=2;x<=N;x++)obs.emplace_back(x,1);
 int count=obs.size();
 std::vector<std::vector<Row>> masks(count,std::vector<Row>(N+1));
 std::vector<int>extent(count);
 for(int i=0;i<count;i++){
  auto[u,v]=obs[i];extent[i]=std::max(u,v);
  for(int x=1;x<=N;x++)for(int y=1;y<=N;y++)
   if(std::gcd(std::abs(x-u),std::abs(y-v))>1)
    masks[i][x][(y-1)/64]|=uint64_t(1)<<((y-1)%64);
 }
 uint64_t total=0;std::array<uint64_t,N+1>hist{};
 for(int d=3;d<count;d++)for(int c=2;c<d;c++)for(int b=1;b<c;b++)for(int a=0;a<b;a++){
  int n=std::max({FIRST,extent[a],extent[b],extent[c],extent[d]});
  int full=n/64,rem=n%64;
  uint64_t tail=rem?((uint64_t(1)<<rem)-1):0;
  bool rejected=false;
  for(int x=1;x<=n&&!rejected;x++){
   const auto &am=masks[a][x],&bm=masks[b][x],&cm=masks[c][x],&dm=masks[d][x];
   for(int w=0;w<full;w++)if(am[w]&bm[w]&cm[w]&dm[w]){rejected=true;break;}
   if(!rejected&&rem&&(am[full]&bm[full]&cm[full]&dm[full]&tail))rejected=true;
  }
  if(!rejected){std::cerr<<"Possible four-cover at "<<n<<'\n';return 1;}
  hist[n]++;total++;
 }
 uint64_t cumulative=0;
 for(int n=FIRST;n<=N;n++){
  cumulative+=hist[n];uint64_t m=2*n-1;
  if(cumulative!=m*(m-1)*(m-2)*(m-3)/24)return 2;
 }
 std::cout<<"{\"total\":"<<total<<",\"histogram\":[";
 for(int n=0;n<=N;n++){if(n)std::cout<<',';std::cout<<hist[n];}
 std::cout<<"]}\n";
}
