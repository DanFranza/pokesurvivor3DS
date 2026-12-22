#!/usr/bin/env python3
"""Build the complete official cosmetic Walk catalogue and bounded frame atlases."""
import json,re,tempfile,subprocess
from pathlib import Path
from PIL import Image
from make_modern_sprites import convert,pot
r=Path(__file__).resolve().parents[1];p=r/'include/spritemeta.h';c=json.loads((r/'tools/cosmetics.json').read_text());variants=json.loads((r/'tools/cosmetic_sprites.json').read_text())
rows=[tuple(map(int,re.findall(r'-?\d+',x)))for x in p.read_text().splitlines()if re.fullmatch(r'  \{-?\d+(?:,-?\d+){8}\},',x)];rows.extend([(0,)*9]*(max(x['sprite']for x in variants)+1-len(rows)));frames=[]
with tempfile.TemporaryDirectory()as td:
 for v in variants:
  d=v['sprite'];m=dict(v['meta']['a']['Walk']);folder=r/'assets/cosmetics/skins'/str(d);im=Image.open(folder/'Walk.png');w,h=im.size
  assert w%m['n']==0 and h%8==0
  fw,fh=w//m['n'],h//8;m['ax']+=(fw-m['w'])/2;m['ay']+=fh-m['h'];m['w']=fw;m['h']=fh
  b,layout=convert(d,m,False,Path(td),asset_folder='cosmetics/skins');sh=(folder/'s/Walk.png').exists()
  if sh:
   assert Image.open(folder/'s/Walk.png').size==(w,h)
   convert(d,m,True,Path(td),layout,asset_folder='cosmetics/skins')
  b=list(b);b[5]=max(30,round(sum(m.get('d',[6]))/len(m.get('d',[6]))*1000/60));rows[d]=(*b,int(sh));v['nativeMeta']=m
 for i,f in enumerate(c['frames']):
  im=Image.open(r/'assets/cosmetics/frames'/f'{i}.png');n=min(8,getattr(im,'n_frames',1));w,h=im.size;assert (w,h)==(96,96)
  atlas=Image.new('RGBA',(pot(w*n),pot(h)));duration=0
  for k in range(n):im.seek(k*im.n_frames//n);atlas.paste(im.convert('RGBA'),(k*w,0));duration+=im.info.get('duration',100)
  dest=Path(td)/f'frame{i}.png';atlas.save(dest);subprocess.run(['tex3ds','-f','rgba5551','-o',str(r/'romfs/gfx'/f'frame{i}.t3x'),str(dest)],check=True,capture_output=True)
  frames.append({'n':n,'tw':atlas.width,'th':atlas.height,'ms':max(30,round(duration/n))})
s=['// Generated sprite metadata: base, forms, powers and cosmetic skins.','#pragma once',f'#define POKE_MAX {len(rows)}','struct PokeSpr { short w,h,n,tw,th,ms,ax,ay,sh; };','static const PokeSpr POKE_SPR[POKE_MAX]={'];s+=['  {'+','.join(map(str,x))+'},'for x in rows];p.write_text('\n'.join(s+['};','']))
(r/'tools/cosmetic_sprites.json').write_text(json.dumps(variants,ensure_ascii=False,indent=2)+'\n');(r/'tools/cosmetic_frames.json').write_text(json.dumps(frames,indent=2)+'\n');print('Built',len(variants),'skin variants and',len(frames),'frames')
