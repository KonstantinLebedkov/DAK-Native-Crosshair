Scriptname DAK_AddonsCollectionQuestScript extends ReferenceAlias

Function DAKN_VMOriginal1_OnInit()
 DAKNativeCrosshair.AttachNative(self as ReferenceAlias)
EndFunction

Function DAKN_VMOriginal1_OnPlayerLoadGame()
 DAKNativeCrosshair.AttachNative(self as ReferenceAlias)
EndFunction

Function DAKN_VMResume1_OnInit(DAKN_Frame1 F)
 DAKNativeCrosshair.AttachNative(self as ReferenceAlias)
EndFunction

Function DAKN_VMResume1_OnPlayerLoadGame(DAKN_Frame1 F)
 DAKNativeCrosshair.AttachNative(self as ReferenceAlias)
EndFunction
