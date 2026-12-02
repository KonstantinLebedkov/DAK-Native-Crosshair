"""Translate the complete original event into native IR and VM resume schema."""
from pathlib import Path
import json,sys
sys.dont_write_bytecode=True
W=Path(__file__).resolve().parent;M=W.parents[1];S=M/'Source/Release-2.2.0';N=M/'Notes/Release-2.2.0'
sys.path.insert(0,str(S/'Tools'))
from event_pex_reader import read
p=read(S/'Original/DAK_AddonsCollectionQuestScript.pex');f=next(f for f in p['functions'] if f['name']=='OnCrosshairRefChange')
symbols=[]
for role,variables in [('Parameter',f['params']),('Local',f['locals']),('Field',[(n,t) for n,t,flags,v in p['objects'][0]['variables']]),('Self',[('self','DAK_AddonsCollectionQuestScript')])]:
 for name,ty in variables:symbols.append(dict(name=name,type=ty,role=role))
ids={s['name'].lower():i for i,s in enumerate(symbols)}
assert len(ids)==len(symbols)
lines=['#pragma once','#include <array>','#include <cstdint>','namespace dak {','enum class Role { Parameter,Local,Field,Self };','struct Symbol { const char*name;const char*type;Role role; };','enum class Kind { None,Symbol,Name,String,Int,Float,Bool };','struct Operand {Kind kind{};int index{};const char*text{};float real{};};','struct Instruction {int opcode;int count;std::array<Operand,12> args;};',f'inline constexpr std::array<Symbol,{len(symbols)}> symbols{{{{']
for s in symbols:lines.append('{'+json.dumps(s['name'])+','+json.dumps(s['type'])+',Role::'+s['role']+'},')
lines+=['}};',f'inline constexpr std::array<Instruction,{len(f["ops"])}> program{{{{']
def operand(arg):
 tag,v=arg
 if tag==0:return '{Kind::None}'
 if tag==1:
  return '{Kind::Symbol,'+str(ids[v.lower()])+','+json.dumps(v)+'}' if v.lower() in ids else '{Kind::Name,0,'+json.dumps(v)+'}'
 if tag==2:return '{Kind::String,0,'+json.dumps(v)+'}'
 if tag==3:return '{Kind::Int,'+str(v)+'}'
 if tag==4:return '{Kind::Float,0,nullptr,'+str(float(v))+'f}'
 if tag==5:return '{Kind::Bool,'+str(int(v))+'}'
 raise AssertionError(arg)
for op,args in f['ops']:
 assert len(args)<=12
 lines.append('{'+str(op)+','+str(len(args))+',{{'+','.join(operand(a) for a in args)+'}}},')
resumeIndices=[ids[n.lower()] for n,t in f['locals'] if t.lower()!='none']
lines+=['}};','inline constexpr int referenceParameter=0;','inline constexpr std::array<int,'+str(len(resumeIndices))+'> resumeLocalIndices{{'+','.join(map(str,resumeIndices))+'}};','}']
(W/'Native/Program.h').write_text('\n'.join(lines)+'\n')
schema=dict(symbols=symbols,operations=f['ops'],parameters=f['params'],locals=f['locals'],resumeLocals=[(n,t) for n,t in f['locals'] if t.lower()!='none'])
(N/'program-schema.json').write_text(json.dumps(schema,indent=2))
print('Generated original',len(f['ops']),'instruction native program;',len(symbols),'typed symbols')
