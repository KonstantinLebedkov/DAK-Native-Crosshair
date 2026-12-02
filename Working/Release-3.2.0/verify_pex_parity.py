"""Differential execution: actual original PEX vs compiled StrictProgram.
Only engine/native-data boundaries are controlled; no Papyrus VM or game runs.
"""
from pathlib import Path
import sys,ctypes,copy,itertools,json,struct,math
sys.dont_write_bytecode=True
W=Path(__file__).resolve().parent;M=W.parents[1]
sys.path.insert(0,str(M/'Source/Release-3.0.0/Tools'))
from event_pex_reader import read
from model import *
class Value(ctypes.Structure):_fields_=[('tag',ctypes.c_uint64),('payload',ctypes.c_uint64)]
class ObjectBox(ctypes.Structure):_fields_=[('handle',ctypes.c_uint64)]
Callback=ctypes.CFUNCTYPE(ctypes.c_int,ctypes.c_void_p,ctypes.c_int,ctypes.c_char_p,ctypes.c_char_p,ctypes.POINTER(Value),ctypes.c_int,ctypes.POINTER(Value))
dll=ctypes.CDLL(str(Path(sys.argv[1]).resolve()));run=getattr(dll,"RunStrictSliced" if "--sliced" in sys.argv else "RunStrict")
run.argtypes=[Callback,ctypes.c_void_p,Value];run.restype=ctypes.c_int
class Invocation:
 def __init__(self,w):self.w=w;self.objects={};self.reverse={};self.errors=[]
 def encode(self,x):
  if x is None:return Value()
  if isinstance(x,bool):return Value(5,int(x))
  if isinstance(x,int):return Value(3,x&0xffffffffffffffff)
  if isinstance(x,float):return Value(4,struct.unpack('<I',struct.pack('<f',x))[0])
  if isinstance(x,Obj):
   if x not in self.objects:
    box=ObjectBox(len(self.objects)+1);self.objects[x]=box;self.reverse[ctypes.addressof(box)]=x
   return Value(0x1000,ctypes.addressof(self.objects[x]))
  raise AssertionError(x)
 def decode(self,v):
  if v.tag==0:return None
  if v.tag>=16:return self.reverse[v.payload] if v.payload else None
  if v.tag==2:return ctypes.string_at(v.payload).decode()
  if v.tag==3:return ctypes.c_int64(v.payload).value
  if v.tag==4:return struct.unpack('<f',struct.pack('<I',v.payload))[0]
  if v.tag==5:return bool(v.payload)
  raise AssertionError(v.tag)
 def callback(self,context,op,name,ty,args,n,out):
  try:
   name=name.decode() if name else None;ty=ty.decode() if ty else None
   values=[self.decode(args[i]) for i in range(n)];result=None
   if op==0:result=self.w.state[name.lower()]
   elif op==1:self.w.state[name.lower()]=values[0]
   elif op==2:result=self.w.cast(values[0],ty)
   elif op==5:result=self.w.prop(values[0],name)
   elif op==6:result=SELF
   elif op==4:
    if ty and ty.lower()=='game':self.w.trace.append(('GetPlayer',));result=PLAYER
    elif name.lower()=='show':self.w.trace.append(('Show',*values));result=-1
    else:result=self.w.call(values[0],name,values[1:])
   else:raise AssertionError(op)
   out[0]=self.encode(result);return 1
  except Exception as error:self.errors.append((op,name,repr(error)));return 0
 def invoke(self,reference):
  callback=Callback(self.callback);result=run(callback,None,self.encode(reference))
  assert not self.errors,self.errors
  assert result==2,('native did not complete',result)
original=read(M/'Source/Release-3.0.0/Original/DAK_AddonsCollectionQuestScript.pex')
cases=0
for last,ref,seed,seed_ref,show,counts,flora,cont,soil_bound,container_bound in itertools.product(
 [None,SOILREF,NPC,GONE],[None,NPC,CHEST,SOILREF,GONE],[None,SEED],[None,SEEDREF],
 [0,1],[(0,0),(0,2),(2,0),(2,2)],[None,FLORA],[None,CONT],[False,True],[False,True]):
 a=World(last=last,ready=2,seed=seed,seedRef=seed_ref,show=show,counts=counts,container=cont,flora=flora,soilBound=soil_bound,containerBound=container_bound);b=copy.deepcopy(a)
 Machine(original,a).run('OnCrosshairRefChange',[ref]);Invocation(b).invoke(ref)
 assert digest(a)==digest(b),(last,ref,seed,show,counts,a.trace,b.trace,a.state,b.state)
 cases+=1
epsilon=struct.unpack('<f',struct.pack('<I',0x38d1b717))[0]
float_cases=0
for show,ready in itertools.product([0.,epsilon,epsilon*1.0001,-epsilon,float('nan'),float('inf')],[0.,1.,epsilon,1.+epsilon,1.-epsilon,float('nan'),float('inf'),-float('inf')]):
 a=World(last=NPC,seed=SEED,ready=ready,show=show,counts=(0,2),flora=FLORA);b=copy.deepcopy(a)
 Machine(original,a).run('OnCrosshairRefChange',[SOILREF]);Invocation(b).invoke(SOILREF)
 assert repr(digest(a))==repr(digest(b)),('float',show,ready,a.trace,b.trace)
 float_cases+=1
print(json.dumps({'originalPEXScenarios':cases,'floatPEXScenarios':float_cases,'actualCompiledStrictProgram':True,'actualOriginalPEX':True,'controlledEngineBoundaries':True,'gameExecuted':False,'everyPCInterrupted':'--sliced' in sys.argv},indent=2))
