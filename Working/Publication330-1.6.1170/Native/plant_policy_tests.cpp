#include "PlantPolicy.h"
#include <iostream>
#include <stdexcept>
using namespace dak::plant;
void check(bool b){if(!b)throw std::runtime_error("plant policy regression");}
int main()try{
 const std::vector<ID> allowed{11,22};
 check(PlantingMenu(88,88)&&!PlantingMenu(89,88)&&!PlantingMenu(88,0));
 check(delays[0]==100&&delays[1]==500&&delays[2]==1000);
 // Quantity is deliberately absent: 2 or 200 apples have the same identity.
 Snapshot apples{{11,11,11}};Distinct(apples.types);check(apples.types.size()==1);
 for(unsigned i=0;i<3;++i){
  check(Decide(apples,allowed,true,0,i).result==Result::Select);
  check(Decide(apples,allowed,false,0,i).result==Result::Cancel);
  check(Decide(apples,allowed,true,11,i).result==Result::Cancel);
  check(Decide(Snapshot{{11,22}},allowed,true,11,i).result==(i==2?Result::Unknown:Result::Wait));
  check(Decide(Snapshot{{}},allowed,true,11,i).result==(i==2?Result::Unknown:Result::Wait));
  check(Decide(Snapshot{{99}},allowed,true,11,i).result==(i==2?Result::Unknown:Result::Wait));
  check(Decide(Snapshot{{22}},allowed,true,11,i).seed==22);
  check(Decide(Snapshot{{22},false},allowed,true,11,i).result==(i==2?Result::Unknown:Result::Wait));
 }
 auto a=Decide(Snapshot{{11,22}},allowed,true,11,0);auto b=Decide(Snapshot{{22}},allowed,true,11,1);
 check(a.result==Result::Wait&&b.result==Result::Select&&b.seed==22);
 std::cout<<"PASS three absolute deadlines, same-type quantities ignored, replacement, cancellation/unchanged, invalid item, empty and unavailable snapshots, timeout unknown\n";
 return 0;
}catch(const std::exception&e){std::cerr<<e.what();return 1;}
