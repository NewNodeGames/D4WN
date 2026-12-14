// Turns W1R3D's device database (src/devices.js) into res/devices.json for D4WN's RIG view.
// usage: node tools/devices_from_w1r3d.js <path to W1R3D/src/devices.js>
const fs = require('fs');
const src = fs.readFileSync(process.argv[2], 'utf8');
const root = {};
new Function('globalThis', 'window', 'module', src)(root, root, undefined);
const db = root.W1R3D_DEVICES || Object.values(root).find(v => v && v.DEVICES);
const list = (db.DEVICES || db).filter(d => ['synth', 'keys', 'drum', 'groove'].includes(d.type));
const out = list.map(d => ({ id: d.id, maker: d.maker_de || d.maker, name: d.name_de || d.name, type: d.type, colour: d.color || d.colour || '#2a2b2e', ch: d.ch || 1, clock: d.clock ? (d.clock.recv ? 'r' : '') + (d.clock.send ? 's' : '') : '' }));
fs.writeFileSync('res/devices.json', JSON.stringify(out));
console.log(out.length + ' devices');
