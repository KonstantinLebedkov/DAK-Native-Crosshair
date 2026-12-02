"""Independent original/emitted PEX interpreter with modeled engine actions."""
from dataclasses import dataclass
import ctypes,struct
def compare_float(a,b):
 difference=ctypes.c_float(float(a)-float(b)).value
 bits=struct.unpack('<I',struct.pack('<f',difference))[0];magnitude=bits&0x7fffffff
 if magnitude>0x7f800000 or magnitude<=0x38d1b717:return 0
 return -1 if bits&0x80000000 else 1
def truth(value):
 if isinstance(value,float):
  bits=struct.unpack('<I',struct.pack('<f',value))[0]&0x7fffffff
  return 0x38d1b717<=bits<=0x7f800000
 return bool(value)
@dataclass(frozen=True)
class Obj:kind:str;key:str
SOIL=Obj('activator','soilBase');NPCBASE=Obj('form','npcBase');PLAYER=Obj('actor','player');SELF=Obj('referencealias','self');QUEST=Obj('quest','quest');SEEDALIAS=Obj('referencealias','seedAlias');SEED=Obj('form','seed');SEEDREF=Obj('objectreference','seedRef');READY=Obj('globalvariable','ready');SHOW=Obj('globalvariable','show');NOSEEDS=Obj('globalvariable','noSeeds');PLANTED=Obj('globalvariable','something');NOMORE=Obj('message','noMore');INFO=Obj('message','info');NPC=Obj('actor','npc');CHEST=Obj('objectreference','chest');SOILREF=Obj('objectreference','soil');OTHER=Obj('objectreference','other');CONT=Obj('objectreference','container');FLORA=Obj('objectreference','flora');GONE=Obj('objectreference','deletedButBoxed')
class World:
 def __init__(self,last=None,ready=0,seed=None,seedRef=SEEDREF,show=0,counts=(0,0),container=CONT,flora=None,plugin=True,soilBound=True,containerBound=True):
  self.state={'lastref':last,'seedopengiftmenu':None,'::lastseed_var':seed,'::lastseedref_var':seedRef,'::byohplantersoil_var':SOIL,'::dak_readytoharvest_var':READY,'::dak_plantershowmessages_var':SHOW,'::dak_noseeds_var':NOSEEDS,'::dak_nomoreseeds_var':NOMORE,'::dak_lastseedinfo_var':INFO,'::dak_somethingplanted_var':PLANTED,'::tgfkhajiitenabler_var':OTHER}
  self.globals={'ready':ready,'show':show,'noSeeds':7.0,'something':0.0};self.counts=list(counts);self.container=container;self.flora=flora;self.alias=None;self.trace=[];self.transport=[];self.plugin=plugin;self.soilBound=soilBound;self.containerBound=containerBound;self.plantedItem=seed
 def cast(self,value,ty):
  ty=ty.lower()
  if ty=='bool':return truth(value)
  if ty=='int':return int(value or 0)
  if ty=='float':return ctypes.c_float(value or 0).value
  if value is None:return None
  if ty=='byohplantersoilscript':return value if value==SOILREF and self.soilBound else None
  if ty=='byohplantercontainerscript':return value if value==CONT and self.containerBound else None
  return value
 def prop(self,obj,name):
  name=name.lower()
  if obj is None:self.trace.append(('NoneProperty',name));return None
  if obj==SOILREF and name=='plantercontainer':return self.container
  if obj==CONT and name=='plantedfloraref':return self.flora
  if obj==CONT and name=='planteditem':return self.plantedItem
  raise AssertionError(('unmodeled property',obj,name))
 def call(self,obj,name,args):
  name=name.lower()
  if name=='getbaseobject':self.trace.append(('GetBaseObject',obj));return SOIL if obj==SOILREF else NPCBASE if obj==NPC else None if obj==GONE else Obj('form','otherBase')
  if name=='getowningquest':self.trace.append(('GetOwningQuest',));return QUEST
  if name=='getaliasbyname':self.trace.append(('GetAliasByName',*args));return SEEDALIAS
  if name=='forcerefto':
   self.trace.append(('ForceRefTo',*args))
   if args[0] is not None:self.alias=args[0]
   return None
  if name=='getvalue':self.trace.append(('GetValue',obj));return ctypes.c_float(self.globals[obj.key]).value if obj is not None else 0.0
  if name=='setvalue':
   self.trace.append(('SetValue',obj,args[0]))
   if obj is not None:self.globals[obj.key]=args[0]
   return None
  if name=='getitemcount':self.trace.append(('GetItemCount',obj,*args));return self.counts.pop(0) if len(self.counts)>1 else self.counts[0]
  if name=='delete':self.trace.append(('Delete',obj));return None
  if name=='placeatme':self.trace.append(('PlaceAtMe',obj,*args));return Obj('objectreference','newSeedRef')
  raise AssertionError(('unmodeled call',obj,name,args))
class Machine:
 def __init__(self,program,world):self.program=program;self.w=world;self.functions={f['name'].lower():f for f in program['functions']};self.varTypes={n.lower():t.lower() for n,t,flags,v in program['objects'][0]['variables']}
 def execute(self,name,args):
  f=self.functions[name.lower()];local={n.lower():v for (n,t),v in zip(f['params'],args)};types={**self.varTypes,**{n.lower():t.lower() for n,t in f['params']+f['locals']}}
  for n,t in f['locals']:local[n.lower()]=False if t.lower()=='bool' else 0 if t.lower() in ['int','float'] else None
  def value(v):
   tag,x=v
   if tag!=1:return x
   key=x.lower()
   if key=='self':return SELF
   if key in local:return local[key]
   assert key in self.w.state,('unknown variable',name,x)
   return self.w.state[key]
  def assign(v,x):
   assert v[0]==1;key=v[1].lower()
   if key in self.w.state:self.w.state[key]=x
   else:local[key]=x
  pc=0
  while pc<len(f['ops']):
   op,a=f['ops'][pc];nextpc=pc+1
   if hasattr(self.w,'before_step'):self.w.before_step(name,pc)
   if getattr(self.w,'pauseAt',None)==(name.lower(),pc):
    self.w.pauseAt=None;yield ('controlled old queued opcode',pc)
   if op==0:pass
   elif op==13:assign(a[0],value(a[1]))
   elif op==14:assign(a[0],self.w.cast(value(a[1]),types[a[0][1].lower()]))
   elif op==1:assign(a[0],value(a[1])+value(a[2]))
   elif op==16:assign(a[0],value(a[1])<value(a[2]))
   elif op==17:assign(a[0],value(a[1])<=value(a[2]))
   elif op==10:assign(a[0],not value(a[1]))
   elif op==15:
    x,y=value(a[1]),value(a[2]);assign(a[0],compare_float(x,y)==0 if isinstance(x,float) and isinstance(y,float) else x==y)
   elif op==18:
    x,y=value(a[1]),value(a[2]);assign(a[0],compare_float(x,y)>0 if isinstance(x,float) and isinstance(y,float) else x>y)
   elif op==19:assign(a[0],value(a[1])>=value(a[2]))
   elif op==20:nextpc=pc+value(a[0])
   elif op in [21,22]:
    if truth(value(a[0]))==(op==21):nextpc=pc+value(a[1])
   elif op==26:return value(a[0])
   elif op==28:
    receiver=value(a[1]);prop=a[0][1].lower()
    if receiver==SELF:
     getter=prop+'.get'
     result=(yield from self.execute(getter,[])) if getter in self.functions else self.w.state['::'+prop+'_var']
    else:result=self.w.prop(receiver,prop)
    assign(a[2],result)
   elif op==23:
    method=a[0][1];receiver=value(a[1]);actual=[value(x) for x in a[3:]]
    if receiver==SELF and method.lower() in self.functions:result=yield from self.execute(method,actual)
    elif method.lower()=='show':
     self.w.trace.append(('Show',receiver,*actual));result=yield ('Message.Show suspended',receiver)
    else:result=self.w.call(receiver,method,actual)
    assign(a[2],result)
   elif op==25:
    cls=a[0][1].lower();method=a[1][1].lower();actual=[value(x) for x in a[3:]]
    if cls=='skse':assert method=='getpluginversion';result=1 if self.w.plugin else -1
    elif cls=='game':assert method=='getplayer';self.w.trace.append(('GetPlayer',));result=PLAYER
    elif cls=='daknativecrosshair':
     if method=='setharvestifdifferent':result=False
     else:self.w.transport.append((method,*actual));result=None
    else:raise AssertionError(('unmodeled static',cls,method))
    assign(a[2],result)
   else:raise AssertionError(('unmodeled op',name,pc,op))
   pc=nextpc
  return None
 def run(self,name,args):
  gen=self.execute(name,args)
  try:
   item=next(gen)
   while True:item=gen.send(-1) # dismiss/cancel message result is ignored by original
  except StopIteration:pass
def digest(w):return w.state,w.globals,w.alias,w.trace,w.counts
