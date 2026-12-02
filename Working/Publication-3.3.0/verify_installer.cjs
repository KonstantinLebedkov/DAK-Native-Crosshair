const fs=require('fs'),path=require('path'),assert=require('node:assert/strict');
const mod=path.resolve(__dirname,'../..'),notes=path.join(mod,'Notes/Publication-3.3.0');
const native=require('C:/Program Files/Vortex/resources/app.asar.unpacked/node_modules/@nexusmods/fomod-installer-native/build/Release/modinstaller.node');
const runtime=process.argv[2],skse=runtime==='1.6.1170'?'2.2.8':'2.3.1';
const report=JSON.parse(fs.readFileSync(path.join(notes,'package-validation.json'),'utf8'));
const entry=report.packages.find(p=>p.runtime===runtime);assert(entry);
const root=path.join(__dirname,'VerifyFinal-'+runtime);
function files(dir){return fs.readdirSync(dir,{withFileTypes:true}).flatMap(e=>e.isDirectory()?files(path.join(dir,e.name)).map(n=>path.join(e.name,n)):[e.name]);}
const fileSystem=new native.FileSystem((file,offset,length)=>{try{const b=new Uint8Array(fs.readFileSync(file));return offset===0&&length===-1?b:b.slice(offset,offset+length);}catch{return null;}},d=>{try{return fs.readdirSync(d,{withFileTypes:true}).filter(e=>e.isFile()).map(e=>path.join(d,e.name));}catch{return null;}},d=>{try{return fs.readdirSync(d,{withFileTypes:true}).filter(e=>e.isDirectory()).map(e=>path.join(d,e.name));}catch{return null;}});fileSystem.setCallbacks();
const logs=[];const logger=new native.Logger((...args)=>logs.push(args));logger.setCallbacks();
const timeout=setTimeout(()=>{console.error('Native FOMOD parser timeout');process.exit(2);},30000);
const extenderRequests=[];
const installer=new native.ModInstaller(()=>[],()=> '2.10.1',()=>runtime+'.0',extender=>{extenderRequests.push(extender);return runtime+'.0';},()=>{},()=>{},()=>{});
globalThis.keepAlive=[fileSystem,logger,installer];
(async()=>{
 const list=files(root);assert(native.ModInstaller.testSupported(list,['XmlScript']).supported);
 const plan=await installer.install(list,['(^|/)fomod(/|$)'],null,root,null,false,true);
 assert(!plan.instructions.some(x=>x.type==='error'),JSON.stringify(plan.instructions.filter(x=>x.type==='error')));
 assert.equal(extenderRequests.length,0,'Installer must not query FOSE/SKSE through the Vortex extender callback');
 const copies=plan.instructions.filter(x=>x.type==='copy');
 const normalize=n=>n.replaceAll('\\','/');assert.deepEqual(copies.map(x=>normalize(x.destination)).sort(),entry.gameFiles.slice().sort());
 assert(copies.every(x=>normalize(x.source)===normalize(x.destination)));
 assert(!copies.some(x=>/fomod|override|LICENSES|variants/i.test(x.destination)));
 assert.equal(copies.filter(x=>x.destination.endsWith('.dll')).length,1);
 assert(!logs.some(x=>x[0]>=4));
 fs.writeFileSync(path.join(notes,'native-installer-'+runtime+'.json'),JSON.stringify({runtime,skse,vortexVersion:'2.10.1',validation:true,planOnly:true,plan,logs},null,2));
 clearTimeout(timeout);console.log(`PASS ${runtime}: native FOMOD schema/dependencies and exact ${copies.length} game files`);process.exit(0);
})().catch(e=>{console.error(e);clearTimeout(timeout);process.exit(1);});
