"""Independently execute the emitted VM entry/cancel gates, not a PSC sketch."""
from pathlib import Path
import sys,json,copy
W=Path(__file__).resolve().parent;M=W.parents[1];S=M/'Source/Release-2.2.0';N=M/'Notes/Release-2.2.0'
sys.dont_write_bytecode=True;sys.path.insert(0,str(S/'Tools'))
from event_pex_reader import read
from extended_model import ExtendedWorld,ExtendedMachine,Obj
p=read(W/'Package/Scripts/DAK_AddonsCollectionQuestScript.pex')
class World(ExtendedWorld):
 def __init__(self,status):super().__init__();self.status=status;self.accepted=False;self.effects=[];self.acks=[]
 def globalCall(self,cls,name,args):
  if cls.lower()=='daknativecrosshair' and name.lower()=='acceptreceipt1':
   self.acks.append(args);assert args==[17,'process:world']
   if self.status=='failed-native':return None
   if self.status!='ready' or self.accepted:return False
   self.accepted=True;return True
  raise AssertionError(('unexpected external operation before handoff',cls,name))
class Machine(ExtendedMachine):
 def execute(self,name,args):
  if name.lower() in ['dakn_resume','dakn_finishframe1']:
   self.w.effects.append((name.lower(),args));return None
  return (yield from super().execute(name,args))
def value(n,t):
 t=t.lower()
 return False if t=='bool' else 31 if t=='int' else 4.5 if t=='float' else n if t=='string' else [None]*100 if t.endswith('[]') else Obj(t,n)
cases=0
for wrapper,target in [('DAKN_ResumeReceipt1','dakn_resume'),('DAKN_FinishReceipt1','dakn_finishframe1')]:
 f=next(f for f in p['functions'] if f['name']==wrapper)
 assert [t.lower() for n,t in f['params'][:2]]==['int','string']
 statics=[a for op,a in f['ops'] if op==25];methods=[a for op,a in f['ops'] if op==23]
 assert len(statics)==len(methods)==1 and statics[0][1][1].lower()=='acceptreceipt1' and methods[0][0][1].lower()==target
 args=[17,'process:world']+[value(n,t) for n,t in f['params'][2:]]
 for status in ['ready','missing','cancelled-unknown-timeout','old-world','old-process','wrong-owner','failed-native']:
  world=World(status);result=Machine(p,world).run(wrapper,args)
  assert result is None and world.acks==[[17,'process:world']]
  assert world.effects==([(target,args[2:])] if status=='ready' else []),(wrapper,status,world.effects)
  if status=='ready':
   Machine(p,world).run(wrapper,args)
   assert len(world.effects)==1,'duplicate delivery repeats suffix'
  cases+=1
 # Independent negative control: inverted branch executes suffix after rejection.
 bad=copy.deepcopy(p);bf=next(x for x in bad['functions'] if x['name']==wrapper)
 j=next(i for i,(op,a) in enumerate(bf['ops']) if op==22);bf['ops'][j]=(21,bf['ops'][j][1])
 world=World('cancelled-unknown-timeout');Machine(bad,world).run(wrapper,args)
 assert world.effects,'negative gate mutant was not detected'
 # No private native latent/Wait path is introduced by these finite wrappers.
 assert not any(op==25 and a[0][1].lower()=='utility' for op,a in f['ops'])
result=dict(actualEmittedPEXGateCases=cases,duplicateDeliveryNoSuffix=True,cancelledEntryFiniteReturnNoWait=True,nativeFailedAckNoneNotAccepted=True,ownerWorldProcessNegativeCases=True,invertedBranchMutantDetected=True,scope='Actual emitted PEX executed in independent VM model. Does not assert a live Skyrim stack resumed or completed.')
(N/'receipt-script-validation.json').write_text(json.dumps(result,indent=2));print(json.dumps(result,indent=2))
