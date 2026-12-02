// Rebuild the exact ten language resources from the published editable JSON.
// Usage: node Localization/build.cjs [output-directory]
const fs=require('fs'),path=require('path'),assert=require('assert/strict');
const {writeStrings,readStrings}=require('./lib.cjs');
const out=path.resolve(process.argv[2]||path.join(__dirname,'../build/localization'));
const en=JSON.parse(fs.readFileSync(path.join(__dirname,'Locales/english.json'),'utf8'));
let count=0;
for(const file of fs.readdirSync(path.join(__dirname,'Locales')).filter(f=>f.endsWith('.json'))){
 const lang=path.basename(file,'.json'),data=JSON.parse(fs.readFileSync(path.join(__dirname,'Locales',file),'utf8'));
 assert.equal(Object.keys(data.mcm).length,89);assert.equal(Object.keys(data.strings).length+Object.keys(data.dlstrings).length,53);
 for(const [kind,long]of [['strings',false],['dlstrings',true]]){
  const bytes=writeStrings(data[kind],long);assert.deepEqual(readStrings(bytes,long),data[kind]);
  const target=path.join(out,'Strings',`Dynamic Activation Key - Addons Collection_${lang}.${kind}`);
  fs.mkdirSync(path.dirname(target),{recursive:true});fs.writeFileSync(target,bytes);
 }
 const keys=Object.keys(en.mcm);assert.deepEqual(Object.keys(data.mcm).sort(),keys.slice().sort());
 const rows=keys.map(key=>key+'\t'+data.mcm[key]).join('\r\n')+'\r\n';
 const target=path.join(out,'interface/translations',`Dynamic Activation Key - MCM_${lang}.txt`);
 fs.mkdirSync(path.dirname(target),{recursive:true});fs.writeFileSync(target,Buffer.concat([Buffer.from([0xff,0xfe]),Buffer.from(rows,'utf16le')]));
 count++;
}
assert.equal(count,10);console.log(`Rebuilt ${count} languages: 890 MCM and 530 plugin values in ${out}`);
