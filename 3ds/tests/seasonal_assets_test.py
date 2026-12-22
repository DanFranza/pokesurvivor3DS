import json,re,struct
from pathlib import Path
r=Path(__file__).resolve().parents[1]
meta=[tuple(map(int,re.findall(r'-?\d+',x)))for x in (r/'include/spritemeta.h').read_text().splitlines()if re.fullmatch(r'  \{-?\d+(?:,-?\d+){8}\},',x)]
rows=json.loads((r/'tools/seasonal_sprites.json').read_text())
assert len({x['sprite']for x in rows})==len(rows)
for row in rows:
 d=row['sprite'];m=row['meta']['a']['Walk'];assert meta[d][0]>0
 for shiny in [False,True] if row['meta'].get('sh') else [False]:
  p=r/'assets/forms'/str(d)/('s/Walk.png'if shiny else 'Walk.png');b=p.read_bytes();assert b[:8]==b'\x89PNG\r\n\x1a\n';w,h=struct.unpack('>II',b[16:24]);assert (w,h)==(m['w']*m['n'],m['h']*m['r']),(d,w,h,m)
 assert meta[d][-1]==row['meta'].get('sh',0)
# Every possible Pokémon prize can be represented, including guaranteed shinies.
dex=[int(x)for x in re.search(r'DEX_NUM\[DEX_N\] = \{([^}]+)',(r/'include/gamedata.h').read_text())[1].split(',')]
for d in [361,363,613,1031,225,459,996,478,215,873,471,131,1032,144,378,646,896,998,1002]:
 assert d in dex and meta[d][0]>0
 if d in [144,378,646,896,998,1002]:assert meta[d][-1]
print('Seasonal sprites and every reward-box Pokémon validated')

png=(r/"assets/ui/reward_boxes.png").read_bytes();assert png[:8]==b"\x89PNG\r\n\x1a\n" and struct.unpack(">II",png[16:24])==(256,64)
