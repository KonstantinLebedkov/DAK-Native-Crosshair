#pragma once
namespace dak::extended {
enum class Progress {Complete,NativeAgain,NeedsVM,Aborted};
template<class Tree>Progress AdvanceEvent(Tree&tree){
 tree.Run();
 if(tree.aborted||tree.host.Aborted())return Progress::Aborted;
 if(tree.Done())return Progress::Complete;
 return tree.yielded?Progress::NativeAgain:Progress::NeedsVM;
}
}
