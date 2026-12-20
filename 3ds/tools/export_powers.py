#!/usr/bin/env python3
import json
from pathlib import Path
root=Path(__file__).resolve().parents[1];p=json.loads((root/'tools/current_powers.json').read_text());types=['normal','fire','water','electric','grass','ice','fighting','poison','ground','flying','psychic','bug','rock','ghost','dragon','dark','steel','fairy'];fx=['heal','burn','slow','stun','chain','shield','poison','pull','coin'];q=lambda s:json.dumps(s,ensure_ascii=False)
s=['#pragma once','struct GmaxDef{short species,sprite;unsigned char type,effect;const char* name;};','static const GmaxDef GMAX[32]={']
for row in p['sprites']:
 g=p['GMAX'][str(row['species'])];s.append('{'+','.join(map(str,[row['species'],row['sprite'],types.index(g['type']),fx.index(g['fx'])]))+','+q(g['name'])+'},')
s+=['};','struct ZOnly{short species;unsigned char type;bool boost;const char*name;};','static const ZOnly Z_ONLY[]={']
for n,z in p['Z_ONLY'].items():s.append('{'+str(n)+','+str(types.index(z['type']))+','+('true'if z.get('boost')else'false')+','+q(z['name'])+'},')
s+=['};','static const char* const Z_NAMES[18]={'+','.join(q(p['Z_BY_TYPE'][t])for t in types)+'};',''];(root/'include/powers.h').write_text('\n'.join(s))
