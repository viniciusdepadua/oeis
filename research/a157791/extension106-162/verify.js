'use strict';

const DEFAULT_WITNESS = [[1, 1], [1, 68], [1, 72], [68, 1], [72, 1]];

function gcd(a, b) {
  while (b !== 0) [a, b] = [b, a % b];
  return a;
}

function isHidden([x, y], [u, v]) {
  return gcd(Math.abs(x - u), Math.abs(y - v)) > 1;
}

function chooseFour(count) {
  if (count < 4) return 0;
  const m = BigInt(count);
  const exact = m * (m - 1n) * (m - 2n) * (m - 3n) / 24n;
  if (exact > BigInt(Number.MAX_SAFE_INTEGER)) throw new RangeError('Subset count exceeds exact Number arithmetic');
  return Number(exact);
}

function buildObservers(maxN) {
  const observers = [[1, 1]];
  for (let side = 2; side <= maxN; side++) observers.push([1, side], [side, 1]);
  return observers;
}

function buildPoints(firstN, maxN, observers) {
  const ranked = [];
  for (let x = 1; x <= firstN; x++) {
    for (let y = 1; y <= firstN; y++) {
      const point = [x, y];
      let score = 0;
      for (const observer of observers) score += isHidden(point, observer);
      ranked.push({ point, score });
    }
  }
  ranked.sort((a, b) => b.score - a.score);
  const points = ranked.map(entry => entry.point);
  for (let side = firstN + 1; side <= maxN; side++) {
    for (let x = 1; x <= side; x++) points.push([x, side]);
    for (let y = 1; y < side; y++) points.push([side, y]);
  }
  return points;
}

// Check all square prefixes in one pass; each point is visited exactly once.
function validatePrefixes(points, firstN, maxN) {
  if (points.length !== maxN * maxN) throw new Error('Incorrect point count');
  const seen = new Uint8Array(points.length);
  let index = 0;
  for (let side = firstN; side <= maxN; side++) {
    for (; index < side * side; index++) {
      const [x, y] = points[index];
      if (x < 1 || x > side || y < 1 || y > side) throw new Error('Point outside square prefix');
      const key = (x - 1) * maxN + y - 1;
      if (seen[key]) throw new Error('Duplicate point');
      seen[key] = 1;
    }
  }
}

function buildMasks(points, observers) {
  const wordCount = Math.ceil(points.length / 32);
  return observers.map(observer => {
    const mask = new Uint32Array(wordCount);
    for (let index = 0; index < points.length; index++) {
      if (isHidden(points[index], observer)) mask[index >>> 5] |= 1 << (index & 31);
    }
    return mask;
  });
}

class PossibleCoverError extends Error {
  constructor(side, observers) {
    super(`Four-observer cover found in square ${side}`);
    this.side = side;
    this.observers = observers;
  }
}

function rejectQuartets(firstN, maxN, observers, masks) {
  const histogram = Array(maxN + 1).fill(0);
  for (let d = 3; d < observers.length; d++) {
    // Shell order makes the last observer have the largest coordinate.
    const side = Math.max(firstN, observers[d][0], observers[d][1]);
    const bound = side * side;
    const fullWords = bound >>> 5;
    const tailBits = bound & 31;
    const tailMask = tailBits === 0 ? 0 : 0xffffffff >>> (32 - tailBits);
    const dm = masks[d];
    let rejected = 0;
    for (let c = 2; c < d; c++) {
      const cm = masks[c];
      const dcFirst = dm[0] & cm[0];
      for (let b = 1; b < c; b++) {
        const bm = masks[b];
        const tripleFirst = dcFirst & bm[0];
        for (let a = 0; a < b; a++) {
          const am = masks[a];
          // The ranked first word usually provides a rejection immediately.
          // It is a full word only when the square has at least 32 points.
          if (fullWords > 0 && (tripleFirst & am[0]) !== 0) {
            rejected++;
            continue;
          }
          let word = fullWords > 0 ? 1 : 0;
          while (word < fullWords && (dm[word] & cm[word] & bm[word] & am[word]) === 0) word++;
          const hiddenInFullWord = word < fullWords;
          const hiddenInTail = tailMask !== 0 && (dm[fullWords] & cm[fullWords] & bm[fullWords] & am[fullWords] & tailMask) !== 0;
          if (!hiddenInFullWord && !hiddenInTail) {
            throw new PossibleCoverError(side, [a, b, c, d].map(i => observers[i]));
          }
          rejected++;
        }
      }
    }
    histogram[side] += rejected;
  }
  let total = 0;
  for (let side = firstN; side <= maxN; side++) {
    total += histogram[side];
    if (total !== chooseFour(2 * side - 1)) throw new Error(`Subset count mismatch at ${side}`);
  }
  return { total, histogram };
}

function validateWitness(witness, points, firstN) {
  if (!Array.isArray(witness) || witness.length !== 5) throw new Error('Expected five observers');
  const unique = new Set();
  for (const point of witness) {
    if (!Array.isArray(point) || point.length !== 2) throw new Error('Invalid observer');
    const [x, y] = point;
    if (!Number.isInteger(x) || !Number.isInteger(y) || x < 1 || y < 1 || x > firstN || y > firstN || (x !== 1 && y !== 1)) {
      throw new Error('Witness must belong to the two adjacent sides of every claimed square');
    }
    unique.add(`${x},${y}`);
  }
  if (unique.size !== 5) throw new Error('Duplicate witness observer');
  for (const point of points) {
    if (witness.every(observer => isHidden(point, observer))) throw new Error(`Witness misses point ${point}`);
  }
}

function certify({ firstN = 106, maxN = 162, witness = DEFAULT_WITNESS } = {}) {
  if (!Number.isSafeInteger(firstN) || !Number.isSafeInteger(maxN) || firstN < 3 || maxN < firstN) {
    throw new RangeError('Require integers 3 <= firstN <= maxN');
  }
  chooseFour(2 * maxN - 1);
  const observers = buildObservers(maxN);
  const points = buildPoints(firstN, maxN, observers);
  validatePrefixes(points, firstN, maxN);
  // A null witness requests only the lower-bound certificate.
  if (witness !== null) validateWitness(witness, points, firstN);
  const counts = rejectQuartets(firstN, maxN, observers, buildMasks(points, observers));
  return { firstN, maxN, ...counts, witness, prefixesVerified: maxN - firstN + 1 };
}

module.exports = { certify, PossibleCoverError };
