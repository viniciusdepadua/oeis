'use strict';

const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const { createHash } = require('node:crypto');
const { execFileSync } = require('node:child_process');

const rounds = process.argv[2] === undefined ? 3 : Number(process.argv[2]);
if (!Number.isInteger(rounds) || rounds < 1 || rounds > 10) throw new Error('Usage: node benchmark.js [rounds:1..10]');
const original = fs.readFileSync(path.join(__dirname, 'original.js'), 'utf8');
const quiet = 'const console = {log(){}};\n';
const timer = 'const {performance}=require("node:perf_hooks");const start=performance.now();\n';
const output = 'process.stdout.write(JSON.stringify({seconds:(performance.now()-start)/1000,total:result.total,histogram:result.histogram}));';
const programs = {
  original_vm: `const vm=require('node:vm');const source=${JSON.stringify(original + '\n;({total,histogram});')};\n${timer}const result=vm.runInNewContext(source,{console:{log(){}}});${output}`,
  original_direct: quiet + timer + original + '\nconst result={total,histogram};' + output,
  optimized: `const {certify}=require(${JSON.stringify(path.join(__dirname, 'verify.js'))});\n${timer}const result=certify();${output}`,
};
const samples = Object.fromEntries(Object.keys(programs).map(name => [name, []]));
const reference = JSON.parse(fs.readFileSync(path.join(__dirname, 'cpp-result.json'), 'utf8'));
for (let round = 0; round < rounds; round++) {
  // Rotate order across rounds and keep CPU-heavy runs sequential.
  const names = Object.keys(programs);
  for (let offset = 0; offset < names.length; offset++) {
    const name = names[(round + offset) % names.length];
    const result = JSON.parse(execFileSync(process.execPath, ['-e', programs[name]], { encoding: 'utf8' }));
    if (result.total !== reference.total || JSON.stringify(result.histogram) !== JSON.stringify(reference.histogram)) {
      throw new Error(`Certificate mismatch in ${name}`);
    }
    samples[name].push(result.seconds);
  }
}
function median(values) {
  const sorted = [...values].sort((a, b) => a - b);
  const middle = Math.floor(sorted.length / 2);
  return sorted.length % 2 ? sorted[middle] : (sorted[middle - 1] + sorted[middle]) / 2;
}
const medians = Object.fromEntries(Object.entries(samples).map(([name, times]) => [name, median(times)]));
console.log(JSON.stringify({
  node: process.version,
  platform: `${os.platform()} ${os.arch()}`,
  cpu: os.cpus()[0]?.model,
  rounds,
  total: reference.total,
  samplesSeconds: samples,
  medianSeconds: medians,
  speedupVsVm: medians.original_vm / medians.optimized,
  speedupVsDirect: medians.original_direct / medians.optimized,
  sourcesSha256: Object.fromEntries(['original.js', 'verify.js', 'run.js'].map(name => [name, createHash('sha256').update(fs.readFileSync(path.join(__dirname, name))).digest('hex')])),
  notes: 'Fresh process per sample; sequential runs in rotating order. VM baseline excludes the old repeated prefix audit; optimized includes the linear prefix audit and witness validation. No speedup is assumed on other machines.',
}, null, 2));
