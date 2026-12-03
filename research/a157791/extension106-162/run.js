'use strict';

const fs = require('node:fs');
const path = require('node:path');
const { performance } = require('node:perf_hooks');
const { certify } = require('./verify');

if (process.argv.length > 3) {
  console.error('Usage: node run.js [output.json]');
  process.exitCode = 2;
} else {
  const start = performance.now();
  const result = certify();
  result.seconds = (performance.now() - start) / 1000;
  const output = process.argv[2] || path.join(__dirname, 'optimized-result.json');
  fs.writeFileSync(output, JSON.stringify(result, null, 2) + '\n');
  console.log(JSON.stringify({ total: result.total, prefixesVerified: result.prefixesVerified, seconds: result.seconds, output }));
}
