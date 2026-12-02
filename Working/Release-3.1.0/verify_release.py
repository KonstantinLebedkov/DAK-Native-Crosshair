from pathlib import Path
import sys,re,json,hashlib,xml.etree.ElementTree as E
sys.dont_write_bytecode=True
W=Path(__file__).resolve().parent;M=W.parents[1];P=W/'Package';S=M/'Source/Release-3.0.0'
sys.path.insert(0,str(S/'Tools'));from event_pex_writer import Pex
sys.path.insert(0,str(W/'Tools'));from inspect_plugin import records,ed
from quest_vmad import QuestVMAD
def clean(s):return re.sub(r'//[^\n]*|/\*.*?\*/','',s,flags=re.S)
for name in ['StrictEngine.h','StrictProgram.h','NativeScalar.h','NativeScheduler.h']:
 text=clean((W/'Native'/name).read_text(encoding='utf-8-sig'))
 for forbidden in ['MarshallAndDispatch','DispatchMethodCall','DispatchStaticCall','FindBoundObject','GetObjectHandlePolicy','GetTypeIDForScriptObject','GetVariableValue','.Pack(','.Unpack(','GetObject()','NativeCallFrame','priorEvent']:
  assert forbidden not in text,(name,forbidden)
game=(W/'Native/Game.cpp').read_text()
start=game.index('bool PumpNativeCross(){');end=game.index('std::unique_ptr',start)
assert 'strictBindings' not in game[start:end] and 'boundVM' not in game[start:end]
assert 'PumpStrict' not in game
assert not re.search(r'UpdatePump.*Install[^;]*PumpNativeCross',game)
assert 'OfferReceipt(*w->vm,w->subject,1,w->packet)' in game
assert 'CaptureCrossReceipt' not in game
q=Pex(P/'Scripts/DAK_AddonsCollectionQuestScript.pex')
functions=[(name,f) for o in q.objects for st,fs in o['states'] for name,f in fs]
removed={'oncrosshairrefchange','dakn_resume','dakn_resumereceipt1','dakn_deliver','dakn_updateharvest'}
assert not removed.intersection(name.lower() for name,f in functions)
attach=0;bridges=0
for name,f in functions:
 for pc,(op,args) in enumerate(f['ops']):
  if op==23:assert args[0][1].lower()!='registerforcrosshairref'
  if op==25 and args[1][1]=='AttachNative':attach+=1
  if op==25 and args[1][1]=='NativeLastRef':bridges+=1
  assert not any(t==1 and str(v).lower()=='lastref' for t,v in args),(name,pc,'legacy shared field used')
  if op in [20,21,22]:assert 0<=pc+args[0 if op==20 else 1][1]<=len(f['ops'])
assert attach==4 and bridges>0,(attach,bridges)
transport_calls=0
for name,f in functions:
 types={n.lower():t.lower() for n,t in f['locals']+f['params']}
 for pc,(op,args) in enumerate(f['ops']):
  if op==25 and args[0][1].lower()=='daknativecrosshair' and args[1][1].lower() in ['attachnative','begin1','continueframe1']:
   assert types.get(str(args[3][1]).lower())=='referencealias',(name,pc,args[1],args[3])
   transport_calls+=1
assert transport_calls==13,transport_calls

for path in (P/'Scripts').glob('*.pex'):assert Pex(path).write()==path.read_bytes()
binding=(W/'Native/StrictBindings.h').read_text()
providers=[]
for path in (S/'FreshProviders').rglob('*.pex'):
 provider=Pex(path).objects[0];assert provider['name'].lower() in binding.lower(),provider['name']
 wanted='PlanterContainer' if 'soil' in path.stem.lower() else 'plantedFloraRef'
 prop=next(p for p in provider['props'] if p[0].lower()==wanted.lower())
 assert prop[4]&4 and prop[1].lower()=='objectreference'
 providers.append({'class':provider['name'],'property':prop[0],'auto':True})
assert len(providers)==2
name='Dynamic Activation Key - Addons Collection.esp'
for path in (S/'CurrentWinning').rglob('*'):
 if path.is_file() and path.name!='provenance.json':
  assert path.read_bytes()==(P/path.relative_to(S/'CurrentWinning')).read_bytes()
for record in records(P/name):
 if record['type']=='QUST':
  for tag,value in record['subs']:
   if tag=='VMAD':
    vmad=QuestVMAD(value)
    assert not any(p['script'].lower()=='dak_addonscollectionquestscript' and p['name'].lower()=='dak_horsebuyperk' for p in vmad.properties)
info=E.parse(P/'fomod/info.xml').getroot()
assert info.findtext('Name')=='Optimization: Dynamic Activation Key - Native Crosshair'
assert info.findtext('Version')==info.find('Version').get('MachineVersion')=='3.1.0'
files=E.parse(P/'fomod/ModuleConfig.xml').getroot().find('requiredInstallFiles')
installed={e.get('source').replace('\\','/') for e in files}
gamefiles={p.relative_to(P).as_posix() for p in P.rglob('*') if p.is_file() and 'fomod' not in p.parts and p.name!='vortex_override_instructions.json'}
assert installed==gamefiles,(installed^gamefiles)
overrides=json.loads((P/'vortex_override_instructions.json').read_text(encoding='utf-8-sig'))
assert next(x['value'] for x in overrides if x['key']=='version')=='3.1.0'
result={'version':'3.1.0','ownCrosshairVMEntrypoints':0,'ownPEXCrosshairRegistrations':0,'nativeAttachSites':attach,'menuNativeLastRefReads':bridges,'providers':providers,'installGameFiles':len(gamefiles),'allRequiredInstallPathsCovered':True,'currentLocalizedESPAndStringsPreserved':True,'horseBuyStaleBindingAbsent':True,'gameTested':False}
print(json.dumps(result,ensure_ascii=False,indent=2))
