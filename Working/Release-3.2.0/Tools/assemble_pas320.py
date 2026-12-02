"""Structured assembler for the official Skyrim compiler PAS output.
No instruction rewriting. Validated against the independent PEX parser.
"""
from pathlib import Path
import re,json,struct
from pex_writer import Pex,COUNTS
from pex_reader import read
OPS='nop iadd fadd isubtract fsubtract imultiply fmultiply idivide fdivide imod not inegate fnegate assign cast compareeq comparelt comparelte comparegt comparegte jump jumpt jumpf callmethod callparent callstatic return strcat propget propset arraycreate arraylength arraygetelement arraysetelement arrayfindelement arrayrfindelement'.split()
def operand(t):
 if t.startswith('"'):return (2,json.loads(t))
 if t.lower()=='none':return (0,None)
 if t.lower() in ['true','false']:return (5,int(t.lower()=='true'))
 if re.fullmatch(r'-?\d+',t):return (3,int(t))
 if re.fullmatch(r'-?(?:\d+\.\d*|\d*\.\d+)(?:e[+-]?\d+)?',t,re.I):return (4,struct.unpack('f',struct.pack('f',float(t)))[0])
 return (1,t)
def assemble(path,out):
 p=Pex.__new__(Pex);p.e='>';p.magic=bytes.fromhex('fa57c0de');p.version=struct.pack('>BBH',3,2,1)
 p.timestamp=b'\0'*8;p.header=[path.stem+'.psc','DHS','Local'];p.strings=[];p.hasdebug=1;p.debugstamp=b'\0'*8;p.debug=[];p.flags=[];p.objects=[]
 obj=None;var=None;prop=None;state=None;f=None;code=False;lineNo=0
 expected=[]
 for line in path.read_text(encoding='utf-8-sig').splitlines():
  tokens=re.findall(r'"(?:\\.|[^"\\])*"|;.*|[^\s;]+',line.strip())
  t=[x for x in tokens if not x.startswith(';')]
  if not t:continue
  k=t[0].lower()
  if k=='.source':p.header[0]=json.loads(t[1])
  elif k=='.compiletime':p.timestamp=struct.pack('>Q',int(t[1]))
  elif k=='.modifytime':p.debugstamp=struct.pack('>Q',int(t[1]))
  elif k=='.user':p.header[1]=json.loads(t[1])
  elif k=='.computer':p.header[2]=json.loads(t[1])
  elif k=='.flag':p.flags.append((t[1],int(t[2])))
  elif k=='.object':
   obj=dict(name=t[1],parent=t[2] if len(t)>2 else '',doc='',flags=0,state='',vars=[],props=[],states=[]);p.objects.append(obj)
  elif k=='.variable':var=[t[1],t[2],0,(0,None)]
  elif k=='.initialvalue':var[3]=operand(t[1])
  elif k=='.endvariable':obj['vars'].append(tuple(var));var=None
  elif k=='.property':
   assert t[3:] in [[],['auto']],t
   prop=[t[1],t[2],'',0,7,''] if t[3:] else [t[1],t[2],'',0,0]
  elif k=='.autovar':prop[5]=t[1]
  elif k=='.endproperty':obj['props'].append(prop);prop=None
  elif k=='.autostate':obj['state']=t[1] if len(t)>1 else ''
  elif k=='.state':state=(t[1] if len(t)>1 else '',[]);obj['states'].append(state)
  elif k=='.function':
   f=dict(type='None',doc='',userflags=0,flags=(1 if 'static' in t else 0)|(2 if 'native' in t else 0),params=[],locals=[],ops=[])
   functionName=t[1]
   if prop is not None:
    assert functionName.lower() in ['get','set']
    prop[4]|=1 if functionName.lower()=='get' else 2;prop.append(f)
    parsedName=prop[0]+'.'+functionName.lower()
   else:state[1].append((t[1],f));parsedName=t[1]
   source=[];labels={};lines=[];lineNo=0
  elif k=='.return':f['type']=t[1]
  elif k=='.param':f['params'].append((t[1],t[2]))
  elif k=='.local':f['locals'].append((t[1],t[2]))
  elif k=='.userflags':
   if f is not None:f['userflags']=int(t[1])
   elif var is not None:var[2]=int(t[1])
   elif prop is not None:prop[3]=int(t[1])
   elif obj is not None:obj['flags']=int(t[1])
  elif k=='.docstring':
   if f is not None:f['doc']=json.loads(t[1])
   elif prop is not None:prop[2]=json.loads(t[1])
   elif obj is not None:obj['doc']=json.loads(t[1])
  elif k=='.code':code=True
  elif k=='.endcode':code=False
  elif k=='.endfunction':
   for i,tt in enumerate(source):
    op=OPS.index(tt[0].lower());a=[operand(x) for x in tt[1:]]
    if op in [20,21,22]:
     slot=0 if op==20 else 1;a[slot]=(3,labels[tt[slot+1]]-i)
    assert len(a)>=COUNTS[op] if op in [23,24,25] else len(a)==COUNTS[op],tt
    f['ops'].append((op,a))
   p.debug.append([obj['name'],'' if prop is not None else state[0],prop[0] if prop is not None else functionName,(1 if functionName.lower()=='get' else 2) if prop is not None else 0,lines])
   expected.append((parsedName,f.copy()));f=None
  elif code:
   if t[0].endswith(':'):labels[t[0][:-1]]=len(source)
   else:
    m=re.search(r';@line (\d+)',line)
    if m:lineNo=int(m[1])
    source.append(t);lines.append(lineNo)
  elif k not in ['.info','.endinfo','.userflagsref','.enduserflagsref','.objecttable','.endobjecttable','.variabletable','.endvariabletable','.propertytable','.endpropertytable','.statetable','.endstatetable','.paramtable','.endparamtable','.localtable','.endlocaltable','.endstate','.endobject']:
   raise ValueError('Unknown PAS directive: '+line)
 out.write_bytes(p.write());j=read(out)
 assert Pex(out).write()==out.read_bytes()
 assert len(expected)==len(j['functions'])
 for (name,f),actual in zip(expected,j['functions']):
  assert name==actual['name']
  for key in ['type','params','locals','ops','flags','userflags','doc']:assert f[key]==actual[key],(name,key)
 return dict(file=out.name,functions=len(expected),instructions=sum(len(f['ops']) for _,f in expected),allInstructionsMatchPAS=True)
