const fs=require('fs'),path=require('path'),assert=require('assert/strict');
const mod=path.resolve(__dirname,'../..'),notes=path.join(mod,'Notes/Installer-Fix-3.3.0');
const native=require('C:/Program Files/Vortex/resources/app.asar.unpacked/node_modules/@nexusmods/fomod-installer-native/build/Release/modinstaller.node');
const runtime=process.argv[2],kind=process.argv[3]||'fixed';
const expectedError=kind==='baseline'||kind==='older-game';
const game=kind==='older-game'?'1.6.1170.0':runtime+'.0';
const source=fs.readFileSync(path.join(mod,'Source/Installer-Fix-3.3.0/SharedDelegates.ts'),'utf8');
const body=source.match(/public getExtenderVersion = \(extender: string\): string => \{([\s\S]*?)\n  \};/);assert(body);
// Execute the actual installed Vortex adapter body, rather than substituting an SKSE version.
const getExtenderVersion=new Function('extender',body[1]);const extenderRequests=[];
const root=path.join(__dirname,(kind==='baseline'?'Baseline-':'VerifyFinal-')+runtime);
const report=JSON.parse(fs.readFileSync(path.join(notes,'package-validation.json'),'utf8'));const entry=report.packages.find(x=>x.runtime===runtime);assert(entry);
const walk=d=>fs.readdirSync(d,{withFileTypes:true}).flatMap(e=>e.isDirectory()?walk(path.join(d,e.name)).map(n=>path.join(e.name,n)):[e.name]);
const fileSystem=new native.FileSystem((file,offset,length)=>{try{const b=new Uint8Array(fs.readFileSync(file));return offset===0&&length===-1?b:b.slice(offset,offset+length);}catch{return null;}},d=>{try{return fs.readdirSync(d,{withFileTypes:true}).filter(e=>e.isFile()).map(e=>path.join(d,e.name));}catch{return null;}},d=>{try{return fs.readdirSync(d,{withFileTypes:true}).filter(e=>e.isDirectory()).map(e=>path.join(d,e.name));}catch{return null;}});fileSystem.setCallbacks();
const logs=[];const logger=new native.Logger((...args)=>logs.push(args));logger.setCallbacks();
const timer=setTimeout(()=>{console.error('FOMOD timeout');process.exit(2);},30000);
const installer=new native.ModInstaller(()=>[],()=> '2.10.1',()=>game,extender=>{const value=getExtenderVersion.call({mGameVersion:game},extender);extenderRequests.push({extender,value});return value;},()=>{},()=>{},()=>{});
globalThis.keepAlive=[fileSystem,logger,installer];
(async()=>{
 const files=walk(root);assert(native.ModInstaller.testSupported(files,['XmlScript']).supported);
 const plan=await installer.install(files,['(^|/)fomod(/|$)'],null,root,null,false,true);
 const errors=plan.instructions.filter(x=>x.type==='error');
 if(expectedError){
  assert(errors.length>0,'Regression control must reproduce the prerequisite error');
  if(kind==='baseline'){assert(extenderRequests.some(x=>x.extender.toLowerCase()==='fose'));assert(JSON.stringify(errors).includes('requires fose'));}
 }else{
  assert.equal(errors.length,0,JSON.stringify(errors));assert.equal(extenderRequests.length,0,'FOMOD must not query any script-extender version');
  const copies=plan.instructions.filter(x=>x.type==='copy'),norm=n=>n.replaceAll('\\','/');assert.deepEqual(copies.map(x=>norm(x.destination)).sort(),entry.gameFiles.slice().sort());assert.equal(copies.length,38);
  assert(copies.every(x=>norm(x.source)===norm(x.destination)));
  assert(!copies.some(x=>/fomod|override|license|notice/i.test(x.destination)));
 }
 fs.writeFileSync(path.join(notes,`native-${runtime}-${kind}.json`),JSON.stringify({runtime,gameVersion:game,kind,installedAdapterBodyUsed:true,expectedError,extenderRequests,errors,plan,logs,actualVortexDatabaseUsed:false},null,2));
 clearTimeout(timer);console.log(`PASS ${runtime} / ${kind}: errors=${errors.length}, extender requests=${extenderRequests.length}`);process.exit(0);
})().catch(e=>{clearTimeout(timer);console.error(e);process.exit(1);});
