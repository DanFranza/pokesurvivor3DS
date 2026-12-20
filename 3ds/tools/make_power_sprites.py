#!/usr/bin/env python3
import json,re,tempfile
from pathlib import Path
from PIL import Image
from make_modern_sprites import convert
r=Path(__file__).resolve().parents[1];forms=json.loads((r/'tools/current_powers.json').read_text())['sprites'];p=r/'include/spritemeta.h'
rows=[tuple(map(int,re.findall(r'-?\d+',x)))for x in p.read_text().splitlines()if re.fullmatch(r'  \{-?\d+(?:,-?\d+){8}\},',x)];rows.extend([(0,)*9]*(max(x['sprite']for x in forms)+1-len(rows)))
with tempfile.TemporaryDirectory()as td:
 for f in forms:
  d=f['sprite'];m=f['meta']['a']['Walk'];b,layout=convert(d,m,False,Path(td),asset_folder='forms');base=r/'assets/forms'/str(d);sh=(base/'s/Walk.png').exists()and Image.open(base/'s/Walk.png').size==Image.open(base/'Walk.png').size
  if sh:convert(d,m,True,Path(td),layout,asset_folder='forms')
  b=list(b);b[5]=round(sum(m['d'])/len(m['d'])*1000/60)if m.get('d')else 100;rows[d]=(*b,int(sh))
s=['// Generated sprite metadata: base, forms and powers.','#pragma once',f'#define POKE_MAX {len(rows)}','struct PokeSpr { short w,h,n,tw,th,ms,ax,ay,sh; };','static const PokeSpr POKE_SPR[POKE_MAX]={'];s+=['  {'+','.join(map(str,x))+'},'for x in rows];p.write_text('\n'.join(s+['};','']));print('Gigamax sprites built:',len(forms))
