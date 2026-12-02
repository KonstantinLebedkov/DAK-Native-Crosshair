"""Original public API plus exact-PC VM continuation and native ingress contract."""
from pathlib import Path
import copy,json,re,subprocess,sys,shutil,difflib
sys.dont_write_bytecode=True
W=Path(__file__).resolve().parent;M=W.parents[1];S=M/'Source/Release-2.2.0';N=M/'Notes/Release-2.2.0'
sys.path.insert(0,str(S/'Tools'))
from event_pex_writer import Pex
from assemble_extended import assemble
for p in [W/'CompilerInput',W/'Compiled',W/'Package/Scripts/Source',N]:p.mkdir(parents=True,exist_ok=True)
# Use the same immutable minimal compiler headers as the validated prior build.
old=M/'Working/Release-1.0.0/CompilerInput'
headers=S/'Headers/CompilerInput'
if not headers.exists():
 headers.mkdir(parents=True)
 for p in old.glob('*.psc'):
  if p.stem not in ['DAKNativeCrosshair','DAK_AddonsCollectionQuestScript','DAKN_OpcodeOracle']:shutil.copyfile(p,headers/p.name)
for p in headers.glob('*.psc'):shutil.copyfile(p,W/'CompilerInput'/p.name)
helper='''Scriptname DAKNativeCrosshair Hidden
; Normal engine scheduling: gameplay callbacks are NOT callable from tasklets.
Bool Function SetHarvestIfDifferent(GlobalVariable target, Float expected) Global Native
; Legacy 1.0.0 saved continuations retain their original gameplay body.
Function Invalidate(ReferenceAlias receiver) Global Native
Function Claim(String ticket, ReferenceAlias receiver) Global Native
Function Complete(String ticket, ReferenceAlias receiver, Bool lastRefIsNone) Global Native
'''
(W/'CompilerInput/DAKNativeCrosshair.psc').write_text(helper)
source=(S/'Original/DAK_AddonsCollectionQuestScript.psc').read_text(encoding='utf-8-sig')
start=source.index('Event OnCrosshairRefChange(');end=source.index('EndEvent',start)+len('EndEvent')
handler=source[start:end]

extra='''
Function DAKN_UpdateHarvest(Float expected)
    If SKSE.GetPluginVersion("DAKNativeCrosshair") >= 0
        If DAKNativeCrosshair.SetHarvestIfDifferent(DAK_ReadyToHarvest, expected)
            Return
        EndIf
    EndIf
    If DAK_ReadyToHarvest.GetValue() != expected
        DAK_ReadyToHarvest.SetValue(expected)
    EndIf
EndFunction
; Compatibility entry points for serialized 1.0.0 call frames, not admission.
Function DAKN_Invalidate()
EndFunction
Function DAKN_Claim(String ticket)
EndFunction
Function DAKN_Complete(String ticket)
EndFunction
'''
originalBody=source[source.index('\n',start)+1:end-len('EndEvent')]
extra+='\nFunction DAKN_Deliver(ObjectReference ref, String DAKNTicket)\n'+originalBody+'\nEndFunction\n'
from render_resume import render
baseline=Pex(S/'Original/DAK_AddonsCollectionQuestScript.pex')
originalHandler=next(f for st,fs in baseline.objects[0]['states'] for name,f in fs if name=='OnCrosshairRefChange')
resumeSource,resumeLines=render(originalHandler)
extra+='\nBool Property DAKN_NativeIngressContract2 = True AutoReadOnly Hidden\n\n'+resumeSource
minimal='''Scriptname DAK_AddonsCollectionQuestScript extends ReferenceAlias
ObjectReference LastRef = None
Form Property LastSeed Auto
ObjectReference Property LastSeedRef Auto
Activator Property BYOHPlanterSoil Auto
GlobalVariable Property DAK_ReadyToHarvest Auto
GlobalVariable Property DAK_PlanterShowMessages Auto
GlobalVariable Property DAK_NoSeeds Auto
Message Property DAK_NoMoreSeeds Auto
Message Property DAK_LastSeedInfo Auto
'''+handler+'\n'+extra
(W/'CompilerInput/DAK_AddonsCollectionQuestScript.psc').write_text(minimal,encoding='utf8')
(W/'CompilerInput/DAKN_OpcodeOracle.psc').write_text('''Scriptname DAKN_OpcodeOracle Hidden
Int Function Subtract(Int a, Int b) Global
    Return a - b
EndFunction
Float Function AddFloat(Float a, Float b) Global
    Return a + b
EndFunction
''')
logs=[]
for name in ['DAKNativeCrosshair','DAK_AddonsCollectionQuestScript','DAKN_OpcodeOracle']:
 args=[str(S/'Compiler/PapyrusCompiler.exe'),str(W/'CompilerInput'/(name+'.psc')),'-i='+str(W/'CompilerInput'),'-o='+str(W/'Compiled'),'-f='+str(S/'Headers/TESV_Papyrus_Flags.flg'),'-asmonly']
 p=subprocess.run(args,capture_output=True,text=True);logs.append(dict(script=name,returncode=p.returncode,stdout=p.stdout,stderr=p.stderr));assert p.returncode==0,(p.stdout,p.stderr)
 assemble(W/'Compiled'/(name+'.pas'),W/'Compiled'/(name+'.pex'))
original=Pex(S/'Original/DAK_AddonsCollectionQuestScript.pex');oracle=Pex(W/'Compiled/DAK_AddonsCollectionQuestScript.pex')
before=copy.deepcopy(original.objects[0]);new={name:f for st,fs in oracle.objects[0]['states'] for name,f in fs}
for flag in oracle.flags:
 matches=[f for f in original.flags if f[0].lower()==flag[0].lower()]
 if matches:assert matches[0][1]==flag[1]
 else:original.flags.append(flag)
# Keep the public original handler unmodified, even for unknown/fallback ingress.
resume=copy.deepcopy(originalHandler)
parameterSources=[(n,t) for n,t in resume['locals'] if t.lower()!='none']
alphaRename={n:'DAKN_L'+str(i) for i,(n,t) in enumerate(parameterSources)}
resume['params']=[('ref','ObjectReference'),('DAKN_ResumePC','Int')]+[(alphaRename[n],t) for n,t in parameterSources]
resume['locals']=[(n,t) for n,t in resume['locals'] if t.lower()=='none']+[('::DAKN_ResumeMatches','Bool')]
prefix=[]
for pc in range(len(originalHandler['ops'])):
 prefix.extend([(15,[(1,'::DAKN_ResumeMatches'),(1,'DAKN_ResumePC'),(3,pc)]),(21,[(1,'::DAKN_ResumeMatches'),(3,0)])])
prefix.append((26,[(0,None)]))
for pc in range(len(originalHandler['ops'])):
 j=2*pc+1;prefix[j][1][1]=(3,len(prefix)+pc-j)
region=copy.deepcopy(originalHandler['ops'])
for op,args in region:
 for i,(tag,value) in enumerate(args):
  if tag==1 and value in alphaRename:args[i]=(tag,alphaRename[value])
resume['ops']=prefix+region+[(26,[(0,None)])]
new['DAKN_Resume']=resume
for prop in oracle.objects[0]['props']:
 if prop[0]=='DAKN_NativeIngressContract2':original.objects[0]['props'].append(copy.deepcopy(prop))
for var in oracle.objects[0]['vars']:
 if var[0].lower().startswith('::dakn_'):original.objects[0]['vars'].append(copy.deepcopy(var))
original.objects[0]['states'][0][1].extend((name,f) for name,f in new.items() if name.startswith('DAKN_'))
assert before['vars']==original.objects[0]['vars'][:len(before['vars'])] and before['props']==original.objects[0]['props'][:len(before['props'])]
original.debug=original.debug+[copy.deepcopy(d) for d in oracle.debug if d[2].startswith('DAKN_')]
original.timestamp=b'\0'*8
if original.hasdebug:original.debugstamp=b'\0'*8
full=source[:start]+handler+source[end:]+'\n'+extra
mapping={}
for a,b,size in difflib.SequenceMatcher(None,source.splitlines(),full.splitlines(),autojunk=False).get_matching_blocks():
 for i in range(size):mapping[a+i+1]=b+i+1
for obj,st,name,kind,lines in original.debug:
 if name=='DAKN_Resume':
  shift=full[:full.index(resumeSource)].count('\n')
  lines[:]=[shift+1]*len(prefix)+[shift+line for line in resumeLines]+[shift+len(resumeSource.splitlines())]
 elif name=='DAKN_NativeIngressContract2':
  lines[:]=[full[:full.index('Bool Property DAKN_NativeIngressContract2')].count('\n')+1]*len(lines)
 elif name.startswith('DAKN_'):
  needle='Function '+name+'('
  shift=full[:full.index(needle)].count('\n')-minimal[:minimal.index(needle)].count('\n')
  lines[:]=[line+shift if line else 0 for line in lines]
 else:lines[:]=[mapping.get(line,line) for line in lines]
assert all(0<=line<=len(full.splitlines()) for d in original.debug for line in d[4])
(W/'Package/Scripts/DAK_AddonsCollectionQuestScript.pex').write_bytes(original.write())
native=Pex(W/'Compiled/DAKNativeCrosshair.pex');native.timestamp=b'\0'*8
native.header[1:]=['Skyrim Translation project','DAK source build']
if native.hasdebug:native.debugstamp=b'\0'*8
(W/'Package/Scripts/DAKNativeCrosshair.pex').write_bytes(native.write())
(W/'Package/Scripts/Source/DAK_AddonsCollectionQuestScript.psc').write_text(full,encoding='utf8')
(W/'Package/Scripts/Source/DAKNativeCrosshair.psc').write_text(helper)
(N/'compiler.json').write_text(json.dumps(logs,indent=2))
(N/'resume-schema.json').write_text(json.dumps(dict(prefixInstructions=len(prefix),originalInstructions=len(originalHandler['ops']),params=resume['params'],locals=resume['locals'],parameterSources=parameterSources,alphaRename=alphaRename,originalPublicHandlerUnchanged=True),indent=2))
print('PASS official compiler; original public handler retained; exact-PC original-opcode continuation emitted')
