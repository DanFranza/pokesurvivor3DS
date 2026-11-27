#!/usr/bin/env python3
"""Retrieve/reassemble the compiled test CIA; no compilation, Git push or release."""
from pathlib import Path
from urllib.request import urlopen
import hashlib
import io
import tarfile

NAME = 'pokesurvivor3ds-compte-web-v0.1.1'
EXPECTED = 'eb696be060b505cb27bb7e0d4220dda80628f8dd384467621a5ee176edbbfca9'
folder = Path(__file__).resolve().parents[1] / 'distribution'
chunks = []
for i in range(1, 5):
    part = NAME + '.tar.xz.part' + str(i).zfill(2)
    local = folder / part
    if local.is_file():
        chunks.append(local.read_bytes())
    else:
        url = 'https://raw.githubusercontent.com/DanFranza/pokesurvivor3DS/3ds-test/3ds/distribution/' + part
        with urlopen(url, timeout=60) as response:
            chunks.append(response.read(11000001))
with tarfile.open(fileobj=io.BytesIO(b''.join(chunks)), mode='r:xz') as archive:
    member = archive.getmember(NAME + '.cia')
    if not member.isfile() or member.size != 60548032:
        raise SystemExit('Unexpected CIA archive content')
    content = archive.extractfile(member).read()
if hashlib.sha256(content).hexdigest() != EXPECTED:
    raise SystemExit('CIA checksum mismatch; no output written')
target = Path.cwd() / (NAME + '.cia')
if target.exists() and hashlib.sha256(target.read_bytes()).hexdigest() != EXPECTED:
    raise SystemExit('Existing different CIA would be overwritten: ' + str(target))
pending = target.with_suffix('.cia.tmp')
pending.write_bytes(content)
pending.replace(target)
print('CIA ready for FBI: ' + str(target))
