#!/usr/bin/env python3
import json
from pathlib import Path
r=Path(__file__).resolve().parents[1];rows=json.loads((r/'tools/progress_rewards.json').read_text());q=lambda x:json.dumps(x,ensure_ascii=False)
s=['// Generated from the official public achievement and mastery definitions.','#pragma once',f'#define NPROGREWARD {len(rows)}','struct ProgressReward {const char *id,*name,*title,*stat;unsigned goal;};','static const ProgressReward PROGRESS_REWARDS[NPROGREWARD]={']
for x in rows:
 key=x.get('stat',x.get('field',''))
 if not key:
  key='owned'if x['id'].startswith('own')else'shiny'if x['id'].startswith('shiny')else'legends'if x['id'].startswith('leg')else'bestMinutes'if x['id'].startswith('time')else'seen'if x['id'].startswith('seen')else'beaten'if x['id'].startswith('beat')else'unknown'
 s.append('{'+','.join([q(x['id']),q(x['name']),q(x.get('title','')),q(key),str(x['goal'])])+'},')
s+=['};',''];(r/'include/progress_rewards.h').write_text('\n'.join(s))
