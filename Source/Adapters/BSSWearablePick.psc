Scriptname BSSWearablePick extends ReferenceAlias

; Keep the DD menu stack short. The original quest owns the effort, pose and practice lock.
BSSCoreController controller
Int ticket
Bool picking
Bool cutting
; 0 = escape menu, 1 = ordinary key, 2 = confirmed repair.
Int serviceMode
Key pendingKey
Bool running
Bool cancelled
Bool releasing
Actor wearer
zadEquipScript equipment
Armor item
Armor rendered

Bool Function TryQueue(zadEquipScript d, Bool pickLock, Int service = 0) Global
    If !d || !d.libs || !d.libs.PlayerRef
        Return False
    EndIf
    If service == 1
        If !d.DeviceKey || !d.libs.zad_NonUniqueKey || !d.DeviceKey.HasKeyword(d.libs.zad_NonUniqueKey)
            Return False
        EndIf
    EndIf
    Message menu = d.zad_DD_EscapeDeviceMSG
    If !menu
        menu = d.libs.zad_DD_EscapeDeviceMSG
    EndIf
    If !menu || menu != Game.GetFormFromFile(0x63013, "Devious Devices - Integration.esm")
        Return False
    EndIf
    Quest host = Game.GetFormFromFile(0x800, "DeviousMechanics.esp") as Quest
    If !host
        Return False
    EndIf
    BSSWearablePick session = host.GetAlias(0) as BSSWearablePick
    If !session
        Return False
    EndIf
    Return session.QueueEscape(d,pickLock,service)
EndFunction

; The VM has already identified the player in the original DD menu.
; The removal marker can disappear before this independent stack runs.
Function AcceptMenuAction(zadEquipScript d, Int request) Global
    If !d || request <= 0
        Return
    EndIf
    Quest host = Game.GetFormFromFile(0x800, "DeviousMechanics.esp") as Quest
    If !host
        Return
    EndIf
    BSSWearablePick session = host.GetAlias(0) as BSSWearablePick
    Bool accepted = session && session.QueueEscape(d,False,0,request)
    BSSPickNative.Note("Menu action " + request + " accepted=" + accepted)
EndFunction

; Keep the original plug removal checks and messages when the lock is inaccessible.
Bool Function PlugBlocked(zadPlugScript plug, Actor p)
    zadLibs api = plug.libs
    Armor body = plug.deviceRendered
    If p.WornHasKeyword(api.zad_DeviousBelt) && !(body.HasKeyword(api.zad_DeviousPlugAnal) && p.WornHasKeyword(api.zad_permitAnal))
        Return True
    EndIf
    If body.HasKeyword(api.zad_kw_InflatablePlugVaginal) && api.zadInflatablePlugStateVaginal.GetValue() > 0
        Return True
    EndIf
    Return body.HasKeyword(api.zad_kw_InflatablePlugAnal) && api.zadInflatablePlugStateAnal.GetValue() > 0
EndFunction

Function ListenForWearChanges()
    RegisterForModEvent("DDI_DeviceEquipped", "OnPickWearChange")
    RegisterForModEvent("DDI_DeviceRemoved", "OnPickWearChange")
EndFunction

Event OnPickWearChange(Form inventory, Form kind, Form who)
    If inventory && who && who == GetActorReference()
        StorageUtil.UnsetIntValue(inventory, "BSS.WearableLocks")
        If ticket && inventory == item
            cancelled = True
            If controller
                controller.Finish(ticket)
            EndIf
        EndIf
    EndIf
EndEvent

Function ResetWearablePick()
    ListenForWearChanges()
    If ticket
        releasing = False
        ReleaseEscape(ticket)
    EndIf
EndFunction

Bool Function QueueEscape(zadEquipScript d, Bool pickLock, Int service, Int request = 0)
    Int visit = BSSPickNative.InventoryVisit(request)
    Actor p = GetActorReference()
    Bool cutOpen = False
    If !p || !d || !d.libs || p != Game.GetPlayer() || p != d.libs.PlayerRef
        Return False
    EndIf
    If request
        ; Only the native producer chooses the operation. A second claim always fails.
        Int op = BSSPickNative.ClaimMenuAction(request,d.deviceInventory,d.deviceRendered)
        If op < 1 || op > 6
            Return False
        EndIf
        pickLock = op == 1
        cutOpen = op == 3
        service = 0
        If op == 4
            service = 2
        ElseIf op >= 5
            service = 1
        EndIf
        BSSPickNative.Note("Menu action " + request + " op=" + op)
        Actor current = d.DeviceWearer
        If current && current != p
            Return False
        EndIf
    ElseIf !BSSWearable.PlayerMenu(p,d)
        Debug.Trace("[Devious Mechanics] Leaving escape with DD: could not verify player menu.")
        Return False
    EndIf
    Armor original = d.deviceInventory
    Armor visible = d.deviceRendered
    String why = BSSWearable.EscapeBlock(p,d,original,visible,pickLock,service != 0,cutOpen)
    If why == "invalid" || why == "protected" || why == "delegate"
        Return False
    EndIf
    BSSCoreController owner = GetOwningQuest() as BSSCoreController
    If !owner || owner.PlayerRef != p || !owner.PauseRecovery || (pickLock && !owner.PracticeLock)
        Return False
    EndIf
    If ticket || releasing || owner.IsBusy() || BSSNative.IsBusyAction()
        Return True
    EndIf
    If service == 1
        If !d.DeviceKey || !d.libs.zad_NonUniqueKey || !d.DeviceKey.HasKeyword(d.libs.zad_NonUniqueKey)
            Return False
        EndIf
        ; Bound adapters return to their parent. The runtime route has already
        ; consumed the top menu so it invokes the original selected branch once.
        Bool manipulated = StorageUtil.GetIntValue(p,"zad_Equipped" + d.libs.LookupDeviceType(d.zad_DeviousDevice) + "_ManipulatedStatus") == 1
        If !request && manipulated
            Return False
        EndIf
        If request
            zadPlugScript plug = d as zadPlugScript
            If manipulated || (plug && PlugBlocked(plug,p))
                If BSSWearable.Matches(p,d,original,visible)
                    If plug
                        plug.RemovePlugLock()
                    Else
                        d.DeviceMenuRemoveWithKey()
                    EndIf
                EndIf
                Return True
            EndIf
        EndIf
        If d.IsUnEquipDeviceConflict(p)
            Return True
        EndIf
    ElseIf service == 2 && d.libs.IsLockJammed(p,d.zad_DeviousDevice) != 1
        Return True
    EndIf
    If why == "jammed"
        Message jam = d.zad_DD_UnlockFailJammedMSG
        If !jam
            jam = d.libs.zad_DD_UnlockFailJammedMSG
        EndIf
        If jam
            jam.Show()
        EndIf
        Return True
    ElseIf service != 1 && BSSNative.IsRecoveryGateActive()
        Debug.Notification("$BSS_RecoverFirst")
        Return True
    ElseIf why == "noStruggle"
        Debug.Notification("$BSS_NoStruggle")
        Return True
    ElseIf why == "noCut"
        Debug.Notification("$BSS_NoCut")
        Return True
    ElseIf why == "unpickable"
        Debug.Notification("$BSS_Unpickable")
        BSSPickNative.Note("Menu action " + request + " unpickable, item=" + original)
        Return True
    ElseIf why == "noPick"
        Debug.Notification("$BSS_NoPick")
        Return True
    ElseIf why == "boundHands"
        Debug.Notification("$BSS_BoundHands")
        Return True
    ElseIf why == "unreachable"
        Debug.Notification("$BSS_Unreachable")
        Return True
    ElseIf why != ""
        Return False
    EndIf
    Float stamina = p.GetActorValue("Stamina")
    If pickLock && BSSPickNative.Budget(stamina) < 1
        Debug.Notification("$BSS_RecoverFirst")
        Return True
    ElseIf service != 1 && !pickLock && stamina < BSSNative.GetSetting("StruggleStaminaCost")
        Return True
    EndIf
    Int id = owner.Begin(d)
    If id == 0
        Return True
    EndIf
    Debug.Trace("[Devious Mechanics] DD escape queued " + id + " item=" + original + " picking=" + pickLock)
    controller = owner
    picking = pickLock
    cutting = cutOpen
    serviceMode = service
    If service == 1
        pendingKey = d.DeviceKey
    EndIf
    ticket = id
    cancelled = False
    equipment = d
    item = original
    rendered = visible
    wearer = p
    ; Return from the DD menu before calling any latent effort or removal code.
    RegisterForSingleUpdate(0.2)
    If request
        BSSPickNative.Note("Menu action " + request + " queued action=" + id + " item=" + original)
    EndIf
    BSSPickNative.CloseInventory(id,visit)
    Return True
EndFunction

Event OnUpdate()
    Int id = ticket
    If id && !running && !releasing
        running = True
        If serviceMode == 1
            AttemptKey(id)
        ElseIf serviceMode == 2
            AttemptRepair(id)
        ElseIf picking
            AttemptPick(id)
        Else
            AttemptEscape(id,cutting)
        EndIf
        ReleaseEscape(id)
    EndIf
EndEvent

Bool Function ValidEscape(Int id)
    Return id < 0 && ticket == id && !cancelled && !releasing && controller && controller.Owns(id) && BSSWearable.Matches(wearer,equipment,item,rendered) && ticket == id
EndFunction

Bool Function ReadyForEffort(Int id, Bool pickLock, Bool cutOpen = False)
    If !ValidEscape(id) || BSSNative.Result(id) != -2 || UI.IsMenuOpen("Lockpicking Menu") || UI.IsMenuOpen("MessageBoxMenu")
        Return False
    EndIf
    Return !BSSNative.IsRecoveryGateActive() && BSSWearable.EscapeBlock(wearer,equipment,item,rendered,pickLock,False,cutOpen) == ""
EndFunction

Function AttemptEscape(Int id, Bool cutOpen)
    If !ReadyForEffort(id,False,cutOpen) || wearer.GetActorValue("Stamina") < BSSNative.GetSetting("StruggleStaminaCost")
        Return
    EndIf
    Float chance = BSSWearable.EscapeChance(equipment,cutOpen)
    If chance <= 0.0
        Return
    EndIf
    chance = chance / 100.0 * equipment.CalculateDifficultyModifier(True)
    If !ValidEscape(id)
        Return
    EndIf
    Int result = controller.RunStruggle(id,chance)
    BSSPickNative.Note("Escape " + id + " cut=" + cutOpen + " chance=" + chance + " result=" + result)
    If !ValidEscape(id)
        Return
    EndIf
    If result == 1
        Message success
        If cutOpen
            success = equipment.zad_DD_EscapeCutSuccessMSG
            If !success
                success = equipment.libs.zad_DD_EscapeCutSuccessMSG
            EndIf
        Else
            success = equipment.zad_DD_EscapeStruggleSuccessMSG
            If !success
                success = equipment.libs.zad_DD_EscapeStruggleSuccessMSG
            EndIf
        EndIf
        Actor player = wearer
        zadLibs api = equipment.libs
        If RemoveAndConfirm(id)
            ; Let DD complete the unequip before opening another pausing message.
            Utility.Wait(0.1)
            If ticket != id
                Return
            EndIf
            BSSPickNative.Note("Removed " + id + " moving=" + Game.IsMovementControlsEnabled() + " animating=" + api.IsAnimating(player) + " cancellable=" + api.PlayerIsInCancellableAnimation)
            If success
                success.Show()
            EndIf
        EndIf
    ElseIf result == 0
        equipment.libs.SendDeviceEscapeEvent(item,equipment.zad_DeviousDevice,False)
    EndIf
EndFunction

String Function JamStatus()
    Return "zad_Equipped" + equipment.libs.LookupDeviceType(equipment.zad_DeviousDevice) + "_LockJammedStatus"
EndFunction

Bool Function KeyStillValid(Int id, Key matched, String status)
    Return ValidEscape(id) && matched && equipment.DeviceKey == matched && matched.HasKeyword(equipment.libs.zad_NonUniqueKey) && wearer.GetItemCount(matched) > 0 && StorageUtil.GetIntValue(wearer,status) != 1 && ticket == id
EndFunction

Function AttemptKey(Int id)
    If !ValidEscape(id) || !pendingKey || pendingKey != equipment.DeviceKey || !pendingKey.HasKeyword(equipment.libs.zad_NonUniqueKey)
        Return
    EndIf
    If equipment.TimedUnlock && equipment.CheckLockTimer()
        If equipment.zad_DD_OnTimedUnlockMSG
            equipment.zad_DD_OnTimedUnlockMSG.Show()
        EndIf
        If ValidEscape(id)
            UnlockWithKey(id)
        EndIf
        Return
    EndIf
    String status = JamStatus()
    If StorageUtil.GetIntValue(wearer,status) == 1
        Message jam = equipment.zad_DD_UnlockFailJammedMSG
        If !jam
            jam = equipment.libs.zad_DD_UnlockFailJammedMSG
        EndIf
        If jam
            jam.Show()
        EndIf
        Return
    EndIf
    If controller.IsRecovering() || !equipment.CheckLockShield() || !BSSWearable.CheckKeyAccess(wearer,equipment)
        Return
    EndIf
    Key matched = pendingKey
    If wearer.GetItemCount(matched) < 1
        If equipment.zad_DD_OnNoKeyMSG
            equipment.zad_DD_OnNoKeyMSG.Show()
        Else
            Debug.Notification("$BSS_NoKey")
        EndIf
        Return
    EndIf
    If !KeyStillValid(id,matched,status)
        Return
    EndIf
    Float jamRisk = 0.0
    If !equipment.libs.Config.DisableLockJam && equipment.KeyBreakChance > 0.0
        jamRisk = BSSWearable.KeyFailureThreshold(equipment.KeyBreakChance,equipment.CalculateKeyModifier(False))
    EndIf
    BSSPickNative.Note("Key " + id + " jam threshold=" + jamRisk)
    If jamRisk > 0.0 && Utility.RandomFloat(0.0,99.9) < jamRisk
        StorageUtil.SetIntValue(wearer,status,1)
        equipment.libs.SendDeviceJamLockEventVerbose(item,equipment.zad_DeviousDevice,wearer)
        Debug.Notification("$BSS_KeyJammed")
        BSSPickNative.Note("Key jam " + id)
        Return
    EndIf
    If !controller.RunKey(id)
        BSSPickNative.Note("Key effort interrupted " + id)
        Return
    EndIf
    Int total = equipment.NumberOfKeysNeeded
    If total < 1
        total = 1
    EndIf
    Int opened = StorageUtil.GetIntValue(item,"BSS.WearableLocks")
    If opened < 0 || opened >= total
        opened = 0
    EndIf
    If !KeyStillValid(id,matched,status)
        Return
    EndIf
    wearer.RemoveItem(matched,1,False)
    CreditLock(id,opened,total,True)
    BSSPickNative.Note("Key used " + id + " lock=" + (opened + 1) + "/" + total)
EndFunction

Function AttemptRepair(Int id)
    If !ValidEscape(id) || controller.IsRecovering() || controller.SecondsAvailable(controller.StaminaCost) < 1
        Return
    EndIf
    String status = JamStatus()
    If StorageUtil.GetIntValue(wearer,status) != 1
        Return
    EndIf
    Float chance = equipment.RepairJammedLockChance / 100.0 * equipment.CalculateDifficultyModifier(True)
    Int result = controller.RunStruggle(id,chance)
    If !ValidEscape(id) || StorageUtil.GetIntValue(wearer,status) != 1
        Return
    EndIf
    Message prompt
    If result == 1
        StorageUtil.UnsetIntValue(wearer,status)
        prompt = equipment.zad_DD_RepairLockSuccessMSG
        If !prompt
            prompt = equipment.libs.zad_DD_RepairLockSuccessMSG
        EndIf
    ElseIf result == 0
        prompt = equipment.zad_DD_RepairLockFailureMSG
        If !prompt
            prompt = equipment.libs.zad_DD_RepairLockFailureMSG
        EndIf
    EndIf
    BSSPickNative.Note("Repair " + id + " result=" + result)
    If prompt
        prompt.Show()
    EndIf
EndFunction

Function AttemptPick(Int id)
    If !ReadyForEffort(id,True)
        Return
    EndIf
    Int total = equipment.NumberOfKeysNeeded
    If total < 1
        total = 1
    EndIf
    Int opened = StorageUtil.GetIntValue(item,"BSS.WearableLocks")
    If opened < 0 || opened >= total
        opened = 0
    EndIf
    Float chance = equipment.LockPickEscapeChance * equipment.CalculateDifficultyModifier(True)
    If !ValidEscape(id)
        Return
    EndIf
    Int outcome = controller.RunLockpick(id,chance,opened,total)
    Debug.Trace("[Devious Mechanics] Pick " + id + " result=" + outcome)
    If ticket != id
        Return
    EndIf
    If outcome == 0
        Debug.Notification("$BSS_PickExpired")
    ElseIf outcome == 1 && ValidEscape(id) && equipment.libs.IsLockJammed(wearer,equipment.zad_DeviousDevice) != 1
        CreditLock(id,opened,total,False)
    EndIf
EndFunction

Function CreditLock(Int id, Int opened, Int total, Bool byKey)
    If !ValidEscape(id)
        Return
    EndIf
    If opened + 1 < total
        StorageUtil.SetIntValue(item,"BSS.WearableLocks",opened + 1)
        controller.ShowProgressAfterMenu(opened + 1,total)
        Return
    EndIf
    If byKey
        UnlockWithKey(id)
    Else
        RemoveAndConfirm(id)
    EndIf
EndFunction

Function UnlockWithKey(Int id)
    zadLibs api = equipment.libs
    String label = equipment.deviceName
    If RemoveAndConfirm(id,True)
        api.NotifyPlayer("Unlocked " + label + ".")
    EndIf
EndFunction

Bool Function RemoveAndConfirm(Int id, Bool byKey = False)
    If !ValidEscape(id)
        Return False
    EndIf
    Actor p = wearer
    Armor original = item
    Armor visible = rendered
    zadLibs api = equipment.libs
    Keyword kind = equipment.zad_DeviousDevice
    If original.HasKeyword(api.zad_QuestItem) || visible.HasKeyword(api.zad_QuestItem) || original.HasKeyword(api.zad_BlockGeneric) || visible.HasKeyword(api.zad_BlockGeneric) || !ValidEscape(id)
        Return False
    EndIf
    If byKey
        StorageUtil.SetIntValue(p,"zad_UntightenToken" + original,1)
    EndIf
    Actor follower = BSSNative.TrackedPartner()
    equipment.RemoveDevice(p)
    Int tries = 0
    While ticket == id && p.GetItemCount(visible) > 0 && tries < 30
        Utility.WaitMenuMode(0.1)
        tries += 1
    EndWhile
    ; The normal remove notification invalidates the wear, so check the token and actual removal here.
    If ticket == id && !p.IsEquipped(visible) && p.GetItemCount(visible) == 0
        BSSDeviceLibrary provider = api as BSSDeviceLibrary
        If provider && follower && p == Game.GetPlayer() && ticket == id
            provider.RecordEscape(follower,original)
        EndIf
        StorageUtil.UnsetIntValue(original,"BSS.WearableLocks")
        If !byKey
            api.zadDeviceEscapeSuccessCount.SetValue(api.zadDeviceEscapeSuccessCount.GetValue() + 1)
            api.SendDeviceEscapeEvent(original,kind,True)
        EndIf
        Return True
    EndIf
    Return False
EndFunction

Function ReleaseEscape(Int id)
    If !id || id != ticket || releasing
        Return
    EndIf
    releasing = True
    If controller
        controller.Finish(id)
    EndIf
    controller = None
    wearer = None
    equipment = None
    item = None
    rendered = None
    pendingKey = None
    serviceMode = 0
    picking = False
    cutting = False
    running = False
    ticket = 0
    releasing = False
EndFunction
