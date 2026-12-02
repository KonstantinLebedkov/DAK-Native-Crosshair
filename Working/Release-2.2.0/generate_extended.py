from pathlib import Path
import json,sys
sys.dont_write_bytecode=True
W=Path(__file__).resolve().parent;M=W.parents[1];S=M/'Source/Release-2.2.0';N=M/'Notes/Release-2.2.0';N.mkdir(exist_ok=True)
sys.path.insert(0,str(S/'Tools'));from event_pex_reader import read
p=read(S/'Original/DAK_AddonsCollectionQuestScript.pex')
names=['OnMenuOpen','OnMenuClose','OnInit','OnPlayerLoadGame','SetAllPerksState','SetPerkState','GetAllPlantsFromPlanters'];programs=[]
for kind,name in enumerate(names):
 f=next(f for f in p['functions'] if f['name']==name);symbols=[]
 for role,rows in [('Parameter',f['params']),('Local',f['locals']),('Field',[(n,t) for n,t,flags,v in p['objects'][0]['variables']]),('Self',[('self',p['objects'][0]['name'])])]:
  for n,t in rows:symbols.append(dict(name=n,type=t,role=role))
 ids={s['name'].lower():i for i,s in enumerate(symbols)}
 slots=[i for i,s in enumerate(symbols) if s['role'] in ['Parameter','Local'] and s['type'].lower()!='none']
 programs.append(dict(kind=kind,name=name,function=f,symbols=symbols,slots=slots,paramCount=len(f['params'])))
h=['#pragma once','#include "Program.h"','#include <span>','namespace dak::extended {','struct Definition {const char*name;const char*result;std::span<const Symbol> symbols;std::span<const Instruction> code;std::span<const int> slots;int parameters;};']
for p in programs:
 k=p['kind'];ids={s['name'].lower():i for i,s in enumerate(p['symbols'])}
 h.append('inline constexpr Symbol symbols'+str(k)+'[]={')
 for s in p['symbols']:h.append('{'+json.dumps(s['name'])+','+json.dumps(s['type'])+',Role::'+s['role']+'},')
 h.append('};');h.append('inline constexpr Instruction code'+str(k)+'[]={')
 def arg(a,op,j):
  tag,v=a
  if tag==0:return '{Kind::None}'
  if tag==1 and ((op in [23,28,29] and j==0) or (op==25 and j<2)):return '{Kind::Name,0,'+json.dumps(v)+'}'
  if tag==1:return '{Kind::'+('Symbol,'+str(ids[v.lower()]) if v.lower() in ids else 'Name,0')+','+json.dumps(v)+'}'
  if tag==2:return '{Kind::String,0,'+json.dumps(v)+'}'
  if tag==3:return '{Kind::Int,'+str(v)+'}'
  if tag==4:return '{Kind::Float,0,nullptr,'+str(v)+'f}'
  if tag==5:return '{Kind::Bool,'+str(int(v))+'}'
 for op,args in p['function']['ops']:h.append('{'+str(op)+','+str(len(args))+',{{'+','.join(arg(a,op,j) for j,a in enumerate(args))+'}}},')
 h.append('};');h.append('inline constexpr std::array<int,'+str(len(p['slots']))+'> slots'+str(k)+'{{'+','.join(map(str,p['slots']))+'}};')
h.append('inline constexpr Definition definitions[]={')
for p in programs:
 k=str(p['kind']);h.append('{'+json.dumps(p['name'])+','+json.dumps(p['function']['type'])+',symbols'+k+',code'+k+',slots'+k+','+str(p['paramCount'])+'},')
h+=['};','inline constexpr int programCount=7;','}'];(W/'Native/ExtendedPrograms.h').write_text('\n'.join(h)+'\n');(N/'extended-schema.json').write_text(json.dumps(programs,indent=2));print('Generated7 original extended programs',sum(len(p['function']['ops']) for p in programs),'ops')
