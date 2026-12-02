from pathlib import Path
import sys,json
sys.dont_write_bytecode=True
W=Path(__file__).resolve().parent;M=W.parents[1]
sys.path.insert(0,str(M/'Source/Release-3.0.0/Tools'));sys.path.insert(0,str(W/'Tools'))
from assemble_pas320 import assemble
checks=[]
for name in ['DAK_AddonsCollectionQuestScript','DAKNativeCrosshair']:
 checks.append(assemble(W/'Compiled'/(name+'.pas'),W/'Package/Scripts'/(name+'.pex')))
(M/'Notes/Release-3.2.0/compiler-assembly.json').write_text(json.dumps(checks,indent=2),encoding='utf8')
print(checks)
