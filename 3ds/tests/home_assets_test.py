#!/usr/bin/env python3
"""Check the built HOME metadata against the shipped 48px artwork."""
from pathlib import Path
import struct
from PIL import Image
r=Path(__file__).resolve().parents[1]
s=(r/'pokesurvivor3ds.smdh').read_bytes();assert s[:4]==b'SMDH' and len(s)==0x36c0
for lang in range(16):
 block=8+lang*0x200
 assert s[block:block+0x80].decode('utf-16le').split('\0')[0]=='PokéSurvivor 3DS'
 assert s[block+0x180:block+0x200].decode('utf-16le').split('\0')[0]=='Dan Franza'
im=Image.open(r/'assets/cia/icon.png').convert('RGB');assert im.size==(48,48)
def morton(x,y):return sum(((x>>b)&1)<<(2*b)|((y>>b)&1)<<(2*b+1)for b in range(3))
for y in range(48):
 for x in range(48):
  off=0x24c0+2*((y//8*6+x//8)*64+morton(x%8,y%8));v=struct.unpack_from('<H',s,off)[0];red,green,blue=im.getpixel((x,y));expected=(red>>3)<<11|(green>>2)<<5|(blue>>3)
  assert v==expected,(x,y,hex(v),hex(expected))
b=(r/'assets/cia/banner.bnr').read_bytes();assert b[:4]==b'CBMD' and len(b)>10000
assert Image.open(r/'assets/cia/banner.png').size==(256,128)
print('HOME titles, author and all 2304 icon pixels validated; banner container valid')
