.info
  .source "DAK_AddonsCollectionQuestScript.psc"
  .modifyTime 1796195893
  .compileTime 1796195916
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
      .variable ::PlayerRef_var actor
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_MerchantTradePerk_var perk
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_TrainerPerk_var perk
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_FollowerPerk_var perk
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_PlanterPerk_var perk
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_HorseInventoryPerk_var perk
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_BooksPerk_var perk
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_ArmorPerk_var perk
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_WeaponPerk_var perk
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_FoodPerk_var perk
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_IngredientPerk_var perk
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_ScrollPerk_var perk
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_SomethingPlanted_var globalvariable
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_ReadyToHarvest_var globalvariable
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_NoSeeds_var globalvariable
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_PlanterShowMessages_var globalvariable
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_HarvestRange_var globalvariable
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::BYOHPlanterSoil_var activator
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::TGFKhajiitEnabler_var objectreference
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_NoMoreSeeds_var message
        .userFlags 0
        .initialValue None
      .endVariable
      .variable ::DAK_LastSeedInfo_var message
        .userFlags 0
        .initialValue None
      .endVariable
      .variable LastRef ObjectReference
        .userFlags 0
        .initialValue None
      .endVariable
      .variable SeedOpenGiftMenu Form
        .userFlags 0
        .initialValue None
      .endVariable
    .endVariableTable
    .propertyTable
	  .property PlayerRef Actor auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::PlayerRef_var
	  .endProperty
	  .property DAK_MerchantTradePerk Perk auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_MerchantTradePerk_var
	  .endProperty
	  .property DAK_TrainerPerk Perk auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_TrainerPerk_var
	  .endProperty
	  .property DAK_FollowerPerk Perk auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_FollowerPerk_var
	  .endProperty
	  .property DAK_PlanterPerk Perk auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_PlanterPerk_var
	  .endProperty
	  .property DAK_HorseInventoryPerk Perk auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_HorseInventoryPerk_var
	  .endProperty
	  .property DAK_BooksPerk Perk auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_BooksPerk_var
	  .endProperty
	  .property DAK_ArmorPerk Perk auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_ArmorPerk_var
	  .endProperty
	  .property DAK_WeaponPerk Perk auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_WeaponPerk_var
	  .endProperty
	  .property DAK_FoodPerk Perk auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_FoodPerk_var
	  .endProperty
	  .property DAK_IngredientPerk Perk auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_IngredientPerk_var
	  .endProperty
	  .property DAK_ScrollPerk Perk auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_ScrollPerk_var
	  .endProperty
	  .property DAK_SomethingPlanted GlobalVariable auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_SomethingPlanted_var
	  .endProperty
	  .property DAK_ReadyToHarvest GlobalVariable auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_ReadyToHarvest_var
	  .endProperty
	  .property DAK_NoSeeds GlobalVariable auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_NoSeeds_var
	  .endProperty
	  .property DAK_PlanterShowMessages GlobalVariable auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_PlanterShowMessages_var
	  .endProperty
	  .property DAK_HarvestRange GlobalVariable auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_HarvestRange_var
	  .endProperty
	  .property BYOHPlanterSoil Activator auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::BYOHPlanterSoil_var
	  .endProperty
	  .property LastSeed Form
	    .userFlags 0
	    .docString ""
	    .function Get 
	      .userFlags 0
	      .docString ""
	      .return Form
	      .paramTable
	      .endParamTable
	      .localTable
	        .local ::temp0 form
	      .endLocalTable
	      .code
	        CALLSTATIC daknativecrosshair NativeLastSeed ::temp0  ;@line 34
	        RETURN ::temp0 ;@line 34
	      .endCode
	    .endFunction
	    .function Set 
	      .userFlags 0
	      .docString ""
	      .return NONE
	      .paramTable
	        .param value Form
	      .endParamTable
	      .localTable
	        .local ::nonevar none
	      .endLocalTable
	      .code
	        CALLSTATIC daknativecrosshair SetNativeLastSeed ::nonevar value ;@line 37
	      .endCode
	    .endFunction
	  .endProperty
	  .property LastSeedRef ObjectReference
	    .userFlags 0
	    .docString ""
	    .function Get 
	      .userFlags 0
	      .docString ""
	      .return ObjectReference
	      .paramTable
	      .endParamTable
	      .localTable
	        .local ::temp1 objectreference
	      .endLocalTable
	      .code
	        CALLSTATIC daknativecrosshair NativeSeedReference ::temp1  ;@line 43
	        RETURN ::temp1 ;@line 43
	      .endCode
	    .endFunction
	    .function Set 
	      .userFlags 0
	      .docString ""
	      .return NONE
	      .paramTable
	        .param value ObjectReference
	      .endParamTable
	      .localTable
	        .local ::nonevar none
	      .endLocalTable
	      .code
	        CALLSTATIC daknativecrosshair SetNativeSeedReference ::nonevar value ;@line 46
	      .endCode
	    .endFunction
	  .endProperty
	  .property TGFKhajiitEnabler ObjectReference auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::TGFKhajiitEnabler_var
	  .endProperty
	  .property DAK_NoMoreSeeds Message auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_NoMoreSeeds_var
	  .endProperty
	  .property DAK_LastSeedInfo Message auto
	    .userFlags 0
	    .docString ""
	    .autoVar ::DAK_LastSeedInfo_var
	  .endProperty
	  .property PluginName String
	    .userFlags 1
	    .docString ""
	    .function get 
	      .userFlags 0
	      .docString ""
	      .return string
	      .paramTable
	      .endParamTable
	      .localTable
	      .endLocalTable
	      .code
	        RETURN "Dynamic Activation Key - MCM" ;@line 61
	      .endCode
	    .endFunction
	  .endProperty
	  .property DAKN_NativeIngressContract2 Bool
	    .userFlags 1
	    .docString ""
	    .function get 
	      .userFlags 0
	      .docString ""
	      .return bool
	      .paramTable
	      .endParamTable
	      .localTable
	      .endLocalTable
	      .code
	        RETURN True ;@line 134
	      .endCode
	    .endFunction
	  .endProperty
	  .property DAKN_NativeBodyContract3 Bool
	    .userFlags 1
	    .docString ""
	    .function get 
	      .userFlags 0
	      .docString ""
	      .return bool
	      .paramTable
	      .endParamTable
	      .localTable
	      .endLocalTable
	      .code
	        RETURN True ;@line 547
	      .endCode
	    .endFunction
	  .endProperty
	  .property DAKN_ReceiptContract1 Bool
	    .userFlags 1
	    .docString ""
	    .function get 
	      .userFlags 0
	      .docString ""
	      .return bool
	      .paramTable
	      .endParamTable
	      .localTable
	      .endLocalTable
	      .code
	        RETURN True ;@line 555
	      .endCode
	    .endFunction
	  .endProperty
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
        .function OnInit 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
          .endParamTable
          .localTable
            .local ::temp2 int
            .local ::temp3 bool
            .local ::nonevar none
            .local ::temp4 bool
            .local ::temp5 referencealias
            .local ::temp6 actor
            .local ::temp7 perk
            .local ::temp8 dakn_frame1
            .local f DAKN_Frame1
          .endLocalTable
          .code
            CALLSTATIC skse GetPluginVersion ::temp2 "DAKNativeCrosshair" ;@line 64
            COMPAREGTE ::temp3 ::temp2 0 ;@line 64
            JUMPF ::temp3 label5 ;@line 64
            CALLSTATIC daknativecrosshair ExtendedAvailable1 ::temp4  ;@line 65
            JUMPF ::temp4 label4 ;@line 65
            CAST ::temp5 self ;@line 66
            CAST ::temp6 None ;@line 66
            CAST ::temp7 None ;@line 66
            CALLSTATIC daknativecrosshair Begin1 ::temp8 ::temp5 2 "" ::temp6 ::temp7 ;@line 66
            ASSIGN f ::temp8 ;@line 66
            JUMPF f label3 ;@line 67
            CALLMETHOD DAKN_FinishFrame1 self ::temp8 f ;@line 68
            ASSIGN f ::temp8 ;@line 68
            JUMP label2
            label3:
            label2:
            RETURN none ;@line 70
            JUMP label1
            label4:
            label1:
            JUMP label0
            label5:
            label0:
            CALLMETHOD DAKN_VMOriginal1_OnInit self ::nonevar  ;@line 73
          .endCode
        .endFunction
        .function OnPlayerLoadGame 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
          .endParamTable
          .localTable
            .local ::temp9 int
            .local ::temp10 bool
            .local ::nonevar none
            .local ::temp11 bool
            .local ::temp12 referencealias
            .local ::temp13 actor
            .local ::temp14 perk
            .local ::temp15 dakn_frame1
            .local f DAKN_Frame1
          .endLocalTable
          .code
            CALLSTATIC skse GetPluginVersion ::temp9 "DAKNativeCrosshair" ;@line 77
            COMPAREGTE ::temp10 ::temp9 0 ;@line 77
            JUMPF ::temp10 label11 ;@line 77
            CALLSTATIC daknativecrosshair ExtendedAvailable1 ::temp11  ;@line 78
            JUMPF ::temp11 label10 ;@line 78
            CAST ::temp12 self ;@line 79
            CAST ::temp13 None ;@line 79
            CAST ::temp14 None ;@line 79
            CALLSTATIC daknativecrosshair Begin1 ::temp15 ::temp12 3 "" ::temp13 ::temp14 ;@line 79
            ASSIGN f ::temp15 ;@line 79
            JUMPF f label9 ;@line 80
            CALLMETHOD DAKN_FinishFrame1 self ::temp15 f ;@line 81
            ASSIGN f ::temp15 ;@line 81
            JUMP label8
            label9:
            label8:
            RETURN none ;@line 83
            JUMP label7
            label10:
            label7:
            JUMP label6
            label11:
            label6:
            CALLMETHOD DAKN_VMOriginal1_OnPlayerLoadGame self ::nonevar  ;@line 86
          .endCode
        .endFunction
        .function SetPerkState 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param p perk
            .param settings String
          .endParamTable
          .localTable
            .local ::temp16 int
            .local ::temp17 bool
            .local ::nonevar none
            .local ::temp18 bool
            .local ::temp19 referencealias
            .local ::temp20 actor
            .local ::temp21 dakn_frame1
            .local f DAKN_Frame1
          .endLocalTable
          .code
            CALLSTATIC skse GetPluginVersion ::temp16 "DAKNativeCrosshair" ;@line 90
            COMPAREGTE ::temp17 ::temp16 0 ;@line 90
            JUMPF ::temp17 label17 ;@line 90
            CALLSTATIC daknativecrosshair ExtendedAvailable1 ::temp18  ;@line 91
            JUMPF ::temp18 label16 ;@line 91
            CAST ::temp19 self ;@line 92
            CAST ::temp20 None ;@line 92
            CALLSTATIC daknativecrosshair Begin1 ::temp21 ::temp19 5 settings ::temp20 p ;@line 92
            ASSIGN f ::temp21 ;@line 92
            JUMPF f label15 ;@line 93
            CALLMETHOD DAKN_FinishFrame1 self ::temp21 f ;@line 94
            ASSIGN f ::temp21 ;@line 94
            JUMP label14
            label15:
            label14:
            RETURN none ;@line 96
            JUMP label13
            label16:
            label13:
            JUMP label12
            label17:
            label12:
            CALLMETHOD DAKN_VMOriginal1_SetPerkState self ::nonevar p settings ;@line 99
          .endCode
        .endFunction
        .function SetAllPerksState 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
          .endParamTable
          .localTable
            .local ::temp22 int
            .local ::temp23 bool
            .local ::nonevar none
            .local ::temp24 bool
            .local ::temp25 referencealias
            .local ::temp26 actor
            .local ::temp27 perk
            .local ::temp28 dakn_frame1
            .local f DAKN_Frame1
          .endLocalTable
          .code
            CALLSTATIC skse GetPluginVersion ::temp22 "DAKNativeCrosshair" ;@line 103
            COMPAREGTE ::temp23 ::temp22 0 ;@line 103
            JUMPF ::temp23 label23 ;@line 103
            CALLSTATIC daknativecrosshair ExtendedAvailable1 ::temp24  ;@line 104
            JUMPF ::temp24 label22 ;@line 104
            CAST ::temp25 self ;@line 105
            CAST ::temp26 None ;@line 105
            CAST ::temp27 None ;@line 105
            CALLSTATIC daknativecrosshair Begin1 ::temp28 ::temp25 4 "" ::temp26 ::temp27 ;@line 105
            ASSIGN f ::temp28 ;@line 105
            JUMPF f label21 ;@line 106
            CALLMETHOD DAKN_FinishFrame1 self ::temp28 f ;@line 107
            ASSIGN f ::temp28 ;@line 107
            JUMP label20
            label21:
            label20:
            RETURN none ;@line 109
            JUMP label19
            label22:
            label19:
            JUMP label18
            label23:
            label18:
            CALLMETHOD DAKN_VMOriginal1_SetAllPerksState self ::nonevar  ;@line 112
          .endCode
        .endFunction
        .function GetAllPlantsFromPlanters 
          .userFlags 0
          .docString ""
          .return ObjectReference[]
          .paramTable
            .param akActor actor
          .endParamTable
          .localTable
            .local ::temp29 int
            .local ::temp30 bool
            .local ::temp36 objectreference[]
            .local ::temp31 bool
            .local ::temp32 referencealias
            .local ::temp33 perk
            .local ::temp34 dakn_frame1
            .local ::temp35 objectreference[]
            .local f DAKN_Frame1
          .endLocalTable
          .code
            CALLSTATIC skse GetPluginVersion ::temp29 "DAKNativeCrosshair" ;@line 116
            COMPAREGTE ::temp30 ::temp29 0 ;@line 116
            JUMPF ::temp30 label29 ;@line 116
            CALLSTATIC daknativecrosshair ExtendedAvailable1 ::temp31  ;@line 117
            JUMPF ::temp31 label28 ;@line 117
            CAST ::temp32 self ;@line 118
            CAST ::temp33 None ;@line 118
            CALLSTATIC daknativecrosshair Begin1 ::temp34 ::temp32 6 "" akActor ::temp33 ;@line 118
            ASSIGN f ::temp34 ;@line 118
            JUMPF f label27 ;@line 119
            CALLMETHOD DAKN_FinishFrame1 self ::temp34 f ;@line 120
            ASSIGN f ::temp34 ;@line 120
            JUMP label26
            label27:
            label26:
            PROPGET ResultRefs f ::temp35 ;@line 122
            RETURN ::temp35 ;@line 122
            JUMP label25
            label28:
            label25:
            JUMP label24
            label29:
            label24:
            CALLMETHOD DAKN_VMOriginal1_GetAllPlantsFromPlanters self ::temp36 akActor ;@line 125
            RETURN ::temp36 ;@line 125
          .endCode
        .endFunction
        .function DAKN_VMOriginal1_OnInit 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
          .endParamTable
          .localTable
            .local ::nonevar none
            .local ::temp37 referencealias
          .endLocalTable
          .code
            CALLMETHOD SetAllPerksState self ::nonevar  ;@line 140
            CAST ::temp37 self ;@line 141
            CALLSTATIC daknativecrosshair AttachNative ::nonevar ::temp37 ;@line 141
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
            .local ::temp38 int
            .local ::temp39 bool
            .local pc Int
            .local ::temp40 bool
            .local ::temp41 bool
            .local ::nonevar none
            .local ::temp42 referencealias
          .endLocalTable
          .code
            PROPGET PC F ::temp38 ;@line 144
            ASSIGN pc ::temp38 ;@line 144
            label30:
            COMPAREGTE ::temp39 pc 0 ;@line 145
            JUMPF ::temp39 label31 ;@line 145
            COMPAREEQ ::temp40 pc 0 ;@line 146
            JUMPF ::temp40 label35 ;@line 146
            CALLMETHOD SetAllPerksState self ::nonevar  ;@line 147
            ASSIGN pc 1 ;@line 148
            JUMP label32
            label35:
            COMPAREEQ ::temp41 pc 1 ;@line 149
            JUMPF ::temp41 label33 ;@line 149
            ASSIGN pc 2 ;@line 150
            JUMP label32
            label33:
            COMPAREEQ ::temp41 pc 2 ;@line 151
            JUMPF ::temp41 label34 ;@line 151
            CAST ::temp42 self ;@line 152
            CALLSTATIC daknativecrosshair AttachNative ::nonevar ::temp42 ;@line 152
            ASSIGN pc 3 ;@line 153
            JUMP label32
            label34:
            RETURN none ;@line 155
            label32:
            JUMP label30
            label31:
          .endCode
        .endFunction
        .function DAKN_VMOriginal1_OnPlayerLoadGame 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
          .endParamTable
          .localTable
            .local ::nonevar none
            .local ::temp43 referencealias
          .endLocalTable
          .code
            CALLMETHOD SetAllPerksState self ::nonevar  ;@line 161
            CAST ::temp43 self ;@line 162
            CALLSTATIC daknativecrosshair AttachNative ::nonevar ::temp43 ;@line 162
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
            .local ::temp44 int
            .local ::temp45 bool
            .local pc Int
            .local ::temp46 bool
            .local ::temp47 bool
            .local ::nonevar none
            .local ::temp48 referencealias
          .endLocalTable
          .code
            PROPGET PC F ::temp44 ;@line 165
            ASSIGN pc ::temp44 ;@line 165
            label36:
            COMPAREGTE ::temp45 pc 0 ;@line 166
            JUMPF ::temp45 label37 ;@line 166
            COMPAREEQ ::temp46 pc 0 ;@line 167
            JUMPF ::temp46 label41 ;@line 167
            CALLMETHOD SetAllPerksState self ::nonevar  ;@line 168
            ASSIGN pc 1 ;@line 169
            JUMP label38
            label41:
            COMPAREEQ ::temp47 pc 1 ;@line 170
            JUMPF ::temp47 label39 ;@line 170
            ASSIGN pc 2 ;@line 171
            JUMP label38
            label39:
            COMPAREEQ ::temp47 pc 2 ;@line 172
            JUMPF ::temp47 label40 ;@line 172
            CAST ::temp48 self ;@line 173
            CALLSTATIC daknativecrosshair AttachNative ::nonevar ::temp48 ;@line 173
            ASSIGN pc 3 ;@line 174
            JUMP label38
            label40:
            RETURN none ;@line 176
            label38:
            JUMP label36
            label37:
          .endCode
        .endFunction
        .function DAKN_VMOriginal1_SetAllPerksState 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
          .endParamTable
          .localTable
            .local ::nonevar none
          .endLocalTable
          .code
            CALLMETHOD SetPerkState self ::nonevar ::DAK_MerchantTradePerk_var "bTrade:Addons" ;@line 182
            CALLMETHOD SetPerkState self ::nonevar ::DAK_TrainerPerk_var "bTrain:Addons" ;@line 183
            CALLMETHOD SetPerkState self ::nonevar ::DAK_FollowerPerk_var "bFollower:Addons" ;@line 184
            CALLMETHOD SetPerkState self ::nonevar ::DAK_PlanterPerk_var "bPlants:Addons" ;@line 185
            CALLMETHOD SetPerkState self ::nonevar ::DAK_HorseInventoryPerk_var "bHorseInventory:Addons" ;@line 187
            CALLMETHOD SetPerkState self ::nonevar ::DAK_BooksPerk_var "bBooks:Addons" ;@line 188
            CALLMETHOD SetPerkState self ::nonevar ::DAK_ArmorPerk_var "bArmor:Addons" ;@line 189
            CALLMETHOD SetPerkState self ::nonevar ::DAK_WeaponPerk_var "bWeapon:Addons" ;@line 190
            CALLMETHOD SetPerkState self ::nonevar ::DAK_FoodPerk_var "bFood:Addons" ;@line 191
            CALLMETHOD SetPerkState self ::nonevar ::DAK_IngredientPerk_var "bIngredient:Addons" ;@line 192
            CALLMETHOD SetPerkState self ::nonevar ::DAK_ScrollPerk_var "bScroll:Addons" ;@line 193
          .endCode
        .endFunction
        .function DAKN_VMResume1_SetAllPerksState 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param F DAKN_Frame1
          .endParamTable
          .localTable
            .local ::temp49 int
            .local ::temp50 bool
            .local pc Int
            .local ::temp51 bool
            .local ::temp52 bool
            .local ::nonevar none
          .endLocalTable
          .code
            PROPGET PC F ::temp49 ;@line 196
            ASSIGN pc ::temp49 ;@line 196
            label42:
            COMPAREGTE ::temp50 pc 0 ;@line 197
            JUMPF ::temp50 label43 ;@line 197
            COMPAREEQ ::temp51 pc 0 ;@line 198
            JUMPF ::temp51 label55 ;@line 198
            CALLMETHOD SetPerkState self ::nonevar ::DAK_MerchantTradePerk_var "bTrade:Addons" ;@line 199
            ASSIGN pc 1 ;@line 200
            JUMP label44
            label55:
            COMPAREEQ ::temp52 pc 1 ;@line 201
            JUMPF ::temp52 label45 ;@line 201
            CALLMETHOD SetPerkState self ::nonevar ::DAK_TrainerPerk_var "bTrain:Addons" ;@line 202
            ASSIGN pc 2 ;@line 203
            JUMP label44
            label45:
            COMPAREEQ ::temp52 pc 2 ;@line 204
            JUMPF ::temp52 label46 ;@line 204
            CALLMETHOD SetPerkState self ::nonevar ::DAK_FollowerPerk_var "bFollower:Addons" ;@line 205
            ASSIGN pc 3 ;@line 206
            JUMP label44
            label46:
            COMPAREEQ ::temp52 pc 3 ;@line 207
            JUMPF ::temp52 label47 ;@line 207
            CALLMETHOD SetPerkState self ::nonevar ::DAK_PlanterPerk_var "bPlants:Addons" ;@line 208
            ASSIGN pc 4 ;@line 209
            JUMP label44
            label47:
            COMPAREEQ ::temp52 pc 4 ;@line 210
            JUMPF ::temp52 label48 ;@line 210
            CALLMETHOD SetPerkState self ::nonevar ::DAK_HorseInventoryPerk_var "bHorseInventory:Addons" ;@line 211
            ASSIGN pc 5 ;@line 212
            JUMP label44
            label48:
            COMPAREEQ ::temp52 pc 5 ;@line 213
            JUMPF ::temp52 label49 ;@line 213
            CALLMETHOD SetPerkState self ::nonevar ::DAK_BooksPerk_var "bBooks:Addons" ;@line 214
            ASSIGN pc 6 ;@line 215
            JUMP label44
            label49:
            COMPAREEQ ::temp52 pc 6 ;@line 216
            JUMPF ::temp52 label50 ;@line 216
            CALLMETHOD SetPerkState self ::nonevar ::DAK_ArmorPerk_var "bArmor:Addons" ;@line 217
            ASSIGN pc 7 ;@line 218
            JUMP label44
            label50:
            COMPAREEQ ::temp52 pc 7 ;@line 219
            JUMPF ::temp52 label51 ;@line 219
            CALLMETHOD SetPerkState self ::nonevar ::DAK_WeaponPerk_var "bWeapon:Addons" ;@line 220
            ASSIGN pc 8 ;@line 221
            JUMP label44
            label51:
            COMPAREEQ ::temp52 pc 8 ;@line 222
            JUMPF ::temp52 label52 ;@line 222
            CALLMETHOD SetPerkState self ::nonevar ::DAK_FoodPerk_var "bFood:Addons" ;@line 223
            ASSIGN pc 9 ;@line 224
            JUMP label44
            label52:
            COMPAREEQ ::temp52 pc 9 ;@line 225
            JUMPF ::temp52 label53 ;@line 225
            CALLMETHOD SetPerkState self ::nonevar ::DAK_IngredientPerk_var "bIngredient:Addons" ;@line 226
            ASSIGN pc 10 ;@line 227
            JUMP label44
            label53:
            COMPAREEQ ::temp52 pc 10 ;@line 228
            JUMPF ::temp52 label54 ;@line 228
            CALLMETHOD SetPerkState self ::nonevar ::DAK_ScrollPerk_var "bScroll:Addons" ;@line 229
            ASSIGN pc 11 ;@line 230
            JUMP label44
            label54:
            RETURN none ;@line 232
            label44:
            JUMP label42
            label43:
          .endCode
        .endFunction
        .function DAKN_VMOriginal1_SetPerkState 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param p Perk
            .param settings String
          .endParamTable
          .localTable
            .local ::temp53 string
            .local ::temp54 bool
            .local ::temp55 bool
            .local ::temp56 bool
            .local ::nonevar none
          .endLocalTable
          .code
            PROPGET PluginName self ::temp53 ;@line 238
            CALLSTATIC mcm GetModSettingBool ::temp54 ::temp53 settings ;@line 238
            CAST ::temp54 ::temp54 ;@line 238
            JUMPF ::temp54 label57 ;@line 238
            CALLMETHOD HasPerk ::PlayerRef_var ::temp55 p ;@line 238
            NOT ::temp55 ::temp55 ;@line 238
            CAST ::temp54 ::temp55 ;@line 238
            label57:
            JUMPF ::temp54 label60 ;@line 238
            CALLMETHOD AddPerk ::PlayerRef_var ::nonevar p ;@line 239
            JUMP label56
            label60:
            PROPGET PluginName self ::temp53 ;@line 240
            CALLSTATIC mcm GetModSettingBool ::temp55 ::temp53 settings ;@line 240
            NOT ::temp55 ::temp55 ;@line 240
            CAST ::temp55 ::temp55 ;@line 240
            JUMPF ::temp55 label58 ;@line 240
            CALLMETHOD HasPerk ::PlayerRef_var ::temp56 p ;@line 240
            CAST ::temp55 ::temp56 ;@line 240
            label58:
            JUMPF ::temp55 label59 ;@line 240
            CALLMETHOD RemovePerk ::PlayerRef_var ::nonevar p ;@line 241
            JUMP label56
            label59:
            label56:
          .endCode
        .endFunction
        .function DAKN_VMResume1_SetPerkState 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param F DAKN_Frame1
          .endParamTable
          .localTable
            .local ::temp57 int
            .local ::temp58 perk
            .local ::temp59 string
            .local ::temp60 bool
            .local pc Int
            .local N0 perk
            .local N1 String
            .local N2 String
            .local N3 Bool
            .local N4 Bool
            .local N5 Bool
            .local ::temp61 bool
            .local ::temp62 bool
            .local ::temp63 bool
            .local ::nonevar none
          .endLocalTable
          .code
            PROPGET PC F ::temp57 ;@line 246
            ASSIGN pc ::temp57 ;@line 246
            PROPGET L5_0 F ::temp58 ;@line 247
            ASSIGN N0 ::temp58 ;@line 247
            PROPGET L5_1 F ::temp59 ;@line 248
            ASSIGN N1 ::temp59 ;@line 248
            PROPGET L5_2 F ::temp59 ;@line 249
            ASSIGN N2 ::temp59 ;@line 249
            PROPGET L5_3 F ::temp60 ;@line 250
            ASSIGN N3 ::temp60 ;@line 250
            PROPGET L5_4 F ::temp60 ;@line 251
            ASSIGN N4 ::temp60 ;@line 251
            PROPGET L5_5 F ::temp60 ;@line 252
            ASSIGN N5 ::temp60 ;@line 252
            label61:
            COMPAREGTE ::temp60 pc 0 ;@line 253
            JUMPF ::temp60 label62 ;@line 253
            COMPAREEQ ::temp61 pc 0 ;@line 254
            JUMPF ::temp61 label91 ;@line 254
            PROPGET PluginName self ::temp59 ;@line 255
            ASSIGN N2 ::temp59 ;@line 255
            ASSIGN pc 1 ;@line 256
            JUMP label63
            label91:
            COMPAREEQ ::temp62 pc 1 ;@line 257
            JUMPF ::temp62 label64 ;@line 257
            CALLSTATIC mcm GetModSettingBool ::temp63 N2 N1 ;@line 258
            ASSIGN N3 ::temp63 ;@line 258
            ASSIGN pc 2 ;@line 259
            JUMP label63
            label64:
            COMPAREEQ ::temp63 pc 2 ;@line 260
            JUMPF ::temp63 label65 ;@line 260
            CAST ::temp62 N3 ;@line 261
            ASSIGN N3 ::temp62 ;@line 261
            ASSIGN pc 3 ;@line 262
            JUMP label63
            label65:
            COMPAREEQ ::temp62 pc 3 ;@line 263
            JUMPF ::temp62 label68 ;@line 263
            NOT ::temp63 N3 ;@line 264
            JUMPF ::temp63 label67 ;@line 264
            ASSIGN pc 7 ;@line 265
            JUMP label66
            label67:
            ASSIGN pc 4 ;@line 267
            label66:
            JUMP label63
            label68:
            COMPAREEQ ::temp63 pc 4 ;@line 269
            JUMPF ::temp63 label69 ;@line 269
            CALLMETHOD HasPerk ::PlayerRef_var ::temp62 N0 ;@line 270
            ASSIGN N4 ::temp62 ;@line 270
            ASSIGN pc 5 ;@line 271
            JUMP label63
            label69:
            COMPAREEQ ::temp62 pc 5 ;@line 272
            JUMPF ::temp62 label70 ;@line 272
            NOT ::temp63 N4 ;@line 273
            ASSIGN N4 ::temp63 ;@line 273
            ASSIGN pc 6 ;@line 274
            JUMP label63
            label70:
            COMPAREEQ ::temp63 pc 6 ;@line 275
            JUMPF ::temp63 label71 ;@line 275
            CAST ::temp62 N4 ;@line 276
            ASSIGN N3 ::temp62 ;@line 276
            ASSIGN pc 7 ;@line 277
            JUMP label63
            label71:
            COMPAREEQ ::temp62 pc 7 ;@line 278
            JUMPF ::temp62 label74 ;@line 278
            NOT ::temp63 N3 ;@line 279
            JUMPF ::temp63 label73 ;@line 279
            ASSIGN pc 10 ;@line 280
            JUMP label72
            label73:
            ASSIGN pc 8 ;@line 282
            label72:
            JUMP label63
            label74:
            COMPAREEQ ::temp63 pc 8 ;@line 284
            JUMPF ::temp63 label75 ;@line 284
            CALLMETHOD AddPerk ::PlayerRef_var ::nonevar N0 ;@line 285
            ASSIGN pc 9 ;@line 286
            JUMP label63
            label75:
            COMPAREEQ ::temp62 pc 9 ;@line 287
            JUMPF ::temp62 label76 ;@line 287
            ASSIGN pc 20 ;@line 288
            JUMP label63
            label76:
            COMPAREEQ ::temp63 pc 10 ;@line 289
            JUMPF ::temp63 label77 ;@line 289
            PROPGET PluginName self ::temp59 ;@line 290
            ASSIGN N2 ::temp59 ;@line 290
            ASSIGN pc 11 ;@line 291
            JUMP label63
            label77:
            COMPAREEQ ::temp62 pc 11 ;@line 292
            JUMPF ::temp62 label78 ;@line 292
            CALLSTATIC mcm GetModSettingBool ::temp63 N2 N1 ;@line 293
            ASSIGN N4 ::temp63 ;@line 293
            ASSIGN pc 12 ;@line 294
            JUMP label63
            label78:
            COMPAREEQ ::temp63 pc 12 ;@line 295
            JUMPF ::temp63 label79 ;@line 295
            NOT ::temp62 N4 ;@line 296
            ASSIGN N4 ::temp62 ;@line 296
            ASSIGN pc 13 ;@line 297
            JUMP label63
            label79:
            COMPAREEQ ::temp62 pc 13 ;@line 298
            JUMPF ::temp62 label80 ;@line 298
            CAST ::temp63 N4 ;@line 299
            ASSIGN N4 ::temp63 ;@line 299
            ASSIGN pc 14 ;@line 300
            JUMP label63
            label80:
            COMPAREEQ ::temp63 pc 14 ;@line 301
            JUMPF ::temp63 label83 ;@line 301
            NOT ::temp62 N4 ;@line 302
            JUMPF ::temp62 label82 ;@line 302
            ASSIGN pc 17 ;@line 303
            JUMP label81
            label82:
            ASSIGN pc 15 ;@line 305
            label81:
            JUMP label63
            label83:
            COMPAREEQ ::temp62 pc 15 ;@line 307
            JUMPF ::temp62 label84 ;@line 307
            CALLMETHOD HasPerk ::PlayerRef_var ::temp63 N0 ;@line 308
            ASSIGN N5 ::temp63 ;@line 308
            ASSIGN pc 16 ;@line 309
            JUMP label63
            label84:
            COMPAREEQ ::temp63 pc 16 ;@line 310
            JUMPF ::temp63 label85 ;@line 310
            CAST ::temp62 N5 ;@line 311
            ASSIGN N4 ::temp62 ;@line 311
            ASSIGN pc 17 ;@line 312
            JUMP label63
            label85:
            COMPAREEQ ::temp62 pc 17 ;@line 313
            JUMPF ::temp62 label88 ;@line 313
            NOT ::temp63 N4 ;@line 314
            JUMPF ::temp63 label87 ;@line 314
            ASSIGN pc 20 ;@line 315
            JUMP label86
            label87:
            ASSIGN pc 18 ;@line 317
            label86:
            JUMP label63
            label88:
            COMPAREEQ ::temp63 pc 18 ;@line 319
            JUMPF ::temp63 label89 ;@line 319
            CALLMETHOD RemovePerk ::PlayerRef_var ::nonevar N0 ;@line 320
            ASSIGN pc 19 ;@line 321
            JUMP label63
            label89:
            COMPAREEQ ::temp62 pc 19 ;@line 322
            JUMPF ::temp62 label90 ;@line 322
            ASSIGN pc 20 ;@line 323
            JUMP label63
            label90:
            RETURN none ;@line 325
            label63:
            JUMP label61
            label62:
          .endCode
        .endFunction
        .function DAKN_VMOriginal1_GetAllPlantsFromPlanters 
          .userFlags 0
          .docString ""
          .return ObjectReference[]
          .paramTable
            .param akActor Actor
          .endParamTable
          .localTable
            .local ::temp64 cell
            .local ::temp65 int
            .local ::temp66 objectreference[]
            .local ::temp67 bool
            .local kCell Cell
            .local iIndex Int
            .local i Int
            .local objectReferencesList ObjectReference[]
            .local ::temp68 objectreference
            .local ::temp69 byohplantersoilscript
            .local soil BYOHPlanterSoilScript
            .local ::temp70 byohplantercontainerscript
            .local ::temp71 bool
            .local ::temp72 float
            .local ::temp73 float
            .local ::temp74 bool
            .local cont BYOHPlanterContainerScript
            .local ::temp75 objectreference
          .endLocalTable
          .code
            CALLMETHOD GetParentCell akActor ::temp64  ;@line 331
            ASSIGN kCell ::temp64 ;@line 331
            CALLMETHOD GetNumRefs kCell ::temp65 24 ;@line 332
            ASSIGN iIndex ::temp65 ;@line 332
            ASSIGN i 0 ;@line 333
            ARRAYCREATE ::temp66 100 ;@line 334
            ASSIGN objectReferencesList ::temp66 ;@line 334
            label92:
            CAST ::temp67 iIndex ;@line 335
            JUMPF ::temp67 label94 ;@line 335
            COMPARELT ::temp67 i 100 ;@line 335
            CAST ::temp67 ::temp67 ;@line 335
            label94:
            JUMPF ::temp67 label93 ;@line 335
            ISUBTRACT ::temp65 iIndex 1 ;@line 336
            ASSIGN iIndex ::temp65 ;@line 336
            CALLMETHOD GetNthRef kCell ::temp68 iIndex 24 ;@line 337
            CAST ::temp69 ::temp68 ;@line 337
            ASSIGN soil ::temp69 ;@line 337
            JUMPF soil label100 ;@line 338
            PROPGET PlanterContainer soil ::temp68 ;@line 339
            CAST ::temp70 ::temp68 ;@line 339
            ASSIGN cont ::temp70 ;@line 339
            CAST ::temp71 cont ;@line 340
            JUMPF ::temp71 label97 ;@line 340
            PROPGET plantedFloraRef cont ::temp68 ;@line 340
            CAST ::temp71 ::temp68 ;@line 340
            label97:
            CAST ::temp71 ::temp71 ;@line 340
            JUMPF ::temp71 label98 ;@line 340
            PROPGET plantedFloraRef cont ::temp68 ;@line 340
            CALLMETHOD GetDistance akActor ::temp72 ::temp68 ;@line 340
            CALLMETHOD GetValue ::DAK_HarvestRange_var ::temp73  ;@line 340
            COMPARELTE ::temp74 ::temp72 ::temp73 ;@line 340
            CAST ::temp71 ::temp74 ;@line 340
            label98:
            JUMPF ::temp71 label99 ;@line 340
            PROPGET plantedFloraRef cont ::temp75 ;@line 341
            ASSIGN ::temp68 ::temp75 ;@line 341
            ARRAYSETELEMENT objectReferencesList i ::temp68 ;@line 341
            IADD ::temp65 i 1 ;@line 342
            ASSIGN i ::temp65 ;@line 342
            JUMP label96
            label99:
            label96:
            JUMP label95
            label100:
            label95:
            JUMP label92
            label93:
            RETURN objectReferencesList ;@line 346
          .endCode
        .endFunction
        .function DAKN_VMResume1_GetAllPlantsFromPlanters 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param F DAKN_Frame1
          .endParamTable
          .localTable
            .local ::temp76 int
            .local ::temp77 actor
            .local ::temp78 cell
            .local ::temp79 objectreference[]
            .local ::temp80 bool
            .local ::temp81 objectreference
            .local ::temp82 byohplantersoilscript
            .local ::temp83 byohplantercontainerscript
            .local ::temp84 float
            .local pc Int
            .local N0 actor
            .local N1 cell
            .local N2 Int
            .local N3 ObjectReference[]
            .local N4 Bool
            .local N5 cell
            .local N6 Int
            .local N7 Int
            .local N8 ObjectReference[]
            .local N9 objectreference
            .local N10 byohplantersoilscript
            .local N11 byohplantersoilscript
            .local N12 byohplantercontainerscript
            .local N13 Bool
            .local N14 Float
            .local N15 Float
            .local N16 Bool
            .local N17 byohplantercontainerscript
            .local N18 objectreference
            .local ::temp85 bool
            .local ::temp86 bool
            .local ::temp87 bool
          .endLocalTable
          .code
            PROPGET PC F ::temp76 ;@line 349
            ASSIGN pc ::temp76 ;@line 349
            PROPGET L6_0 F ::temp77 ;@line 350
            ASSIGN N0 ::temp77 ;@line 350
            PROPGET L6_1 F ::temp78 ;@line 351
            ASSIGN N1 ::temp78 ;@line 351
            PROPGET L6_2 F ::temp76 ;@line 352
            ASSIGN N2 ::temp76 ;@line 352
            PROPGET L6_3 F ::temp79 ;@line 353
            ASSIGN N3 ::temp79 ;@line 353
            PROPGET L6_4 F ::temp80 ;@line 354
            ASSIGN N4 ::temp80 ;@line 354
            PROPGET L6_5 F ::temp78 ;@line 355
            ASSIGN N5 ::temp78 ;@line 355
            PROPGET L6_6 F ::temp76 ;@line 356
            ASSIGN N6 ::temp76 ;@line 356
            PROPGET L6_7 F ::temp76 ;@line 357
            ASSIGN N7 ::temp76 ;@line 357
            PROPGET L6_8 F ::temp79 ;@line 358
            ASSIGN N8 ::temp79 ;@line 358
            PROPGET L6_9 F ::temp81 ;@line 359
            ASSIGN N9 ::temp81 ;@line 359
            PROPGET L6_10 F ::temp82 ;@line 360
            ASSIGN N10 ::temp82 ;@line 360
            PROPGET L6_11 F ::temp82 ;@line 361
            ASSIGN N11 ::temp82 ;@line 361
            PROPGET L6_12 F ::temp83 ;@line 362
            ASSIGN N12 ::temp83 ;@line 362
            PROPGET L6_13 F ::temp80 ;@line 363
            ASSIGN N13 ::temp80 ;@line 363
            PROPGET L6_14 F ::temp84 ;@line 364
            ASSIGN N14 ::temp84 ;@line 364
            PROPGET L6_15 F ::temp84 ;@line 365
            ASSIGN N15 ::temp84 ;@line 365
            PROPGET L6_16 F ::temp80 ;@line 366
            ASSIGN N16 ::temp80 ;@line 366
            PROPGET L6_17 F ::temp83 ;@line 367
            ASSIGN N17 ::temp83 ;@line 367
            PROPGET L6_18 F ::temp81 ;@line 368
            ASSIGN N18 ::temp81 ;@line 368
            label101:
            COMPAREGTE ::temp80 pc 0 ;@line 369
            JUMPF ::temp80 label102 ;@line 369
            COMPAREEQ ::temp85 pc 0 ;@line 370
            JUMPF ::temp85 label157 ;@line 370
            CALLMETHOD GetParentCell N0 ::temp78  ;@line 371
            ASSIGN N1 ::temp78 ;@line 371
            ASSIGN pc 1 ;@line 372
            JUMP label103
            label157:
            COMPAREEQ ::temp86 pc 1 ;@line 373
            JUMPF ::temp86 label104 ;@line 373
            ASSIGN N5 N1 ;@line 374
            ASSIGN pc 2 ;@line 375
            JUMP label103
            label104:
            COMPAREEQ ::temp86 pc 2 ;@line 376
            JUMPF ::temp86 label105 ;@line 376
            CALLMETHOD GetNumRefs N5 ::temp76 24 ;@line 377
            ASSIGN N2 ::temp76 ;@line 377
            ASSIGN pc 3 ;@line 378
            JUMP label103
            label105:
            COMPAREEQ ::temp86 pc 3 ;@line 379
            JUMPF ::temp86 label106 ;@line 379
            ASSIGN N6 N2 ;@line 380
            ASSIGN pc 4 ;@line 381
            JUMP label103
            label106:
            COMPAREEQ ::temp86 pc 4 ;@line 382
            JUMPF ::temp86 label107 ;@line 382
            ASSIGN N7 0 ;@line 383
            ASSIGN pc 5 ;@line 384
            JUMP label103
            label107:
            COMPAREEQ ::temp86 pc 5 ;@line 385
            JUMPF ::temp86 label108 ;@line 385
            ARRAYCREATE ::temp79 100 ;@line 386
            ASSIGN N3 ::temp79 ;@line 386
            ASSIGN pc 6 ;@line 387
            JUMP label103
            label108:
            COMPAREEQ ::temp86 pc 6 ;@line 388
            JUMPF ::temp86 label109 ;@line 388
            ASSIGN N8 N3 ;@line 389
            ASSIGN pc 7 ;@line 390
            JUMP label103
            label109:
            COMPAREEQ ::temp86 pc 7 ;@line 391
            JUMPF ::temp86 label110 ;@line 391
            CAST ::temp87 N6 ;@line 392
            ASSIGN N4 ::temp87 ;@line 392
            ASSIGN pc 8 ;@line 393
            JUMP label103
            label110:
            COMPAREEQ ::temp87 pc 8 ;@line 394
            JUMPF ::temp87 label113 ;@line 394
            NOT ::temp86 N4 ;@line 395
            JUMPF ::temp86 label112 ;@line 395
            ASSIGN pc 11 ;@line 396
            JUMP label111
            label112:
            ASSIGN pc 9 ;@line 398
            label111:
            JUMP label103
            label113:
            COMPAREEQ ::temp86 pc 9 ;@line 400
            JUMPF ::temp86 label114 ;@line 400
            COMPARELT ::temp87 N7 100 ;@line 401
            ASSIGN N4 ::temp87 ;@line 401
            ASSIGN pc 10 ;@line 402
            JUMP label103
            label114:
            COMPAREEQ ::temp87 pc 10 ;@line 403
            JUMPF ::temp87 label115 ;@line 403
            CAST ::temp86 N4 ;@line 404
            ASSIGN N4 ::temp86 ;@line 404
            ASSIGN pc 11 ;@line 405
            JUMP label103
            label115:
            COMPAREEQ ::temp86 pc 11 ;@line 406
            JUMPF ::temp86 label118 ;@line 406
            NOT ::temp87 N4 ;@line 407
            JUMPF ::temp87 label117 ;@line 407
            ASSIGN pc 41 ;@line 408
            JUMP label116
            label117:
            ASSIGN pc 12 ;@line 410
            label116:
            JUMP label103
            label118:
            COMPAREEQ ::temp87 pc 12 ;@line 412
            JUMPF ::temp87 label119 ;@line 412
            ISUBTRACT ::temp76 N6 1 ;@line 413
            ASSIGN N2 ::temp76 ;@line 413
            ASSIGN pc 13 ;@line 414
            JUMP label103
            label119:
            COMPAREEQ ::temp86 pc 13 ;@line 415
            JUMPF ::temp86 label120 ;@line 415
            ASSIGN N6 N2 ;@line 416
            ASSIGN pc 14 ;@line 417
            JUMP label103
            label120:
            COMPAREEQ ::temp87 pc 14 ;@line 418
            JUMPF ::temp87 label121 ;@line 418
            CALLMETHOD GetNthRef N5 ::temp81 N6 24 ;@line 419
            ASSIGN N9 ::temp81 ;@line 419
            ASSIGN pc 15 ;@line 420
            JUMP label103
            label121:
            COMPAREEQ ::temp86 pc 15 ;@line 421
            JUMPF ::temp86 label122 ;@line 421
            CAST ::temp82 N9 ;@line 422
            ASSIGN N10 ::temp82 ;@line 422
            ASSIGN pc 16 ;@line 423
            JUMP label103
            label122:
            COMPAREEQ ::temp87 pc 16 ;@line 424
            JUMPF ::temp87 label123 ;@line 424
            ASSIGN N11 N10 ;@line 425
            ASSIGN pc 17 ;@line 426
            JUMP label103
            label123:
            COMPAREEQ ::temp86 pc 17 ;@line 427
            JUMPF ::temp86 label126 ;@line 427
            NOT ::temp87 N11 ;@line 428
            JUMPF ::temp87 label125 ;@line 428
            ASSIGN pc 40 ;@line 429
            JUMP label124
            label125:
            ASSIGN pc 18 ;@line 431
            label124:
            JUMP label103
            label126:
            COMPAREEQ ::temp87 pc 18 ;@line 433
            JUMPF ::temp87 label127 ;@line 433
            PROPGET PlanterContainer N11 ::temp81 ;@line 434
            ASSIGN N9 ::temp81 ;@line 434
            ASSIGN pc 19 ;@line 435
            JUMP label103
            label127:
            COMPAREEQ ::temp86 pc 19 ;@line 436
            JUMPF ::temp86 label128 ;@line 436
            CAST ::temp83 N9 ;@line 437
            ASSIGN N12 ::temp83 ;@line 437
            ASSIGN pc 20 ;@line 438
            JUMP label103
            label128:
            COMPAREEQ ::temp87 pc 20 ;@line 439
            JUMPF ::temp87 label129 ;@line 439
            ASSIGN N17 N12 ;@line 440
            ASSIGN pc 21 ;@line 441
            JUMP label103
            label129:
            COMPAREEQ ::temp86 pc 21 ;@line 442
            JUMPF ::temp86 label130 ;@line 442
            CAST ::temp87 N17 ;@line 443
            ASSIGN N13 ::temp87 ;@line 443
            ASSIGN pc 22 ;@line 444
            JUMP label103
            label130:
            COMPAREEQ ::temp87 pc 22 ;@line 445
            JUMPF ::temp87 label133 ;@line 445
            NOT ::temp86 N13 ;@line 446
            JUMPF ::temp86 label132 ;@line 446
            ASSIGN pc 25 ;@line 447
            JUMP label131
            label132:
            ASSIGN pc 23 ;@line 449
            label131:
            JUMP label103
            label133:
            COMPAREEQ ::temp86 pc 23 ;@line 451
            JUMPF ::temp86 label134 ;@line 451
            PROPGET plantedFloraRef N17 ::temp81 ;@line 452
            ASSIGN N9 ::temp81 ;@line 452
            ASSIGN pc 24 ;@line 453
            JUMP label103
            label134:
            COMPAREEQ ::temp87 pc 24 ;@line 454
            JUMPF ::temp87 label135 ;@line 454
            CAST ::temp86 N9 ;@line 455
            ASSIGN N13 ::temp86 ;@line 455
            ASSIGN pc 25 ;@line 456
            JUMP label103
            label135:
            COMPAREEQ ::temp86 pc 25 ;@line 457
            JUMPF ::temp86 label136 ;@line 457
            CAST ::temp87 N13 ;@line 458
            ASSIGN N13 ::temp87 ;@line 458
            ASSIGN pc 26 ;@line 459
            JUMP label103
            label136:
            COMPAREEQ ::temp87 pc 26 ;@line 460
            JUMPF ::temp87 label139 ;@line 460
            NOT ::temp86 N13 ;@line 461
            JUMPF ::temp86 label138 ;@line 461
            ASSIGN pc 32 ;@line 462
            JUMP label137
            label138:
            ASSIGN pc 27 ;@line 464
            label137:
            JUMP label103
            label139:
            COMPAREEQ ::temp86 pc 27 ;@line 466
            JUMPF ::temp86 label140 ;@line 466
            PROPGET plantedFloraRef N17 ::temp81 ;@line 467
            ASSIGN N9 ::temp81 ;@line 467
            ASSIGN pc 28 ;@line 468
            JUMP label103
            label140:
            COMPAREEQ ::temp87 pc 28 ;@line 469
            JUMPF ::temp87 label141 ;@line 469
            CALLMETHOD GetDistance N0 ::temp84 N9 ;@line 470
            ASSIGN N14 ::temp84 ;@line 470
            ASSIGN pc 29 ;@line 471
            JUMP label103
            label141:
            COMPAREEQ ::temp86 pc 29 ;@line 472
            JUMPF ::temp86 label142 ;@line 472
            CALLMETHOD GetValue ::DAK_HarvestRange_var ::temp84  ;@line 473
            ASSIGN N15 ::temp84 ;@line 473
            ASSIGN pc 30 ;@line 474
            JUMP label103
            label142:
            COMPAREEQ ::temp87 pc 30 ;@line 475
            JUMPF ::temp87 label143 ;@line 475
            COMPARELTE ::temp86 N14 N15 ;@line 476
            ASSIGN N16 ::temp86 ;@line 476
            ASSIGN pc 31 ;@line 477
            JUMP label103
            label143:
            COMPAREEQ ::temp86 pc 31 ;@line 478
            JUMPF ::temp86 label144 ;@line 478
            CAST ::temp87 N16 ;@line 479
            ASSIGN N13 ::temp87 ;@line 479
            ASSIGN pc 32 ;@line 480
            JUMP label103
            label144:
            COMPAREEQ ::temp87 pc 32 ;@line 481
            JUMPF ::temp87 label147 ;@line 481
            NOT ::temp86 N13 ;@line 482
            JUMPF ::temp86 label146 ;@line 482
            ASSIGN pc 39 ;@line 483
            JUMP label145
            label146:
            ASSIGN pc 33 ;@line 485
            label145:
            JUMP label103
            label147:
            COMPAREEQ ::temp86 pc 33 ;@line 487
            JUMPF ::temp86 label148 ;@line 487
            PROPGET plantedFloraRef N17 ::temp81 ;@line 488
            ASSIGN N18 ::temp81 ;@line 488
            ASSIGN pc 34 ;@line 489
            JUMP label103
            label148:
            COMPAREEQ ::temp87 pc 34 ;@line 490
            JUMPF ::temp87 label149 ;@line 490
            ASSIGN N9 N18 ;@line 491
            ASSIGN pc 35 ;@line 492
            JUMP label103
            label149:
            COMPAREEQ ::temp86 pc 35 ;@line 493
            JUMPF ::temp86 label150 ;@line 493
            ASSIGN ::temp81 N9 ;@line 494
            ARRAYSETELEMENT N8 N7 ::temp81 ;@line 494
            ASSIGN pc 36 ;@line 495
            JUMP label103
            label150:
            COMPAREEQ ::temp87 pc 36 ;@line 496
            JUMPF ::temp87 label151 ;@line 496
            IADD ::temp76 N7 1 ;@line 497
            ASSIGN N2 ::temp76 ;@line 497
            ASSIGN pc 37 ;@line 498
            JUMP label103
            label151:
            COMPAREEQ ::temp86 pc 37 ;@line 499
            JUMPF ::temp86 label152 ;@line 499
            ASSIGN N7 N2 ;@line 500
            ASSIGN pc 38 ;@line 501
            JUMP label103
            label152:
            COMPAREEQ ::temp87 pc 38 ;@line 502
            JUMPF ::temp87 label153 ;@line 502
            ASSIGN pc 39 ;@line 503
            JUMP label103
            label153:
            COMPAREEQ ::temp86 pc 39 ;@line 504
            JUMPF ::temp86 label154 ;@line 504
            ASSIGN pc 40 ;@line 505
            JUMP label103
            label154:
            COMPAREEQ ::temp87 pc 40 ;@line 506
            JUMPF ::temp87 label155 ;@line 506
            ASSIGN pc 7 ;@line 507
            JUMP label103
            label155:
            COMPAREEQ ::temp86 pc 41 ;@line 508
            JUMPF ::temp86 label156 ;@line 508
            ASSIGN ::temp79 N8 ;@line 509
            PROPSET ResultRefs F ::temp79 ;@line 509
            RETURN none ;@line 510
            JUMP label103
            label156:
            RETURN none ;@line 512
            label103:
            JUMP label101
            label102:
          .endCode
        .endFunction
        .function DAKN_FinishFrame1 
          .userFlags 0
          .docString ""
          .return DAKN_Frame1
          .paramTable
            .param f DAKN_Frame1
          .endParamTable
          .localTable
            .local ::temp88 bool
            .local ::temp89 referencealias
            .local ::temp90 dakn_frame1
            .local ::temp91 bool
            .local ::temp92 int
            .local ::temp93 bool
            .local ::temp94 bool
            .local ::nonevar none
            .local ::temp95 dakn_frame1
          .endLocalTable
          .code
            label158:
            JUMPF f label159 ;@line 518
            PROPGET Yielded f ::temp88 ;@line 519
            JUMPF ::temp88 label171 ;@line 519
            CAST ::temp89 self ;@line 520
            CALLSTATIC daknativecrosshair ContinueFrame1 ::temp90 ::temp89 f ;@line 520
            ASSIGN f ::temp90 ;@line 520
            JUMP label160
            label171:
            PROPGET Done f ::temp91 ;@line 522
            NOT ::temp91 ::temp91 ;@line 522
            JUMPF ::temp91 label168 ;@line 522
            PROPGET Program f ::temp92 ;@line 523
            COMPAREEQ ::temp93 ::temp92 2 ;@line 523
            JUMPF ::temp93 label167 ;@line 523
            CALLMETHOD DAKN_VMResume1_OnInit self ::nonevar f ;@line 524
            JUMP label162
            label167:
            PROPGET Program f ::temp92 ;@line 525
            COMPAREEQ ::temp94 ::temp92 3 ;@line 525
            JUMPF ::temp94 label163 ;@line 525
            CALLMETHOD DAKN_VMResume1_OnPlayerLoadGame self ::nonevar f ;@line 526
            JUMP label162
            label163:
            PROPGET Program f ::temp92 ;@line 527
            COMPAREEQ ::temp94 ::temp92 4 ;@line 527
            JUMPF ::temp94 label164 ;@line 527
            CALLMETHOD DAKN_VMResume1_SetAllPerksState self ::nonevar f ;@line 528
            JUMP label162
            label164:
            PROPGET Program f ::temp92 ;@line 529
            COMPAREEQ ::temp94 ::temp92 5 ;@line 529
            JUMPF ::temp94 label165 ;@line 529
            CALLMETHOD DAKN_VMResume1_SetPerkState self ::nonevar f ;@line 530
            JUMP label162
            label165:
            PROPGET Program f ::temp92 ;@line 531
            COMPAREEQ ::temp94 ::temp92 6 ;@line 531
            JUMPF ::temp94 label166 ;@line 531
            CALLMETHOD DAKN_VMResume1_GetAllPlantsFromPlanters self ::nonevar f ;@line 532
            JUMP label162
            label166:
            CAST ::temp90 None ;@line 534
            RETURN ::temp90 ;@line 534
            label162:
            ASSIGN ::temp94 True ;@line 536
            PROPSET Done f ::temp94 ;@line 536
            JUMP label161
            label168:
            label161:
            PROPGET Up f ::temp90 ;@line 538
            JUMPF ::temp90 label170 ;@line 538
            PROPGET Up f ::temp95 ;@line 539
            CAST ::temp89 self ;@line 539
            CALLSTATIC daknativecrosshair ContinueFrame1 ::temp95 ::temp89 ::temp95 ;@line 539
            ASSIGN f ::temp95 ;@line 539
            JUMP label169
            label170:
            RETURN f ;@line 541
            label169:
            label160:
            JUMP label158
            label159:
            CAST ::temp95 None ;@line 545
            RETURN ::temp95 ;@line 545
          .endCode
        .endFunction
        .function DAKN_FinishReceipt1 
          .userFlags 0
          .docString ""
          .return NONE
          .paramTable
            .param ticket Int
            .param ownerToken String
            .param frame DAKN_Frame1
          .endParamTable
          .localTable
            .local ::temp96 bool
            .local ::temp97 dakn_frame1
          .endLocalTable
          .code
            CALLSTATIC daknativecrosshair AcceptReceipt1 ::temp96 ticket ownerToken ;@line 551
            JUMPF ::temp96 label173 ;@line 551
            CALLMETHOD DAKN_FinishFrame1 self ::temp97 frame ;@line 552
            JUMP label172
            label173:
            label172:
          .endCode
        .endFunction
      .endState
    .endStateTable
  .endObject
.endObjectTable