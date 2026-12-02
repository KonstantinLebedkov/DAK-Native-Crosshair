.info
  .source "DAKNativeCrosshair.psc"
  .modifyTime 1796195893
  .compileTime 1796195979
  .user "lebed"
  .computer "KOSTJA-S_NOTE"
.endInfo
.userFlagsRef
  .flag hidden 0
  .flag conditional 1
.endUserFlagsRef
.objectTable
  .object DAKNativeCrosshair 
    .userFlags 1
    .docString ""
    .autoState 
    .variableTable
    .endVariableTable
    .propertyTable
    .endPropertyTable
    .stateTable
      .state
        .function GetState
          .userFlags 0
          .docString "Function that returns the current state"
          .return String
          .paramTable
          .endParamTable
          .localTable
          .endLocalTable
          .code
            RETURN ::state
          .endCode
        .endFunction
        .function GotoState
          .userFlags 0
          .docString "Function that switches this object to the specified state"
          .return None
          .paramTable
            .param newState String
          .endParamTable
          .localTable
            .local ::NoneVar None
          .endLocalTable
          .code
            CALLMETHOD onEndState self ::NoneVar
            ASSIGN ::state newState
            CALLMETHOD onBeginState self ::NoneVar
          .endCode
        .endFunction
        .function SetHarvestIfDifferent native static
          .userFlags 0
          .docString ""
          .return Bool
          .paramTable
            .param target GlobalVariable
            .param expected Float
          .endParamTable
        .endFunction
        .function Invalidate native static
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param receiver ReferenceAlias
          .endParamTable
        .endFunction
        .function Claim native static
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param ticket String
            .param receiver ReferenceAlias
          .endParamTable
        .endFunction
        .function Complete native static
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param ticket String
            .param receiver ReferenceAlias
            .param lastRefIsNone Bool
          .endParamTable
        .endFunction
        .function ExtendedAvailable1 native static
          .userFlags 0
          .docString ""
          .return Bool
          .paramTable
          .endParamTable
        .endFunction
        .function Begin1 native static
          .userFlags 0
          .docString ""
          .return DAKN_Frame1
          .paramTable
            .param receiver ReferenceAlias
            .param program Int
            .param text String
            .param actorArg Actor
            .param perkArg Perk
          .endParamTable
        .endFunction
        .function ContinueFrame1 native static
          .userFlags 0
          .docString ""
          .return DAKN_Frame1
          .paramTable
            .param receiver ReferenceAlias
            .param pending DAKN_Frame1
          .endParamTable
        .endFunction
        .function AcceptReceipt1 native static
          .userFlags 0
          .docString ""
          .return Bool
          .paramTable
            .param ticket Int
            .param ownerToken String
          .endParamTable
        .endFunction
        .function PendingReceiptCount1 native static
          .userFlags 0
          .docString ""
          .return Int
          .paramTable
          .endParamTable
        .endFunction
        .function ReceiptState1 native static
          .userFlags 0
          .docString ""
          .return Int
          .paramTable
            .param ticket Int
          .endParamTable
        .endFunction
        .function RetryPublications1 native static
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
          .endParamTable
        .endFunction
        .function CancelReceipt1 native static
          .userFlags 0
          .docString ""
          .return Bool
          .paramTable
            .param ticket Int
          .endParamTable
        .endFunction
        .function AttachNative native static
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param receiver ReferenceAlias
          .endParamTable
        .endFunction
        .function NativeLastRef native static
          .userFlags 0
          .docString ""
          .return ObjectReference
          .paramTable
          .endParamTable
        .endFunction
        .function NativeLastSeed native static
          .userFlags 0
          .docString ""
          .return Form
          .paramTable
          .endParamTable
        .endFunction
        .function NativeSeedReference native static
          .userFlags 0
          .docString ""
          .return ObjectReference
          .paramTable
          .endParamTable
        .endFunction
        .function SetNativeLastSeed native static
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param value Form
          .endParamTable
        .endFunction
        .function SetNativeSeedReference native static
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param value ObjectReference
          .endParamTable
        .endFunction
        .function onBeginState
          .userFlags 0
          .docString "Event received when this state is switched to"
          .return None
          .paramTable
          .endParamTable
          .localTable
          .endLocalTable
          .code
          .endCode
        .endFunction
        .function onEndState
          .userFlags 0
          .docString "Event received when this state is switched away from"
          .return None
          .paramTable
          .endParamTable
          .localTable
          .endLocalTable
          .code
          .endCode
        .endFunction
      .endState
    .endStateTable
  .endObject
.endObjectTable