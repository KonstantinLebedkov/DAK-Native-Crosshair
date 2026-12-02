from pathlib import Path
import sys,json,re,copy,subprocess
sys.dont_write_bytecode=True
W=Path(__file__).resolve().parent;M=W.parents[1];S=M/'Source/Release-2.2.0';N=M/'Notes/Release-2.2.0';I=W/'CompilerInput';O=W/'ExtendedCompiled';O.mkdir(exist_ok=True)
sys.path.insert(0,str(S/'Tools'));from event_pex_writer import Pex
from assemble_extended import assemble
programs=json.loads((N/'extended-schema.json').read_text())
base=Pex(W/'Package/Scripts/DAK_AddonsCollectionQuestScript.pex')
functions={name:f for state,fs in base.objects[0]['states'] for name,f in fs}
source=(W/'Package/Scripts/Source/DAK_AddonsCollectionQuestScript.psc').read_text(encoding='utf-8')
frame='Scriptname DAKN_Frame1 Hidden\nInt Property Program Auto Hidden\nInt Property PC Auto Hidden\nBool Property Done Auto Hidden\nBool Property Yielded Auto Hidden\nDAKN_Frame1 Property Up Auto Hidden\nObjectReference[] Property ResultRefs Auto Hidden\n'
for p in programs:
 for i in p['slots']:
  s=p['symbols'][i];frame+=s['type']+' Property L'+str(p['kind'])+'_'+str(i)+' Auto Hidden\n'
(I/'DAKN_Frame1.psc').write_text(frame)
helper=(I/'DAKNativeCrosshair.psc').read_text()+'''
Bool Function ExtendedAvailable1() Global Native
DAKN_Frame1 Function Begin1(ReferenceAlias receiver, Int program, String text, Actor actorArg, Perk perkArg) Global Native
DAKN_Frame1 Function ContinueFrame1(ReferenceAlias receiver, DAKN_Frame1 pending) Global Native
Bool Function AcceptReceipt1(Int ticket, String ownerToken) Global Native
Int Function PendingReceiptCount1() Global Native
Int Function ReceiptState1(Int ticket) Global Native
Function RetryPublications1() Global Native
Bool Function CancelReceipt1(Int ticket) Global Native
'''
(I/'DAKNativeCrosshair.psc').write_text(helper)
(I/'Cell.psc').write_text('Scriptname Cell extends Form Hidden\nInt Function GetNumRefs(Int formType) Native\nObjectReference Function GetNthRef(Int index, Int formType) Native\n')
(I/'Perk.psc').write_text('Scriptname Perk extends Form Hidden\n')
(I/'MCM.psc').write_text('Scriptname MCM Hidden\nBool Function GetModSettingBool(String modName, String setting) Global Native\n')
with (I/'Actor.psc').open('a') as f:f.write('\nBool Function HasPerk(Perk p) Native\nFunction AddPerk(Perk p) Native\nFunction RemovePerk(Perk p) Native\n')
with (I/'ObjectReference.psc').open('a') as f:f.write('\nFunction Delete() Native\nObjectReference Function PlaceAtMe(Form formToPlace, Int count = 1, Bool forcePersist = False, Bool initiallyDisabled = False) Native\nCell Function GetParentCell() Native\nFloat Function GetDistance(ObjectReference other) Native\n')
with (I/'Alias.psc').open('a') as f:f.write('\nFunction RegisterForMenu(String name) Native\nFunction RegisterForCrosshairRef() Native\n')
with (I/'BYOHPlanterContainerScript.psc').open('a') as f:f.write('\nForm Property plantedItem Auto Hidden\n')
extra=[]
propertyVars={v.lower():n for n,t,doc,flags,kind,v in base.objects[0]['props'] if kind&4}
for p in programs:
 name=p['name'];k=p['kind'];f=p['function'];event=name.startswith('On')
 pattern=r'(?im)^[ \t]*(?:(?:ObjectReference\[\]|\w+)[ \t]+)?'+('Event' if event else 'Function')+r'[ \t]+'+re.escape(name)+r'\([^\n]*\)'
 match=re.search(pattern,source)
 if not match:(N/'failed-extended-source.psc').write_text(source,encoding='utf-8')
 assert match,name
 end=source.lower().index('endevent' if event else 'endfunction',match.end())+len('endevent' if event else 'endfunction')
 original=source[match.start():end];params=', '.join(t+' '+n for n,t in f['params']);ret=f['type']
 header=('Event ' if event else ('' if ret.lower()=='none' else ret+' ')+'Function ')+name+'('+params+')'
 text='MenuName' if name in ['OnMenuOpen','OnMenuClose'] else 'settings' if name=='SetPerkState' else '""'
 actor='akActor' if name=='GetAllPlantsFromPlanters' else 'None';perk='p' if name=='SetPerkState' else 'None'
 wrapper=header+'\n If SKSE.GetPluginVersion("DAKNativeCrosshair") >= 0\n  If DAKNativeCrosshair.ExtendedAvailable1()\n   DAKN_Frame1 f = DAKNativeCrosshair.Begin1(self, '+str(k)+', '+text+', '+actor+', '+perk+')\n   If f\n    f = DAKN_FinishFrame1(f)\n   EndIf\n'
 wrapper+=('   Return f.ResultRefs\n' if ret.lower()!='none' else '   Return\n')+'  EndIf\n EndIf\n '
 wrapper+=('Return ' if ret.lower()!='none' else '')+'DAKN_VMOriginal1_'+name+'('+', '.join(n for n,t in f['params'])+')\n'+('EndEvent' if event else 'EndFunction')
 source=source[:match.start()]+wrapper+source[end:]
 clone=re.sub(r'(?i)(Event|Function)\s+'+re.escape(name)+r'\(', 'Function DAKN_VMOriginal1_'+name+'(',original,count=1)
 clone=re.sub(r'(?i)EndEvent','EndFunction',clone);extra.append(clone)
 decl='Function DAKN_VMResume1_'+name+'(DAKN_Frame1 F)\n Int pc = F.PC\n'
 ids={s['name'].lower():i for i,s in enumerate(p['symbols'])}
 for i in p['slots']:decl+=' '+p['symbols'][i]['type']+' N'+str(i)+' = F.L'+str(k)+'_'+str(i)+'\n'
 def v(a):
  tag,x=a
  if tag==1:
   sym=p['symbols'][ids[x.lower()]] if x.lower() in ids else None
   if sym and sym['role'] in ['Local','Parameter']:return 'None' if sym['type'].lower()=='none' else 'N'+str(ids[x.lower()])
   return propertyVars.get(x.lower(),x)
  if tag==0:return 'None'
  if tag==2:return json.dumps(x)
  if tag==5:return 'True' if x else 'False'
  return str(x)
 decl+=' While pc >= 0\n'
 for pc,(op,a) in enumerate(f['ops']):
  decl+=(' If' if pc==0 else ' ElseIf')+' pc == '+str(pc)+'\n';nextpc=pc+1;line=None
  if op in [13,14]:line=v(a[0])+' = '+v(a[1])+(' as '+p['symbols'][ids[a[0][1].lower()]]['type'] if op==14 else '')
  elif op in [1,3,15,16,17,18,19]:line=v(a[0])+' = '+v(a[1])+' '+{1:'+',3:'-',15:'==',16:'<',17:'<=',18:'>',19:'>='}[op]+' '+v(a[2])
  elif op==10:line=v(a[0])+' = !'+v(a[1])
  elif op in [23,25]:
   expr=v(a[1])+'.'+a[0][1] if op==23 else a[0][1]+'.'+a[1][1]
   expr+='('+', '.join(v(x) for x in a[3:])+')';line=('' if v(a[2])=='None' else v(a[2])+' = ')+expr
  elif op==28:line=v(a[2])+' = '+v(a[1])+'.'+a[0][1]
  elif op==30:line=v(a[0])+' = new '+p['symbols'][ids[a[0][1].lower()]]['type'][:-2]+'['+v(a[1])+']'
  elif op==33:line=v(a[0])+'['+v(a[1])+'] = '+v(a[2])
  elif op==26:
   if ret.lower()!='none':decl+='  F.ResultRefs = '+v(a[0])+'\n'
   decl+='  Return\n';continue
  elif op==20:nextpc=pc+a[0][1]
  elif op in [21,22]:
   decl+='  If '+('!' if op==22 else '')+v(a[0])+'\n   pc = '+str(pc+a[1][1])+'\n  Else\n   pc = '+str(pc+1)+'\n  EndIf\n';continue
  elif op!=0:raise AssertionError(op)
  if line:decl+='  '+line+'\n'
  decl+='  pc = '+str(nextpc)+'\n'
 decl+=' Else\n  Return\n EndIf\n EndWhile\nEndFunction\n';extra.append(decl)
finish='''
DAKN_Frame1 Function DAKN_FinishFrame1(DAKN_Frame1 f)
 While f
  If f.Yielded
   f = DAKNativeCrosshair.ContinueFrame1(self, f)
  Else
   If !f.Done
SWITCH
    f.Done = True
   EndIf
   If f.Up
    f = DAKNativeCrosshair.ContinueFrame1(self, f.Up)
   Else
    Return f
   EndIf
  EndIf
 EndWhile
 Return None
EndFunction
Bool Property DAKN_NativeBodyContract3 = True AutoReadOnly Hidden
'''
switch=''
for p in programs:switch+=('    If' if p['kind']==0 else '    ElseIf')+' f.Program == '+str(p['kind'])+'\n     DAKN_VMResume1_'+p['name']+'(f)\n'
switch+='    Else\n     Return None\n    EndIf';finish=finish.replace('SWITCH',switch)
legacy=functions['DAKN_Resume'];params=legacy['params']
receipt='\nFunction DAKN_ResumeReceipt1(Int ticket, String ownerToken, '+', '.join(t+' '+n for n,t in params)+')\n If DAKNativeCrosshair.AcceptReceipt1(ticket, ownerToken)\n  DAKN_Resume('+', '.join(n for n,t in params)+')\n EndIf\nEndFunction\n'
receipt+='Function DAKN_FinishReceipt1(Int ticket, String ownerToken, DAKN_Frame1 frame)\n If DAKNativeCrosshair.AcceptReceipt1(ticket, ownerToken)\n  DAKN_FinishFrame1(frame)\n EndIf\nEndFunction\nBool Property DAKN_ReceiptContract1 = True AutoReadOnly Hidden\n'
source+='\n'+'\n'.join(extra)+finish+receipt
(I/'DAK_AddonsCollectionQuestScript.psc').write_text(source,encoding='utf-8')
logs=[]
for name in ['DAKN_Frame1','DAKNativeCrosshair','DAK_AddonsCollectionQuestScript']:
 args=[str(S/'Compiler/PapyrusCompiler.exe'),str(I/(name+'.psc')),'-i='+str(I),'-o='+str(O),'-f='+str(S/'Headers/TESV_Papyrus_Flags.flg'),'-asmonly']
 r=subprocess.run(args,capture_output=True,text=True);logs.append(dict(script=name,returncode=r.returncode,stdout=r.stdout,stderr=r.stderr));assert r.returncode==0,(r.stdout,r.stderr);assemble(O/(name+'.pas'),O/(name+'.pex'))
oracle=Pex(O/'DAK_AddonsCollectionQuestScript.pex')
compiled={name:f for state,fs in oracle.objects[0]['states'] for name,f in fs}
for p in programs:
 name=p['name'];functions['DAKN_VMOriginal1_'+name]=copy.deepcopy(functions[name]);functions[name]=copy.deepcopy(compiled[name])
for name,f in compiled.items():
 if name.startswith('DAKN_VMResume1_') or name in ['DAKN_FinishFrame1','DAKN_ResumeReceipt1','DAKN_FinishReceipt1']:functions[name]=copy.deepcopy(f)
for p in programs:
 name=p['name'];f=functions['DAKN_VMResume1_'+name];original=copy.deepcopy(functions['DAKN_VMOriginal1_'+name]);k=p['kind']
 rename={p['symbols'][i]['name'].lower():'N'+str(i) for i in p['slots']}
 none=[(n,t) for n,t in original['locals'] if t.lower()=='none']
 f['locals']=[(rename[n.lower()],t) for n,t in original['params']+original['locals'] if t.lower()!='none']+none+[('DAKN_PC','Int'),('DAKN_Match','Bool')]
 prefix=[(28,[(1,'PC'),(1,'F'),(1,'DAKN_PC')])]
 for i in p['slots']:prefix.append((28,[(1,'L'+str(k)+'_'+str(i)),(1,'F'),(1,'N'+str(i))]))
 dispatch=len(prefix)
 for pc in range(len(original['ops'])):prefix.extend([(15,[(1,'DAKN_Match'),(1,'DAKN_PC'),(3,pc)]),(21,[(1,'DAKN_Match'),(3,0)])])
 prefix.append((26,[(0,None)]));region=[];mapping={}
 for pc,(op,args) in enumerate(original['ops']):
  mapping[pc]=len(region);args=[(tag,rename.get(v.lower(),v) if tag==1 and not ((op in [23,28,29] and j==0) or (op==25 and j<2)) else v) for j,(tag,v) in enumerate(args)]
  if op==26 and original['type'].lower()!='none':region.extend([(29,[(1,'ResultRefs'),(1,'F'),args[0]]),(26,[(0,None)])])
  else:region.append((op,args))
 mapping[len(original['ops'])]=len(region);region.append((26,[(0,None)]))
 for pc,(op,args) in enumerate(original['ops']):
  if op in [20,21,22]:
   idx=0 if op==20 else 1;at=mapping[pc];region[at][1][idx]=(3,mapping[pc+args[idx][1]]-at)
 for pc in range(len(original['ops'])):
  at=dispatch+2*pc+1;prefix[at][1][1]=(3,len(prefix)+mapping[pc]-at)
 f['ops']=prefix+region
for prop in oracle.objects[0]['props']:
 if prop[0] in ['DAKN_NativeBodyContract3','DAKN_ReceiptContract1']:base.objects[0]['props'].append(copy.deepcopy(prop))
for var in oracle.objects[0]['vars']:
 if var[0].lower()=='::dakn_nativebodycontract3_var':base.objects[0]['vars'].append(copy.deepcopy(var))
base.objects[0]['states'][0]=(base.objects[0]['states'][0][0],list(functions.items()));base.debug=[];base.hasdebug=0;base.timestamp=b'\0'*8
(W/'Package/Scripts/DAK_AddonsCollectionQuestScript.pex').write_bytes(base.write())
for name in ['DAKN_Frame1','DAKNativeCrosshair']:
 x=Pex(O/(name+'.pex'));x.timestamp=b'\0'*8;x.debug=[];x.hasdebug=0;x.header[1:]=['Skyrim Translation project','DAK source build']
 (W/'Package/Scripts'/(name+'.pex')).write_bytes(x.write())
 (W/'Package/Scripts/Source'/(name+'.psc')).write_text((I/(name+'.psc')).read_text(encoding='utf-8'),encoding='utf-8')
(W/'Package/Scripts/Source/DAK_AddonsCollectionQuestScript.psc').write_text(source,encoding='utf-8')
(N/'extended-compiler.json').write_text(json.dumps(logs,indent=2))
print('PASS7 public native wrappers + typed VM frame + exact109-op suffixes; original CODE clones retained')
