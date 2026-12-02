import struct
class QuestVMAD:
 def __init__(self,b):
  self.b=b;self.p=0;self.scripts=[];self.properties=[]
  self.version=self.num('H');self.fmt=self.num('H');assert self.version in [3,4,5] and self.fmt in [1,2]
  self.block(self.num('H'),'record')
  self.extra=self.num('B');fragments=self.num('H');self.file=self.string()
  for _ in range(fragments):self.take(9);self.string();self.string()
  for i in range(self.num('H')):
   owner=self.take(8).hex();version=self.num('H');fmt=self.num('H');assert version in [3,4,5] and fmt in [1,2]
   self.block(self.num('H'),'alias:'+str(i)+':'+owner,fmt)
  assert self.p==len(b),(self.p,len(b))
 def take(self,n):
  assert 0<=n<=len(self.b)-self.p
  out=self.b[self.p:self.p+n];self.p+=n;return out
 def num(self,f):return struct.unpack('<'+f,self.take(struct.calcsize('<'+f)))[0]
 def string(self):return self.take(self.num('H')).decode('utf8')
 def value(self,t,fmt):
  if t==0:return None
  if t==1:
   b=self.take(8);return dict(raw=b.hex(),form=struct.unpack_from('<I',b,4 if fmt==2 else 0)[0])
  if t==2:return self.string()
  if t==3:return self.num('i')
  if t==4:return self.num('f')
  if t==5:return self.num('B')
  if 11<=t<=15:return [self.value(t-10,fmt) for _ in range(self.num('I'))]
  raise ValueError(t)
 def block(self,count,context,fmt=None):
  fmt=fmt or self.fmt
  for _ in range(count):
   script=self.string();status=self.num('B');countAt=self.p;num=self.num('H');item=dict(script=script,status=status,countAt=countAt,count=num,context=context);self.scripts.append(item)
   for _ in range(num):
    start=self.p;name=self.string();typ=self.num('B');flags=self.num('B');value=self.value(typ,fmt)
    self.properties.append(dict(script=script,context=context,name=name,type=typ,flags=flags,value=value,start=start,end=self.p,countAt=countAt,count=num))
