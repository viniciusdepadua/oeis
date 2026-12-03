'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const test = require('node:test');
const { certify, PossibleCoverError } = require('./verify');

function gcd(a, b) {
  while (b) { const remainder = a % b; a = b; b = remainder; }
  return a;
}

// Slow oracle, deliberately using coordinates rather than packed masks.
function covers(side, observers) {
  for (let x = 1; x <= side; x++) {
    for (let y = 1; y <= side; y++) {
      if (observers.every(([u, v]) => gcd(Math.abs(x - u), Math.abs(y - v)) > 1)) return false;
    }
  }
  return true;
}

for (const side of [3, 5, 6, 8, 12, 25]) {
  test(`Detect an actual four-cover at n=${side}`, () => {
    assert.throws(() => certify({ firstN: side, maxN: side, witness: null }), error => {
      assert.ok(error instanceof PossibleCoverError);
      assert.equal(error.side, side);
      assert.equal(new Set(error.observers.map(p => p.join(','))).size, 4);
      assert.ok(error.observers.every(([x, y]) => x === 1 || y === 1));
      assert.ok(covers(side, error.observers));
      return true;
    });
  });
}

test('Reject all four-covers across aligned and partial 32-bit tails', () => {
  const result = certify({ firstN: 31, maxN: 33, witness: null });
  assert.equal(result.histogram[31], 521855);
  assert.equal(result.histogram[32], 595665 - 521855);
  assert.equal(result.histogram[33], 677040 - 595665);
  assert.equal(result.total, 677040);
});

test('Reject malformed input and an inadmissible or insufficient witness', () => {
  for (const options of [{ firstN: 2 }, { firstN: 106.5 }, { firstN: 110, maxN: 109 }]) {
    assert.throws(() => certify(options), RangeError);
  }
  const invalid = [
    [[1, 1], [1, 1], [1, 2], [2, 1], [3, 1]],
    [[1, 1], [1, 2], [2, 2], [2, 1], [3, 1]],
    [[1, 1], [1, 2], [1, 3], [1, 4], [1, 107]],
    [[1, 1], [1, 2], [1, 3], [1, 4], [1, 5]],
  ];
  for (const witness of invalid) assert.throws(() => certify({ witness }));
});

test('Reproduce both published exhaustive certificates and five-observer witness', () => {
  const result = certify();
  for (const name of ['js-result.json', 'cpp-result.json']) {
    const reference = JSON.parse(fs.readFileSync(path.join(__dirname, name), 'utf8'));
    assert.equal(result.total, reference.total);
    assert.deepEqual(result.histogram, reference.histogram);
  }
  assert.equal(result.prefixesVerified, 57);
  assert.equal(result.total, 445145680);
  assert.equal(result.histogram[106], 80260180);
});
