from pathlib import Path
import json,zipfile,hashlib,xml.etree.ElementTree as E

W=Path(__file__).resolve().parent;M=W.parents[1];N=M/'Notes/Installer-Fix-3.3.0';S=M/'Source/Installer-Fix-3.3.0';O=M/'Output/Publication-3.3.0'
for d in [N,S,O]:d.mkdir(parents=True,exist_ok=True)
sha=lambda b:hashlib.sha256(b).hexdigest()
changed_expected={'fomod/ModuleConfig.xml','fomod/info.xml','vortex_override_instructions.json'}
approved_name='Optimization - DAK AC (Native Crosshair)'
reports=[]
for runtime,skse in [('1.6.1170','2.2.8'),('1.7.104','2.3.1')]:
 old=M/f'Output/Publication-3.3.0/Optimization - DAK AC (Native Crosshair)-3.3.0-Skyrim-{runtime}.zip'
 snapshot=S/old.name
 if not snapshot.exists():snapshot.write_bytes(old.read_bytes())
 # Preserve the originally rejected archive; subsequent repacks use this immutable snapshot.
 with zipfile.ZipFile(snapshot) as z:
  assert z.testzip() is None
  original={n:z.read(n) for n in z.namelist()}
 package=dict(original)
 config=E.fromstring(package['fomod/ModuleConfig.xml']);deps=config.find('moduleDependencies');fose=deps.find('foseDependency');assert fose is not None and fose.attrib=={'version':skse};deps.remove(fose)
 config.find('moduleName').text=approved_name
 assert deps.find('gameDependency').get('version')==runtime
 package['fomod/ModuleConfig.xml']=E.tostring(config,encoding='utf-8',xml_declaration=False)
 info=E.fromstring(package['fomod/info.xml']);version=info.find('Version');assert version.text==version.get('MachineVersion')=='3.3.0'
 info.find('Name').text=approved_name;package['fomod/info.xml']=E.tostring(info,encoding='utf-8',xml_declaration=False)
 override=json.loads(package['vortex_override_instructions.json'])
 for item in override:
  if item.get('key')=='version':assert item['value']=='3.3.0'
  if item.get('key') in ['customFileName','logicalFileName']:item['value']=approved_name
 package['vortex_override_instructions.json']=json.dumps(override,ensure_ascii=False,indent=2).encode('utf-8')
 changed={k for k in package if package[k]!=original[k]};assert changed==changed_expected,changed
 expected=sorted(e.get('destination').replace('\\','/') for e in config.find('requiredInstallFiles'))
 assert len(expected)==38 and all(x.tag=='file' for x in config.find('requiredInstallFiles'))
 assert not any('license' in x.lower() or 'fomod/' in x.lower() for x in expected)
 for label,data in [('Baseline',original),('VerifyFinal',package)]:
  root=W/f'{label}-{runtime}';root.mkdir(exist_ok=True)
  for name,content in data.items():
   p=root/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(content)
 target=O/f'Optimization - DAK AC (Native Crosshair)-3.3.0-Skyrim-{runtime}.zip'
 with zipfile.ZipFile(target,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
  for name,data in sorted(package.items()):
   i=zipfile.ZipInfo(name,(2026,12,2,0,0,0));i.compress_type=zipfile.ZIP_DEFLATED;z.writestr(i,data,compresslevel=9)
 with zipfile.ZipFile(target) as z:
  assert z.testzip() is None and {n:z.read(n) for n in z.namelist()}==package
 reports.append({'runtime':runtime,'skse':skse,'packageVersion':'3.3.0','nativeDLLVersion':'3.3.0','archive':str(target.resolve()),'bytes':target.stat().st_size,'sha256':sha(target.read_bytes()),'baseline':str(old.resolve()),'baselineSHA256':sha(snapshot.read_bytes()),'changedFiles':sorted(changed),'gameFiles':expected,'gameFilesIdentical':all(package[x]==original[x] for x in expected),'licenseIdentical':package['LICENSES.txt']==original['LICENSES.txt'],'licenseSelectedForStaging':False,'nativeDLLSHA256':sha(package['SKSE/Plugins/DAKNativeCrosshair.dll']),'archiveEntries':len(package)})
result={'packageVersion':'3.3.0','nativeDLLVersion':'3.3.0','installerOnlyCorrection':True,'nativeRebuilt':False,'packages':reports,'installed':False,'deployed':False,'uploaded':False,'newGameRequired':True}
(N/'package-validation.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
(S/'baseline-provenance.json').write_text(json.dumps([{'original':r['baseline'],'snapshot':str((S/Path(r['baseline']).name).resolve()),'sha256':r['baselineSHA256']} for r in reports],indent=2),encoding='utf-8')
print(json.dumps(result,indent=2))
