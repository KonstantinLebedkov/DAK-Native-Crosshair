"""Independent PEX structure validation; no execution or byte replacement."""
from pathlib import Path
import struct, json

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
TAG='DanceCleanupV2-2026-10-23'

def read(path):
    b=Path(path).read_bytes();p=0;strings=[];debug=[];functions=[]
    endian='>' if b[:4]==bytes.fromhex('fa57c0de') else '<'
    assert b[:4] in [bytes.fromhex('fa57c0de'),bytes.fromhex('dec057fa')]
    def num(fmt):
        nonlocal p
        n=struct.calcsize(fmt);assert p+n<=len(b)
        v=struct.unpack_from(endian+fmt,b,p)[0];p+=n;return v
    def string():
        nonlocal p
        n=num('H');v=b[p:p+n].decode('utf-8');p+=n;return v
    def ref():
        i=num('H');assert i<len(strings);return strings[i]
    def val():
        t=num('B');assert 0<=t<=5
        return (t,ref() if t in [1,2] else num('i') if t==3 else num('f') if t==4 else num('B') if t==5 else None)
    p=4;version=[num('B'),num('B'),num('H')];stamp=num('Q')
    header=[string(),string(),string()]
    for _ in range(num('H')):strings.append(string())
    if num('B'):
        num('Q')
        for _ in range(num('H')):
            name=[ref(),ref(),ref(),num('B')];lines=[num('H') for _ in range(num('H'))];debug.append((name,lines))
    userflags=[(ref(),num('B')) for _ in range(num('H'))]
    counts=[0,3,3,3,3,3,3,3,3,3,2,2,2,2,2,3,3,3,3,3,1,2,2,3,2,3,1,3,3,3,2,2,3,3,4,4]
    def function(obj,state,name):
        result={'object':obj,'state':state,'name':name,'type':ref(),'doc':ref(),'userflags':num('I'),'flags':num('B')}
        result['params']=[(ref(),ref()) for _ in range(num('H'))]
        result['locals']=[(ref(),ref()) for _ in range(num('H'))]
        ops=[]
        for _ in range(num('H')):
            op=num('B');assert op<len(counts)
            args=[val() for _ in range(counts[op])]
            if op in [23,24,25]:
                count=val();assert count[0]==3 and count[1]>=0
                args.extend(val() for _ in range(count[1]))
            ops.append((op,args))
        for i,(op,args) in enumerate(ops):
            if op in [20,21,22]:
                arg=args[0 if op==20 else 1];assert arg[0]==3 and 0<=i+arg[1]<=len(ops)
        result['ops']=ops;functions.append(result);return result
    objects=[]
    for _ in range(num('H')):
        obj=ref();size_start=p;size=num('I');parent=ref();doc=ref();flags=num('I');state=ref()
        variables=[(ref(),ref(),num('I'),val()) for _ in range(num('H'))]
        properties=[]
        for _ in range(num('H')):
            name=ref();prop=[name,ref(),ref(),num('I'),num('B')]
            if prop[4]&4:prop.append(ref())
            else:
                if prop[4]&1:prop.append(function(obj,'',name+'.get'))
                if prop[4]&2:prop.append(function(obj,'',name+'.set'))
            properties.append(prop)
        for _ in range(num('H')):
            st=ref()
            for _ in range(num('H')):function(obj,st,ref())
        assert p in [size_start+size,size_start+size+4],(path,p,size_start+size)
        objects.append({'name':obj,'parent':parent,'doc':doc,'flags':flags,'autoState':state,'variables':variables,'properties':properties})
    assert p==len(b) or b[p:]==bytes([13,10])*((len(b)-p)//2),(path,p,len(b))
    return {'version':version,'header':header,'flags':userflags,'objects':objects,'functions':functions,'debugEntries':len(debug),'debug':debug}



