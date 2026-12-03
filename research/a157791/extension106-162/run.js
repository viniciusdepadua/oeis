const fs = require('node:fs');
const vm = require('node:vm');
const path = require('node:path');
const root = __dirname;
const start=Date.now();
const extra = `
for (let n=firstN;n<=maxN;n++) {
 const seen=new Set();
 for(let i=0;i<n*n;i++) {
  const [x,y]=points[i];
  if(x<1||x>n||y<1||y>n) throw Error('Prefix outside square');
  seen.add(x+','+y);
 }
 if(seen.size!==n*n) throw Error('Duplicate prefix point');
}
({firstN,maxN,total,witness,histogram,prefixesVerified:maxN-firstN+1});
`;
const result=vm.runInNewContext(fs.readFileSync(path.join(root,'original.js'),'utf8')+extra,{console});
result.seconds=(Date.now()-start)/1000;
fs.writeFileSync(path.join(root,'js-result.json'),JSON.stringify(result,null,2)+'\n');
console.log({prefixesVerified:result.prefixesVerified,seconds:result.seconds});
