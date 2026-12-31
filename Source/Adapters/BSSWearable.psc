Scriptname BSSWearable Hidden

; Read-only checks. The caller still owns the action token, time and final DD removal.
Bool Function Matches(Actor player, zadEquipScript device, Armor inventoryItem, Armor rendered) Global
    If !player || !device || !inventoryItem || !rendered || !device.libs
        Return False
    EndIf
    If device.libs.PlayerRef != player || player.IsDead() || !player.IsEquipped(rendered)
        Return False
    EndIf
    Return device.deviceInventory == inventoryItem && device.deviceRendered == rendered
EndFunction

Bool Function PlayerMenu(Actor player, zadEquipScript device) Global
    If !player || !device || !device.zad_DeviousDevice || !device.deviceInventory
        Return False
    EndIf
    Actor owner = device.DeviceWearer
    If owner
        Return owner == player
    EndIf
    ; OnEquipped can clear DeviceWearer while OnUnequipped is showing the menu.
    ; Only accept the player's current DD removal operation for this exact item.
    Return device.GetBaseObject() == device.deviceInventory && player.IsEquipped(device.deviceInventory) && StorageUtil.GetIntValue(player,"zad_RemovalOperation" + device.zad_DeviousDevice) == 1
EndFunction

Float Function EscapeChance(zadEquipScript device, Bool cutting) Global
    If cutting
        Return device.CutDeviceEscapeChance
    EndIf
    Return device.BaseEscapeChance
EndFunction

; Empty string means allowed. A stale target is distinct from a player-facing rejection.
String Function EscapeBlock(Actor player, zadEquipScript device, Armor inventoryItem, Armor rendered, Bool picking, Bool service = False, Bool cutting = False) Global
    If !Matches(player, device, inventoryItem, rendered) || !device.zad_DeviousDevice
        Return "invalid"
    EndIf
    zadLibs api = device.libs
    If !api.zad_QuestItem || !api.zad_BlockGeneric || !api.zad_DeviousHeavyBondage
        Return "invalid"
    EndIf
    If inventoryItem.HasKeyword(api.zad_QuestItem) || rendered.HasKeyword(api.zad_QuestItem)
        Return "protected"
    EndIf
    If inventoryItem.HasKeyword(api.zad_BlockGeneric) || rendered.HasKeyword(api.zad_BlockGeneric)
        Return "protected"
    EndIf
    If service
        Return ""
    EndIf
    If picking
        If !api.Lockpick || !device.AllowLockPick || device.LockPickEscapeChance < 0.0 || device.AllowedLockPicks.Length > 0
            Return "delegate"
        EndIf
        If api.IsLockJammed(player, device.zad_DeviousDevice) == 1
            Return "jammed"
        EndIf
        ; A standard lock with no pick chance is a denial, even without a tool.
        If device.LockPickEscapeChance == 0.0
            Return "unpickable"
        EndIf
        If player.GetItemCount(api.Lockpick) < 1
            Return "noPick"
        EndIf
    ElseIf EscapeChance(device,cutting) <= 0.0
        If cutting
            Return "noCut"
        EndIf
        Return "noStruggle"
    EndIf
    If player.WornHasKeyword(api.zad_DeviousHeavyBondage) && !rendered.HasKeyword(api.zad_DeviousHeavyBondage)
        Return "boundHands"
    EndIf
    If picking && device.LockAccessDifficulty >= 100.0
        Return "unreachable"
    EndIf
    Return ""
EndFunction

; Negative means unreachable. Apply the multiplier after validating the configured base.
Float Function SearchSeconds(Float baseSeconds, Float access) Global
    If access >= 100.0 || baseSeconds <= 0.0
        Return -1.0
    EndIf
    If access < 0.0
        access = 0.0
    EndIf
    Return baseSeconds * (1.0 + access / 100.0)
EndFunction

Int Function LockLevel(Float chance) Global
    If chance > 75.0
        Return 1
    ElseIf chance >= 50.0
        Return 25
    ElseIf chance >= 25.0
        Return 50
    ElseIf chance >= 10.0
        Return 75
    EndIf
    Return 100
EndFunction

; DD's break roll is the only random failure. Mechanics changes its consequence.
Float Function KeyFailureThreshold(Float baseChance, Float difficulty) Global
    Float risk = baseChance * difficulty
    If baseChance < 100.0 && risk >= 100.0
        Return 95.0
    EndIf
    Return risk
EndFunction

Bool Function CheckKeyAccess(Actor player, zadEquipScript device) Global
    zadLibs api = device.libs
    Armor visible = device.deviceRendered
    If !visible.HasKeyword(api.zad_DeviousHeavyBondage)
        If player.WornHasKeyword(api.zad_DeviousHeavyBondage) || (player.WornHasKeyword(api.zad_DeviousBondageMittens) && !visible.HasKeyword(api.zad_DeviousBondageMittens))
            Debug.Notification("$BSS_BoundHands")
            Return False
        EndIf
    EndIf
    If device.LockAccessDifficulty >= 100.0
        Debug.Notification("$BSS_Unreachable")
        Return False
    EndIf
    Return True
EndFunction
