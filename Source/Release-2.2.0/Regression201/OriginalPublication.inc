  continuation[0]=std::move(frame->locals[dak::referenceParameter]);continuation[1].SetSInt(frame->pc);
  for(std::size_t i=0;i<dak::resumeLocalIndices.size();++i)continuation[i+2]=std::move(frame->locals[dak::resumeLocalIndices[i]]);
  Packed payload(std::move(continuation));Callback callback;
  if(vm->DispatchMethodCall(subject,"DAKN_Resume",&payload,callback)){
   auto n=++runtime.vmResume;if(n==1||n%256==0)Log("native_to_vm_resume",frame->pc,host->reason);
  }else{
   ++runtime.dispatchFailures;spdlog::error("DAK exact-PC continuation refused by VM at {}; prefix is not replayed",frame->pc);Log("vm_resume_refused",frame->pc,host->reason);
  }