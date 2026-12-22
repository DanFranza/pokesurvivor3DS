#!/usr/bin/env python3
import json
from pathlib import Path
r=Path(__file__).resolve().parents[1];a=json.loads((r/'tools/progress_species.json').read_text());s=['// Public species identifiers and official weekly eligibility.','#pragma once',f'static const unsigned short PROGRESS_SPECIES[{len(a)}][2]={{']
s += ['{%d,%d},'%(x['dex'],x['base']) for x in a];s+=['};','static const unsigned short WEEKLY_SPECIES[]={'+','.join(str(x['dex'])for x in sorted(a,key=lambda x:x['dex'])if x['weekly'])+'};',''];(r/'include/progress_species.h').write_text('\n'.join(s))
