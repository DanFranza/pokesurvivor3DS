#!/usr/bin/env python3
import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
forms=json.loads((root/'tools/current_forms.json').read_text());types=['normal','fire','water','electric','grass','ice','fighting','poison','ground','flying','psychic','bug','rock','ghost','dragon','dark','steel','fairy']
q=lambda x:json.dumps(x,ensure_ascii=False)
lines=['// Generated from the served official forms catalogue; sprite IDs are append-only.','#pragma once',f'#define NFORMS {len(forms)}','struct FormDef { short sprite, species; unsigned char kind,t1,t2; float hp,spd,pa,sa,df,sd; const char *name,*key; };','static const FormDef FORMS[NFORMS] = {']
for f in forms:
 lines.append('{'+','.join(map(str,[f['sprite'],1073 if f['fk']=='galar-zen' else f['d'],['look','stat','battle','power','mega'].index(f['k']),types.index(f['t'][0]),types.index(f['t'][1]) if len(f['t'])>1 else 255]+[f[k] for k in ['hp','spd','pa','sa','df','sd']]))+','+q(f['fn'])+','+q(f['fk'])+'},')
lines+=['};',''];(root/'include/forms.h').write_text('\n'.join(lines))
