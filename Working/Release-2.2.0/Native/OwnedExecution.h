#pragma once
#include <utility>
#include <optional>
namespace dak {
// The base receipt, host and frame share one control block/allocation.
// Frame references this exact host; no owning aliases back to this object.
template<class Base,class Host,class Frame>struct OwnedExecution:Base {
 Host executionHost;Frame executionFrame;
 template<class...Args>explicit OwnedExecution(Args&&...args):
  executionHost(std::forward<Args>(args)...),executionFrame(executionHost){}
};
template<class Base,class Host,class Tree>struct OwnedProgram:Base {
 Host executionHost;std::optional<Tree>executionTree;
 template<class...Args>explicit OwnedProgram(Args&&...args):executionHost(std::forward<Args>(args)...){}
};
}
