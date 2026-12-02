const fs=require('fs'),path=require('path'),vm=require('vm'),assert=require('assert/strict');
const {stripTypeScriptTypes}=require('node:module');
const mod=path.resolve(__dirname,'../..'),notes=path.join(mod,'Notes/Installer-Fix-3.3.0');
const sourceRoot=path.join(mod,'Source/Release-2.2.0/Vortex/src/extensions');
const source=fs.readFileSync(path.join(sourceRoot,'mod_management/InstallManager.ts'),'utf8');
const constants=fs.readFileSync(path.join(sourceRoot,'mod_management/constants.ts'),'utf8');
const filename=constants.match(/VORTEX_OVERRIDE_INSTRUCTIONS_FILENAME = "([^"]+)"/)[1];
const extract=(a,b)=>{const i=source.indexOf(a),j=source.indexOf(b,i);assert(i>=0&&j>i);return source.slice(i,j);};
const ensure=extract('        const overrideCopyInstructionExists =','        return installerResult;');
const reader=extract('                    const overrideFile = result.instructions.find(','                  } catch (err) {');
const merge=extract('    const isActivityRunning = (activity: string)','    const invalidInstructions = this.validateInstructions(finalInstructions);');
const attribute=extract('  private processAttribute(','  private processEnableAllPlugins(');
const transform=extract('  private transformInstructions(','  private reportUnsupported(');
const wrapper=`class Harness {modTypeExists(){return true;} ensure(installerResult,overrideInstructionsFilePresentInArchive){${ensure}return installerResult;} async read(result,tempPath){${reader}} merge(result,api,gameId){${merge}return finalInstructions;} ${attribute} ${transform}} Harness`;
const sandbox={process:{platform:'win32'},path,fs:{readFileAsync:fs.promises.readFile},JSON,Promise,Map,Set,VORTEX_OVERRIDE_INSTRUCTIONS_FILENAME:filename,getSafe:(o,keys,f)=>keys.reduce((v,k)=>v?.[k],o)??f,log:()=>{},truthy:x=>!!x,setModAttribute:(gameId,modId,key,value)=>({gameId,modId,key,value}),InstructionGroups:class{constructor(){this.copy=[];this.attribute=[];this.enableallplugins=[];}}};
const Harness=vm.runInNewContext(stripTypeScriptTypes(wrapper,{mode:'strip'}),sandbox),harness=new Harness();
const runtime=process.argv[2],root=path.join(__dirname,'VerifyFinal-'+runtime);
const native=JSON.parse(fs.readFileSync(path.join(notes,'native-'+runtime+'-fixed.json'),'utf8'));
async function run(activities=[],modify){
 const attrs={};const api={getState:()=>({session:{base:{activity:{mods:activities}}}}),store:{dispatch:a=>{attrs[a.key]=a.value;}}};
 let result=structuredClone(native.plan);result.instructions.push({type:'attribute',key:'installerChoices',value:{type:'fomod'}});
 result=harness.ensure(result,true);result=await harness.read(result,root);if(modify)result=modify(result);
 const final=harness.merge(result,api,'skyrimse'),groups=harness.transformInstructions(final);await harness.processAttribute(api,groups.attribute,'skyrimse','isolated-only');
 assert(!final.some(x=>x.type==='copy'&&/fomod|override|LICENSES/i.test(x.destination)));return{attrs,final};
}
(async()=>{
 const current=await run();assert.equal(current.attrs.customFileName,'Optimization - DAK AC (Native Crosshair)');assert.equal(current.attrs.logicalFileName,'Optimization - DAK AC (Native Crosshair)');assert.equal(current.attrs.version,'3.3.0');assert.equal(current.attrs.author,'EvilCreator');assert.equal(current.attrs.category,'95');assert.equal(current.attrs.installerChoices.type,'fomod');assert.equal(current.final.filter(x=>x.type==='copy').length,38);
 assert(current.attrs.description.includes(runtime));assert(current.attrs.description.includes(runtime==='1.6.1170'?'2.2.8':'2.3.1'));
 if(runtime==='1.6.1170')assert(current.attrs.description.includes('3.3.0 has NOT been tested in-game'));
 assert.deepEqual(Buffer.from(current.attrs.pictureUrl.split(',')[1],'base64'),fs.readFileSync(path.join(root,'fomod/header.png')));
 const next=await run([],r=>({...r,overrideInstructions:r.overrideInstructions.map(x=>x.key==='version'?{...x,value:'3.3.1'}:x)}));assert.equal(next.attrs.customFileName,current.attrs.customFileName);assert.equal(next.attrs.version,'3.3.1');
 const absent=await run([],r=>({...r,overrideInstructions:[]}));assert.equal(absent.attrs.version,undefined);
 const collision=await run([],r=>({...r,overrideInstructions:r.overrideInstructions.map(({source,...x})=>x)}));assert.notEqual(collision.attrs.customFileName,current.attrs.customFileName);
 const collection=await run(['installing_dependencies']);assert.equal(collection.attrs.version,undefined);
 const cleanAttrs={...current.attrs,pictureUrl:'<embedded PNG bytes verified>'};
 fs.writeFileSync(path.join(notes,'vortex-metadata-'+runtime+'.json'),JSON.stringify({passed:5,vortexVersion:'2.10.1',attrs:cleanAttrs,actualVortexDatabaseUsed:false,liveImportTested:false,rulesMigrationTested:false},null,2));
 console.log(`PASS ${runtime}: five isolated Vortex metadata checks, SKSE requirement and publication warning`);
})().catch(e=>{console.error(e);process.exitCode=1;});
