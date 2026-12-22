// Usage: node 3ds/tools/export_weekly_fixtures.cjs /path/to/decoded-official-app.js
// Evaluates the public Challenge module only; never runs the full application.
const fs=require('fs'),vm=require('vm'),path=require('path'),crypto=require('crypto');
if(!process.argv[2])throw Error('Provide the decoded official app snapshot');
const root=path.resolve(__dirname,'..'),s=fs.readFileSync(process.argv[2],'utf8'),re=/b\[['"]Challenge['"]\]=/g,m=re.exec(s);if(!m)throw Error('Challenge module missing');
const end=s.indexOf('})()),b[',m.index);if(end<0)throw Error('Module boundary missing');const code=s.slice(m.index,end+5)+';';
const meta=JSON.parse(fs.readFileSync(path.join(__dirname,'progress_species.json')));if(new Set(meta.map(x=>x.dex)).size!==meta.length)throw Error('Duplicate species');
const b={DEX:meta.map(x=>({dex:x.dex,leg:!x.weekly,rarity:2})),_8fdb509:Object.fromEntries(meta.map(x=>[x.dex,true]))};
vm.runInNewContext(code,{b,er:()=>'',document:{},performance:{now:()=>0}},{timeout:2000});
const conditions=['rain','sun','fog','snow','sand','fast','glass','noheal','night','mono','noitems'],types=['normal','fire','water','electric','grass','ice','fighting','poison','ground','flying','psychic','bug','rock','ghost','dragon','dark','steel','fairy'],rows=[];
for(let y=2024;y<=2028;y++)for(let w=1;w<=53;w++){const c=b.Challenge.of(`w${y}-${String(w).padStart(2,'0')}`);rows.push([y*100+w,c.dex,conditions.indexOf(c.cond.id),c.seed,Number(c.noItems),types.indexOf(c.type)]);}
fs.writeFileSync(path.join(root,'tests/weekly_fixtures.h'),'// Official public Challenge.of fixtures; https://pokesurvivor.com/js/app.min.js?v=5b0575a351\n// Module SHA-256: '+crypto.createHash('sha256').update(code).digest('hex')+'\nstatic const unsigned WEEKLY_FIXTURES[][6]={\n'+rows.map(x=>'{'+x.map(v=>v<0?'0xffffffffu':v).join(',')+'}').join(',\n')+'\n};\n');
console.log(rows.length,'official challenge fixtures exported');
