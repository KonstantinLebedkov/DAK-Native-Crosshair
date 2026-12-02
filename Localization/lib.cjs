const fs=require('fs'),zlib=require('zlib'),assert=require('assert/strict'),crypto=require('crypto');
const crcTable=Array.from({length:256},(_,n)=>{for(let k=0;k<8;k++)n=n&1?0xedb88320^(n>>>1):n>>>1;return n>>>0;});
function crc32(b){let c=0xffffffff;for(const v of b)c=crcTable[(c^v)&255]^(c>>>8);return(c^0xffffffff)>>>0;}
function readZip(file){
 const raw=Buffer.isBuffer(file)?file:fs.readFileSync(file),out=new Map();let end=raw.length-22;
 while(end>=Math.max(0,raw.length-65557)&&raw.readUInt32LE(end)!==0x06054b50)end--;assert(end>=0,'EOCD');
 assert.equal(raw.readUInt16LE(end+4),0);assert.equal(raw.readUInt16LE(end+6),0);
 let p=raw.readUInt32LE(end+16);
 for(let i=0;i<raw.readUInt16LE(end+10);i++){
  assert.equal(raw.readUInt32LE(p),0x02014b50);const method=raw.readUInt16LE(p+10),crc=raw.readUInt32LE(p+16),packed=raw.readUInt32LE(p+20),size=raw.readUInt32LE(p+24),n=raw.readUInt16LE(p+28),extra=raw.readUInt16LE(p+30),comment=raw.readUInt16LE(p+32),name=raw.toString('utf8',p+46,p+46+n).replaceAll('\\','/'),local=raw.readUInt32LE(p+42);
  assert.equal(raw.readUInt32LE(local),0x04034b50);assert(!name.startsWith('/')&&!name.split('/').includes('..'),'safe ZIP path');
  const start=local+30+raw.readUInt16LE(local+26)+raw.readUInt16LE(local+28),payload=raw.subarray(start,start+packed),b=method===0?Buffer.from(payload):method===8?zlib.inflateRawSync(payload):null;
  assert(b,`compression ${method}`);assert.equal(b.length,size);assert.equal(crc32(b),crc,`CRC ${name}`);assert(!out.has(name));out.set(name,b);p+=46+n+extra+comment;
 }return out;
}
function writeZip(file,entries){
 const chunks=[],central=[];let at=0;
 for(const [name,raw]of [...entries].sort(([a],[b])=>a.localeCompare(b,'en'))){
  assert(!name.startsWith('/')&&!name.split('/').includes('..'));const n=Buffer.from(name),b=Buffer.isBuffer(raw)?raw:Buffer.from(raw),payload=zlib.deflateRawSync(b,{level:9}),crc=crc32(b),h=Buffer.alloc(30),c=Buffer.alloc(46);
  h.writeUInt32LE(0x04034b50);h.writeUInt16LE(20,4);h.writeUInt16LE(0x800,6);h.writeUInt16LE(8,8);h.writeUInt16LE(0x5d82,12);h.writeUInt32LE(crc,14);h.writeUInt32LE(payload.length,18);h.writeUInt32LE(b.length,22);h.writeUInt16LE(n.length,26);
  c.writeUInt32LE(0x02014b50);c.writeUInt16LE(20,4);c.writeUInt16LE(20,6);c.writeUInt16LE(0x800,8);c.writeUInt16LE(8,10);c.writeUInt16LE(0x5d82,14);c.writeUInt32LE(crc,16);c.writeUInt32LE(payload.length,20);c.writeUInt32LE(b.length,24);c.writeUInt16LE(n.length,28);c.writeUInt32LE(at,42);
  chunks.push(h,n,payload);central.push(c,n);at+=h.length+n.length+payload.length;
 }
 const cd=Buffer.concat(central),end=Buffer.alloc(22);assert(entries.size<65535);end.writeUInt32LE(0x06054b50);end.writeUInt16LE(entries.size,8);end.writeUInt16LE(entries.size,10);end.writeUInt32LE(cd.length,12);end.writeUInt32LE(at,16);
 fs.writeFileSync(file,Buffer.concat([...chunks,cd,end]));
}
function readStrings(b,long){
 const count=b.readUInt32LE(0),size=b.readUInt32LE(4),start=8+count*8,out={};assert.equal(start+size,b.length);
 for(let i=0;i<count;i++){const id=b.readUInt32LE(8+i*8),offset=b.readUInt32LE(12+i*8);let at=start+offset;assert(at<b.length);let stop;
  if(long){const length=b.readUInt32LE(at);at+=4;stop=at+length-1;assert(stop<b.length);}else stop=b.indexOf(0,at);
  assert(stop>=at);assert.equal(b[stop],0);const value=new TextDecoder('utf-8',{fatal:true}).decode(b.subarray(at,stop));assert(!(id in out));out[id]=value;
 }return out;
}
function writeStrings(values,long){const entries=[],parts=[];let offset=0;for(const [id,value]of Object.entries(values)){const raw=Buffer.from(value+'\0'),entry=Buffer.alloc(8);entry.writeUInt32LE(Number(id));entry.writeUInt32LE(offset,4);entries.push(entry);if(long){const h=Buffer.alloc(4);h.writeUInt32LE(raw.length);parts.push(h);offset+=4;}parts.push(raw);offset+=raw.length;}const head=Buffer.alloc(8);head.writeUInt32LE(entries.length);head.writeUInt32LE(offset,4);return Buffer.concat([head,...entries,...parts]);}
function subrecords(body){const out=[];for(let p=0;p<body.length;){const start=p,tag=body.toString('ascii',p,p+4);let size=body.readUInt16LE(p+4);p+=6;if(tag==='XXXX'){assert.equal(size,4);const extended=body.readUInt32LE(p);p+=4;const next=body.toString('ascii',p,p+4);p+=6;size=extended;assert(p+size<=body.length);out.push({tag:next,data:body.subarray(p,p+size),raw:body.subarray(start,p+size)});p+=size;continue;}assert(p+size<=body.length);out.push({tag,data:body.subarray(p,p+size),raw:body.subarray(start,p+size)});p+=size;}return out;}
function walkPlugin(raw,edit){
 let count=0;function walk(start,end){const out=[];for(let p=start;p<end;){const header=raw.subarray(p,p+24),tag=header.toString('ascii',0,4),size=header.readUInt32LE(4);if(tag==='GRUP'){assert(size>=24&&p+size<=end);const body=walk(p+24,p+size),head=Buffer.from(header);head.writeUInt32LE(24+body.length,4);out.push(head,body);p+=size;continue;}assert(p+24+size<=end);count++;const flags=header.readUInt32LE(8),form=header.readUInt32LE(12),stored=raw.subarray(p+24,p+24+size),body=flags&0x40000?zlib.inflateSync(stored.subarray(4)):stored;if(flags&0x40000)assert.equal(body.length,stored.readUInt32LE(0));const replacement=edit({tag,form,flags,header,body});if(!replacement||replacement.equals(body)){out.push(header,stored);}else{const head=Buffer.from(header);let data=replacement;if(flags&0x40000){const h=Buffer.alloc(4);h.writeUInt32LE(replacement.length);data=Buffer.concat([h,zlib.deflateSync(replacement)]);}head.writeUInt32LE(data.length,4);out.push(head,data);}p+=24+size;}return Buffer.concat(out);}return{bytes:walk(0,raw.length),count};
}
function localizedFields(raw){const out=[];walkPlugin(raw,({tag,form,body})=>{let type;for(const s of subrecords(body)){if(s.tag==='EPFT')type=s.data[0];const relevant=(['PERK','QUST'].includes(tag)&&s.tag==='FULL')||(tag==='MESG'&&s.tag==='DESC')||(tag==='PERK'&&s.tag==='EPFD'&&type===7);if(relevant&&s.data.length)out.push({record:tag,form:form.toString(16),field:s.tag,data:s.data});}});return out;}
const sha=b=>crypto.createHash('sha256').update(b).digest('hex');
module.exports={readZip,writeZip,readStrings,writeStrings,subrecords,walkPlugin,localizedFields,sha,crc32};
