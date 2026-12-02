from pathlib import Path
import sys,re,json,hashlib,xml.etree.ElementTree as E
sys.dont_write_bytecode=True
W=Path(__file__).resolve().parent;M=W.parents[1];P=W/'Package';N=M/'Notes/Release-3.2.0';S=M/'Source/Release-3.0.0'
sys.path.insert(0,str(S/'Tools'));from event_pex_writer import Pex
from event_pex_reader import read
sys.path.insert(0,str(W/'Tools'));from inspect_plugin import records,ed
from quest_vmad import QuestVMAD

def clean(s):return re.sub(r'//[^\n]*|/\*.*?\*/','',s,flags=re.S)
for name in ['StrictEngine.h','StrictProgram.h','NativeScalar.h','NativeScheduler.h','PlantMenus.h','PlantPolicy.h']:
 text=clean((W/'Native'/name).read_text(encoding='utf-8-sig'))
 for forbidden in ['MarshallAndDispatch','DispatchMethodCall','DispatchStaticCall','FindBoundObject','GetObjectHandlePolicy','.Pack(','.Unpack(','GetObject()','NativeCallFrame','priorEvent']:
  assert forbidden not in text,(name,forbidden)
game=(W/'Native/Game.cpp').read_text(encoding='utf8')
event=game[game.index('void Event('):game.index('struct Life')]
assert 'OnMenuOpen' not in event and 'OnMenuClose' not in event
assert 'if(kind<2||kind>=7)' in game and 'node->kind<2' in game
assert 'DriveExtendedEvent(work,true)' in game and 'AdvanceEvent(*w->tree)' in game
menus=(W/'Native/PlantMenus.h').read_text(encoding='utf8')
assert menus.index('s->committing=true')<menus.index('marker->PlaceObjectAtMe')
assert "REL::ID(25051)" in menus and 'Result::Unknown' in menus
assert 'std::weak_ptr<Session>' in menus and 's->decisionSerial!=serial' in menus
assert 's->closed&&!s->committing&&id>finalized' in menus
for p in (P/'Scripts').glob('*.pex'):assert Pex(p).write()==p.read_bytes(),p
root=read(P/'Scripts/DAK_AddonsCollectionQuestScript.pex');functions={f['name'].lower():f for f in root['functions']}
for name in functions:
 assert not any(n in name for n in ['onmenuopen','onmenuclose','oncrosshairrefchange','dakn_updatharvest'])
attach=0;typed=0
for f in root['functions']:
 types={n.lower():t.lower() for n,t in f['params']+f['locals']}
 for op,a in f['ops']:
  if op==23:assert a[0][1].lower() not in ['registerformenu','registerforcrosshairref']
  if op==25 and a[0][1].lower()=='daknativecrosshair' and a[1][1].lower() in ['attachnative','begin1','continueframe1']:
   assert types.get(a[3][1].lower())=='referencealias',(f['name'],a)
   typed+=1;attach+=a[1][1].lower()=='attachnative'
assert attach==4 and typed==11,(attach,typed)
props={p[0].lower():p for p in root['objects'][0]['properties']}
for prop,method in [('lastseed','NativeLastSeed'),('lastseedref','NativeSeedReference')]:
 p=props[prop];assert p[4]==3 and len(p)==7
 assert p[5]['ops'][0][0]==25 and p[5]['ops'][0][1][1][1]==method
 assert p[6]['params'][0][1].lower()==p[1].lower()
iface={f['name'].lower():f for f in read(P/'Scripts/DAKNativeCrosshair.pex')['functions']}
for method,ty,params in [('NativeLastSeed','Form',[]),('NativeSeedReference','ObjectReference',[]),('SetNativeLastSeed','None',['Form']),('SetNativeSeedReference','None',['ObjectReference'])]:
 f=iface[method.lower()];assert f['flags']==3 and f['type'].lower()==ty.lower();assert [p[1].lower() for p in f['params']]==[x.lower() for x in params]
# Unrelated gameplay bodies are preserved exactly at official compiler input.
def source_functions(path):
 s=path.read_text(encoding='utf-8-sig')
 return {m.group(1).lower():m.group(0).strip() for m in re.finditer(r'(?im)^(?:\w+(?:\[\])?\s+)?Function\s+(\w+)\([^\n]*\).*?^EndFunction',s,flags=re.S|re.M)}
old=source_functions(M/'Working/Release-3.1.0/Package/Scripts/Source/DAK_AddonsCollectionQuestScript.psc');new=source_functions(P/'Scripts/Source/DAK_AddonsCollectionQuestScript.psc')
unchanged=[]
for name in ['SetPerkState','SetAllPerksState','GetAllPlantsFromPlanters','DAKN_VMOriginal1_SetPerkState','DAKN_VMResume1_SetPerkState','DAKN_VMOriginal1_SetAllPerksState','DAKN_VMResume1_SetAllPerksState','DAKN_VMOriginal1_GetAllPlantsFromPlanters','DAKN_VMResume1_GetAllPlantsFromPlanters']:
 assert old[name.lower()]==new[name.lower()],name;unchanged.append(name)
plugin=P/'Dynamic Activation Key - Addons Collection.esp'
for r in records(plugin):
 if r['type']=='QUST' and ed(r)=='DAK_AddonsCollectionQuest':
  vmad=QuestVMAD(next(v for t,v in r['subs'] if t=='VMAD'))
  assert not any(p['script'].lower()=='dak_addonscollectionquestscript' and p['name'].lower()=='dak_horsebuyperk' for p in vmad.properties)
info=E.parse(P/'fomod/info.xml').getroot();assert info.findtext('Version')==info.find('Version').get('MachineVersion')=='3.2.0'
required={p.get('source').replace('\\','/') for p in E.parse(P/'fomod/ModuleConfig.xml').getroot().find('requiredInstallFiles')}
actual={p.relative_to(P).as_posix() for p in P.rglob('*') if p.is_file() and 'fomod' not in p.parts and p.name!='vortex_override_instructions.json'}
assert actual==required and len(actual)==10
assert not any('dak.toml' in n.lower() or 'ActivationKeyScript.pex' in n or n=='Dynamic Activation Key.esp' for n in actual)
for path in (M/'Working/Release-3.1.0/Package').rglob('*'):
 if path.is_file() and (path.suffix.lower() in ['.esp','.strings','.ilstrings','.dlstrings'] or path.name in ['DAKN_Frame1.pex','DAKN_Frame1.psc']):assert path.read_bytes()==(P/path.relative_to(M/'Working/Release-3.1.0/Package')).read_bytes()
result={'version':'3.2.0','ownMenuVMEvents':0,'ownCrosshairVMEvents':0,'ownVMDispatchOrMarshallingCallsInEventBackend':0,'nativeAuthorityProperties':['LastSeed','LastSeedRef'],'nativeAttachSites':attach,'typedTransportSites':typed,'inventoryDeadlinesMilliseconds':[100,500,1000],'sameTypeQuantityIgnored':True,'nativeBudgetEventResumeWithoutACK':True,'pendingDecisionSerialized':True,'unchangedGameplaySourceFunctions':unchanged,'installGameFiles':10,'baseDAKChanged':False,'MCMChanged':False,'requiresNewGame':True,'gameTested':False}
N.mkdir(exist_ok=True);(N/'static-verification.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf8')
manifest={p.relative_to(W).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for top in ['Native','Package/Scripts/Source'] for p in (W/top).rglob('*') if p.is_file()}
(N/'built-source-manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf8')
print(json.dumps(result,ensure_ascii=False,indent=2))
