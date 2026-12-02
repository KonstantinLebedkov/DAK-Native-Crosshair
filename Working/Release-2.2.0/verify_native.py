"""Execute actual compiled production Interpreter.h/Program.h versus original PEX.
Only engine calls/VM fields are modeled. UI/unavailable operations resume the
actual emitted PEX at the exact original instruction with real native locals.
"""
from pathlib import Path
import copy,ctypes,itertools,json,struct,sys
sys.dont_write_bytecode=True
W=Path(__file__).resolve().parent;M=W.parents[1];S=M/'Source/Release-2.2.0';N=M/'Notes/Release-2.2.0'
sys.path.insert(0,str(S/'Tools'))
from event_pex_reader import read
from model import *
original=read(S/'Original/DAK_AddonsCollectionQuestScript.pex');candidate=read(W/'Package/Scripts/DAK_AddonsCollectionQuestScript.pex');compiled=read(W/'Compiled/DAK_AddonsCollectionQuestScript.pex')
schema=json.loads((N/'program-schema.json').read_text());resume=json.loads((N/'resume-schema.json').read_text());symbols=schema['symbols']
class Value(ctypes.Structure):_fields_=[('tag',ctypes.c_uint64),('payload',ctypes.c_uint64)]
Callback=ctypes.CFUNCTYPE(ctypes.c_int,ctypes.c_void_p,ctypes.c_int,ctypes.c_char_p,ctypes.c_char_p,ctypes.POINTER(Value),ctypes.c_int,ctypes.POINTER(Value))
dll=ctypes.CDLL(str(W/'Build/Release/DAKNativeInterpreterDriver.dll'));run=dll.Run
fixture=ctypes.CDLL(str(W/'Build/Release/DAKEngineSemanticsFixture.dll'));fixture.GetFunction.argtypes=[ctypes.c_int];fixture.GetFunction.restype=ctypes.c_void_p
dll.SetSemantics.argtypes=[ctypes.c_void_p]*3;dll.SetSemantics.restype=ctypes.c_int
assert dll.SetSemantics(*[fixture.GetFunction(i) for i in range(3)])==1
run.argtypes=[Callback,ctypes.c_void_p,Value,ctypes.c_int,ctypes.c_int,ctypes.POINTER(ctypes.c_int),ctypes.POINTER(Value),ctypes.c_int];run.restype=ctypes.c_int
class ObjectBox(ctypes.Structure):_fields_=[('header',ctypes.c_byte*0x20),('handle',ctypes.c_uint64),('refs',ctypes.c_int32),('pad',ctypes.c_uint32)]
class Invocation:
 def __init__(self,world):self.w=world;self.objects={};self.reverse={};self.errors=[];self.nativeReads=[];self.pcs=[];self.pc=-1;self.fieldFail=None
 def encode(self,x):
  if x is None:return Value()
  if isinstance(x,bool):return Value(5,int(x))
  if isinstance(x,int):return Value(3,x&0xffffffffffffffff)
  if isinstance(x,float):return Value(4,struct.unpack('<I',struct.pack('<f',x))[0])
  if isinstance(x,Obj):
   if x not in self.objects:
    box=ObjectBox();box.handle=len(self.objects)+1;box.refs=2;self.objects[x]=box;self.reverse[ctypes.addressof(box)]=x
   return Value(0x1000,ctypes.addressof(self.objects[x]))
  raise AssertionError(('encoding',x))
 def decode(self,v):
  if v.tag==0:return None
  if v.tag==1 or (v.tag>=16 and v.tag&1==0):return self.reverse[v.payload] if v.payload else None
  if v.tag==2:return ctypes.string_at(v.payload).decode()
  if v.tag==3:return ctypes.c_int64(v.payload).value
  if v.tag==4:return struct.unpack('<f',struct.pack('<I',v.payload))[0]
  if v.tag==5:return bool(v.payload)
  raise AssertionError(('tag',v.tag))
 def callback(self,ctx,op,name,ty,args,n,out):
  try:
   name=name.decode() if name else None;ty=ty.decode() if ty else None;v=[self.decode(args[i]) for i in range(n)];result=None
   if op==0:
    self.nativeReads.append((self.pc,name.lower()))
    if self.fieldFail and self.fieldFail(self.pc,name):return 0
    result=self.w.state[name.lower()]
   elif op==1:self.w.state[name.lower()]=v[0]
   elif op==2:result=self.w.cast(v[0],ty)
   elif op==3:result=(v[0]==v[1]) if name=='==' else (v[0]>v[1])
   elif op==4:
    if getattr(self.w,'nativeFailBefore',None)==(self.pc,name.lower()):out[0]=Value();return 2
    if ty and ty.lower()=='game':assert name.lower()=='getplayer';self.w.trace.append(('GetPlayer',));result=PLAYER
    else:
     if v[0] is None or (name.lower()=='getbaseobject' and v[0]==GONE):return 0
     result=self.w.call(v[0],name,v[1:])
     if name.lower()=='getvalue':result=float(result)
    if getattr(self.w,'nativeFailAfter',None)==(self.pc,name.lower()):out[0]=self.encode(result);return 2
   elif op==5:
    if v[0] is None:return 0
    if getattr(self.w,'customProperty',None)==name.lower():return 0
    result=self.w.prop(v[0],name)
   elif op==6:result=SELF
   elif op==9:
    self.pc=v[0];self.pcs.append(self.pc)
    if hasattr(self.w,'before_native'):self.w.before_native(self.pc)
   else:raise AssertionError(op)
   out[0]=self.encode(result);return 1
  except Exception as e:self.errors.append((op,name,str(e)));return 0
 def invoke(self,ref,defer=-1,bad=0,finish=True,program=candidate):
  cb=Callback(self.callback);pc=ctypes.c_int();values=(Value*len(symbols))()
  outcome=run(cb,None,self.encode(ref),defer,bad,ctypes.byref(pc),values,len(values));assert outcome in [0,1,2]
  assert not self.errors,self.errors
  parameters=[ref,pc.value]+[self.decode(values[next(i for i,s in enumerate(symbols) if s['name']==name)]) for name,ty in resume['parameterSources']]
  if outcome==1 and finish:Machine(program,self.w).run('DAKN_Resume',parameters)
  return outcome,pc.value,parameters

scenarios=0;nativeComplete=0;resumed=0
for last,ref,seed,show,inventory,flora,cont in itertools.product([None,SOILREF,NPC,GONE],[None,NPC,CHEST,SOILREF,GONE],[None,SEED],[0,1],[(0,0),(0,2),(2,0),(2,2)],[None,FLORA],[None,CONT]):
 a=World(last=last,ready=2,seed=seed,show=show,counts=inventory,container=cont,flora=flora);b=copy.deepcopy(a)
 Machine(original,a).run('OnCrosshairRefChange',[ref]);call=Invocation(b);outcome,pc,params=call.invoke(ref)
 assert digest(a)==digest(b),(last,ref,seed,show,inventory,flora,cont,pc,a.trace,b.trace,a.state,b.state)
 # All ordinary valid nonplanters complete pre-VM, including nonempty LastRef.
 if ref in [None,NPC,CHEST]:assert outcome==0,(ref,last,pc)
 if seed is None and ref==SOILREF:assert outcome==0 or pc==35,(pc,b.trace)
 nativeComplete+=outcome==0;resumed+=outcome==1;scenarios+=1

# Exhaust every reachable native-to-VM boundary; compare both optimized exact
# original-opcode continuation and official-compiler readable PSC equivalent.
boundaryCases=0
for ref,last,seed,show,flora in itertools.product([None,NPC,SOILREF,GONE],[None,SOILREF],[None,SEED],[0,1],[None,FLORA]):
 for defer in range(70):
  a=World(last=last,ready=2,seed=seed,show=show,counts=(0,2),flora=flora);b=copy.deepcopy(a);c=copy.deepcopy(a)
  Machine(original,a).run('OnCrosshairRefChange',[ref]);inv=Invocation(b);outcome,pc,args=inv.invoke(ref,defer)
  assert digest(a)==digest(b),('boundary',defer,pc,ref,last,a.trace,b.trace)
  inv2=Invocation(c);inv2.invoke(ref,defer,program=compiled)
  assert digest(a)==digest(c),('readable PSC',defer,pc,a.trace,c.trace)
  boundaryCases+=1

# Prefix sampling is not repeated: mutate the base after the actual native
# GetBaseObject but before continuation; continuation must use captured local.
samplingCases=0
for ref in [NPC,SOILREF]:
 a=World(seed=SEED,show=1,counts=(0,2),flora=FLORA);b=copy.deepcopy(a)
 Machine(original,a).run('OnCrosshairRefChange',[ref]);inv=Invocation(b);outcome,pc,args=inv.invoke(ref,6,finish=False);assert outcome==1 and pc==6
 oldcall=b.call
 def changed_base(obj,name,args):
  if name.lower()=='getbaseobject':raise AssertionError('GetBaseObject sampled twice')
  return oldcall(obj,name,args)
 b.call=changed_base;Machine(candidate,b).run('DAKN_Resume',args);assert digest(a)==digest(b);samplingCases+=1

# No message field is prefetched before the exact latent boundary. Properties
# changed while the VM continuation waits are sampled at the original opcode.
a=World(seed=SEED,show=1,counts=(0,2));b=copy.deepcopy(a)
def mutate_before(name,pc):
 if name.lower()=='oncrosshairrefchange' and pc==22:a.state['::dak_nomoreseeds_var']=INFO
a.before_step=mutate_before;Machine(original,a).run('OnCrosshairRefChange',[SOILREF])
inv=Invocation(b);outcome,pc,args=inv.invoke(SOILREF,finish=False);assert outcome==1 and pc==22
assert not any(name in ['::dak_nomoreseeds_var','::dak_lastseedinfo_var'] for pc,name in inv.nativeReads)
b.state['::dak_nomoreseeds_var']=INFO;Machine(candidate,b).run('DAKN_Resume',args);assert digest(a)==digest(b);samplingCases+=1

# A retired frame can change LastRef before/after each fresh native invocation.
# There is no native empty-state cache to invalidate or rebuild via save/load.
a=World();b=copy.deepcopy(a)
for i in range(600):
 ref=[None,NPC,CHEST,SOILREF][i%4];a.state['lastref']=b.state['lastref']=[None,SOILREF,GONE][i%3];a.globals['ready']=b.globals['ready']=float(i%3)
 Machine(original,a).run('OnCrosshairRefChange',[ref]);Invocation(b).invoke(ref);assert digest(a)==digest(b)

# Independently read the compiled IR out of the DLL and compare every operand
# against the original PEX, not against the generator's schema.
export=dll.ExportInstruction
export.argtypes=[ctypes.c_int,ctypes.POINTER(ctypes.c_int),ctypes.POINTER(ctypes.c_int),ctypes.POINTER(ctypes.c_int),ctypes.POINTER(ctypes.c_int),ctypes.POINTER(ctypes.c_char_p),ctypes.POINTER(ctypes.c_float)]
originalEvent=next(f for f in original['functions'] if f['name']=='OnCrosshairRefChange')
for pc,(expectedOp,operands) in enumerate(originalEvent['ops']):
 op=ctypes.c_int();count=ctypes.c_int();kinds=(ctypes.c_int*12)();indices=(ctypes.c_int*12)();texts=(ctypes.c_char_p*12)();reals=(ctypes.c_float*12)()
 assert export(pc,ctypes.byref(op),ctypes.byref(count),kinds,indices,texts,reals)==1
 assert (op.value,count.value)==(expectedOp,len(operands))
 for i,(tag,value) in enumerate(operands):
  if tag==1:
   assert kinds[i] in [1,2] and texts[i].decode()==value
   if kinds[i]==1:assert symbols[indices[i]]['name'].lower()==value.lower()
  elif tag==2:assert kinds[i]==3 and texts[i].decode()==value
  elif tag==3:assert kinds[i]==4 and indices[i]==value
  elif tag==4:assert kinds[i]==5 and reals[i]==value
  elif tag==5:assert kinds[i]==6 and indices[i]==int(value)
  else:assert kinds[i]==0

# VM float boundaries, including unordered NaNs: original PEX oracle uses an
# independent float32 bit implementation, production uses captured engine code.
def normalized(w):
 return repr(digest(w)) # NaN identity is irrelevant; exact state/action text is not.
numericCases=0
values=[-float('inf'),-1.0,-0.000100001,-0.0001,-0.000099999,-0.0,0.0,0.000099999,0.0001,0.000100001,0.9998,0.99995,1.0,1.00005,1.0002,float('inf'),float('nan')]
for ready,show,ref,flora in itertools.product(values,values,[NPC,SOILREF],[None,FLORA]):
 a=World(last=SOILREF if ref==NPC else None,ready=ready,show=show,seed=SEED,counts=(0,2),flora=flora);b=copy.deepcopy(a)
 Machine(original,a).run('OnCrosshairRefChange',[ref]);Invocation(b).invoke(ref)
 assert normalized(a)==normalized(b),('VM numeric behavior',ready,show,ref,a.trace,b.trace)
 numericCases+=1

# Actual field operands are sampled when their original opcode executes.
a=World(last=SOILREF,ready=2);b=copy.deepcopy(a)
def mutate_a(name,pc):
 if name.lower()=='oncrosshairrefchange' and pc==68:a.state['::dak_readytoharvest_var']=NOSEEDS

def mutate_b(pc):
 if pc==68:b.state['::dak_readytoharvest_var']=NOSEEDS

a.before_step=mutate_a;b.before_native=mutate_b
Machine(original,a).run('OnCrosshairRefChange',[NPC]);Invocation(b).invoke(NPC)
assert digest(a)==digest(b) and ('SetValue',NOSEEDS,0.0) in b.trace
samplingCases+=1

customCases=0
for prop in ['plantercontainer','plantedfloraref']:
 a=World(flora=FLORA);b=copy.deepcopy(a);b.customProperty=prop
 Machine(original,a).run('OnCrosshairRefChange',[SOILREF]);outcome,pc,args=Invocation(b).invoke(SOILREF)
 assert outcome==1 and pc in [35,40] and digest(a)==digest(b)
 customCases+=1

# A non-latent native stub returning false means handler abortion (actual
# engine NativeFunctionBase::Call kFailedAbort), never an exact-PC retry.
abortCases=0
for pc,name,ref in [(5,'getbaseobject',NPC),(64,'getvalue',NPC),(68,'setvalue',NPC),(13,'forcerefto',SOILREF),(31,'setvalue',SOILREF)]:
 b=World(last=SOILREF if ref==NPC else None,ready=2,seed=SEED,show=0,counts=(2,2));b.nativeFailAfter=(pc,name)
 inv=Invocation(b);outcome,stop,args=inv.invoke(ref)
 assert outcome==2 and stop==pc and max(inv.pcs)==pc
 assert sum(1 for e in b.trace if e[0].lower()==name)==1,(pc,b.trace)
 abortCases+=1

# Run real old serialized handlers through their original Message.Show wait.
# A new native event may complete while the old frame waits; old CODE then
# continues normally and its final LastRef is read by the next native event.
migrationCases=0
for oldFile in [S/'Migration/DAK-1.0.0.pex',S/'Migration/DAK-1.1.0.pex']:
 old=read(oldFile)
 names={f['name'].lower() for f in old['functions']}
 entry='DAKN_Deliver' if 'dakn_deliver' in names else 'OnCrosshairRefChange'
 f=next(f for f in old['functions'] if f['name'].lower()==entry.lower())
 for middle in [None,NPC,CHEST]:
  a=World(seed=SEED,show=1,counts=(0,2),flora=FLORA);b=copy.deepcopy(a)
  def params():return [SOILREF] if len(f['params'])==1 else [SOILREF,'old-frame-ticket']
  ga=Machine(old,a).execute(entry,params());gb=Machine(old,b).execute(entry,params())
  assert next(ga)[0]=='Message.Show suspended' and next(gb)[0]=='Message.Show suspended'
  Machine(original,a).run('OnCrosshairRefChange',[middle]);Invocation(b).invoke(middle)
  for gen in [ga,gb]:
   try:gen.send(-1)
   except StopIteration:pass
   else:raise AssertionError('unexpected second wait')
  assert digest(a)==digest(b)
  Machine(original,a).run('OnCrosshairRefChange',[NPC]);Invocation(b).invoke(NPC)
  assert digest(a)==digest(b);migrationCases+=1

for oldFile in [S/'Migration/DAK-1.0.0.pex',S/'Migration/DAK-1.1.0.pex']:
 old=read(oldFile);names={f['name'].lower() for f in old['functions']};entry='DAKN_Deliver' if 'dakn_deliver' in names else 'OnCrosshairRefChange'
 f=next(f for f in old['functions'] if f['name'].lower()==entry.lower())
 getBasePC=next(i for i,(op,args) in enumerate(f['ops']) if op==23 and args[0][1].lower()=='getbaseobject')
 for middle in [None,NPC,CHEST]:
  a=World(seed=None,flora=FLORA);b=copy.deepcopy(a)
  a.pauseAt=b.pauseAt=(entry.lower(),getBasePC)
  params=[SOILREF] if len(f['params'])==1 else [SOILREF,'old-queued-ticket']
  ga=Machine(old,a).execute(entry,params);gb=Machine(old,b).execute(entry,params)
  assert next(ga)[0]=='controlled old queued opcode' and next(gb)[0]=='controlled old queued opcode'
  Machine(original,a).run('OnCrosshairRefChange',[middle]);Invocation(b).invoke(middle)
  for gen in [ga,gb]:
   try:gen.send(-1)
   except StopIteration:pass
   else:raise AssertionError('unexpected wait')
  Machine(original,a).run('OnCrosshairRefChange',[NPC]);Invocation(b).invoke(NPC)
  assert digest(a)==digest(b);migrationCases+=1

negativeControls=[]
for mode,ref,last in [(1,NPC,None),(2,None,SOILREF)]:
 a=World(last=last,ready=2);b=copy.deepcopy(a);Machine(original,a).run('OnCrosshairRefChange',[ref]);Invocation(b).invoke(ref,bad=mode)
 assert digest(a)!=digest(b);negativeControls.append('duplicate GetBaseObject detected' if mode==1 else 'stale empty LastRef detected')

report=dict(compiledIR70InstructionsIndependentlyVerified=True,numericCases=numericCases,customGetterContinuations=customCases,postDispatchAbortCases=abortCases,actualOldPEXWaitInterleavings=migrationCases,nativeVsOriginalPEXScenarios=scenarios,nativeCompletionsInMatrix=nativeComplete,exactVMContinuationsInMatrix=resumed,allOrdinaryValidNonplantersPreVM=True,exhaustiveResumeBoundariesAndReadablePSC=boundaryCases,samplingCases=samplingCases,oldFieldWritesThen600FreshNativeCalls=True,negativeControls=negativeControls,scope=__doc__)
(N/'native-behavior-validation.json').write_text(json.dumps(report,indent=2));print(json.dumps(report,indent=2))
