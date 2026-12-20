import json,re,struct
from pathlib import Path
r=Path(__file__).resolve().parents[1]
powers=json.loads((r/'tools/current_powers.json').read_text())
rows=[tuple(map(int,re.findall(r'-?\d+',x)))for x in (r/'include/spritemeta.h').read_text().splitlines()if re.fullmatch(r'  \{-?\d+(?:,-?\d+){8}\},',x)]
assert len(powers['sprites'])==32
for p in powers['sprites']:
 d=p['sprite'];assert p['source']==150000+p['species'] and rows[d][0]>0
 for shiny in [False,True]if rows[d][-1]else[False]:
  b=(r/'assets/forms'/str(d)/('s/Walk.png'if shiny else'Walk.png')).read_bytes();assert b[:8]==b'\x89PNG\r\n\x1a\n';w,h=struct.unpack('>II',b[16:24]);assert 0<w<=4096 and 0<h<=4096
  assert (r/'romfs/gfx'/('p%04d%s.t3x'%(d,'s'if shiny else''))).is_file()
print('32 Gigamax assets validated')
