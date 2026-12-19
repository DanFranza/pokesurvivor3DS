import json,re
from pathlib import Path
root=Path(__file__).resolve().parents[1]
forms=json.loads((root/'tools/current_forms.json').read_text())
rows=[tuple(map(int,re.findall(r'-?\d+',x))) for x in (root/'include/spritemeta.h').read_text().splitlines() if re.fullmatch(r'  \{-?\d+(?:,-?\d+){8}\},',x)]
assert len(forms)==331 and len({f['id']for f in forms})==331 and len({f['sprite']for f in forms})==331
for f in forms:
 d=f['sprite'];row=rows[d];assert row[0]>0 and row[1]>0 and row[2]>0 and row[5]>0
 assert row[3]<=1024 and row[4]<=1024
 assert (root/f'romfs/gfx/p{d:04d}.t3x').is_file(),f['slug']
 if row[-1]:assert (root/f'romfs/gfx/p{d:04d}s.t3x').is_file()
 assert d>=4000 and d<65536
assert max(f['sprite']-4000 for f in forms)+128<512 # coop command can carry every form
req=json.loads((root/'tools/prestige_requirements.json').read_text());assert len(req)==100 and all(len(r)==3 for r in req)
assert max(x['c']for r in req for x in r)<=65535
print('331 form sprites and 100 prestige stages validated')
