"""Capture/rebase scalar VM helpers for controlled offline ABI/semantic tests.
No game control, source mutation, deployment or runtime compatibility hashing.
"""
from pathlib import Path
import bisect,json,struct,sys,hashlib
W=Path(__file__).resolve().parent;M=W.parents[1];A=M.parents[1];N=M/'Notes/Release-2.2.0';S=M/'Source/Release-2.2.0/EngineSemantics'
sys.dont_write_bytecode=True
sys.path.insert(0,str(A/'Tools/FaceGenTrace/python-libs'))
import pefile,capstone
from capstone.x86_const import X86_OP_IMM,X86_OP_MEM,X86_REG_RIP
exe=A/'Mods/crde-search-preparation/Working/StageDecode-0.5.0/Engine/SkyrimSE-analysis.exe.unpacked.exe'
pe=pefile.PE(str(exe));base=pe.OPTIONAL_HEADER.ImageBase;md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_64);md.detail=True
entries=sorted((e.struct.BeginAddress,e.struct.EndAddress) for e in pe.DIRECTORY_ENTRY_EXCEPTION);starts=[a for a,b in entries]
functions=[('Truth',0x1469d30,None),('Compare',0x1469f00,None),('None',0x146a5e0,0x146a670),('EqualOpcode',0x1465e50,None),('GetObject',0x1424770,None),('GetHandle',0x1422240,None),('ReadFloat',0x146a560,0x146a5a0),('ReadInt',0x146a520,0x146a560),('ReadBool',0x146a5a0,0x146a5e0)]
S.mkdir(parents=True,exist_ok=True);captures=[];relocs=[];calls=set();memory={}
def keep(path,b):
 if path.exists():assert path.read_bytes()==b,path
 else:path.write_bytes(b)
for name,rva,end in functions:
 if end is None:
  i=bisect.bisect_right(starts,rva)-1;lo,end=entries[i]
  if not lo<=rva<end:
   ins=list(md.disasm(pe.get_data(rva,256),rva));end=next(i.address+i.size for i in ins if i.mnemonic=='ret')
 b=pe.get_data(rva,end-rva);keep(S/(name+'.bin'),b)
 captures.append(dict(name=name,rva=rva,size=len(b),sha256=hashlib.sha256(b).hexdigest(),original=str(exe.resolve()),copy=str((S/(name+'.bin')).relative_to(M))))
 for ins in md.disasm(b,rva):
  if ins.mnemonic=='call' or ins.group(capstone.CS_GRP_JUMP):
   for operand in ins.operands:
    if operand.type==X86_OP_IMM:calls.add(operand.imm)
  for operand in ins.operands:
   if operand.type==X86_OP_MEM and operand.mem.base==X86_REG_RIP:
    target=ins.address+ins.size+operand.mem.disp
    memory[target]=max(memory.get(target,0),max(operand.size,16))
    relocs.append(dict(function=name,instruction=hex(ins.address),mnemonic=ins.mnemonic,target=hex(target),bytes=operand.size))
included=lambda p:any(c['rva']<=p<c['rva']+c['size'] for c in captures)
bridges=sorted(p for p in calls if not included(p))
imports={int(e.address-base):e.name.decode() if e.name else 'ordinal' for d in getattr(pe,'DIRECTORY_ENTRY_IMPORT',[]) for e in d.imports}
data=[]
for rva,size in sorted(memory.items()):
 b=pe.get_data(rva,size);keep(S/(f'Data-{rva:X}.bin'),b)
 assert pe.get_section_by_rva(rva) is not None,hex(rva)
 data.append(dict(rva=rva,bytes=list(b.ljust(size,b'\0')),sourceBytes=len(b),zeroFilledVirtualBSS=size-len(b),importName=imports.get(rva)))
manifest=dict(scope=__doc__,functions=captures,bridges=bridges,data=data,relocations=relocs,epsilonBits=struct.unpack('<I',pe.get_data(0x17743e8,4))[0],epsilon=struct.unpack('<f',pe.get_data(0x17743e8,4))[0],policyPointerRVA=0x3329d50)
keep(S/'manifest-v2.json',(json.dumps(manifest,indent=2)+'\n').encode())
lines=['#pragma once','#include <cstdint>','namespace dak::fixture {','struct Block {std::uint32_t rva;const unsigned char*bytes;std::uint32_t size;};']
for i,c in enumerate(captures):lines.append('inline constexpr unsigned char function'+str(i)+'[]={'+','.join(str(n) for n in (S/(c['name']+'.bin')).read_bytes())+'};')
for i,d in enumerate(data):lines.append('inline constexpr unsigned char data'+str(i)+'[]={'+','.join(map(str,d['bytes']))+'};')
lines+=['inline constexpr Block functions[]={']+[f'{{{c["rva"]},function{i},{c["size"]}}},' for i,c in enumerate(captures)]+['};','inline constexpr Block data[]={']+[f'{{{d["rva"]},data{i},{len(d["bytes"])}}},' for i,d in enumerate(data)]+['};','inline constexpr std::uint32_t bridges[]={'+','.join(map(str,bridges))+'};','inline constexpr std::uint32_t policyPointer='+str(manifest['policyPointerRVA'])+';','inline constexpr std::uint32_t epsilonBits='+str(manifest['epsilonBits'])+';','}']
(W/'Native/Source/EngineSemantics.h').write_text('\n'.join(lines)+'\n')
(N/'engine-semantics-captures.json').write_text(json.dumps(manifest,indent=2))
print('Captured',len(captures),'actual scalar/operand functions;',len(bridges),'controlled helper bridges; epsilon=',manifest['epsilon'],'bits=',hex(manifest['epsilonBits']))
print('bridges',','.join(hex(p) for p in bridges));print('imports',[(hex(d['rva']),d['importName']) for d in data if d['importName']])
