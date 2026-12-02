Scriptname DAKNativeCrosshair Hidden
; Normal engine scheduling: gameplay callbacks are NOT callable from tasklets.
Bool Function SetHarvestIfDifferent(GlobalVariable target, Float expected) Global Native
; Legacy 1.0.0 saved continuations retain their original gameplay body.
Function Invalidate(ReferenceAlias receiver) Global Native
Function Claim(String ticket, ReferenceAlias receiver) Global Native
Function Complete(String ticket, ReferenceAlias receiver, Bool lastRefIsNone) Global Native

Bool Function ExtendedAvailable1() Global Native
DAKN_Frame1 Function Begin1(ReferenceAlias receiver, Int program, String text, Actor actorArg, Perk perkArg) Global Native
DAKN_Frame1 Function ContinueFrame1(ReferenceAlias receiver, DAKN_Frame1 pending) Global Native
Bool Function AcceptReceipt1(Int ticket, String ownerToken) Global Native
Int Function PendingReceiptCount1() Global Native
Int Function ReceiptState1(Int ticket) Global Native
Function RetryPublications1() Global Native
Bool Function CancelReceipt1(Int ticket) Global Native

; Setup/read operations for init/load/menu paths only. Never called by crosshair.
Function AttachNative(ReferenceAlias receiver) Global Native
ObjectReference Function NativeLastRef() Global Native

; Native authority for public AC properties. Menu processing does not call VM.
Form Function NativeLastSeed() Global Native
ObjectReference Function NativeSeedReference() Global Native
Function SetNativeLastSeed(Form value) Global Native
Function SetNativeSeedReference(ObjectReference value) Global Native
