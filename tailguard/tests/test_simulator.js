// Checks that the simulator uses the same levels as the firmware.
// Run from the project folder: node tests/test_simulator.js
const fs = require('fs');
const path = require('path');
const assert = require('assert');

const html = fs.readFileSync(path.join(__dirname, '..', 'simulator', 'index.html'), 'utf8');
const logic = html.match(/<script id="logic">([\s\S]*?)<\/script>/)[1];
const levelForTarget = new Function(logic + '; return levelForTarget;')();

const car = (distanceM, speedKmh, angleDeg = 0, approaching = true) =>
  ({ distanceM, speedKmh, angleDeg, approaching });

assert.strictEqual(levelForTarget(car(101, 60)), 1);
assert.strictEqual(levelForTarget(car(100, 60)), 2);
assert.strictEqual(levelForTarget(car(59, 60)), 2);
assert.strictEqual(levelForTarget(car(58, 60)), 3);
assert.strictEqual(levelForTarget(car(30, 60, 0, false)), 1);
assert.strictEqual(levelForTarget(car(30, 60, 15)), 1);
assert.strictEqual(levelForTarget(car(5, 3)), 1);
assert.strictEqual(levelForTarget(car(30, 0)), 1);
console.log('simulator logic: 8 checks passed');
