#!/usr/bin/env python3
import struct,zlib,subprocess,tempfile
from pathlib import Path
r=Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory()as d:
 p=Path(d);(p/'sdmc:/3ds').mkdir(parents=True)
 def chunk(t,v):return struct.pack('>I',len(v))+t+v+struct.pack('>I',zlib.crc32(t+v))
 png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',1,1,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(bytes([0,1,2,3,255])))+chunk(b'IEND',b'')
 (p/'pixel.png').write_bytes(png);source=(r/'source/profile_photo.cpp').read_text().replace('#include "game.h"','#include "photo_platform.h"');(p/'photo.cpp').write_text(source)
 subprocess.run(['clang++','-std=c++17','-fsanitize=address,undefined','-I'+str(r/'source'),'-I'+str(r/'tests'),str(p/'photo.cpp'),str(r/'tests/profile_photo_test.cpp'),'-o',str(p/'test')],check=True)
 subprocess.run([str(p/'test'),str(p/'pixel.png')],cwd=p,check=True)
print('Profile PNG, texture conversion, cache/offline, malformed input: passed')
