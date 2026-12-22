#!/usr/bin/env python3
import json
from pathlib import Path
r=Path(__file__).resolve().parents[1];c=json.loads((r/'tools/cosmetics.json').read_text());v=json.loads((r/'tools/cosmetic_sprites.json').read_text());f=json.loads((r/'tools/cosmetic_frames.json').read_text());rot=json.loads((r/'tools/cosmetic_rotation.json').read_text());forms=json.loads((r/'tools/current_forms.json').read_text());megas=json.loads((r/'tools/modern_megas.json').read_text())['megas'];fw=json.loads((r/'tools/current_web.json').read_text())['formWeb'];native={int(val):int(key)for key,val in fw.items()};sprite={x['id']:x['sprite']for x in forms}
for m in megas:sprite[(100000 if m['slot']==0 else 300000)+m['base']]=m['sprite']
q=lambda s:json.dumps(s,ensure_ascii=False);ix={x['key']:i for i,x in enumerate(c['skins'])}
s=['// Generated from tools/cosmetics.json and vendored official assets.','#pragma once',f'#define NSKIN {len(c["skins"])}',f'#define NTRAIL {len(c["trails"])}',f'#define NFRAME {len(c["frames"])}','struct CosmeticSkin {const char *key,*name,*how;int price;short species,xm;unsigned char rarity;};','static const CosmeticSkin COS_SKINS[NSKIN]={']
for x in c['skins']:
 how=x.get('premio','Rotación semanal de Kecleon'if x['key']in c['rotation']or any(x['key']in w for w in c['xmas']['weeks'])else'Evento o recompensa')
 s.append('{'+','.join([q(x['key']),q(x['name']),q(how),str(x['cost']),str(native.get(x['dex'],x['dex'])),str(x.get('xm',0)),str(x.get('r',3))])+'},')
s+=['};','static const unsigned char COS_PACK[NSKIN]={'+','.join(str(ix[x['pack'][0]])for x in c['skins'])+'};','struct CosmeticVariant {short skin,match,sprite;};',f'static const CosmeticVariant COS_VARIANTS[{len(v)}]={{']
for x in v:s.append('{'+f'{x["skin"]},{sprite.get(x["source"],native.get(x["source"],x["source"]))},{x["sprite"]}'+'},')
s+=['};','struct CosmeticTrail {const char *key,*name,*shape;unsigned colors[5];int price;unsigned short candy;unsigned char rarity,flags;};','static const CosmeticTrail COS_TRAILS[NTRAIL]={']
for x in c['trails']:
 colors=[int(z[1:],16)for z in x['c']];colors=(colors*5)[:5];xm=c['xmas']['shop']['trails'].get(x['id'],[0])[0]
 s.append('{'+','.join([q(x['id']),q(x['name']),q(x['s']),'{'+','.join(hex(z)for z in colors)+'}',str(x['price']),str(xm),str(x['r']),str(int(bool(x.get('casino')))+2*int(bool(x.get('xm'))))])+'},')
s+=['};','struct CosmeticFrame {const char *key,*name,*how,*achievement;int price;unsigned short tw,th,ms,candy;unsigned char n,prestige;};','static const CosmeticFrame COS_FRAMES[NFRAME]={']
for i,x in enumerate(c['frames']):
 m=f[i];xm=c['xmas']['shop']['marcos'].get(x['id'],[0])[0]
 s.append('{'+','.join([q(x['id']),q(x['name']),q(x['how']),q(x.get('ach','')),str(x.get('price',0)),str(m['tw']),str(m['th']),str(m['ms']),str(xm),str(m['n']),str(x.get('pres',0))])+'},')
s+=['};',f'static const unsigned char COS_ROTATION[{len(rot)}][3]={{']
for row in rot:s.append('{'+','.join(str(ix[x])for x in row)+'},')
s+=['};','static const unsigned char COS_BOX_SKINS[]={'+','.join(str(i)for i,x in enumerate(c['skins'])if'caja'in x.get('premio','').lower())+'};','static const unsigned char COS_OLD_WINTER[]={'+','.join(str(ix[k])for k in ['gorro-piplup','navideno-glaceon','navideno-stantler','rodolfo-primarina','mrsclaus-lopunny','celestial-tropius','papanoel-snorlax'])+'};','static const unsigned char COS_OLD_HALLOWEEN[]={'+','.join(str(ix[k])for k in ['bruja-gengar','bruja-pikachu','bruja-umbreon'])+'};','static const char* COS_EXPR[20]={'+','.join(q(x[0])for x in c['expressions'])+'};','static const char* COS_EXPR_NAME[20]={'+','.join(q(x[1])for x in c['expressions'])+'};','static const unsigned COS_PHOTOS[1026][2]={{0,0},']
for p in c['photos']:s.append('{'+','.join(hex(sum(1<<next(i for i,e in enumerate(c['expressions'])if e[0]==name)for name in p[k]))for k in ['normal','shiny'])+'},')
s+=['};',''];(r/'include/cosmetics.h').write_text('\n'.join(s))
print('Cosmetics exported:',len(c['skins']),len(c['trails']),len(c['frames']))
