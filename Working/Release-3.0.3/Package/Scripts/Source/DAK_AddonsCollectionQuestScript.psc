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
ObjectReference LastRef = None ; unused by native crosshair; native state is serialized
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


; Compatibility entry points for serialized 1.0.0 call frames, not admission.




Bool Property DAKN_NativeIngressContract2 = True AutoReadOnly Hidden

; Readable state-machine equivalent of the optimized original-opcode resume.
; The build grafts the original 70 operations behind an exact-PC dispatcher.

Function DAKN_VMOriginal1_OnMenuOpen(String MenuName)
    ; Debug.Notification("Menu " + MenuName + " open!")
    If DAKNativeCrosshair.NativeLastRef()
        SeedOpenGiftMenu = ((DAKNativeCrosshair.NativeLastRef() as BYOHPlanterSoilScript).PlanterContainer as BYOHPlanterContainerScript).plantedItem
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
  If !DAKNativeCrosshair.NativeLastRef()
   pc = 7
  Else
   pc = 1
  EndIf
 ElseIf pc == 1
  N1 = DAKNativeCrosshair.NativeLastRef() as byohplantersoilscript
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
    If DAKNativeCrosshair.NativeLastRef()
        Form plantedItem = ((DAKNativeCrosshair.NativeLastRef() as BYOHPlanterSoilScript).PlanterContainer as BYOHPlanterContainerScript).plantedItem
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
  If !DAKNativeCrosshair.NativeLastRef()
   pc = 23
  Else
   pc = 1
  EndIf
 ElseIf pc == 1
  N1 = DAKNativeCrosshair.NativeLastRef() as byohplantersoilscript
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
    DAKNativeCrosshair.AttachNative(self as ReferenceAlias)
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
  DAKNativeCrosshair.AttachNative(self as ReferenceAlias)
  pc = 3
 Else
  Return
 EndIf
 EndWhile
EndFunction

Function DAKN_VMOriginal1_OnPlayerLoadGame()
    SetAllPerksState()
    RegisterForMenu("GiftMenu")
    DAKNativeCrosshair.AttachNative(self as ReferenceAlias)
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
  DAKNativeCrosshair.AttachNative(self as ReferenceAlias)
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


Function DAKN_FinishReceipt1(Int ticket, String ownerToken, DAKN_Frame1 frame)
 If DAKNativeCrosshair.AcceptReceipt1(ticket, ownerToken)
  DAKN_FinishFrame1(frame)
 EndIf
EndFunction
Bool Property DAKN_ReceiptContract1 = True AutoReadOnly Hidden
