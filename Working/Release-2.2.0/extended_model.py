from model import *
import copy
@dataclass(eq=False)
class VMFrame:
 props:dict
 snapshot:list=None
 def __bool__(self):return True
class ExtendedWorld(World):
 def __init__(self,**kwargs):
  super().__init__(**kwargs)
  self.state['::playerref_var']=PLAYER
  self.state['::dak_harvestrange_var']=Obj('globalvariable','range')
  self.globals['range']=100.0;self.perks=set();self.settings={};self.settingReads={}
  self.pluginName='Dynamic Activation Key - MCM';self.refs=[];self.soils={};self.containers={};self.distances={}
  self.ownDenied=set();self.nativeGetterDenied=set();self.bridge=None
 def prop(self,obj,name):
  name=name.lower()
  if isinstance(obj,VMFrame):return obj.props[name]
  if obj==SELF and name=='pluginname':return self.pluginName
  if obj in self.soils and name=='plantercontainer':return self.soils[obj]
  if obj in self.containers:return self.containers[obj][name]
  if obj==CONT and name=='planteditem':return self.plantedItem
  return super().prop(obj,name)
 def cast(self,obj,ty):
  if isinstance(obj,VMFrame):return obj
  if ty.lower()=='byohplantersoilscript' and obj in self.soils:return obj
  if ty.lower()=='byohplantercontainerscript' and obj in self.containers:return obj
  return super().cast(obj,ty)
 def globalCall(self,cls,name,args):
  if cls.lower()=='mcm':
   assert name.lower()=='getmodsettingbool';key=args[1];read=self.settingReads.get(key,0);self.settingReads[key]=read+1
   sequence=self.settings.get(key,[False]);result=sequence[min(read,len(sequence)-1)]
   self.trace.append(('MCM',args[0],key,result));return result
  if cls.lower()=='skse':return 1 if self.plugin else -1
  if cls.lower()=='game':assert name.lower()=='getplayer';self.trace.append(('GetPlayer',));return PLAYER
  if cls.lower()=='daknativecrosshair':
   if name.lower()=='extendedavailable1':return True
   if name.lower() in ['begin1','continueframe1']:return self.bridge(name,args)
   return False
  raise AssertionError((cls,name,args))
 def call(self,obj,name,args):
  name=name.lower()
  if name=='hasperk':self.trace.append(('HasPerk',obj,args[0]));return args[0] in self.perks
  if name=='addperk':self.trace.append(('AddPerk',obj,args[0]));self.perks.add(args[0]);return None
  if name=='removeperk':self.trace.append(('RemovePerk',obj,args[0]));self.perks.discard(args[0]);return None
  if name in ['registerformenu','registerforcrosshairref']:self.trace.append((name,obj,*args));return None
  if name=='getparentcell':self.trace.append(('GetParentCell',obj));return Obj('cell','cell')
  if name=='getnumrefs':self.trace.append(('GetNumRefs',obj,*args));return len(self.refs)
  if name=='getnthref':self.trace.append(('GetNthRef',obj,*args));return self.refs[args[0]]
  if name=='getdistance':self.trace.append(('GetDistance',obj,*args));return self.distances.get(args[0],10.0)
  return super().call(obj,name,args)
class ExtendedMachine(Machine):
 def execute(self,name,args):
  f=self.functions[name.lower()];local={n.lower():v for (n,t),v in zip(f['params'],args)};types={**self.varTypes,**{n.lower():t.lower() for n,t in f['params']+f['locals']}}
  for n,t in f['locals']:local[n.lower()]=False if t.lower()=='bool' else 0 if t.lower()=='int' else 0.0 if t.lower()=='float' else '' if t.lower()=='string' else None
  def value(v):
   tag,x=v
   if tag!=1:return x
   key=x.lower()
   if key=='self':return SELF
   if key in local:return local[key]
   assert key in self.w.state,('unknown',name,x)
   return self.w.state[key]
  def assign(v,x):
   key=v[1].lower()
   if key in self.w.state:self.w.state[key]=x
   else:local[key]=x
  pc=0
  while pc<len(f['ops']):
   op,a=f['ops'][pc];nextpc=pc+1
   if hasattr(self.w,'before_step'):self.w.before_step(name,pc)
   if op==0:pass
   elif op==13:assign(a[0],value(a[1]))
   elif op==14:assign(a[0],self.w.cast(value(a[1]),types[a[0][1].lower()]))
   elif op in [1,3]:assign(a[0],ctypes.c_int32(value(a[1])+(1 if op==1 else -1)*value(a[2])).value)
   elif op==10:assign(a[0],not truth(value(a[1])))
   elif op in [15,16,17,18,19]:
    x,y=value(a[1]),value(a[2]);cmp=compare_float(x,y) if isinstance(x,float) and isinstance(y,float) else 0 if x==y else -1 if op in [16,17,18,19] and x<y else 1
    assign(a[0],{15:cmp==0,16:cmp<0,17:cmp<=0,18:cmp>0,19:cmp>=0}[op])
   elif op==20:nextpc=pc+value(a[0])
   elif op in [21,22]:
    if truth(value(a[0]))==(op==21):nextpc=pc+value(a[1])
   elif op==26:return value(a[0])
   elif op==28:
    receiver=value(a[1]);prop=a[0][1].lower()
    if receiver==SELF and prop!='pluginname':
     getter=prop+'.get';result=(yield from self.execute(getter,[])) if getter in self.functions else self.w.state['::'+prop+'_var']
    else:result=self.w.prop(receiver,prop)
    assign(a[2],result)
   elif op==29:
    receiver=value(a[1]);assert isinstance(receiver,VMFrame);receiver.props[a[0][1].lower()]=value(a[2])
   elif op==30:assign(a[0],[None]*value(a[1]))
   elif op==33:value(a[0])[value(a[1])]=value(a[2])
   elif op==23:
    method=a[0][1];receiver=value(a[1]);actual=[value(x) for x in a[3:]]
    if receiver==SELF and method.lower() in self.functions:result=yield from self.execute(method,actual)
    elif method.lower()=='show':self.w.trace.append(('Show',receiver,*actual));result=yield ('Show',receiver)
    else:result=self.w.call(receiver,method,actual)
    assign(a[2],result)
   elif op==25:assign(a[2],self.w.globalCall(a[0][1],a[1][1],[value(x) for x in a[3:]]))
   else:raise AssertionError((name,pc,op))
   pc=nextpc
  return None
 def run(self,name,args):
  gen=self.execute(name,args)
  try:
   next(gen)
   while True:gen.send(-1)
  except StopIteration as done:return done.value
def extendedDigest(w,result=None):return w.state,w.globals,w.perks,w.trace,w.counts,w.settingReads,result
