"""BSA 105 accepts both raw LZ4 blocks and LZ4 frames. No writes."""
def block(src,prefix=b''):
 out=bytearray(prefix);start=len(out);p=0
 while p<len(src):
  t=src[p];p+=1;n=t>>4
  if n==15:
   while True:
    x=src[p];p+=1;n+=x
    if x!=255:break
  assert p+n<=len(src);out.extend(src[p:p+n]);p+=n
  if p==len(src):break
  d=int.from_bytes(src[p:p+2],'little');p+=2;assert 0<d<=len(out)
  n=(t&15)+4
  if (t&15)==15:
   while True:
    x=src[p];p+=1;n+=x
    if x!=255:break
  c=out[-d:];out.extend((c*((n+d-1)//d))[:n])
 return bytes(out[start:])
def decode(src,expected):
 if src[:4]!=bytes.fromhex('04224d18'):out=block(src)
 else:
  flags=src[4];assert flags>>6==1;at=6
  if flags&8:at+=8
  if flags&1:at+=4
  at+=1;out=b''
  while True:
   n=int.from_bytes(src[at:at+4],'little');at+=4
   if not n:break
   length=n&0x7fffffff;b=src[at:at+length];assert len(b)==length;at+=length
   out+=b if n&0x80000000 else block(b,b'' if flags&32 else out[-65536:])
   if flags&16:at+=4
  if flags&4:at+=4
  assert at==len(src),(at,len(src))
 assert len(out)==expected,(len(out),expected)
 return out
