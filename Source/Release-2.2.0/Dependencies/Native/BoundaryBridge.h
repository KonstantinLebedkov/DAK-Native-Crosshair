#pragma once
namespace asfn {
template<class Interface,class SaveStorage,class LoadStorage,class Reader>struct BoundaryABI {
 using Save=bool(Interface*,SaveStorage*,Reader*,bool);
 using Load=bool(Interface*,LoadStorage*,Reader*,bool*,bool*);
};
template<class Prior,class Interface,class Storage,class Reader,class After>
bool LoadBoundary(Prior prior,Interface*self,Storage*storage,Reader*reader,bool*status,bool*invalid,After after){
 bool result=prior(self,storage,reader,status,invalid);if(result)after();return result;
}
template<class Prior,class Interface,class Storage,class Reader,class Before,class After>
bool SaveBoundary(Prior prior,Interface*self,Storage*storage,Reader*reader,bool reset,Before before,After after){
 before();struct Finish {After&f;~Finish(){f();}}finish{after};return prior(self,storage,reader,reset);
}
}
