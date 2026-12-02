.info
  .source "DAK_AddonsCollectionQuestScript.psc"
  .modifyTime 1796113687
  .compileTime 1796113832
  .user "lebed"
  .computer "KOSTJA-S_NOTE"
.endInfo
.userFlagsRef
  .flag hidden 0
  .flag conditional 1
.endUserFlagsRef
.objectTable
  .object DAK_AddonsCollectionQuestScript ReferenceAlias
    .userFlags 0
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
        .function DAKN_VMOriginal1_OnInit 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
          .endParamTable
          .localTable
            .local ::temp0 referencealias
            .local ::nonevar none
          .endLocalTable
          .code
            CAST ::temp0 self ;@line 4
            CALLSTATIC daknativecrosshair AttachNative ::nonevar ::temp0 ;@line 4
          .endCode
        .endFunction
        .function DAKN_VMOriginal1_OnPlayerLoadGame 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
          .endParamTable
          .localTable
            .local ::temp1 referencealias
            .local ::nonevar none
          .endLocalTable
          .code
            CAST ::temp1 self ;@line 8
            CALLSTATIC daknativecrosshair AttachNative ::nonevar ::temp1 ;@line 8
          .endCode
        .endFunction
        .function DAKN_VMResume1_OnInit 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param F DAKN_Frame1
          .endParamTable
          .localTable
            .local ::temp2 referencealias
            .local ::nonevar none
          .endLocalTable
          .code
            CAST ::temp2 self ;@line 12
            CALLSTATIC daknativecrosshair AttachNative ::nonevar ::temp2 ;@line 12
          .endCode
        .endFunction
        .function DAKN_VMResume1_OnPlayerLoadGame 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param F DAKN_Frame1
          .endParamTable
          .localTable
            .local ::temp3 referencealias
            .local ::nonevar none
          .endLocalTable
          .code
            CAST ::temp3 self ;@line 16
            CALLSTATIC daknativecrosshair AttachNative ::nonevar ::temp3 ;@line 16
          .endCode
        .endFunction
      .endState
    .endStateTable
  .endObject
.endObjectTable