#!/usr/bin/env python3
"""Reproduce the exact console-validated CIA and assemble the rebuilt homebrew 3DSX."""
import hashlib, struct, sys, zipfile
from pathlib import Path

def H(x): return hashlib.sha256(x).digest()
def A(n,a): return (n+a-1)//a*a
def U(b,o): return struct.unpack_from('<I',b,o)[0]
def P(b,o,n): struct.pack_into('<I',b,o,n)
def decomp(b):
    top,extra=struct.unpack_from('<II',b,len(b)-8)
    assert 0<extra<10000000
    buf=bytearray(b)+bytearray(extra); src=len(b)-(top>>24); end=len(b)-(top&0xffffff); dst=len(buf)
    while src>end and dst>end:
        src-=1; f=buf[src]
        for _ in range(8):
            if src<=end or dst<=end: break
            if f&128:
                src-=2; seg=buf[src]|buf[src+1]<<8
                for _ in range((seg>>12)+3):
                    dst-=1; buf[dst]=buf[dst+(seg&0xfff)+3]
            else:
                src-=1; dst-=1; buf[dst]=buf[src]
            f<<=1
    assert src==dst==end
    return buf

DELTA=[
(94664,'1720a013','0020a013'),
(111812,'940adfed','a40adfed'),
(111856,'890adfed','990adfed'),
(112184,'600ab0ee','460a9fed'),
(112208,'78019fe534ceffeb74319fe5387a9fed026ad3ed117adfed877a46eee77afdee0020a0e16010a0e3903a17ee54019fe541ae01eb0120a0e3311a9fed310adfed310a9fed40119fe538019fe5','0020e0e32a0a9fed5d0adfed5d1a9fed361adfed3a2a9fed60019fe568119fe557ebffeb000050e30700000a74319fe50020a0e3d328c3e51b20a0e35021c3e50800a0e3d5c6ffeb0000a0e1'),
(112292,'f04fbde8','f08fbde8'),
(112376,'00006042','00004042'),
(112424,'00001643','00000843'),
(112456,'00004643','00003643'),
(112468,'7b14ae3e0000604300002043','8fc2f53e000046430000b442'),
(112596,'a0f12e00c4d531008ca5dcff','0000524300008c4328a0aaff'),
(1794784,'53544152543a2073616c697220c2b720566f6c756d656e202564252520284c2f52290000','436f6d70746520506f6bc3a95375727669766f72202d205445535420302e312e32000000')]
EXPECTED='c27333a4a887a86512cd6c7fd82b95bd6d04e169ce15a9d22ac5d92a74023b19'
def patch_cia(d):
    assert H(d).hex()=='eb696be060b505cb27bb7e0d4220dda80628f8dd384467621a5ee176edbbfca9'
    h,typ,ver,cert,tik,tmd,meta,cont=struct.unpack_from('<IHHIIIIQ',d)
    ti=A(A(h,64)+cert,64); tm=A(ti+tik,64); cn=A(tm+tmd,64); me=A(cn+cont,64)
    n=d[cn:cn+cont]; assert n[0x100:0x104]==b'NCCH'
    e,r,rs=(U(n,i)*512 for i in (0x1a0,0x1b0,0x1b4))
    fs={}
    for i in range(10):
        name=n[e+i*16:e+i*16+8].rstrip(b'\0')
        if not name: continue
        off,size=struct.unpack_from('<II',n,e+i*16+8)
        fs[name]=n[e+512+off:e+512+off+size]
    assert list(fs)==[b'.code',b'banner',b'icon']
    code=decomp(fs[b'.code'])
    for off,old,new in DELTA:
        old,new=bytes.fromhex(old),bytes.fromhex(new)
        assert len(old)==len(new) and code[off:off+len(old)]==old
        code[off:off+len(old)]=new
    fs[b'.code']=bytes(code)
    icon=bytearray(fs[b'icon'])
    for i in range(16):
        off=8+i*0x200
        if not any(icon[off:off+0x80]): continue
        for j,size,s in [(0,0x80,'PokeSurvivor 3DS TEST 0.1.2'),(0x80,0x100,'PokeSurvivor 3DS - Compte web TEST 0.1.2')]:
            icon[off+j:off+j+size]=s.encode('utf-16le').ljust(size,b'\0')
    fs[b'icon']=bytes(icon)
    exhead=bytearray(n[:e]);exhead[0x20d]&=~1
    exefs=bytearray(512)
    for i,(name,f) in enumerate(fs.items()):
        off=len(exefs)-512; exefs[i*16:i*16+8]=name.ljust(8,b'\0')
        struct.pack_into('<II',exefs,i*16+8,off,len(f))
        exefs[0x1e0-i*32:0x200-i*32]=H(f)
        exefs+=f;exefs+=bytes(A(len(exefs),512)-len(exefs))
    newr=A(e+len(exefs),4096); newcont=newr+rs
    P(exhead,0x104,newcont//512);P(exhead,0x1a4,len(exefs)//512);P(exhead,0x1b0,newr//512)
    exhead[0x160:0x180]=H(exhead[0x200:0x600]);exhead[0x1c0:0x1e0]=H(exefs[:512])
    newn=bytes(exhead)+bytes(exefs)+bytes(newr-e-len(exefs))+n[r:r+rs]
    pre=bytearray(d[:cn]);struct.pack_into('<Q',pre,24,newcont)
    body=tm+0x140;rec=body+0x9c4
    struct.pack_into('>H',pre,body+0x9c,3074);struct.pack_into('>H',pre,ti+0x140+0xa6,3074)
    struct.pack_into('>Q',pre,rec+8,newcont);pre[rec+16:rec+48]=H(newn)
    pre[body+0xc8:body+0xe8]=H(pre[rec:rec+48]);pre[body+0xa4:body+0xc4]=H(pre[body+0xc4:rec])
    metadata=bytearray(d[me:]); metadata[0x400:0x400+0x36c0]=fs[b'icon']
    out=bytes(pre)+newn+bytes(A(cn+newcont,64)-cn-newcont)+bytes(metadata)
    assert H(out).hex()==EXPECTED, H(out).hex()
    return out

def romfs_offset(data):
    assert data[:4]==b'3DSX' and struct.unpack_from('<H',data,4)[0]>=44
    off=U(data,40)
    assert 44<=off<len(data)
    return off

root=Path(__file__).resolve().parents[2]
oldcia,old3dsx,new3dsx,outdir=map(Path,sys.argv[1:])
outdir.mkdir(parents=True,exist_ok=True)
cia=patch_cia(oldcia.read_bytes())
old=old3dsx.read_bytes(); new=new3dsx.read_bytes()
oldoff=romfs_offset(old); newoff=romfs_offset(new)
assert len(old)-oldoff>40000000
assert b'Compte Pok' in new[:newoff] and b'identitytoolkit.googleapis.com' in new[:newoff]
homebrew=new[:newoff]+old[oldoff:]
assert romfs_offset(homebrew)==newoff and homebrew[newoff:]==old[oldoff:]
for ext,data,archive in [('cia',cia,'pokesurvivor3ds-cia.zip'),('3dsx',homebrew,'pokesurvivor3ds.zip')]:
    name='pokesurvivor3ds.'+ext
    (outdir/name).write_bytes(data)
    with zipfile.ZipFile(outdir/archive,'w',zipfile.ZIP_DEFLATED) as z:
        z.writestr(name,data)
        for p in ('LICENSE','LICENSE-NONCOMMERCIAL.md','LICENSE-NONCOMMERCIAL.fr.md','CREDITS.md','3ds/MUSIC-LICENSE.md','3ds/third_party/mbedtls/LICENSE','3ds/distribution/NOTICE.fr.txt'):
            z.write(root/p,'mbedTLS-LICENSE' if 'mbedtls' in p else Path(p).name)
    print(name,len(data),H(data).hex())
