#pragma once
namespace dak {
// A producer is borrowed and may be stateful/one-shot. Replay uses owned
// values. Null producers and uncertain eligibility retain the original API.
template<class API,class Args>void Ingress(API&api,Args*args){
 if(!args||!api.Eligible()){api.Original(args);return;}
 auto scope=api.Enter();
 auto packet=api.Pack(args);
 if(!packet.valid)return; // producer's explicit refusal, no replay/resampling
 if(!api.Prepare(packet)){api.Replay(packet);return;}
 api.Execute();
}
}
