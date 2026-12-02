from pathlib import Path
import json,zipfile,hashlib,xml.etree.ElementTree as E
W=Path(__file__).resolve().parent;M=W.parents[1];N=M/'Notes/Name-Fix-3.3.0';S=M/'Source/Name-Fix-3.3.0'
NAME='Optimization - DAK AC (Native Crosshair)';sha=lambda b:hashlib.sha256(b).hexdigest()
for d in [N,S]:d.mkdir(exist_ok=True)
reports=[]
for runtime in ['1.6.1170','1.7.104']:
 archive=M/f'Output/Publication-3.3.0/{NAME}-3.3.0-Skyrim-{runtime}.zip';snapshot=S/archive.name
 if not snapshot.exists():snapshot.write_bytes(archive.read_bytes())
 with zipfile.ZipFile(snapshot) as z:original={n:z.read(n) for n in z.namelist()}
 final=dict(original)
 config=E.fromstring(final['fomod/ModuleConfig.xml']);assert config.find('.//foseDependency') is None
 config.find('moduleName').text=NAME
 final['fomod/ModuleConfig.xml']=E.tostring(config,encoding='utf-8',xml_declaration=False)
 info=E.fromstring(final['fomod/info.xml']);assert info.find('Version').text=='3.3.0';info.find('Name').text=NAME
 final['fomod/info.xml']=E.tostring(info,encoding='utf-8',xml_declaration=False)
 override=json.loads(final['vortex_override_instructions.json'])
 for row in override:
  if row.get('key') in ['customFileName','logicalFileName']:row['value']=NAME
 final['vortex_override_instructions.json']=json.dumps(override,ensure_ascii=False,indent=2).encode('utf-8')
 assert {row['key']:row['value'] for row in override if row.get('key') in ['customFileName','logicalFileName']}=={'customFileName':NAME,'logicalFileName':NAME}
 changed=sorted(n for n in final if final[n]!=original[n]);assert changed==['fomod/ModuleConfig.xml','fomod/info.xml','vortex_override_instructions.json']
 game=sorted(x.get('destination').replace('\\','/') for x in config.find('requiredInstallFiles'));assert len(game)==38 and all(final[p]==original[p] for p in game)
 assert final['LICENSES.txt']==original['LICENSES.txt'] and 'LICENSES.txt' not in game
 with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
  for name,data in sorted(final.items()):
   i=zipfile.ZipInfo(name,(2026,12,2,0,0,0));i.compress_type=zipfile.ZIP_DEFLATED;z.writestr(i,data,compresslevel=9)
 with zipfile.ZipFile(archive) as z:
  assert z.testzip() is None and {n:z.read(n) for n in z.namelist()}==final
  for root in [W/f'VerifyFinal-{runtime}',M/f'Working/Publication-3.3.0/VerifyFinal-{runtime}',M/f'Working/Publication-3.3.0/Package-{runtime}',M/f'Working/Installer-Fix-3.3.0/VerifyFinal-{runtime}']:
   root.mkdir(exist_ok=True)
   for name,data in final.items():
    p=root/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
 reports.append({'runtime':runtime,'version':'3.3.0','archive':str(archive.resolve()),'bytes':archive.stat().st_size,'sha256':sha(archive.read_bytes()),'baselineSnapshot':str(snapshot.resolve()),'baselineSHA256':sha(snapshot.read_bytes()),'changedFiles':changed,'customFileName':NAME,'logicalFileName':NAME,'infoName':NAME,'moduleName':NAME,'gameFiles':game,'gameFilesIdentical':True,'licensesSelectedForStaging':False,'foSeDependencyAbsent':True,'archiveEntries':len(final),'nativeDLLSHA256':sha(final['SKSE/Plugins/DAKNativeCrosshair.dll'])})
result={'version':'3.3.0','approvedName':NAME,'bothNamesIdentical':True,'nativeRebuilt':False,'packages':reports,'installed':False,'deployed':False,'uploaded':False}
(N/'package-validation.json').write_text(json.dumps(result,indent=2),encoding='utf-8');print(json.dumps(result,indent=2))
