const maxN = 162;
const firstN = 106;
const words = Math.ceil(maxN * maxN / 32);
const observers = [[1, 1]];
for (let n = 2; n <= maxN; n++) observers.push([1, n], [n, 1]);
function gcd(a, b) {
  while (b) {
    const remainder = a % b;
    a = b;
    b = remainder;
  }
  return a;
}
function hidden([x, y], [u, v]) {
  return gcd(Math.abs(x - u), Math.abs(y - v)) > 1;
}
const ranked = [];
for (let x = 1; x <= firstN; x++) {
  for (let y = 1; y <= firstN; y++) {
    const point = [x, y];
    const score = observers.reduce((total, observer) => total + hidden(point, observer), 0);
    ranked.push({ point, score });
  }
}
ranked.sort((a, b) => b.score - a.score);
const points = ranked.map(({ point }) => point);
for (let n = firstN + 1; n <= maxN; n++) {
  for (let i = 1; i <= n; i++) points.push([i, n]);
  for (let i = 1; i < n; i++) points.push([n, i]);
}
const masks = observers.map(observer => {
  const mask = new Int32Array(words);
  for (let index = 0; index < points.length; index++) {
    if (hidden(points[index], observer)) mask[index >>> 5] |= 1 << (index & 31);
  }
  return mask;
});
const histogram = Array(maxN + 1).fill(0);
for (let d = 3; d < observers.length; d++) {
  const n = Math.max(firstN, ...observers[d]);
  const bound = n * n;
  const fullWords = bound >>> 5;
  const lastBits = (1 << (bound & 31)) - 1;
  const dm = masks[d];
  for (let c = 2; c < d; c++) {
    const cm = masks[c];
    for (let b = 1; b < c; b++) {
      const bm = masks[b];
      for (let a = 0; a < b; a++) {
        const am = masks[a];
        let word = 0;
        while (word < fullWords && (dm[word] & cm[word] & bm[word] & am[word]) === 0) word++;
        if (word === fullWords && (dm[word] & cm[word] & bm[word] & am[word] & lastBits) === 0) {
          throw Error(JSON.stringify({ n, possibleCover: [a, b, c, d].map(i => observers[i]) }));
        }
        histogram[n]++;
      }
    }
  }
}
let total = 0;
for (let n = firstN; n <= maxN; n++) {
  total += histogram[n];
  const m = 2 * n - 1;
  if (total !== m * (m - 1) * (m - 2) * (m - 3) / 24) throw Error('Subset count mismatch');
}
const witness = [[1, 1], [1, 68], [1, 72], [68, 1], [72, 1]];
if (points.some(point => witness.every(observer => hidden(point, observer)))) {
  throw Error('Five-observer witness failed');
}
console.log({ firstN, maxN, total, witness });
