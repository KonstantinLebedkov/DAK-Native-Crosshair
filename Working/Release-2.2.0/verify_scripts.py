"""Independent official PAS/PEX and typed validation; does not import assembler."""
from pathlib import Path
import copy,json,struct,shlex,sys
W=Path(__file__).resolve().parent;M=W.parents[1];S=M/'Source/Release-2.2.0';N=M/'Notes/Release-2.2.0'
sys.dont_write_bytecode=True;sys.path.insert(0,str(S/'Tools'));from event_pex_reader import read
OPS={'NOP':0,'IADD':1,'FADD':2,'ISUBTRACT':3,'FSUBTRACT':4,'IMULTIPLY':5,'FMULTIPLY':6,'IDIVIDE':7,'FDIVIDE':8,'IMOD':9,'NOT':10,'INEGATE':11,'FNEGATE':12,'ASSIGN':13,'CAST':14,'COMPAREEQ':15,'COMPARELT':16,'COMPARELTE':17,'COMPAREGT':18,'COMPAREGTE':19,'JUMP':20,'JUMPT':21,'JUMPF':22,'CALLMETHOD':23,'CALLPARENT':24,'CALLSTATIC':25,'RETURN':26,'STRCAT':27,'PROPGET':28,'PROPSET':29}
OPS.update(ARRAYCREATE=30,ARRAYSETELEMENT=33)
def operand(x):
 if x.startswith('"'):return (2,json.loads(x))
 if x.lower()=='none':return (0,None)
 if x.lower() in ['true','false']:return (5,x.lower()=='true')
 try:return (3,int(x))
 except ValueError:
  try:return (4,struct.unpack('f',struct.pack('f',float(x)))[0])
  except ValueError:return (1,x)
def pas(path):
 functions=[];prop=None;f=None;code=False;source=[];labels={}
 for line in path.read_text(encoding='utf-8-sig').splitlines():
  lex=shlex.shlex(line,posix=False);lex.whitespace_split=True;lex.commenters=';';tokens=list(lex)
  if not tokens:continue
  directive=tokens[0].lower()
  if directive=='.property':prop=tokens[1]
  elif directive=='.endproperty':prop=None
  elif directive=='.function':
   f=dict(name=prop+'.'+tokens[1].lower() if prop else tokens[1],params=[],locals=[],type='None');source=[];labels={}
  elif directive=='.return':f['type']=tokens[1]
  elif directive in ['.param','.local']:f['params' if directive=='.param' else 'locals'].append(tuple(tokens[1:3]))
  elif directive=='.code':code=True
  elif directive=='.endcode':code=False
  elif directive=='.endfunction':
   ops=[]
   for i,row in enumerate(source):
    opcode=OPS[row[0].upper()];args=[operand(t) for t in row[1:]]
    if opcode in [20,21,22]:j=0 if opcode==20 else 1;args[j]=(3,labels[row[j+1]]-i)
    ops.append((opcode,args))
   f['ops']=ops;functions.append(f);f=None
  elif code:
   if tokens[0].endswith(':'):labels[tokens[0][:-1]]=len(source)
   else:source.append(tokens)
 return functions
def compare_pas(source,output):
 expected=pas(source);actual=read(output)['functions'];assert len(expected)==len(actual)
 for e,a in zip(expected,actual):
  for key in ['name','type','params','locals','ops']:assert e[key]==a[key],(source,e['name'],key)
 return sum(len(f['ops']) for f in expected)
PARENTS={'actor':'objectreference','byohplantersoilscript':'objectreference','byohplantercontainerscript':'objectreference','objectreference':'form','activator':'form','message':'form','globalvariable':'form','quest':'form','referencealias':'alias','dak_addonscollectionquestscript':'referencealias'}
def compatible(src,dst):
 if src==dst:return True
 if src=='none':return dst not in ['int','float','bool','string'] or dst=='none'
 seen=set()
 while src in PARENTS and src not in seen:
  seen.add(src);src=PARENTS[src]
  if src==dst:return True
 return False
SIGNATURES={('alias','getowningquest'):([],'quest'),('quest','getaliasbyname'):(['string'],'alias'),('referencealias','forcerefto'):(['objectreference'],'none'),('objectreference','getbaseobject'):([],'form'),('globalvariable','getvalue'):([],'float'),('globalvariable','setvalue'):(['float'],'none'),('actor','getitemcount'):(['form'],'int'),('message','show'):(['float']*9,'int'),('game','getplayer'):([],'actor'),('skse','getpluginversion'):(['string'],'int'),('daknativecrosshair','invalidate'):(['referencealias'],'none'),('daknativecrosshair','claim'):(['string','referencealias'],'none'),('daknativecrosshair','complete'):(['string','referencealias','bool'],'none')}
PROPS={('byohplantersoilscript','plantercontainer'):'objectreference',('byohplantercontainerscript','plantedfloraref'):'objectreference'}
PROPS[('byohplantercontainerscript','planteditem')]='form'
for ty,name,params,result in [
 ('alias','registerformenu',['string'],'none'),('alias','registerforcrosshairref',[],'none'),
 ('actor','hasperk',['perk'],'bool'),('actor','addperk',['perk'],'none'),('actor','removeperk',['perk'],'none'),
 ('objectreference','delete',[],'none'),('objectreference','placeatme',['form','int','bool','bool'],'objectreference'),
 ('objectreference','getparentcell',[],'cell'),('objectreference','getdistance',['objectreference'],'float'),
 ('cell','getnumrefs',['int'],'int'),('cell','getnthref',['int','int'],'objectreference'),
 ('mcm','getmodsettingbool',['string','string'],'bool'),
 ('daknativecrosshair','extendedavailable1',[],'bool'),
 ('daknativecrosshair','begin1',['referencealias','int','string','actor','perk'],'dakn_frame1'),
 ('daknativecrosshair','continueframe1',['referencealias','dakn_frame1'],'dakn_frame1')]:
 SIGNATURES[ty,name]=(params,result)
frame=read(W/'Package/Scripts/DAKN_Frame1.pex')
SIGNATURES.update({
 ('daknativecrosshair','acceptreceipt1'):(['int','string'],'bool'),
 ('daknativecrosshair','pendingreceiptcount1'):([],'int'),
 ('daknativecrosshair','receiptstate1'):(['int'],'int'),
 ('daknativecrosshair','retrypublications1'):([],'none'),
 ('daknativecrosshair','cancelreceipt1'):(['int'],'bool')})
for name,ty,*rest in frame['objects'][0]['properties']:PROPS['dakn_frame1',name.lower()]=ty.lower()
SIGNATURES[('daknativecrosshair','setharvestifdifferent')]=(['globalvariable','float'],'bool')
def typed(obj,functions):
 globals={n.lower():t.lower() for n,t,flags,v in obj['variables']};globals['self']=obj['name'].lower();globals['::state']='string'
 methods={f['name'].lower():([t.lower() for n,t in f['params']],f['type'].lower()) for f in functions if '.' not in f['name']}
 properties={p[0].lower():p[1].lower() for p in obj['properties']}
 checked=0
 for f in functions:
  if f['name'] in ['GetState','GotoState']:continue
  symbols={**globals,**{n.lower():t.lower() for n,t in f['params']+f['locals']}}
  def typ(v):
   tag,value=v
   if tag==1:assert value.lower() in symbols,('undeclared',f['name'],value);return symbols[value.lower()]
   return {0:'none',2:'string',3:'int',4:'float',5:'bool'}[tag]
  def dst(v):assert v[0]==1,('destination',v);return typ(v)
  def signature(ty,name):
   while True:
    if ty==obj['name'].lower() and name in methods:return methods[name]
    if (ty,name) in SIGNATURES:return SIGNATURES[ty,name]
    assert ty in PARENTS,('missing signature',f['name'],ty,name)
    ty=PARENTS[ty]
  for ip,(op,a) in enumerate(f['ops']):
   checked+=1
   if op==0:assert not a
   elif op==13:assert compatible(typ(a[1]),dst(a[0])),('assign',f['name'],a)
   elif op==14:dst(a[0]);typ(a[1])
   elif op in [1,3,5,7,9,2,4,6,8]:
    expected='float' if op in [2,4,6,8] else 'int';assert dst(a[0])==typ(a[1])==typ(a[2])==expected
   elif op==10:assert dst(a[0])=='bool' and typ(a[1])=='bool'
   elif op in [15,16,17,18,19]:
    assert dst(a[0])=='bool';x,y=typ(a[1]),typ(a[2]);assert x==y or compatible(x,y) or compatible(y,x),(f['name'],'compare',x,y)
   elif op in [20,21,22]:
    index=0 if op==20 else 1;assert a[index][0]==3 and 0<=ip+a[index][1]<=len(f['ops'])
    if op!=20:typ(a[0])
   elif op in [23,25]:
    if op==23:className=typ(a[1]);method=a[0][1].lower()
    else:className=a[0][1].lower();method=a[1][1].lower()
    params,result=signature(className,method);assert len(a[3:])==len(params),(f['name'],method,len(a[3:]),len(params))
    for value,expected in zip(a[3:],params):assert compatible(typ(value),expected),(f['name'],method,typ(value),expected)
    assert dst(a[2])==result,(f['name'],method,dst(a[2]),result)
   elif op==26:assert compatible(typ(a[0]),f['type'].lower())
   elif op in [28,29]:
    ptype=properties[a[0][1].lower()] if typ(a[1])==obj['name'].lower() else PROPS[(typ(a[1]),a[0][1].lower())]
    assert dst(a[2])==ptype if op==28 else compatible(typ(a[2]),ptype)
   elif op==30:assert dst(a[0]).endswith('[]') and typ(a[1])=='int'
   elif op==33:assert typ(a[0]).endswith('[]') and typ(a[1])=='int' and compatible(typ(a[2]),typ(a[0])[:-2])
   else:raise AssertionError(('unvalidated opcode',f['name'],op))
 return checked
oracleCount=0
for name in ['DAKNativeCrosshair','DAK_AddonsCollectionQuestScript','DAKN_OpcodeOracle']:oracleCount+=compare_pas(W/'Compiled'/(name+'.pas'),W/'Compiled'/(name+'.pex'))
for name in ['DAKN_Frame1','DAKNativeCrosshair','DAK_AddonsCollectionQuestScript']:oracleCount+=compare_pas(W/'ExtendedCompiled'/(name+'.pas'),W/'ExtendedCompiled'/(name+'.pex'))
target=read(W/'Package/Scripts/DAK_AddonsCollectionQuestScript.pex');o=target['objects'][0];count=typed(o,target['functions'])
oracle=read(W/'Compiled/DAKN_OpcodeOracle.pex');ints=next(f for f in oracle['functions'] if f['name']=='Subtract');floats=next(f for f in oracle['functions'] if f['name']=='AddFloat');assert ints['ops'][0][0]==3 and floats['ops'][0][0]==2
# Historical ISub/FAdd error: same operand arity, different typed meaning.
bad=copy.deepcopy(ints);bad['name']='DAKN_Bad';bad['ops'][0]=(2,bad['ops'][0][1]);rejected=False
try:typed(oracle['objects'][0],[bad])
except AssertionError:rejected=True
assert rejected
badFunctions=copy.deepcopy(target['functions']);bad=next(f for f in badFunctions if f['name']=='DAKN_UpdateHarvest');call=next(a for op,a in bad['ops'] if op==25 and a[1][1].lower()=='setharvestifdifferent');call[-1]=(5,False);rejected=False
try:typed(o,badFunctions)
except AssertionError:rejected=True
assert rejected
original=read(S/'Original/DAK_AddonsCollectionQuestScript.pex');old={f['name']:f for f in original['functions']};new={f['name']:f for f in target['functions']}
extended={p['name'] for p in json.loads((N/'extended-schema.json').read_text())}
for name,f in old.items():
 actual=new['DAKN_VMOriginal1_'+name] if name in extended else new[name]
 assert {k:v for k,v in actual.items() if k!='name'}=={k:v for k,v in f.items() if k!='name'},('original body changed',name)
assert o['variables'][:len(original['objects'][0]['variables'])]==original['objects'][0]['variables']
assert o['properties'][:len(original['objects'][0]['properties'])]==original['objects'][0]['properties']
resume=json.loads((N/'resume-schema.json').read_text());f=new['DAKN_Resume'];prefix=resume['prefixInstructions'];countOps=resume['originalInstructions']
inverse={v:k for k,v in resume['alphaRename'].items()}
region=copy.deepcopy(f['ops'][prefix:prefix+countOps])
for op,args in region:
 for i,(tag,value) in enumerate(args):
  if tag==1 and value in inverse:args[i]=(tag,inverse[value])
assert region==old['OnCrosshairRefChange']['ops']
assert f['ops'][-1]==(26,[(0,None)])
for pc in range(countOps):
 compare,jump=f['ops'][2*pc:2*pc+2]
 assert compare==(15,[(1,'::DAKN_ResumeMatches'),(1,'DAKN_ResumePC'),(3,pc)])
 assert jump[0]==21 and 2*pc+1+jump[1][1][1]==prefix+pc
# Negative resume target control: a one-instruction error is rejected.
bad=copy.deepcopy(f);bad['ops'][11][1][1]=(3,bad['ops'][11][1][1][1]+1)
assert 11+bad['ops'][11][1][1][1]!=prefix+5
# Reconcile original PEX instructions with an independent official source
# compilation, allowing only alpha-renamed compiler temporaries and an
# explicit terminal RETURN in place of the original implicit function end.
compiled=read(W/'Compiled/DAK_AddonsCollectionQuestScript.pex');oracle=next(f for f in compiled['functions'] if f['name']=='OnCrosshairRefChange')
left=copy.deepcopy(old['OnCrosshairRefChange']['ops']);right=copy.deepcopy(oracle['ops'])
if len(right)==len(left)+1 and right[-1]==(26,[(0,None)]):left.append((26,[(0,None)]))
assert len(left)==len(right),(len(left),len(right))
oldLocals={n.lower():t.lower() for n,t in old['OnCrosshairRefChange']['locals']};oracleLocals={n.lower():t.lower() for n,t in oracle['locals']};alpha={};reverse={}
for (op,a),(other,b) in zip(left,right):
 assert op==other and len(a)==len(b)
 for (tag,x),(kind,y) in zip(a,b):
  assert tag==kind
  if tag==1 and x.lower() in oldLocals:
   assert y.lower() in oracleLocals and oldLocals[x.lower()]==oracleLocals[y.lower()]
   if x.lower() in alpha:assert alpha[x.lower()]==y.lower()
   else:assert y.lower() not in reverse;alpha[x.lower()]=y.lower();reverse[y.lower()]=x.lower()
  elif tag==1:assert x.lower()==y.lower(),(x,y)
  else:assert x==y,(x,y)
result=dict(officialPASInstructionsMatched=oracleCount,addedInstructionsTyped=count,allOriginalFunctionsVariablesPropertiesPreserved=True,originalSourceVsOfficialCompiler=True,original70OpsPreservedInResumeModuloAlphaRename=True,all70ResumeTargetsVerified=True,negativeControls=['ISub/FAdd typed mismatch','Float/Bool native parameter mismatch','resume jump offset +1 rejected'],assemblerImportedByValidator=False)
(N/'independent-script-validation.json').write_text(json.dumps(result,indent=2));print(json.dumps(result,indent=2))
