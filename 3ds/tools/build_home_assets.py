#!/usr/bin/env python3
"""Build the HOME Menu icon and banner from the checked-in full-size artwork."""
from pathlib import Path
from PIL import Image
import os,subprocess,tempfile,wave
r=Path(__file__).resolve().parents[1];a=r/'assets/cia'
for src,dest,size in [('home-icon-source.png','icon.png',(48,48)),('home-banner-source.png','banner.png',(256,128))]:
 im=Image.open(a/src).convert('RGB');im.resize(size,Image.Resampling.LANCZOS).save(a/dest)
with tempfile.TemporaryDirectory()as d:
 sound=Path(d)/'silence.wav'
 with wave.open(str(sound),'wb')as w:w.setparams((1,2,22050,0,'NONE','not compressed'));w.writeframes(bytes(22050*2))
 subprocess.run([os.environ.get('BANNERTOOL','bannertool'),'makebanner','-i',str(a/'banner.png'),'-a',str(sound),'-o',str(a/'banner.bnr')],check=True)
print('HOME icon 48x48 and banner 256x128 built')
