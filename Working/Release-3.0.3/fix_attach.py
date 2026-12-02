"""Reproducible typed PEX transformation and compiler-oracle regression checks.
Run from the mod directory. No game or deployment writes.
"""
from pathlib import Path
import sys, copy, json, re
M=Path.cwd(); W=M/'Working/Release-3.0.3'; N=M/'Notes/Release-3.0.3'
sys.path.insert(0,str(M/'Source/Release-3.0.0/Tools'))
from event_pex_writer import Pex, ID
from event_pex_reader import read
from assemble_pas import assemble
name='DAK_AddonsCollectionQuestScript'
base=M/'Working/Release-3.0.2/Package'
dst=W/'Package'
old=Pex(base/'Scripts'/f'{name}.pex'); new=copy.deepcopy(old)
def functions(p):
 return {n:f for o in p.objects for st,fs in o['states'] for n,f in fs}
def attach(ins):
 op,a=ins
 return op==25 and a[0][1].lower()=='daknativecrosshair' and a[1][1].lower()=='attachnative'
changed={}; jumps=0
for n,f in functions(new).items():
 sites=[i for i,v in enumerate(f['ops']) if attach(v)]
 if not sites:continue
 assert len(sites)==1 and n in ['DAKN_VMOriginal1_OnInit','DAKN_VMOriginal1_OnPlayerLoadGame','DAKN_VMResume1_OnInit','DAKN_VMResume1_OnPlayerLoadGame'],n
 prev=copy.deepcopy(f['ops']); temp='::DAKN_AttachReceiver'
 assert temp.lower() not in [x.lower() for x,t in f['locals']]
 f['locals'].append((temp,'ReferenceAlias'))
 mapping={i:i+sum(s<i for s in sites) for i in range(len(prev)+1)}
 result=[]; line_map=[]
 for i,(op,args) in enumerate(prev):
  args=list(args)
  if i in sites:
   assert args[3]==ID('self'),args
   result.append((14,[ID(temp),ID('self')]));line_map.append(i)
   args[3]=ID(temp)
  if op in [20,21,22]:
   slot=0 if op==20 else 1; target=i+args[slot][1]
   assert 0<=target<=len(prev)
   args[slot]=(3,mapping[target]-len(result));jumps+=1
  result.append((op,args));line_map.append(i)
 f['ops']=result
 # Verify every old instruction and every CFG edge independently after mapping.
 for i,(op,a) in enumerate(prev):
  actual=mapping[i]+(1 if i in sites else 0)
  no,na=result[actual];assert no==op
  if op in [20,21,22]:
   k=0 if op==20 else 1
   assert actual+na[k][1]==mapping[i+a[k][1]]
   assert na[:k]+na[k+1:]==a[:k]+a[k+1:]
  elif i in sites:assert na[:3]==a[:3] and na[4:]==a[4:]
  else:assert na==a
 for d in new.debug:
  if d[2]==n and d[4]:
   assert len(d[4])==len(prev)
   d[4]=[d[4][i] for i in line_map]
 changed[n]={'oldInstructions':len(prev),'newInstructions':len(result),'callPC':sites[0],'allEdgesPreserved':True}
assert len(changed)==4
out=dst/'Scripts'/f'{name}.pex';out.write_bytes(new.write()); read(out)
roundtrip=Pex(out);assert roundtrip.write()==out.read_bytes()
for n,f in functions(old).items():
 if n not in changed:assert f==functions(roundtrip)[n],n
assert old.objects[0]['props']==new.objects[0]['props']
src=base/'Scripts/Source'/f'{name}.psc'
text=src.read_text(encoding='utf-8-sig')
text,count=re.subn(r'(?:self\.)?DAKNativeCrosshair\.AttachNative\(self\)', 'DAKNativeCrosshair.AttachNative(self as ReferenceAlias)',text,flags=re.I)
assert count==4,count
(dst/'Scripts/Source'/f'{name}.psc').write_text(text,encoding='utf-8')
# Official compiler output is independently assembled and parsed, never the shipped script.
assemble(W/'Oracle'/f'{name}.pas',W/'Oracle'/f'{name}.pex')
oracle=functions(Pex(W/'Oracle'/f'{name}.pex'))
checks=[]
for n in changed:
 for origin,f in [('compiler',oracle[n]),('package',functions(roundtrip)[n])]:
  locals_={k.lower():t.lower() for k,t in f['locals']}
  sites=[i for i,v in enumerate(f['ops']) if attach(v)];assert len(sites)==1
  i=sites[0];arg=f['ops'][i][1][3];assert arg[0]==1
  assert locals_[arg[1].lower()]=='referencealias'
  assert f['ops'][i-1]==(14,[arg,ID('self')])
 # Negative control: the old uncast self has the derived script type and fails
 # the same formal-variable type requirement reported by the live VM.
 oldarg=next(v[1][3] for v in functions(old)[n]['ops'] if attach(v))
 assert oldarg==ID('self') and name.lower()!='referencealias'
 checks.append({'function':n,'compilerAndPackageTypedCastAgree':True,'oldUntypedSelfNegativeControl':True})
for rel in ['fomod/info.xml','vortex_override_instructions.json']:
 p=dst/rel;p.write_text(p.read_text(encoding='utf-8').replace('3.0.2','3.0.3'),encoding='utf-8')
report={'changedFunctions':changed,'verifiedRelativeJumps':jumps,'typedCallChecks':checks,'sourceCalls':count,'independentParseAndRoundtrip':True,'unmodifiedFunctionsEqual':True,'gameTested':False,'compilerOracleScope':'minimal derived script, exact four function signatures and explicit casts; not full gameplay script compilation'}
(N/'attach-validation.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print(json.dumps(report,indent=2))
