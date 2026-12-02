"""Typed PEX reader/writer. Rewrites functions, never searches/replaces raw bytes."""
import struct,json,copy
from pathlib import Path
from event_pex_reader import read as independent_read
ROOT=Path(__file__).resolve().parents[1]
COUNTS=[0,3,3,3,3,3,3,3,3,3,2,2,2,2,2,3,3,3,3,3,1,2,2,3,2,3,1,3,3,3,2,2,3,3,4,4]
class Pex:
 def __init__(self,path,allow_bad_object_size=False):
  self.b=Path(path).read_bytes();self.p=0;self.e='>' if self.b[:4]==bytes.fromhex('fa57c0de') else '<';self.strings=[]
  self.magic=self.take(4);self.version=self.take(4);self.timestamp=self.take(8);self.header=[self.string() for _ in range(3)]
  self.strings=[self.string() for _ in range(self.num('H'))];self.debug=[];self.hasdebug=self.num('B')
  if self.hasdebug:
   self.debugstamp=self.take(8)
   for _ in range(self.num('H')):self.debug.append([self.ref(),self.ref(),self.ref(),self.num('B'),[self.num('H') for _ in range(self.num('H'))]])
  self.flags=[(self.ref(),self.num('B')) for _ in range(self.num('H'))];self.objects=[];self.size_errors=[]
  for _ in range(self.num('H')):
   o={'name':self.ref()};start=self.p;size=self.num('I');o.update(parent=self.ref(),doc=self.ref(),flags=self.num('I'),state=self.ref())
   o['vars']=[(self.ref(),self.ref(),self.num('I'),self.val()) for _ in range(self.num('H'))];o['props']=[]
   for _ in range(self.num('H')):
    q=[self.ref(),self.ref(),self.ref(),self.num('I'),self.num('B')]
    if q[4]&4:q.append(self.ref())
    else:
     if q[4]&1:q.append(self.function())
     if q[4]&2:q.append(self.function())
    o['props'].append(q)
   o['states']=[(self.ref(),[(self.ref(),self.function()) for _ in range(self.num('H'))]) for _ in range(self.num('H'))]
   if self.p not in [start+size,start+size+4]:
    self.size_errors.append(dict(object=o['name'],offset=start,declared=size,actual=self.p-start))
    assert allow_bad_object_size,self.size_errors[-1]
   self.objects.append(o)
  assert self.p==len(self.b) or self.b[self.p:]==bytes([13,10])*((len(self.b)-self.p)//2),(str(path),self.p,len(self.b),self.b[self.p:self.p+16].hex())
 def take(self,n):v=self.b[self.p:self.p+n];assert len(v)==n;self.p+=n;return v
 def num(self,f):return struct.unpack(self.e+f,self.take(struct.calcsize(f)))[0]
 def string(self):return self.take(self.num('H')).decode('utf8')
 def ref(self):return self.strings[self.num('H')]
 def val(self):
  t=self.num('B');return(t,self.ref() if t in [1,2] else self.num('i') if t==3 else self.num('f') if t==4 else self.num('B') if t==5 else None)
 def function(self):
  f=dict(type=self.ref(),doc=self.ref(),userflags=self.num('I'),flags=self.num('B'));f['params']=[(self.ref(),self.ref()) for _ in range(self.num('H'))];f['locals']=[(self.ref(),self.ref()) for _ in range(self.num('H'))];f['ops']=[]
  for _ in range(self.num('H')):
   op=self.num('B');a=[self.val() for _ in range(COUNTS[op])]
   if op in [23,24,25]:a.extend(self.val() for _ in range(self.val()[1]))
   f['ops'].append((op,a))
  return f
 def write(self):
  strings=list(self.strings)
  def n(f,x):return struct.pack(self.e+f,x)
  def s(x):b=x.encode('utf8');return n('H',len(b))+b
  def ref(x):
   if x not in strings:strings.append(x)
   return n('H',strings.index(x))
  def val(v):
   t,x=v;return n('B',t)+(ref(x) if t in [1,2] else n('i',x) if t==3 else n('f',x) if t==4 else n('B',x) if t==5 else b'')
  def pairs(a):return n('H',len(a))+b''.join(ref(x)+ref(y) for x,y in a)
  def fun(f):
   out=ref(f['type'])+ref(f['doc'])+n('I',f['userflags'])+n('B',f['flags'])+pairs(f['params'])+pairs(f['locals'])+n('H',len(f['ops']))
   for op,a in f['ops']:
    out+=n('B',op)+b''.join(val(v) for v in a[:COUNTS[op]])
    if op in [23,24,25]:out+=val((3,len(a)-COUNTS[op]))+b''.join(val(v) for v in a[COUNTS[op]:])
   return out
  body=n('B',self.hasdebug)
  if self.hasdebug:
   body+=self.debugstamp+n('H',len(self.debug))
   for o,st,fn,k,lines in self.debug:body+=ref(o)+ref(st)+ref(fn)+n('B',k)+n('H',len(lines))+b''.join(n('H',x) for x in lines)
  body+=n('H',len(self.flags))+b''.join(ref(x)+n('B',y) for x,y in self.flags)+n('H',len(self.objects))
  for o in self.objects:
   b=ref(o['parent'])+ref(o['doc'])+n('I',o['flags'])+ref(o['state'])+n('H',len(o['vars']))
   for name,ty,fl,v in o['vars']:b+=ref(name)+ref(ty)+n('I',fl)+val(v)
   b+=n('H',len(o['props']))
   for q in o['props']:
    b+=ref(q[0])+ref(q[1])+ref(q[2])+n('I',q[3])+n('B',q[4]);b+=ref(q[5]) if q[4]&4 else b''.join(fun(f) for f in q[5:])
   b+=n('H',len(o['states']))
   for st,funcs in o['states']:b+=ref(st)+n('H',len(funcs))+b''.join(ref(name)+fun(f) for name,f in funcs)
   body+=ref(o['name'])+n('I',len(b)+4)+b
  return self.magic+self.version+self.timestamp+b''.join(s(h) for h in self.header)+n('H',len(strings))+b''.join(s(x) for x in strings)+body

ID=lambda x:(1,x)
STR=lambda x:(2,x)
INT=lambda x:(3,x)
BOOL=lambda x:(5,int(x))
NONE=(0,None)
def call(name,obj,dest,*args):return(23,[ID(name),ID(obj),ID(dest),*args])


