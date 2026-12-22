#!/usr/bin/env python3
import json,subprocess,tempfile
from pathlib import Path
from PIL import Image
r=Path(__file__).resolve().parents[1]
rows=json.loads(subprocess.check_output(['node',str(r/'tools/render_reward_boxes.cjs')]))
atlas=Image.new('RGBA',(256,64))
for i,row in enumerate(rows):
 assert (row['width'],row['height'])==(38,44)
 im=Image.frombytes('RGBA',(38,44),bytes(row['pixels']));atlas.paste(im,(i*48,0))
(r/'assets/ui').mkdir(exist_ok=True);atlas.save(r/'assets/ui/reward_boxes.png')
subprocess.run(['tex3ds','-f','rgba5551','-o',str(r/'romfs/gfx/reward_boxes.t3x'),str(r/'assets/ui/reward_boxes.png')],check=True)
print('Five official box illustrations rendered; texture 256x64')
