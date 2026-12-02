import struct,zlib
from pathlib import Path
def records(path):
 b=Path(path).read_bytes();out=[]
 def walk(p,end,parent=None):
  while p<end:
   t=b[p:p+4].decode();n=struct.unpack_from('<I',b,p+4)[0]
   if t=='GRUP':walk(p+24,p+n,b[p+8:p+12].hex());p+=n;continue
   flags,fid=struct.unpack_from('<II',b,p+8);v=b[p+24:p+24+n];p+=24+n
   if flags&0x40000:v=zlib.decompress(v[4:])
   subs=[];i=0;size=None
   while i<len(v):
    st=v[i:i+4].decode();sn=struct.unpack_from('<H',v,i+4)[0];i+=6
    if st=='XXXX':size=struct.unpack_from('<I',v,i)[0];i+=sn;continue
    if size is not None:sn=size;size=None
    subs.append((st,v[i:i+sn]));i+=sn
   out.append({'type':t,'form':fid,'parent':parent,'subs':subs})
 walk(0,len(b));return out
def dec(b):
 try:return b.rstrip(b'\0').decode('utf-8')
 except:return b.rstrip(b'\0').decode('cp1252',errors='replace')
def ed(r):return next((dec(v) for t,v in r['subs'] if t=='EDID'),'')
