from pathlib import Path
import sys,json
W=Path(__file__).resolve().parent;S=W.parents[1]/'Source/Release-2.2.0'
sys.dont_write_bytecode=True;sys.path.insert(0,str(S/'Tools'))
from event_pex_reader import read
o=read(W/'Package/Scripts/DAKN_Frame1.pex')['objects'][0]
variables={n.lower():i for i,(n,*rest) in enumerate(o['variables'])}
rows=[]
for name,ty,doc,flags,kind,backing in o['properties']:
 assert kind&4
 rows.append('{'+','.join([json.dumps(name),json.dumps(ty),json.dumps(backing),str(variables[backing.lower()])])+'}')
(W/'Native/FrameSchemaFixture.h').write_text('#pragma once\nstruct FrameField {const char*name;const char*type;const char*backing;int index;};\ninline constexpr FrameField frameFields[]={\n'+',\n'.join(rows)+'\n};\n')
print('SDK fixture from actual Frame1 PEX:',len(rows),'properties')
