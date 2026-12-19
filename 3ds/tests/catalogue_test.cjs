const fs=require('fs'),cp=require('child_process'),assert=require('assert');
const root=require('path').join(__dirname,'..','..'),gd=fs.readFileSync(root+'/3ds/include/gamedata.h','utf8');
const current=JSON.parse(fs.readFileSync(root+'/3ds/tools/current_web.json'));
assert.equal(current.moves.length,442);assert.equal(new Set(current.moves.map(m=>m.id)).size,442);assert.equal(Object.keys(current.evo).length,349);assert.equal(Object.keys(current.tmPrices).length,247);
const moves=txt=>txt.split('static const MoveDef MOVES[NMOVES] = {')[1].split('\n};')[0].split('\n').map(l=>l.match(/\/\/ ([a-z0-9-]+)$/)?.[1]).filter(Boolean);
const old=cp.execFileSync('git',['show','f13d2c24:3ds/include/gamedata.h'],{cwd:root,encoding:'utf8'});
assert.deepEqual(moves(gd).slice(0,176),moves(old));
const tm=txt=>JSON.parse('['+txt.match(/TM_ID\[NTM\] = \{([^}]+)\}/)[1]+']');assert.deepEqual(tm(gd).slice(0,92),tm(old));assert.equal(tm(gd).length,250);
assert(!gd.includes('NaN'));assert(gd.includes('TM_MASK[DEX_N][4]'));
for(const m of current.moves){assert.equal(m.ups.length,4);for(const u of m.ups)assert(Object.keys(u.m).length<=8);for(const k of ['dmg','cd','radius'])if(m[k]!=null)assert(Number.isFinite(m[k]));}
const allowed=new Set(current.moves.map(m=>m.id));for(const id in current.evo)assert(allowed.has(id));for(const id in current.tmPrices)assert(allowed.has(id));
console.log('Catalogue: 442 moves / 349 evolutions / 247 active TMs; published IDs preserved');
