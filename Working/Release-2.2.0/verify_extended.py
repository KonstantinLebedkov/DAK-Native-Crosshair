from pathlib import Path
import sys,json,ctypes,struct,copy,itertools
sys.dont_write_bytecode=True
W=Path(__file__).resolve().parent;M=W.parents[1];N=M/'Notes/Release-2.2.0';S=M/'Source/Release-2.2.0'
sys.path.insert(0,str(S/'Tools'));from event_pex_reader import read
from extended_model import *
schemas=json.loads((N/'extended-schema.json').read_text())
original=read(S/'Original/DAK_AddonsCollectionQuestScript.pex')
candidate=read(W/'Package/Scripts/DAK_AddonsCollectionQuestScript.pex')
readable=read(W/'ExtendedCompiled/DAK_AddonsCollectionQuestScript.pex')
class Value(ctypes.Structure):_fields_=[('tag',ctypes.c_uint64),('payload',ctypes.c_uint64)]
class Box(ctypes.Structure):_fields_=[('header',ctypes.c_byte*32),('handle',ctypes.c_uint64),('refs',ctypes.c_int32),('pad',ctypes.c_uint32)]
Callback=ctypes.CFUNCTYPE(ctypes.c_int,ctypes.c_void_p,ctypes.c_int,ctypes.c_char_p,ctypes.c_char_p,ctypes.POINTER(Value),ctypes.c_int,ctypes.POINTER(Value))
dll=ctypes.CDLL(str(W/'Build/Release/DAKNativeInterpreterDriver.dll'))
fixture=ctypes.CDLL(str(W/'Build/Release/DAKEngineSemanticsFixture.dll'));fixture.GetFunction.argtypes=[ctypes.c_int];fixture.GetFunction.restype=ctypes.c_void_p
dll.SetSemantics.argtypes=[ctypes.c_void_p]*3;assert dll.SetSemantics(*[fixture.GetFunction(i) for i in range(3)])==1
dll.RunExtended.argtypes=[Callback,ctypes.c_void_p,ctypes.c_int,ctypes.POINTER(Value),ctypes.c_int,ctypes.c_uint]
dll.ContinueExtended.argtypes=[Callback,ctypes.c_void_p,ctypes.POINTER(Value),ctypes.POINTER(ctypes.c_int),ctypes.c_int,ctypes.c_uint]
# Read back the compiled program independently; do not trust generated JSON as
# an oracle for opcode operands (especially a local/property name collision).
dll.ExportExtended.argtypes=[ctypes.c_int,ctypes.c_int,ctypes.POINTER(ctypes.c_int),ctypes.POINTER(ctypes.c_int),ctypes.POINTER(ctypes.c_int),ctypes.POINTER(ctypes.c_int),ctypes.POINTER(ctypes.c_char_p),ctypes.POINTER(ctypes.c_float)]
irCount=0
for k,schema in enumerate(schemas):
 f=next(f for f in original['functions'] if f['name']==schema['name'])
 for pc,(op,args) in enumerate(f['ops']):
  opcode=ctypes.c_int();count=ctypes.c_int();kinds=(ctypes.c_int*12)();indices=(ctypes.c_int*12)();texts=(ctypes.c_char_p*12)();reals=(ctypes.c_float*12)()
  assert dll.ExportExtended(k,pc,ctypes.byref(opcode),ctypes.byref(count),kinds,indices,texts,reals)==1
  assert opcode.value==op and count.value==len(args)
  for j,(tag,value) in enumerate(args):
   name=tag==1 and ((op in [23,28,29] and j==0) or (op==25 and j<2))
   expected={0:0,1:2 if name else 1,2:3,3:4,4:5,5:6}[tag]
   assert kinds[j]==expected,(k,pc,j,tag,value,kinds[j],expected)
   if tag in [1,2]:assert texts[j].decode().lower()==value.lower()
   if tag==1 and not name:assert schema['symbols'][indices[j]]['name'].lower()==value.lower()
   if tag in [3,5]:assert indices[j]==value
   if tag==4:assert reals[j]==value
  irCount+=1
class Invocation:
 def __init__(self,world,defer=None,budget=4096,vmProgram=candidate):
  self.w=world;self.defer=defer;self.budget=budget;self.vmProgram=vmProgram;self.buffers=[];self.objects={};self.reverse={};self.arrays={};self.errors=[];self.snapshots=[];self.returned=None;self.position=None;self.steps=[];self.calls=0;self.forceCount=0
  self.callback=Callback(self.cb);world.bridge=self.bridge
 def encode(self,v):
  if v is None:return Value()
  if isinstance(v,bool):return Value(5,v)
  if isinstance(v,int):return Value(3,v&0xffffffffffffffff)
  if isinstance(v,float):return Value(4,struct.unpack('<I',struct.pack('<f',v))[0])
  if isinstance(v,str):
   b=ctypes.create_string_buffer(v.encode());self.buffers.append(b);return Value(2,ctypes.addressof(b))
  if isinstance(v,list):
   if id(v) not in self.arrays:
    b=ctypes.create_string_buffer(32+16*len(v));self.buffers.append(b);self.arrays[id(v)]=(b,v);self.reverse[ctypes.addressof(b)]=v
   return Value(0x1001,ctypes.addressof(self.arrays[id(v)][0]))
  if isinstance(v,Obj):
   if v not in self.objects:
    b=Box();b.handle=len(self.objects)+1;b.refs=2;self.objects[v]=b;self.reverse[ctypes.addressof(b)]=v
   return Value(0x1000,ctypes.addressof(self.objects[v]))
  raise AssertionError(('encode',v))
 def decode(self,v):
  if not v.tag:return None
  if v.tag>=16:return self.reverse[v.payload] if v.payload else None
  if v.tag==2:return ctypes.string_at(v.payload).decode() if v.payload else ''
  if v.tag==3:return ctypes.c_int32(v.payload&0xffffffff).value
  if v.tag==4:return struct.unpack('<f',struct.pack('<I',v.payload))[0]
  if v.tag==5:return bool(v.payload)
  raise AssertionError(('decode',v.tag))
 def cb(self,ctx,op,name,ty,args,count,out):
  try:
   name=name.decode() if name else None;ty=ty.decode() if ty else None;values=[self.decode(args[i]) for i in range(count)];result=None
   if op==0:result=self.w.state[name.lower()]
   elif op==1:self.w.state[name.lower()]=values[0]
   elif op==2:result=self.w.cast(values[0],ty)
   elif op==4:
    if getattr(self.w,'failNative',None)==self.position:return 2
    if name.lower() in getattr(self.w,'denyNative',set()):return 0
    if not ty and values[0] is None:return 0
    result=self.w.globalCall(ty,name,values[1:]) if ty else self.w.call(values[0],name,values[1:])
   elif op==5:
    if name.lower() in self.w.nativeGetterDenied:return 0
    if values[0] is None:return 0
    result=self.w.prop(values[0],name)
   elif op==6:result=SELF
   elif op==7:result=ctypes.c_int32(values[0]+(1 if name=='add' else -1)*values[1]).value
   elif op==8:
    if name=='create':assert ty.lower()=='objectreference[]';result=[None]*values[0]
    else:values[0][values[1]]=values[2]
   elif op==9:
    pc,kind=values;self.position=(kind,pc);self.steps.append(self.position)
    if hasattr(self.w,'before_native'):self.w.before_native(kind,pc)
    if self.defer and self.position==self.defer[:2]:
     self.forceCount+=1
     if self.forceCount==self.defer[2]:return 0
   elif op==10:
    if name.lower() in self.w.ownDenied:return 0
   elif op==12:self.snapshots.append(values)
   elif op==13:self.returned=values[0]
   else:raise AssertionError(op)
   out[0]=self.encode(result);return 1
  except Exception as e:self.errors.append((op,name,str(e)));return 0
 def capture(self,status):
  up=None
  for snap in reversed(self.snapshots):
   k,pc=snap[:2];schema=schemas[k]
   props=dict(program=k,pc=pc,done=status==0 and up is None,yielded=False,up=up,resultrefs=self.returned if status==0 and k==6 else None)
   for i in schema['slots']:
    value=snap[i+2]
    if value is None and schema['symbols'][i]['type'].lower()=='string':value=''
    props['l'+str(k)+'_'+str(i)]=value
   up=VMFrame(props,snap)
  up.props['yielded']=status==2
  return up
 def begin(self,kind,args):
  self.snapshots=[];self.returned=None;self.calls+=1
  encoded=(Value*len(args))(*[self.encode(v) for v in args])
  status=dll.RunExtended(self.callback,None,kind,encoded,len(args),self.budget);assert status in [0,1,2,3] and not self.errors,self.errors
  if status==3:raise RuntimeError('native abort')
  return self.capture(status) if status!=0 or kind==6 else None
 def continueFrame(self,frame):
  nodes=[];f=frame
  while f:nodes.append(f.snapshot);f=f.props['up']
  flat=[v for row in nodes for v in row];data=(Value*len(flat))(*[self.encode(v) for v in flat]);sizes=(ctypes.c_int*len(nodes))(*map(len,nodes));self.snapshots=[];self.returned=None;self.calls+=1
  status=dll.ContinueExtended(self.callback,None,data,sizes,len(nodes),self.budget);assert status in [0,1,2,3] and not self.errors,self.errors
  if status==3:raise RuntimeError('native abort')
  root=nodes[-1][0];return self.capture(status) if status!=0 or root==6 else None
 def bridge(self,name,args):
  if name.lower()=='begin1':
   receiver,k,text,actor,perk=args;assert receiver==SELF
   params=[text] if k<2 else [perk,text] if k==5 else [actor] if k==6 else []
   return self.begin(k,params)
  receiver,frame=args;assert receiver==SELF;return self.continueFrame(frame)
 def run(self,kind,args):
  return ExtendedMachine(self.vmProgram,self.w).run(schemas[kind]['name'],args)
def world(**kwargs):
 w=ExtendedWorld(**kwargs)
 for name,t,flags,value in original['objects'][0]['variables']:
  key=name.lower()
  if key not in w.state:w.state[key]=Obj(t,key)
 return w
cases=0;continuations=0;unreachable=[]
def reachablePC(ops):
 seen=set();todo=[0]
 while todo:
  pc=todo.pop()
  if pc in seen or pc>=len(ops):continue
  seen.add(pc);op,a=ops[pc]
  if op==26:continue
  if op in [20,21,22]:todo.append(pc+a[0 if op==20 else 1][1])
  if op!=20:todo.append(pc+1)
 return seen
for seed,before,last,kind in itertools.product([None,SEED],[None,SEED,Obj('form','different')],[None,SOILREF],[0,1]):
 a=world(seed=seed,last=last);a.plantedItem=seed;a.state['seedopengiftmenu']=before;b=copy.deepcopy(a)
 expected=ExtendedMachine(original,a).run(schemas[kind]['name'],['GiftMenu']);iv=Invocation(b);result=iv.run(kind,['GiftMenu'])
 assert extendedDigest(a,expected)==extendedDigest(b,result),(kind,a.trace,b.trace,a.state,b.state)
 cases+=1
for seq,perkPresent,kind in itertools.product([[False],[True],[True,False],[False,True]],[False,True],[2,3,4,5]):
 a=world()
 for name,ty,flags,value in original['objects'][0]['variables']:
  if ty.lower()=='perk' and perkPresent:a.perks.add(a.state[name.lower()])
 keys=[arg[1] for f in original['functions'] if f['name']=='SetAllPerksState' for op,args in f['ops'] for arg in args if arg[0]==2]
 for key in keys:a.settings[key]=seq
 a.settings['custom']=seq;args=[a.state['::dak_foodperk_var'],'custom'] if kind==5 else []
 b=copy.deepcopy(a);expected=ExtendedMachine(original,a).run(schemas[kind]['name'],args);iv=Invocation(b);result=iv.run(kind,args)
 assert extendedDigest(a,expected)==extendedDigest(b,result),(kind,seq,a.trace,b.trace)
 cases+=1
# Cells include more than100 scanned objects, more than100 matching results,
# changing/range-boundary values and repeated flora reads.
for count,spacing,distance in itertools.product([0,1,99,100,101,400],[1,3],[0.0,99.99995,100.0002,float('nan')]):
 a=world()
 for i in range(count):
  ref=Obj('objectreference','ref'+str(i));a.refs.append(ref)
  if i%spacing==0:
   cont=Obj('objectreference','cont'+str(i));flora=Obj('objectreference','flora'+str(i));a.soils[ref]=cont;a.containers[cont]={'plantedfloraref':flora,'planteditem':None};a.distances[flora]=distance
 b=copy.deepcopy(a);expected=ExtendedMachine(original,a).run('GetAllPlantsFromPlanters',[PLAYER]);iv=Invocation(b);result=iv.run(6,[PLAYER])
 assert len(result)==100 and extendedDigest(a,expected)==extendedDigest(b,result),(count,spacing,distance,a.trace[-5:],b.trace[-5:])
 cases+=1
# Every original PC, including child frames, must continue without replay.
for root in range(7):
 for deferredKind in ([root,4,5] if root in [2,3] else [root,5] if root==4 else [root]):
  for pc in range(len(schemas[deferredKind]['function']['ops'])):
   if pc not in reachablePC(schemas[deferredKind]['function']['ops']):
    unreachable.append((root,deferredKind,pc));continue
   reached=False
   for sequence,present in [([True],False),([True],True),([False],False),([False],True),([True,False],True)]:
    a=world(last=SOILREF,seed=SEED,ready=2);a.plantedItem=SEED
    a.state['seedopengiftmenu']=SEED if present else None
    if root==6:a.refs=[SOILREF,SOILREF];a.flora=FLORA
    if present:
     a.perks={a.state[n.lower()] for n,t,flags,value in original['objects'][0]['variables'] if t.lower()=='perk'}
    a.settings={key:sequence for f in original['functions'] if f['name']=='SetAllPerksState' for op,args in f['ops'] for tag,key in args if tag==2}
    a.settings['custom']=sequence
    args=['GiftMenu'] if root<2 else [a.state['::dak_foodperk_var'],'custom'] if root==5 else [PLAYER] if root==6 else []
    b=copy.deepcopy(a);c=copy.deepcopy(a);expected=ExtendedMachine(original,a).run(schemas[root]['name'],args)
    for w,program in [(b,candidate),(c,readable)]:
     iv=Invocation(w,defer=(deferredKind,pc,1),vmProgram=program);result=iv.run(root,args)
     assert extendedDigest(a,expected)==extendedDigest(w,result),('exact suffix',root,deferredKind,pc,a.trace,w.trace)
     hit=iv.forceCount>0
    if hit:reached=True;continuations+=1;break
   assert reached,('boundary not actually reached',root,deferredKind,pc)
# Force small native budgets through nested perk frames and a large cell.
for root in [2,4,6]:
 a=world();a.refs=[SOILREF]*500;a.flora=FLORA
 args=[PLAYER] if root==6 else [];b=copy.deepcopy(a)
 expected=ExtendedMachine(original,a).run(schemas[root]['name'],args);iv=Invocation(b,budget=7);result=iv.run(root,args)
 assert iv.calls>1 and extendedDigest(a,expected)==extendedDigest(b,result),('budget',root)
# Dynamic reads are repeated at the original operation, including three flora
# properties in a single iteration. Make each read observably different.
mutationCases=0
for denied in [set(),{'plantedfloraref'},{'pluginname'}]:
 class ChangingWorld(ExtendedWorld):
  def prop(self,obj,name):
   if name.lower()=='plantedfloraref':
    n=getattr(self,'floraReads',0);self.floraReads=n+1
    return [FLORA,Obj('objectreference','distanceTarget'),Obj('objectreference','returnedPlant')][n%3]
   return super().prop(obj,name)
 a=ChangingWorld();a.state.update(world().state);a.refs=[SOILREF]*3;a.flora=FLORA;a.nativeGetterDenied=denied
 b=copy.deepcopy(a);expected=ExtendedMachine(original,a).run(schemas[6]['name'],[PLAYER]);iv=Invocation(b);result=iv.run(6,[PLAYER])
 assert extendedDigest(a,expected)==extendedDigest(b,result)
 mutationCases+=1
# Native refusal after a side effect aborts once; no prefix replay.
fallbackCases=0
for own,getter,leaf in [({'setallperksstate'},set(),set()),({'setperkstate'},set(),set()),(set(),{'pluginname'},set()),(set(),set(),{'hasperk'}),(set(),set(),{'getmodsettingbool'})]:
 a=world();a.ownDenied=own;a.nativeGetterDenied=getter;a.denyNative=leaf
 a.settings={key:[True,False] for f in original['functions'] if f['name']=='SetAllPerksState' for op,args in f['ops'] for tag,key in args if tag==2}
 b=copy.deepcopy(a);expected=ExtendedMachine(original,a).run('OnInit',[]);iv=Invocation(b);result=iv.run(2,[])
 assert extendedDigest(a,expected)==extendedDigest(b,result)
 fallbackCases+=1
a=world();a.settings['custom']=[True];a.failNative=(5,8)
iv=Invocation(a)
try:iv.run(5,[a.state['::dak_foodperk_var'],'custom'])
except RuntimeError:pass
else:raise AssertionError('expected abort')
assert len([t for t in a.trace if t[0]=='MCM'])==1
# Save-format-independent transport round trip: typed model graph only.
oldCodeCases=0
for root in range(7):
 a=world(last=SOILREF,seed=SEED);a.plantedItem=SEED;a.refs=[SOILREF];a.flora=FLORA
 a.settings={key:[True,False] for f in original['functions'] if f['name']=='SetAllPerksState' for op,args in f['ops'] for tag,key in args if tag==2}
 args=['GiftMenu'] if root<2 else [a.state['::dak_foodperk_var'],'custom'] if root==5 else [PLAYER] if root==6 else []
 b=copy.deepcopy(a);expected=ExtendedMachine(original,a).run(schemas[root]['name'],args)
 iv=Invocation(b);hybrid=copy.deepcopy(candidate)
 oldRoot=next(f for f in original['functions'] if f['name']==schemas[root]['name'])
 hybrid['functions']=[copy.deepcopy(oldRoot) if f['name']==oldRoot['name'] else f for f in hybrid['functions']]
 result=ExtendedMachine(hybrid,b).run(oldRoot['name'],args)
 assert extendedDigest(a,expected)==extendedDigest(b,result),('old root/new callees',root)
 oldCodeCases+=1
# This is not an ESS writer or an in-game save/load proof.
import pickle
a=world();iv=Invocation(a,budget=1);frame=iv.begin(2,[])
from dataclasses import asdict
restored=pickle.loads(pickle.dumps(frame));assert asdict(restored)==asdict(frame)
report=dict(compiledOriginalIRInstructionsVerified=irCount,differentialCases=cases,actuallyReachedOriginalPCContinuations=continuations,structurallyUnreachablePC=unreachable,optimizedAndOfficialReadableSuffix=True,budgetNestedAndLargeCellCases=3,dynamicReadAndGetterFallbackCases=mutationCases,calleeAndInterfaceFallbackCases=fallbackCases,oldOriginalRootsCallingNewWrappers=oldCodeCases,postEffectAbortNoReplay=True,modelFrameGraphRoundTrip=True,liveESSRoundTripTested=False,scope='Execute production C++ ExtendedInterpreter/Tree + actual engine scalar helpers versus independent original PEX. Engine calls, fields and VM frame storage are modeled, not a live game.')
(N/'extended-behavior-validation.json').write_text(json.dumps(report,indent=2));print(json.dumps(report,indent=2))
