#!/usr/bin/env python3
import json,re,tempfile,sys
from pathlib import Path
from PIL import Image
from make_modern_sprites import convert
root=Path(__file__).resolve().parents[1];forms=json.loads((root/'tools/current_forms.json').read_text());header=root/'include/spritemeta.h'
rows=[tuple(map(int,re.findall(r'-?\d+',line)))for line in header.read_text().splitlines() if re.fullmatch(r'  \{-?\d+(?:,-?\d+){8}\},',line)]
limit=max(f['sprite'] for f in forms)+1;rows.extend([(0,)*9]*(limit-len(rows)))
with tempfile.TemporaryDirectory() as td:
 for f in forms:
  if len(sys.argv)>1 and f["sprite"]!=int(sys.argv[1]):continue
  m=f['meta']['a']['Walk'];d=f['sprite'];base,layout=convert(d,m,False,Path(td),asset_folder='forms');sh=(root/'assets/forms'/str(d)/'s/Walk.png').exists()
  if sh and Image.open(root/'assets/forms'/str(d)/'s/Walk.png').size != Image.open(root/'assets/forms'/str(d)/'Walk.png').size:sh=False
  if sh:convert(d,m,True,Path(td),layout,asset_folder='forms')
  base=list(base);base[5]=round(sum(m['d'])/len(m['d'])*1000/60) if m.get('d') else 100
  rows[d]=(*base,int(sh))
lines=['// Generated sprite metadata: base, regional, Mega and additional forms.','#pragma once',f'#define POKE_MAX {len(rows)}','struct PokeSpr { short w, h, n, tw, th, ms, ax, ay, sh; };',f'static const PokeSpr POKE_SPR[POKE_MAX] = {{']
lines+=['  {'+','.join(map(str,r))+'},'for r in rows];lines+=['};',''];header.write_text('\n'.join(lines));print('Built',len(forms),'forms')
