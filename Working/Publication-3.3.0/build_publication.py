from pathlib import Path
import argparse,zipfile,json,hashlib,struct,xml.etree.ElementTree as E,re,shutil

W=Path(__file__).resolve().parent;M=W.parents[1];N=M/'Notes/Publication-3.3.0'
O=M/'Output/Publication-3.3.0';NAME='Optimization - DAK AC (Native Crosshair)';VERSION='3.3.0'
LANGS=['english','french','italian','german','spanish','russian','polish','chinese','japanese','portuguese']
sha=lambda b:hashlib.sha256(b).hexdigest()

def read_tree(p):
 if p.is_dir():return {f.relative_to(p).as_posix():f.read_bytes() for f in p.rglob('*') if f.is_file()}
 with zipfile.ZipFile(p) as z:
  assert z.testzip() is None
  return {n:z.read(n) for n in z.namelist() if not n.endswith('/')}

def dll_metadata(b):
 pe=struct.unpack_from('<I',b,0x3c)[0];assert b[pe:pe+4]==b'PE\0\0'
 machine,count,_,_,_,size,_=struct.unpack_from('<HHIIIHH',b,pe+4);assert machine==0x8664
 opt=pe+24;assert struct.unpack_from('<H',b,opt)[0]==0x20b
 sections=[struct.unpack_from('<IIII',b,opt+size+i*40+8) for i in range(count)]
 def off(rva):
  for vs,va,rs,rp in sections:
   if va<=rva<va+max(vs,rs):return rp+rva-va
  raise ValueError(hex(rva))
 export=off(struct.unpack_from('<I',b,opt+112)[0]);names=struct.unpack_from('<I',b,export+24)[0];fa,na,oa=struct.unpack_from('<III',b,export+28)
 for i in range(names):
  at=off(struct.unpack_from('<I',b,off(na)+4*i)[0]);name=b[at:b.index(b'\0',at)]
  if name==b'SKSEPlugin_Version':
   ordinal=struct.unpack_from('<H',b,off(oa)+2*i)[0];v=off(struct.unpack_from('<I',b,off(fa)+4*ordinal)[0]);break
 else:raise ValueError('No SKSEPlugin_Version')
 assert struct.unpack_from('<II',b,v)==(1,0x03030000)
 unpack=lambda x:'.'.join(map(str,[(x>>24)&255,(x>>16)&255,(x>>4)&4095,x&15]))
 return {'version':unpack(struct.unpack_from('<I',b,v+4)[0]),'runtimeList':[unpack(x) for x in struct.unpack_from('<16I',b,v+0x30c) if x],'minimumSKSE':unpack(struct.unpack_from('<I',b,v+0x34c)[0]),'flags':struct.unpack_from('<II',b,v+0x304)}

def strings(data,dl):
 count,size=struct.unpack_from('<II',data);start=8+count*8;assert start+size==len(data)
 result={}
 for i in range(count):
  key,offset=struct.unpack_from('<II',data,8+8*i);pos=start+offset
  assert key not in result and start<=pos<len(data)
  if dl:
   length=struct.unpack_from('<I',data,pos)[0];raw=data[pos+4:pos+4+length];assert len(raw)==length and raw.endswith(b'\0')
  else:raw=data[pos:data.index(b'\0',pos)+1]
  result[key]=raw[:-1].decode('utf-8');assert result[key]
 return result

def write_xml(root):return E.tostring(root,encoding='utf-8',xml_declaration=False).replace(b'\n',b'')

def build(localization,completion):
 assert completion.is_file(),'The localization completion report is required before final packaging.'
 assert json.loads(completion.read_text(encoding='utf-8-sig'))['status']=='complete','Localization completion must be recorded.'
 local=read_tree(localization);lower={k.lower():v for k,v in local.items()}
 baseline_dir=M/'Source/Publication-3.3.0/CurrentGameFiles'
 template_dir=M/'Source/Publication-3.3.0/PublicationTemplate'
 baseline=read_tree(baseline_dir if baseline_dir.exists() else M/'Output/Optimization-Dynamic-Activation-Key-Native-Crosshair-3.2.0.zip')
 prior=read_tree(template_dir if template_dir.exists() else M/'Output/Publication-2.3.0'/f'{NAME}-2.3.0.zip')
 esp='Dynamic Activation Key - Addons Collection.esp';assert prior[esp]==baseline[esp]
 common={k:v for k,v in baseline.items() if k.startswith('Scripts/') or k==esp}
 if esp.lower() in lower:assert lower[esp.lower()]==baseline[esp]
 language_manifest={};tables={}
 for lang in LANGS:
  for suffix,dl in [('strings',False),('dlstrings',True)]:
   name=f'Strings/Dynamic Activation Key - Addons Collection_{lang}.{suffix}'
   data=lower[name.lower()];table=strings(data,dl);tables[(lang,suffix)]=table
   common[name]=data;language_manifest[name]=sha(data)
  name=f'interface/translations/Dynamic Activation Key - MCM_{lang}.txt';data=lower[name.lower()]
  rows=[line.split('\t',1) for line in data.decode('utf-16').splitlines() if line.startswith('$')]
  assert len(rows)==89 and len(dict(rows))==89 and all(len(r)==2 and r[1].strip() for r in rows),(lang,len(rows))
  keys={r[0] for r in rows}
  if lang=='english':english_keys=keys
  else:assert keys==english_keys
  common[name]=data;language_manifest[name]=sha(data)
 for lang in LANGS:
  for suffix in ['strings','dlstrings']:assert tables[(lang,suffix)].keys()==tables[('english',suffix)].keys()
  assert sum(len(tables[(lang,s)]) for s in ['strings','dlstrings'])==53
 common['fomod/header.png']=prior['fomod/header.png'];common['LICENSES.txt']=local.get('LICENSES.txt',prior['LICENSES.txt'])
 common.update({k:v for k,v in local.items() if k.startswith('Notices/')})
 common['LICENSES.txt']=common['LICENSES.txt'].replace(b'3.2.0 publication package',b'3.3.0 publication package')
 packages=[]
 for runtime,skse,builddir in [('1.6.1170','2.2.8','P330-B1170'),('1.7.104','2.3.1','P330-B17104')]:
  label=NAME+' - Skyrim '+runtime
  short=f'Native crosshair and planting-menu handling for DAK Addons Collection. Skyrim {runtime}, SKSE {skse}. New game required.'
  requirements=f'Requires Skyrim Special Edition {runtime} with all three DLCs, SKSE64 {skse}, Address Library for Skyrim {runtime}, Dynamic Activation Key, DAK MCM, and Addons Collection 2.3.0. New game required.'
  warning=('Version 3.3.0 has NOT been tested in-game on Skyrim 1.6.1170. Earlier testing for this runtime was limited to package 2.3.0. The current build passed offline address, hook, ABI and automated checks; these do not replace an in-game test.' if runtime=='1.6.1170' else 'The underlying 3.2.0 code has partial in-game validation on Skyrim 1.7.104. Full gameplay, save/load and performance validation remain incomplete; this publication DLL was rebuilt with explicit SKSE requirements.')
  description=short+'\n\n'+requirements+'\n\n'+warning
  rebuilt=M/f'Working/Build-3.3.0-{runtime}/Release/DAKNativeCrosshair.dll'
  package=dict(common);dll=(rebuilt if rebuilt.exists() else M/f'Working/{builddir}/Release/DAKNativeCrosshair.dll').read_bytes();metadata=dll_metadata(dll)
  assert metadata['runtimeList']==[runtime+'.0'] and metadata['minimumSKSE']==skse+'.0' and metadata['flags']==(2,5),metadata
  package['SKSE/Plugins/DAKNativeCrosshair.dll']=dll
  info=E.Element('fomod');E.SubElement(info,'Name').text=label;E.SubElement(info,'Author').text='EvilCreator';E.SubElement(info,'Version',MachineVersion=VERSION).text=VERSION;E.SubElement(info,'Description').text=description
  package['fomod/info.xml']=write_xml(info)
  config=E.Element('config',{'xmlns:xsi':'http://www.w3.org/2001/XMLSchema-instance','xsi:noNamespaceSchemaLocation':'http://qconsulting.ca/fo3/ModConfig5.0.xsd'})
  E.SubElement(config,'moduleName').text=label;E.SubElement(config,'moduleImage',path='fomod/header.png',showImage='true',showFade='false',height='150')
  dependencies=E.SubElement(config,'moduleDependencies',operator='And');E.SubElement(dependencies,'gameDependency',version=runtime);E.SubElement(dependencies,'foseDependency',version=skse)
  required=E.SubElement(config,'requiredInstallFiles')
  game=sorted(k for k in package if not k.startswith(('fomod/','Notices/')) and k!='LICENSES.txt')
  assert len(game)==38
  for name in game:E.SubElement(required,'file',source=name.replace('/','\\'),destination=name.replace('/','\\'))
  package['fomod/ModuleConfig.xml']=write_xml(config)
  old=json.loads(prior['vortex_override_instructions.json']);attributes={x['key']:x['value'] for x in old if x['type']=='attribute'}
  attributes.update(customFileName=label,logicalFileName=NAME,version=VERSION,description=description,shortDescription=short)
  package['vortex_override_instructions.json']=json.dumps([{'type':'attribute','source':'metadata.'+k,'key':k,'value':v} for k,v in attributes.items()],ensure_ascii=False,indent=2).encode('utf-8')
  folder=W/('Package-'+runtime);folder.mkdir(exist_ok=True)
  assert not list(folder.rglob('*')),'Preserve previously staged package; use an empty directory.'
  for name,data in package.items():p=folder/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
  O.mkdir(parents=True,exist_ok=True);archive=O/f'{NAME}-{VERSION}-Skyrim-{runtime}.zip'
  with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
   for name,data in sorted(package.items()):
    info=zipfile.ZipInfo(name,(2026,12,2,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED;z.writestr(info,data,compresslevel=9)
  final=read_tree(archive);assert final==package
  assert not any(n.lower().endswith(('.log','.md','.json')) and n!='vortex_override_instructions.json' and not n.startswith('Notices/') for n in final)
  E.fromstring(final['fomod/info.xml']);E.fromstring(final['fomod/ModuleConfig.xml'])
  assert dll_metadata(final['SKSE/Plugins/DAKNativeCrosshair.dll'])==metadata
  for name,data in common.items():assert final[name]==data
  packages.append({'runtime':runtime,'skse':skse,'archive':str(archive.resolve()),'bytes':archive.stat().st_size,'sha256':sha(archive.read_bytes()),'dll':metadata,'dllSHA256':sha(dll),'gameFiles':game,'archiveEntries':len(final),'description':description,'localizedResourceSHA256':language_manifest})
 assert all(packages[0]['localizedResourceSHA256'][n]==packages[1]['localizedResourceSHA256'][n] for n in language_manifest)
 result={'version':VERSION,'localizationSource':str(localization.resolve()),'localizationCompletionReport':str(completion.resolve()),'localizationCompletionSHA256':sha(completion.read_bytes()),'packages':packages,'installed':False,'deployed':False,'uploaded':False,'requiresNewGame':True}
 (N/'package-validation.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
 print(json.dumps({k:v for k,v in result.items() if k!='packages'}|{'packages':[{k:v for k,v in p.items() if k not in ['localizedResourceSHA256','gameFiles','description']} for p in packages]},indent=2))

if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--localization',type=Path,required=True);p.add_argument('--completion-report',type=Path,required=True);a=p.parse_args();build(a.localization,a.completion_report)
