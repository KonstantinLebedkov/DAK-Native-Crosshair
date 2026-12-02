Scriptname DAK_AddonsCollectionQuestScript Extends ReferenceAlias

Actor Property PlayerRef Auto

Perk Property DAK_MerchantTradePerk Auto
Perk Property DAK_TrainerPerk Auto
Perk Property DAK_FollowerPerk Auto
Perk Property DAK_PlanterPerk Auto
;Perk Property DAK_HorseBuyPerk Auto
Perk Property DAK_HorseInventoryPerk Auto
Perk Property DAK_BooksPerk Auto
Perk Property DAK_ArmorPerk Auto
Perk Property DAK_WeaponPerk Auto
Perk Property DAK_FoodPerk Auto
Perk Property DAK_IngredientPerk Auto
Perk Property DAK_ScrollPerk Auto

; When you look at soil with anything planted.
GlobalVariable Property DAK_SomethingPlanted Auto
; When you are looking at soil with grown plant.
GlobalVariable Property DAK_ReadyToHarvest Auto
; When you do not have any seeds in inventory for auto plant feature.
GlobalVariable Property DAK_NoSeeds Auto
; If set to 1, will let see messages about quick planting when cursor is on soil.
GlobalVariable Property DAK_PlanterShowMessages Auto
; Range for auto harvest feature. Counted from player.
GlobalVariable Property DAK_HarvestRange Auto

; Planter Activator for comparision.
Activator Property BYOHPlanterSoil Auto
; Last planted seed.
Form Property LastSeed Auto
; Ref to last seed used for Seed Alias Text Replacement purpose in messages.
ObjectReference Property LastSeedRef Auto
; Marker used to spawn seed for Seed Alias Text Replacement purpose in messages.
ObjectReference Property TGFKhajiitEnabler Auto
; Message about last seed if you do NOT have any in inventory.
Message Property DAK_NoMoreSeeds Auto
; Message about last seed if you have any in inventory.
Message Property DAK_LastSeedInfo Auto

; Last reference to object under cursor. Used to find last seed in gift menu.
ObjectReference LastRef = None
; Seed given as gift to soil for planting.
Form SeedOpenGiftMenu = None

String Property PluginName = "Dynamic Activation Key - MCM" AutoReadOnly Hidden

Event OnInit()
 If SKSE.GetPluginVersion("DAKNativeCrosshair") >= 0
  If DAKNativeCrosshair.ExtendedAvailable1()
   DAKN_Frame1 f = DAKNativeCrosshair.Begin1(self, 2, "", None, None)
   If f
    f = DAKN_FinishFrame1(f)
   EndIf
   Return
  EndIf
 EndIf
 DAKN_VMOriginal1_OnInit()
EndEvent
    
Event OnPlayerLoadGame()
 If SKSE.GetPluginVersion("DAKNativeCrosshair") >= 0
  If DAKNativeCrosshair.ExtendedAvailable1()
   DAKN_Frame1 f = DAKNativeCrosshair.Begin1(self, 3, "", None, None)
   If f
    f = DAKN_FinishFrame1(f)
   EndIf
   Return
  EndIf
 EndIf
 DAKN_VMOriginal1_OnPlayerLoadGame()
EndEvent

Function SetPerkState(perk p, String settings)
 If SKSE.GetPluginVersion("DAKNativeCrosshair") >= 0
  If DAKNativeCrosshair.ExtendedAvailable1()
   DAKN_Frame1 f = DAKNativeCrosshair.Begin1(self, 5, settings, None, p)
   If f
    f = DAKN_FinishFrame1(f)
   EndIf
   Return
  EndIf
 EndIf
 DAKN_VMOriginal1_SetPerkState(p, settings)
EndFunction

Function SetAllPerksState()
 If SKSE.GetPluginVersion("DAKNativeCrosshair") >= 0
  If DAKNativeCrosshair.ExtendedAvailable1()
   DAKN_Frame1 f = DAKNativeCrosshair.Begin1(self, 4, "", None, None)
   If f
    f = DAKN_FinishFrame1(f)
   EndIf
   Return
  EndIf
 EndIf
 DAKN_VMOriginal1_SetAllPerksState()
EndFunction

Event OnMenuOpen(String MenuName)
 If SKSE.GetPluginVersion("DAKNativeCrosshair") >= 0
  If DAKNativeCrosshair.ExtendedAvailable1()
   DAKN_Frame1 f = DAKNativeCrosshair.Begin1(self, 0, MenuName, None, None)
   If f
    f = DAKN_FinishFrame1(f)
   EndIf
   Return
  EndIf
 EndIf
 DAKN_VMOriginal1_OnMenuOpen(MenuName)
EndEvent


Event OnMenuClose(String MenuName)
 If SKSE.GetPluginVersion("DAKNativeCrosshair") >= 0
  If DAKNativeCrosshair.ExtendedAvailable1()
   DAKN_Frame1 f = DAKNativeCrosshair.Begin1(self, 1, MenuName, None, None)
   If f
    f = DAKN_FinishFrame1(f)
   EndIf
   Return
  EndIf
 EndIf
 DAKN_VMOriginal1_OnMenuClose(MenuName)
EndEvent

Event OnCrosshairRefChange(ObjectReference ref)
	; Performance optimization:
	; This event can fire very frequently as the crosshair moves.
	; Avoid doing any work if the reference under the crosshair
	; has not actually changed.
	If ref == LastRef
		Return
	EndIf

	If ref ; Used to determine if it's none or not.
		If ref.GetBaseObject() == BYOHPlanterSoil
			If LastSeed
				(self.GetOwningQuest().GetAliasByName("Seed") as ReferenceAlias).ForceRefTo(LastSeedRef)
				; Debug.Notification("Last seed is " + LastSeed.GetName() + ".")
				If DAK_PlanterShowMessages.GetValue() > 0
					If Game.GetPlayer().GetItemCount(LastSeed) == 0
						DAK_NoMoreSeeds.Show()
					Else
						DAK_LastSeedInfo.Show()
					EndIf
				EndIf
				DAK_NoSeeds.SetValue((Game.GetPlayer().GetItemCount(LastSeed) == 0) as Int)
			EndIf
			; Debug.Notification("It is BYOHPlanterSoil")
			LastRef = ref
			BYOHPlanterContainerScript cont = (LastRef as BYOHPlanterSoilScript).PlanterContainer as BYOHPlanterContainerScript
			If cont && cont.plantedFloraRef
				; Debug.Notification("Flora is " + cont.plantedFloraRef.GetBaseObject().GetName())
				If DAK_ReadyToHarvest.GetValue() != 1.0
					DAK_ReadyToHarvest.SetValue(1.0)
				EndIf
				Return
			EndIf
			; soil under crosshair but nothing planted
			If DAK_ReadyToHarvest.GetValue() != 0.0
				DAK_ReadyToHarvest.SetValue(0.0)
			EndIf
			Return
		EndIf
	EndIf

	; No valid planter under the crosshair, clear only if needed
	If LastRef
		LastRef = None
	EndIf
	If DAK_ReadyToHarvest.GetValue() != 0.0
		DAK_ReadyToHarvest.SetValue(0.0)
	EndIf
EndEvent


ObjectReference[] Function GetAllPlantsFromPlanters(actor akActor)
 If SKSE.GetPluginVersion("DAKNativeCrosshair") >= 0
  If DAKNativeCrosshair.ExtendedAvailable1()
   DAKN_Frame1 f = DAKNativeCrosshair.Begin1(self, 6, "", akActor, None)
   If f
    f = DAKN_FinishFrame1(f)
   EndIf
   Return f.ResultRefs
  EndIf
 EndIf
 Return DAKN_VMOriginal1_GetAllPlantsFromPlanters(akActor)
EndFunction

Function DAKN_UpdateHarvest(Float expected)
    If SKSE.GetPluginVersion("DAKNativeCrosshair") >= 0
        If DAKNativeCrosshair.SetHarvestIfDifferent(DAK_ReadyToHarvest, expected)
            Return
        EndIf
    EndIf
    If DAK_ReadyToHarvest.GetValue() != expected
        DAK_ReadyToHarvest.SetValue(expected)
    EndIf
EndFunction
; Compatibility entry points for serialized 1.0.0 call frames, not admission.
Function DAKN_Invalidate()
EndFunction
Function DAKN_Claim(String ticket)
EndFunction
Function DAKN_Complete(String ticket)
EndFunction

Function DAKN_Deliver(ObjectReference ref, String DAKNTicket)
	; Performance optimization:
	; This event can fire very frequently as the crosshair moves.
	; Avoid doing any work if the reference under the crosshair
	; has not actually changed.
	If ref == LastRef
		Return
	EndIf

	If ref ; Used to determine if it's none or not.
		If ref.GetBaseObject() == BYOHPlanterSoil
			If LastSeed
				(self.GetOwningQuest().GetAliasByName("Seed") as ReferenceAlias).ForceRefTo(LastSeedRef)
				; Debug.Notification("Last seed is " + LastSeed.GetName() + ".")
				If DAK_PlanterShowMessages.GetValue() > 0
					If Game.GetPlayer().GetItemCount(LastSeed) == 0
						DAK_NoMoreSeeds.Show()
					Else
						DAK_LastSeedInfo.Show()
					EndIf
				EndIf
				DAK_NoSeeds.SetValue((Game.GetPlayer().GetItemCount(LastSeed) == 0) as Int)
			EndIf
			; Debug.Notification("It is BYOHPlanterSoil")
			LastRef = ref
			BYOHPlanterContainerScript cont = (LastRef as BYOHPlanterSoilScript).PlanterContainer as BYOHPlanterContainerScript
			If cont && cont.plantedFloraRef
				; Debug.Notification("Flora is " + cont.plantedFloraRef.GetBaseObject().GetName())
				If DAK_ReadyToHarvest.GetValue() != 1.0
					DAK_ReadyToHarvest.SetValue(1.0)
				EndIf
				Return
			EndIf
			; soil under crosshair but nothing planted
			If DAK_ReadyToHarvest.GetValue() != 0.0
				DAK_ReadyToHarvest.SetValue(0.0)
			EndIf
			Return
		EndIf
	EndIf

	; No valid planter under the crosshair, clear only if needed
	If LastRef
		LastRef = None
	EndIf
	If DAK_ReadyToHarvest.GetValue() != 0.0
		DAK_ReadyToHarvest.SetValue(0.0)
	EndIf

EndFunction

Bool Property DAKN_NativeIngressContract2 = True AutoReadOnly Hidden

; Readable state-machine equivalent of the optimized original-opcode resume.
; The build grafts the original 70 operations behind an exact-PC dispatcher.
Function DAKN_Resume(ObjectReference ref, Int DAKN_ResumePC, Bool DAKN_L0, form DAKN_L1, form DAKN_L2, byohplantersoilscript DAKN_L3, objectreference DAKN_L4, byohplantercontainerscript DAKN_L5, quest DAKN_L6, alias DAKN_L7, ReferenceAlias DAKN_L8, Float DAKN_L9, Float DAKN_L10, Bool DAKN_L11, actor DAKN_L12, Int DAKN_L13, Bool DAKN_L14, byohplantercontainerscript DAKN_L15)
    Int DAKN_PC = DAKN_ResumePC
    Int DAKN_Next
    While DAKN_PC >= 0 && DAKN_PC < 70
        DAKN_Next = DAKN_PC + 1
        If DAKN_PC == 0
            DAKN_L0 = (ref == LastRef)
        ElseIf DAKN_PC == 1
            If !(DAKN_L0 As Bool)
                DAKN_Next = 4
            EndIf
        ElseIf DAKN_PC == 2
            Return
        ElseIf DAKN_PC == 3
            DAKN_Next = 4
        ElseIf DAKN_PC == 4
            If !(ref As Bool)
                DAKN_Next = 60
            EndIf
        ElseIf DAKN_PC == 5
            DAKN_L1 = ref.GetBaseObject()
        ElseIf DAKN_PC == 6
            DAKN_L2 = (BYOHPlanterSoil As form)
        ElseIf DAKN_PC == 7
            DAKN_L0 = (DAKN_L1 == DAKN_L2)
        ElseIf DAKN_PC == 8
            If !(DAKN_L0 As Bool)
                DAKN_Next = 59
            EndIf
        ElseIf DAKN_PC == 9
            If !(LastSeed As Bool)
                DAKN_Next = 33
            EndIf
        ElseIf DAKN_PC == 10
            DAKN_L6 = self.GetOwningQuest()
        ElseIf DAKN_PC == 11
            DAKN_L7 = DAKN_L6.GetAliasByName("Seed")
        ElseIf DAKN_PC == 12
            DAKN_L8 = (DAKN_L7 As ReferenceAlias)
        ElseIf DAKN_PC == 13
            DAKN_L8.ForceRefTo(LastSeedRef)
        ElseIf DAKN_PC == 14
            DAKN_L9 = DAK_PlanterShowMessages.GetValue()
        ElseIf DAKN_PC == 15
            DAKN_L10 = (0 As Float)
        ElseIf DAKN_PC == 16
            DAKN_L11 = (DAKN_L9 > DAKN_L10)
        ElseIf DAKN_PC == 17
            If !(DAKN_L11 As Bool)
                DAKN_Next = 26
            EndIf
        ElseIf DAKN_PC == 18
            DAKN_L12 = game.GetPlayer()
        ElseIf DAKN_PC == 19
            DAKN_L13 = DAKN_L12.GetItemCount(LastSeed)
        ElseIf DAKN_PC == 20
            DAKN_L14 = (DAKN_L13 == 0)
        ElseIf DAKN_PC == 21
            If !(DAKN_L14 As Bool)
                DAKN_Next = 24
            EndIf
        ElseIf DAKN_PC == 22
            DAKN_L13 = DAK_NoMoreSeeds.Show(0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0)
        ElseIf DAKN_PC == 23
            DAKN_Next = 25
        ElseIf DAKN_PC == 24
            DAKN_L13 = DAK_LastSeedInfo.Show(0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0)
        ElseIf DAKN_PC == 25
            DAKN_Next = 26
        ElseIf DAKN_PC == 26
            DAKN_L12 = game.GetPlayer()
        ElseIf DAKN_PC == 27
            DAKN_L13 = DAKN_L12.GetItemCount(LastSeed)
        ElseIf DAKN_PC == 28
            DAKN_L14 = (DAKN_L13 == 0)
        ElseIf DAKN_PC == 29
            DAKN_L13 = (DAKN_L14 As Int)
        ElseIf DAKN_PC == 30
            DAKN_L10 = (DAKN_L13 As Float)
        ElseIf DAKN_PC == 31
            DAK_NoSeeds.SetValue(DAKN_L10)
        ElseIf DAKN_PC == 32
            DAKN_Next = 33
        ElseIf DAKN_PC == 33
            LastRef = ref
        ElseIf DAKN_PC == 34
            DAKN_L3 = (LastRef As byohplantersoilscript)
        ElseIf DAKN_PC == 35
            DAKN_L4 = DAKN_L3.PlanterContainer
        ElseIf DAKN_PC == 36
            DAKN_L5 = (DAKN_L4 As byohplantercontainerscript)
        ElseIf DAKN_PC == 37
            DAKN_L15 = DAKN_L5
        ElseIf DAKN_PC == 38
            DAKN_L11 = (DAKN_L15 As Bool)
        ElseIf DAKN_PC == 39
            If !(DAKN_L11 As Bool)
                DAKN_Next = 42
            EndIf
        ElseIf DAKN_PC == 40
            DAKN_L4 = DAKN_L15.plantedFloraRef
        ElseIf DAKN_PC == 41
            DAKN_L11 = (DAKN_L4 As Bool)
        ElseIf DAKN_PC == 42
            If !(DAKN_L11 As Bool)
                DAKN_Next = 51
            EndIf
        ElseIf DAKN_PC == 43
            DAKN_L9 = DAK_ReadyToHarvest.GetValue()
        ElseIf DAKN_PC == 44
            DAKN_L14 = (DAKN_L9 == 1.0)
        ElseIf DAKN_PC == 45
            DAKN_L14 = !DAKN_L14
        ElseIf DAKN_PC == 46
            If !(DAKN_L14 As Bool)
                DAKN_Next = 49
            EndIf
        ElseIf DAKN_PC == 47
            DAK_ReadyToHarvest.SetValue(1.0)
        ElseIf DAKN_PC == 48
            DAKN_Next = 49
        ElseIf DAKN_PC == 49
            Return
        ElseIf DAKN_PC == 50
            DAKN_Next = 51
        ElseIf DAKN_PC == 51
            DAKN_L10 = DAK_ReadyToHarvest.GetValue()
        ElseIf DAKN_PC == 52
            DAKN_L14 = (DAKN_L10 == 0.0)
        ElseIf DAKN_PC == 53
            DAKN_L14 = !DAKN_L14
        ElseIf DAKN_PC == 54
            If !(DAKN_L14 As Bool)
                DAKN_Next = 57
            EndIf
        ElseIf DAKN_PC == 55
            DAK_ReadyToHarvest.SetValue(0.0)
        ElseIf DAKN_PC == 56
            DAKN_Next = 57
        ElseIf DAKN_PC == 57
            Return
        ElseIf DAKN_PC == 58
            DAKN_Next = 59
        ElseIf DAKN_PC == 59
            DAKN_Next = 60
        ElseIf DAKN_PC == 60
            If !(LastRef As Bool)
                DAKN_Next = 64
            EndIf
        ElseIf DAKN_PC == 61
            DAKN_L4 = None
        ElseIf DAKN_PC == 62
            LastRef = DAKN_L4
        ElseIf DAKN_PC == 63
            DAKN_Next = 64
        ElseIf DAKN_PC == 64
            DAKN_L9 = DAK_ReadyToHarvest.GetValue()
        ElseIf DAKN_PC == 65
            DAKN_L11 = (DAKN_L9 == 0.0)
        ElseIf DAKN_PC == 66
            DAKN_L11 = !DAKN_L11
        ElseIf DAKN_PC == 67
            If !(DAKN_L11 As Bool)
                DAKN_Next = 70
            EndIf
        ElseIf DAKN_PC == 68
            DAK_ReadyToHarvest.SetValue(0.0)
        ElseIf DAKN_PC == 69
            DAKN_Next = 70
        EndIf
        DAKN_PC = DAKN_Next
    EndWhile
EndFunction

Function DAKN_VMOriginal1_OnMenuOpen(String MenuName)
    ; Debug.Notification("Menu " + MenuName + " open!")
    If LastRef
        SeedOpenGiftMenu = ((LastRef as BYOHPlanterSoilScript).PlanterContainer as BYOHPlanterContainerScript).plantedItem
        ; If SeedOpenGiftMenu
        ;     Debug.Notification("Seed is " + SeedOpenGiftMenu.GetName())
        ; Else
        ;     Debug.Notification("Seed is NONE.")
        ; EndIf
    EndIf
EndFunction
Function DAKN_VMResume1_OnMenuOpen(DAKN_Frame1 F)
 Int pc = F.PC
 String N0 = F.L0_0
 byohplantersoilscript N1 = F.L0_1
 objectreference N2 = F.L0_2
 byohplantercontainerscript N3 = F.L0_3
 form N4 = F.L0_4
 While pc >= 0
 If pc == 0
  If !LastRef
   pc = 7
  Else
   pc = 1
  EndIf
 ElseIf pc == 1
  N1 = LastRef as byohplantersoilscript
  pc = 2
 ElseIf pc == 2
  N2 = N1.PlanterContainer
  pc = 3
 ElseIf pc == 3
  N3 = N2 as byohplantercontainerscript
  pc = 4
 ElseIf pc == 4
  N4 = N3.plantedItem
  pc = 5
 ElseIf pc == 5
  SeedOpenGiftMenu = N4
  pc = 6
 ElseIf pc == 6
  pc = 7
 Else
  Return
 EndIf
 EndWhile
EndFunction

Function DAKN_VMOriginal1_OnMenuClose(String MenuName)
    ; Debug.Notification("Menu " + MenuName + " closed!")
    If LastRef
        Form plantedItem = ((LastRef as BYOHPlanterSoilScript).PlanterContainer as BYOHPlanterContainerScript).plantedItem
        If plantedItem && SeedOpenGiftMenu != plantedItem
            LastSeed = plantedItem
            If LastSeedRef
                LastSeedRef.Delete()
            EndIf
            LastSeedRef = TGFKhajiitEnabler.PlaceAtMe(LastSeed)
            DAK_SomethingPlanted.SetValue(1.0)
            ; Debug.Notification("Changed seed to " + plantedItem.GetName())
            return
        EndIf
        ; If plantedItem
        ;     Debug.Notification("PlantedItem is " + plantedItem.GetName())
        ; Else
        ;     Debug.Notification("PlantedItem is NONE.")
        ; EndIf
        return
    EndIf
EndFunction
Function DAKN_VMResume1_OnMenuClose(DAKN_Frame1 F)
 Int pc = F.PC
 String N0 = F.L1_0
 byohplantersoilscript N1 = F.L1_1
 objectreference N2 = F.L1_2
 byohplantercontainerscript N3 = F.L1_3
 form N4 = F.L1_4
 Bool N5 = F.L1_5
 form N6 = F.L1_6
 While pc >= 0
 If pc == 0
  If !LastRef
   pc = 23
  Else
   pc = 1
  EndIf
 ElseIf pc == 1
  N1 = LastRef as byohplantersoilscript
  pc = 2
 ElseIf pc == 2
  N2 = N1.PlanterContainer
  pc = 3
 ElseIf pc == 3
  N3 = N2 as byohplantercontainerscript
  pc = 4
 ElseIf pc == 4
  N4 = N3.plantedItem
  pc = 5
 ElseIf pc == 5
  N6 = N4
  pc = 6
 ElseIf pc == 6
  N5 = N6 as Bool
  pc = 7
 ElseIf pc == 7
  If !N5
   pc = 11
  Else
   pc = 8
  EndIf
 ElseIf pc == 8
  N5 = SeedOpenGiftMenu == N6
  pc = 9
 ElseIf pc == 9
  N5 = !N5
  pc = 10
 ElseIf pc == 10
  N5 = N5 as Bool
  pc = 11
 ElseIf pc == 11
  If !N5
   pc = 21
  Else
   pc = 12
  EndIf
 ElseIf pc == 12
  LastSeed = N6
  pc = 13
 ElseIf pc == 13
  If !LastSeedRef
   pc = 16
  Else
   pc = 14
  EndIf
 ElseIf pc == 14
  LastSeedRef.Delete()
  pc = 15
 ElseIf pc == 15
  pc = 16
 ElseIf pc == 16
  N2 = TGFKhajiitEnabler.PlaceAtMe(LastSeed, 1, False, False)
  pc = 17
 ElseIf pc == 17
  LastSeedRef = N2
  pc = 18
 ElseIf pc == 18
  DAK_SomethingPlanted.SetValue(1.0)
  pc = 19
 ElseIf pc == 19
  Return
 ElseIf pc == 20
  pc = 21
 ElseIf pc == 21
  Return
 ElseIf pc == 22
  pc = 23
 Else
  Return
 EndIf
 EndWhile
EndFunction

Function DAKN_VMOriginal1_OnInit()
    SetAllPerksState()
    RegisterForMenu("GiftMenu")
    RegisterforCrosshairRef()
EndFunction
Function DAKN_VMResume1_OnInit(DAKN_Frame1 F)
 Int pc = F.PC
 While pc >= 0
 If pc == 0
  self.SetAllPerksState()
  pc = 1
 ElseIf pc == 1
  self.RegisterForMenu("GiftMenu")
  pc = 2
 ElseIf pc == 2
  self.RegisterforCrosshairRef()
  pc = 3
 Else
  Return
 EndIf
 EndWhile
EndFunction

Function DAKN_VMOriginal1_OnPlayerLoadGame()
    SetAllPerksState()
    RegisterForMenu("GiftMenu")
    RegisterforCrosshairRef()
EndFunction
Function DAKN_VMResume1_OnPlayerLoadGame(DAKN_Frame1 F)
 Int pc = F.PC
 While pc >= 0
 If pc == 0
  self.SetAllPerksState()
  pc = 1
 ElseIf pc == 1
  self.RegisterForMenu("GiftMenu")
  pc = 2
 ElseIf pc == 2
  self.RegisterforCrosshairRef()
  pc = 3
 Else
  Return
 EndIf
 EndWhile
EndFunction

Function DAKN_VMOriginal1_SetAllPerksState()   
    SetPerkState(DAK_MerchantTradePerk, "bTrade:Addons")
    SetPerkState(DAK_TrainerPerk, "bTrain:Addons")
    SetPerkState(DAK_FollowerPerk, "bFollower:Addons")
    SetPerkState(DAK_PlanterPerk, "bPlants:Addons")
    ;SetPerkState(DAK_HorseBuyPerk, "bBuyHorse:Addons")
    SetPerkState(DAK_HorseInventoryPerk, "bHorseInventory:Addons")
    SetPerkState(DAK_BooksPerk, "bBooks:Addons")
    SetPerkState(DAK_ArmorPerk, "bArmor:Addons")
    SetPerkState(DAK_WeaponPerk, "bWeapon:Addons")
    SetPerkState(DAK_FoodPerk, "bFood:Addons")
    SetPerkState(DAK_IngredientPerk, "bIngredient:Addons")
    SetPerkState(DAK_ScrollPerk, "bScroll:Addons")
EndFunction
Function DAKN_VMResume1_SetAllPerksState(DAKN_Frame1 F)
 Int pc = F.PC
 While pc >= 0
 If pc == 0
  self.SetPerkState(DAK_MerchantTradePerk, "bTrade:Addons")
  pc = 1
 ElseIf pc == 1
  self.SetPerkState(DAK_TrainerPerk, "bTrain:Addons")
  pc = 2
 ElseIf pc == 2
  self.SetPerkState(DAK_FollowerPerk, "bFollower:Addons")
  pc = 3
 ElseIf pc == 3
  self.SetPerkState(DAK_PlanterPerk, "bPlants:Addons")
  pc = 4
 ElseIf pc == 4
  self.SetPerkState(DAK_HorseInventoryPerk, "bHorseInventory:Addons")
  pc = 5
 ElseIf pc == 5
  self.SetPerkState(DAK_BooksPerk, "bBooks:Addons")
  pc = 6
 ElseIf pc == 6
  self.SetPerkState(DAK_ArmorPerk, "bArmor:Addons")
  pc = 7
 ElseIf pc == 7
  self.SetPerkState(DAK_WeaponPerk, "bWeapon:Addons")
  pc = 8
 ElseIf pc == 8
  self.SetPerkState(DAK_FoodPerk, "bFood:Addons")
  pc = 9
 ElseIf pc == 9
  self.SetPerkState(DAK_IngredientPerk, "bIngredient:Addons")
  pc = 10
 ElseIf pc == 10
  self.SetPerkState(DAK_ScrollPerk, "bScroll:Addons")
  pc = 11
 Else
  Return
 EndIf
 EndWhile
EndFunction

Function DAKN_VMOriginal1_SetPerkState(Perk p, String settings)
    If MCM.GetModSettingBool(PluginName, settings) && !PlayerRef.HasPerk(p)
    	PlayerRef.AddPerk(p)
    ElseIf !MCM.GetModSettingBool(PluginName, settings) && PlayerRef.HasPerk(p)
    	PlayerRef.RemovePerk(p)
    EndIf
    ; Debug.Trace(settings + " " + MCM.GetModSettingBool(PluginName, settings) + " " + p.GetName())
EndFunction
Function DAKN_VMResume1_SetPerkState(DAKN_Frame1 F)
 Int pc = F.PC
 perk N0 = F.L5_0
 String N1 = F.L5_1
 String N2 = F.L5_2
 Bool N3 = F.L5_3
 Bool N4 = F.L5_4
 Bool N5 = F.L5_5
 While pc >= 0
 If pc == 0
  N2 = self.PluginName
  pc = 1
 ElseIf pc == 1
  N3 = mcm.GetModSettingBool(N2, N1)
  pc = 2
 ElseIf pc == 2
  N3 = N3 as Bool
  pc = 3
 ElseIf pc == 3
  If !N3
   pc = 7
  Else
   pc = 4
  EndIf
 ElseIf pc == 4
  N4 = PlayerRef.HasPerk(N0)
  pc = 5
 ElseIf pc == 5
  N4 = !N4
  pc = 6
 ElseIf pc == 6
  N3 = N4 as Bool
  pc = 7
 ElseIf pc == 7
  If !N3
   pc = 10
  Else
   pc = 8
  EndIf
 ElseIf pc == 8
  PlayerRef.AddPerk(N0)
  pc = 9
 ElseIf pc == 9
  pc = 20
 ElseIf pc == 10
  N2 = self.PluginName
  pc = 11
 ElseIf pc == 11
  N4 = mcm.GetModSettingBool(N2, N1)
  pc = 12
 ElseIf pc == 12
  N4 = !N4
  pc = 13
 ElseIf pc == 13
  N4 = N4 as Bool
  pc = 14
 ElseIf pc == 14
  If !N4
   pc = 17
  Else
   pc = 15
  EndIf
 ElseIf pc == 15
  N5 = PlayerRef.HasPerk(N0)
  pc = 16
 ElseIf pc == 16
  N4 = N5 as Bool
  pc = 17
 ElseIf pc == 17
  If !N4
   pc = 20
  Else
   pc = 18
  EndIf
 ElseIf pc == 18
  PlayerRef.RemovePerk(N0)
  pc = 19
 ElseIf pc == 19
  pc = 20
 Else
  Return
 EndIf
 EndWhile
EndFunction

ObjectReference[] Function DAKN_VMOriginal1_GetAllPlantsFromPlanters(Actor akActor)
    Cell kCell = akActor.GetParentCell()
    Int iIndex = kCell.GetNumRefs(24)
    Int i = 0
    ObjectReference[] objectReferencesList = new ObjectReference[100]
    while iIndex && i < 100
        iIndex -= 1
        BYOHPlanterSoilScript soil = kCell.GetNthRef(iIndex, 24) as BYOHPlanterSoilScript
        If soil
            BYOHPlanterContainerScript cont = soil.PlanterContainer as BYOHPlanterContainerScript
            If cont && cont.plantedFloraRef && akActor.GetDistance(cont.plantedFloraRef) <= DAK_HarvestRange.GetValue()
                objectReferencesList[i] = cont.plantedFloraRef
                i += 1
            EndIf
        EndIf
    Endwhile
    return objectReferencesList
EndFunction
Function DAKN_VMResume1_GetAllPlantsFromPlanters(DAKN_Frame1 F)
 Int pc = F.PC
 actor N0 = F.L6_0
 cell N1 = F.L6_1
 Int N2 = F.L6_2
 ObjectReference[] N3 = F.L6_3
 Bool N4 = F.L6_4
 cell N5 = F.L6_5
 Int N6 = F.L6_6
 Int N7 = F.L6_7
 ObjectReference[] N8 = F.L6_8
 objectreference N9 = F.L6_9
 byohplantersoilscript N10 = F.L6_10
 byohplantersoilscript N11 = F.L6_11
 byohplantercontainerscript N12 = F.L6_12
 Bool N13 = F.L6_13
 Float N14 = F.L6_14
 Float N15 = F.L6_15
 Bool N16 = F.L6_16
 byohplantercontainerscript N17 = F.L6_17
 objectreference N18 = F.L6_18
 While pc >= 0
 If pc == 0
  N1 = N0.GetParentCell()
  pc = 1
 ElseIf pc == 1
  N5 = N1
  pc = 2
 ElseIf pc == 2
  N2 = N5.GetNumRefs(24)
  pc = 3
 ElseIf pc == 3
  N6 = N2
  pc = 4
 ElseIf pc == 4
  N7 = 0
  pc = 5
 ElseIf pc == 5
  N3 = new ObjectReference[100]
  pc = 6
 ElseIf pc == 6
  N8 = N3
  pc = 7
 ElseIf pc == 7
  N4 = N6 as Bool
  pc = 8
 ElseIf pc == 8
  If !N4
   pc = 11
  Else
   pc = 9
  EndIf
 ElseIf pc == 9
  N4 = N7 < 100
  pc = 10
 ElseIf pc == 10
  N4 = N4 as Bool
  pc = 11
 ElseIf pc == 11
  If !N4
   pc = 41
  Else
   pc = 12
  EndIf
 ElseIf pc == 12
  N2 = N6 - 1
  pc = 13
 ElseIf pc == 13
  N6 = N2
  pc = 14
 ElseIf pc == 14
  N9 = N5.GetNthRef(N6, 24)
  pc = 15
 ElseIf pc == 15
  N10 = N9 as byohplantersoilscript
  pc = 16
 ElseIf pc == 16
  N11 = N10
  pc = 17
 ElseIf pc == 17
  If !N11
   pc = 40
  Else
   pc = 18
  EndIf
 ElseIf pc == 18
  N9 = N11.PlanterContainer
  pc = 19
 ElseIf pc == 19
  N12 = N9 as byohplantercontainerscript
  pc = 20
 ElseIf pc == 20
  N17 = N12
  pc = 21
 ElseIf pc == 21
  N13 = N17 as Bool
  pc = 22
 ElseIf pc == 22
  If !N13
   pc = 25
  Else
   pc = 23
  EndIf
 ElseIf pc == 23
  N9 = N17.plantedFloraRef
  pc = 24
 ElseIf pc == 24
  N13 = N9 as Bool
  pc = 25
 ElseIf pc == 25
  N13 = N13 as Bool
  pc = 26
 ElseIf pc == 26
  If !N13
   pc = 32
  Else
   pc = 27
  EndIf
 ElseIf pc == 27
  N9 = N17.plantedFloraRef
  pc = 28
 ElseIf pc == 28
  N14 = N0.GetDistance(N9)
  pc = 29
 ElseIf pc == 29
  N15 = DAK_HarvestRange.GetValue()
  pc = 30
 ElseIf pc == 30
  N16 = N14 <= N15
  pc = 31
 ElseIf pc == 31
  N13 = N16 as Bool
  pc = 32
 ElseIf pc == 32
  If !N13
   pc = 39
  Else
   pc = 33
  EndIf
 ElseIf pc == 33
  N18 = N17.plantedFloraRef
  pc = 34
 ElseIf pc == 34
  N9 = N18
  pc = 35
 ElseIf pc == 35
  N8[N7] = N9
  pc = 36
 ElseIf pc == 36
  N2 = N7 + 1
  pc = 37
 ElseIf pc == 37
  N7 = N2
  pc = 38
 ElseIf pc == 38
  pc = 39
 ElseIf pc == 39
  pc = 40
 ElseIf pc == 40
  pc = 7
 ElseIf pc == 41
  F.ResultRefs = N8
  Return
 Else
  Return
 EndIf
 EndWhile
EndFunction

DAKN_Frame1 Function DAKN_FinishFrame1(DAKN_Frame1 f)
 While f
  If f.Yielded
   f = DAKNativeCrosshair.ContinueFrame1(self, f)
  Else
   If !f.Done
    If f.Program == 0
     DAKN_VMResume1_OnMenuOpen(f)
    ElseIf f.Program == 1
     DAKN_VMResume1_OnMenuClose(f)
    ElseIf f.Program == 2
     DAKN_VMResume1_OnInit(f)
    ElseIf f.Program == 3
     DAKN_VMResume1_OnPlayerLoadGame(f)
    ElseIf f.Program == 4
     DAKN_VMResume1_SetAllPerksState(f)
    ElseIf f.Program == 5
     DAKN_VMResume1_SetPerkState(f)
    ElseIf f.Program == 6
     DAKN_VMResume1_GetAllPlantsFromPlanters(f)
    Else
     Return None
    EndIf
    f.Done = True
   EndIf
   If f.Up
    f = DAKNativeCrosshair.ContinueFrame1(self, f.Up)
   Else
    Return f
   EndIf
  EndIf
 EndWhile
 Return None
EndFunction
Bool Property DAKN_NativeBodyContract3 = True AutoReadOnly Hidden

Function DAKN_ResumeReceipt1(Int ticket, String ownerToken, ObjectReference ref, Int DAKN_ResumePC, Bool DAKN_L0, form DAKN_L1, form DAKN_L2, byohplantersoilscript DAKN_L3, objectreference DAKN_L4, byohplantercontainerscript DAKN_L5, quest DAKN_L6, alias DAKN_L7, ReferenceAlias DAKN_L8, Float DAKN_L9, Float DAKN_L10, Bool DAKN_L11, actor DAKN_L12, Int DAKN_L13, Bool DAKN_L14, byohplantercontainerscript DAKN_L15)
 If DAKNativeCrosshair.AcceptReceipt1(ticket, ownerToken)
  DAKN_Resume(ref, DAKN_ResumePC, DAKN_L0, DAKN_L1, DAKN_L2, DAKN_L3, DAKN_L4, DAKN_L5, DAKN_L6, DAKN_L7, DAKN_L8, DAKN_L9, DAKN_L10, DAKN_L11, DAKN_L12, DAKN_L13, DAKN_L14, DAKN_L15)
 EndIf
EndFunction
Function DAKN_FinishReceipt1(Int ticket, String ownerToken, DAKN_Frame1 frame)
 If DAKNativeCrosshair.AcceptReceipt1(ticket, ownerToken)
  DAKN_FinishFrame1(frame)
 EndIf
EndFunction
Bool Property DAKN_ReceiptContract1 = True AutoReadOnly Hidden
