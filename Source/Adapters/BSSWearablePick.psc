Scriptname BSSWearablePick extends ReferenceAlias

; Native stage results. Success need not mean the device has been removed.
Int Property EFFORT_RUNNING = -2 AutoReadOnly
Int Property EFFORT_UNSUCCESSFUL = 0 AutoReadOnly
Int Property EFFORT_SUCCEEDED = 1 AutoReadOnly

; ClaimMenuAction returns DD menu codes. QueueEscape normalizes them here;
; the request, selection and effort ticket are identities, never operation codes.
Int Property MENU_PICK = 1 AutoReadOnly
Int Property MENU_STRUGGLE = 2 AutoReadOnly
Int Property MENU_CUT = 3 AutoReadOnly
Int Property MENU_REPAIR = 4 AutoReadOnly
Int Property MENU_UNLOCK = 5 AutoReadOnly
Int Property MENU_PLUG_KEY = 6 AutoReadOnly
Int Property MENU_UNTIE = 9 AutoReadOnly

Int Property SERVICE_ESCAPE = 0 AutoReadOnly
Int Property SERVICE_KEY = 1 AutoReadOnly
Int Property SERVICE_REPAIR = 2 AutoReadOnly
Int Property SERVICE_UNTIE = 3 AutoReadOnly

Int Property ACTION_STRUGGLE = 1 AutoReadOnly
Int Property ACTION_CUT = 2 AutoReadOnly
Int Property ACTION_PICK = 3 AutoReadOnly
Int Property ACTION_REPAIR = 4 AutoReadOnly
Int Property ACTION_KEY = 5 AutoReadOnly

; Keep the DD menu stack short. The original quest owns the effort, pose and practice lock.
BSSCoreController controller
Int ticket
Bool picking
Bool cutting
Int serviceMode
Key pendingKey
Bool running
Bool cancelled
Bool releasing
Actor wearer
zadEquipScript equipment
Armor item
Armor rendered
; Only a selection. It never reserves the controller or starts an update.
zadEquipScript prepared
; Keep the claimed branch for retries, even if the key is lost before the press.
Bool preparedUntie

; Global adapters have no Self. The literal default is SERVICE_ESCAPE.
Bool Function TryQueue(zadEquipScript d, Bool pickLock, Int service = 0) Global
    If !d || !d.libs || !d.libs.PlayerRef
        Return False
    EndIf
    Int KEY_SERVICE = 1
    If service == KEY_SERVICE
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
    Int ESCAPE_SERVICE = 0
    Bool accepted = session && session.QueueEscape(d,False,ESCAPE_SERVICE,request)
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

; DD checked these special menus before selection. A cover can be added
; between selection and a later press without changing the selected item.
Bool Function Covered(zadEquipScript d, Actor p, Bool byKey)
    zadLibs api = d.libs
    zadPlugScript plug = d as zadPlugScript
    If plug
        If byKey
            Return PlugBlocked(plug,p)
        EndIf
        Return p.WornHasKeyword(api.zad_DeviousBelt)
    ElseIf d as zadPiercingVaginalScript
        Return p.WornHasKeyword(api.zad_DeviousBelt)
    ElseIf (d as zadCollarNPiercingsScript) || (d as zadPiercingNippleScript) || (d as zadxChainHarnessNippleChainScript)
        Return p.WornHasKeyword(api.zad_DeviousBra) && !p.WornHasKeyword(api.zad_BraNoBlockPiercings)
    EndIf
    Return False
EndFunction

Function ListenForWearChanges()
    RegisterForModEvent("DDI_DeviceEquipped", "OnPickWearChange")
    RegisterForModEvent("DDI_DeviceRemoved", "OnPickWearChange")
EndFunction

Event OnPickWearChange(Form inventory, Form kind, Form who)
    If inventory && who && who == GetActorReference()
        StorageUtil.UnsetIntValue(inventory, "BSS.WearableLocks")
        If prepared && inventory == prepared.deviceInventory
            BSSPickNative.ForgetEscape(inventory as Armor)
            prepared = None
            preparedUntie = False
        EndIf
        If ticket && inventory == item
            cancelled = True
            If controller
                controller.Finish(ticket)
            EndIf
        EndIf
    EndIf
EndEvent

Function ResetWearablePick()
    prepared = None
    preparedUntie = False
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
        pickLock = op == MENU_PICK
        cutOpen = op == MENU_CUT
        If pickLock || cutOpen || op == MENU_STRUGGLE
            service = SERVICE_ESCAPE
        ElseIf op == MENU_REPAIR
            service = SERVICE_REPAIR
        ElseIf op == MENU_UNLOCK || op == MENU_PLUG_KEY
            service = SERVICE_KEY
        ElseIf op == MENU_UNTIE
            service = SERVICE_UNTIE
        Else
            Return False
        EndIf
        BSSPickNative.Note("Menu action " + request + " op=" + op)
        Actor current = d.DeviceWearer
        If current && current != p
            Return False
        EndIf
    ElseIf service == SERVICE_UNTIE || !BSSWearable.PlayerMenu(p,d)
        Debug.Trace("[Devious Mechanics] Leaving escape with DD: could not verify player menu.")
        Return False
    EndIf
    Armor original = d.deviceInventory
    Armor visible = d.deviceRendered
    String why = BSSWearable.EscapeBlock(p,d,original,visible,pickLock,service != SERVICE_ESCAPE,cutOpen)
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
    Bool direct = service == SERVICE_KEY || service == SERVICE_UNTIE
    If direct
        If service == SERVICE_UNTIE
            If d.DeviceKey
                Return False
            EndIf
        ElseIf !d.DeviceKey || !d.libs.zad_NonUniqueKey || !d.DeviceKey.HasKeyword(d.libs.zad_NonUniqueKey)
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
    ElseIf service == SERVICE_REPAIR && d.libs.IsLockJammed(p,d.zad_DeviousDevice) != 1
        Return True
    EndIf
    If why != ""
        If why == "unpickable"
            BSSPickNative.Note("Menu action " + request + " unpickable, item=" + original)
        EndIf
        Return ReportBlock(d,why)
    EndIf
    If BSSNative.GetSetting("ActiveEscape") > 0
        Int operation = ACTION_STRUGGLE
        If cutOpen
            operation = ACTION_CUT
        ElseIf pickLock
            operation = ACTION_PICK
        ElseIf service == SERVICE_REPAIR
            If d.RepairJammedLockChance <= 0.0
                Return True
            EndIf
            operation = ACTION_REPAIR
        ElseIf direct
            operation = ACTION_KEY
        EndIf
        Int selection = BSSPickNative.SelectEscape(original,visible,operation)
        If selection
            preparedUntie = service == SERVICE_UNTIE
            prepared = d
            BSSPickNative.CloseInventory(selection,visit)
        EndIf
        Return True
    EndIf
    Float stamina = p.GetActorValue("Stamina")
    If pickLock && BSSPickNative.Budget(stamina) < 1
        Debug.Notification("$BSS_RecoverFirst")
        Return True
    ElseIf !direct && !pickLock && stamina < AutoCost(cutOpen,service == SERVICE_REPAIR)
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
    If service == SERVICE_KEY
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

Bool Function ReportBlock(zadEquipScript d, String why)
    If why == "jammed"
        Message jam = d.zad_DD_UnlockFailJammedMSG
        If !jam
            jam = d.libs.zad_DD_UnlockFailJammedMSG
        EndIf
        If jam
            jam.Show()
        EndIf
    ElseIf why == "noStruggle"
        Debug.Notification("$BSS_NoStruggle")
    ElseIf why == "noCut"
        Debug.Notification("$BSS_NoCut")
    ElseIf why == "unpickable"
        Debug.Notification("$BSS_Unpickable")
    ElseIf why == "noPick"
        Debug.Notification("$BSS_NoPick")
    ElseIf why == "boundHands"
        Debug.Notification("$BSS_BoundHands")
    ElseIf why == "unreachable"
        Debug.Notification("$BSS_Unreachable")
    Else
        Return False
    EndIf
    Return True
EndFunction

Function ForgetSelection()
    If !BSSPickNative.SelectedRestraint()
        prepared = None
        preparedUntie = False
    EndIf
EndFunction

; Called once for a new effective press. The normal DD menu stack has retired.
Function TryEscape(Int request)
    If ticket || releasing || !BSSPickNative.PressCurrent(request)
        Return
    EndIf
    Actor p = GetActorReference()
    zadEquipScript d = prepared
    Armor original = BSSPickNative.SelectedRestraint()
    Int operation = BSSPickNative.SelectedAction()
    If !p || p != Game.GetPlayer()
        Return
    EndIf
    Bool pickLock = operation == ACTION_PICK
    Bool cutOpen = operation == ACTION_CUT
    Bool repair = operation == ACTION_REPAIR
    Bool byKey = operation == ACTION_KEY
    String why = "invalid"
    Armor visible
    If d && original
        visible = d.deviceRendered
        why = BSSWearable.EscapeBlock(p,d,original,visible,pickLock,repair || byKey,cutOpen)
    EndIf
    If why == "invalid"
        If BSSPickNative.PressCurrent(request)
            BSSPickNative.ForgetEscape(original)
            prepared = None
            preparedUntie = False
            Debug.Notification("$BSS_NoEscapeTarget")
        EndIf
        Return
    ElseIf why != ""
        ReportBlock(d,why)
        Return
    ElseIf p.GetSitState() || p.IsOnMount() || p.IsSwimming() || p.IsInCombat() || p.GetCurrentScene() || d.libs.config.clibs.GetDevice(p) || p.IsInFaction(d.libs.SexLab.AnimatingFaction)
        Return
    EndIf
    If Covered(d,p,byKey) || d.IsUnEquipDeviceConflict(p)
        Return
    EndIf
    BSSCoreController host = GetOwningQuest() as BSSCoreController
    If !host || ticket || releasing || (!pickLock && p.GetActorValue("Stamina") <= 0.0)
        Return
    EndIf
    Float chance
    If operation == ACTION_STRUGGLE || cutOpen
        chance = BSSWearable.EscapeChance(d,cutOpen) * d.CalculateDifficultyModifier(True)
    ElseIf pickLock
        If !host.PracticeLock
            Return
        EndIf
    ElseIf byKey
        If StorageUtil.GetIntValue(p,"zad_Equipped" + d.libs.LookupDeviceType(d.zad_DeviousDevice) + "_ManipulatedStatus") == 1
            Return
        EndIf
    ElseIf !repair || d.RepairJammedLockChance <= 0.0 || d.libs.IsLockJammed(p,d.zad_DeviousDevice) != 1
        Return
    EndIf
    If !BSSPickNative.PressCurrent(request)
        Return
    EndIf
    ; Reject before Reserve can interrupt resistance or take control. Keep the selection.
    If pickLock && BSSPickNative.Budget(host.Stamina(),True) < 1
        Debug.Notification("$BSS_RecoverFirst")
        Return
    EndIf
    Int id = host.Begin(d)
    If !id
        Return
    EndIf
    controller = host
    equipment = d
    item = original
    rendered = visible
    wearer = p
    cancelled = False
    running = True
    ticket = id
    If byKey
        If preparedUntie
            AttemptUntie(id,request)
        Else
            pendingKey = d.DeviceKey
            AttemptKey(id,request)
        EndIf
    ElseIf pickLock
        AttemptPick(id,request)
    ElseIf repair
        AttemptRepair(id,request)
    ElseIf ValidEscape(id) && BSSPickNative.BeginEscape(id,request,visible,chance)
        Int result = host.RunActiveEscape(id,operation)
        If ticket == id
            ResolveEscape(id,cutOpen,result)
        EndIf
    EndIf
    ReleaseEscape(id)
EndFunction

Event OnUpdate()
    Int id = ticket
    If id && !running && !releasing
        running = True
        If serviceMode == SERVICE_KEY
            AttemptKey(id)
        ElseIf serviceMode == SERVICE_UNTIE
            AttemptUntie(id)
        ElseIf serviceMode == SERVICE_REPAIR
            AttemptRepair(id)
        ElseIf picking
            AttemptPick(id)
        Else
            AttemptEscape(id,cutting)
        EndIf
        ReleaseEscape(id)
    EndIf
EndEvent

Bool Function OwnsAttempt(Int id)
    Return id < 0 && ticket == id && !cancelled && !releasing && controller && controller.Owns(id) && ticket == id
EndFunction

Bool Function ValidEscape(Int id)
    Return OwnsAttempt(id) && BSSWearable.Matches(wearer,equipment,item,rendered) && ticket == id
EndFunction

Bool Function ReadyForEffort(Int id, Bool pickLock, Bool cutOpen = False)
    If !OwnsAttempt(id) || BSSNative.Result(id) != EFFORT_RUNNING || UI.IsMenuOpen("Lockpicking Menu") || UI.IsMenuOpen("MessageBoxMenu")
        Return False
    EndIf
    ; EscapeBlock already includes the identity and actual wear check.
    Return BSSWearable.EscapeBlock(wearer,equipment,item,rendered,pickLock,False,cutOpen) == "" && ticket == id && !cancelled && !releasing
EndFunction

Float Function AutoCost(Bool cutOpen, Bool repair)
    If repair
        Return BSSNative.GetSetting("AutoRepairCost")
    ElseIf cutOpen
        Return BSSNative.GetSetting("AutoCutCost")
    EndIf
    Return BSSNative.GetSetting("AutoStruggleCost")
EndFunction

Function AttemptEscape(Int id, Bool cutOpen)
    If !ReadyForEffort(id,False,cutOpen) || wearer.GetActorValue("Stamina") < AutoCost(cutOpen,False)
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
    Int operation = ACTION_STRUGGLE
    If cutOpen
        operation = ACTION_CUT
    EndIf
    Int result = controller.RunStruggle(id,chance,operation)
    BSSPickNative.Note("Escape " + id + " cut=" + cutOpen + " chance=" + chance + " result=" + result)
    ResolveEscape(id,cutOpen,result)
EndFunction

Function ResolveEscape(Int id, Bool cutOpen, Int result)
    If !ValidEscape(id)
        Return
    EndIf
    If result == EFFORT_SUCCEEDED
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
    ElseIf result == EFFORT_UNSUCCESSFUL
        equipment.libs.SendDeviceEscapeEvent(item,equipment.zad_DeviousDevice,False)
    EndIf
EndFunction

String Function JamStatus()
    Return "zad_Equipped" + equipment.libs.LookupDeviceType(equipment.zad_DeviousDevice) + "_LockJammedStatus"
EndFunction

Bool Function KeyStillValid(Int id, Key matched, String status)
    Return ValidEscape(id) && matched && equipment.DeviceKey == matched && matched.HasKeyword(equipment.libs.zad_NonUniqueKey) && wearer.GetItemCount(matched) > 0 && StorageUtil.GetIntValue(wearer,status) != 1 && ticket == id
EndFunction

; One clock, cost, input and pose for direct release. Only real keys use
; the jam roll, consume an item and update the partial-lock counter.
Bool Function DirectEffort(Int id, Int request)
    If request
        Return BSSPickNative.BeginEscape(id,request,rendered,0.0) && controller.RunActiveEscape(id,ACTION_KEY) == EFFORT_SUCCEEDED
    EndIf
    Bool completed = controller.RunKey(id)
    If !completed
        BSSPickNative.Note("Key effort interrupted " + id)
    EndIf
    Return completed
EndFunction

Function AttemptUntie(Int id, Int request = 0)
    If !ValidEscape(id) || equipment.DeviceKey || equipment.TimedUnlock || equipment.NumberOfKeysNeeded != 1
        Return
    EndIf
    ; Active rechecks on the press. Auto has crossed the delayed menu handoff.
    If !request && (StorageUtil.GetIntValue(wearer,"zad_Equipped" + equipment.libs.LookupDeviceType(equipment.zad_DeviousDevice) + "_ManipulatedStatus") == 1 || equipment.IsUnEquipDeviceConflict(wearer))
        Return
    EndIf
    If !equipment.CheckLockShield() || !BSSWearable.CheckKeyAccess(wearer,equipment) || !ValidEscape(id)
        Return
    EndIf
    If !DirectEffort(id,request) || !ValidEscape(id) || equipment.DeviceKey
        Return
    EndIf
    ; DD uses the untighten token for both kinds of direct release.
    zadLibs api = equipment.libs
    String label = equipment.deviceName
    If RemoveAndConfirm(id,True)
        api.NotifyPlayer(BSSPickNative.UntieMessage(label))
    EndIf
EndFunction

Function AttemptKey(Int id, Int request = 0)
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
        ReportBlock(equipment,"jammed")
        Return
    EndIf
    If !equipment.CheckLockShield() || !BSSWearable.CheckKeyAccess(wearer,equipment)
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
    ; Test once per new press, never on a return stroke or a resumed hold.
    If request && (!ValidEscape(id) || wearer.GetActorValue("Stamina") <= 0.0 || !BSSPickNative.PressCurrent(request))
        Return
    EndIf
    If jamRisk > 0.0 && Utility.RandomFloat(0.0,99.9) < jamRisk
        StorageUtil.SetIntValue(wearer,status,1)
        equipment.libs.SendDeviceJamLockEventVerbose(item,equipment.zad_DeviousDevice,wearer)
        Debug.Notification("$BSS_KeyJammed")
        BSSPickNative.Note("Key jam " + id)
        Return
    EndIf
    If !DirectEffort(id,request)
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

Function AttemptRepair(Int id, Int request = 0)
    If !ValidEscape(id) || (!request && controller.SecondsAvailable(AutoCost(False,True)) < 1)
        Return
    EndIf
    String status = JamStatus()
    If StorageUtil.GetIntValue(wearer,status) != 1
        Return
    EndIf
    Int result
    If request
        Float percent = equipment.RepairJammedLockChance * equipment.CalculateDifficultyModifier(True)
        If !ValidEscape(id) || !BSSPickNative.BeginEscape(id,request,rendered,percent)
            Return
        EndIf
        result = controller.RunActiveEscape(id,ACTION_REPAIR)
    Else
        Float chance = equipment.RepairJammedLockChance / 100.0 * equipment.CalculateDifficultyModifier(True)
        result = controller.RunStruggle(id,chance,ACTION_REPAIR)
    EndIf
    If !ValidEscape(id) || StorageUtil.GetIntValue(wearer,status) != 1
        Return
    EndIf
    Message prompt
    If result == EFFORT_SUCCEEDED
        StorageUtil.UnsetIntValue(wearer,status)
        If request
            BSSPickNative.ForgetEscape(item)
            ForgetSelection()
        EndIf
        prompt = equipment.zad_DD_RepairLockSuccessMSG
        If !prompt
            prompt = equipment.libs.zad_DD_RepairLockSuccessMSG
        EndIf
    ElseIf result == EFFORT_UNSUCCESSFUL && !request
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

Function AttemptPick(Int id, Int request = 0)
    ; Active passed eligibility in TryEscape. Auto arrives on a delayed update.
    If request
        If !OwnsAttempt(id) || !equipment
            Return
        EndIf
    ElseIf !ReadyForEffort(id,True)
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
    If request
        ; The lock count and DD difficulty calls can yield. Recheck the whole
        ; selection here and retain the separate post-HUD handoff check.
        If !ReadyForEffort(id,True) || !BSSPickNative.BeginEscape(id,request,rendered,equipment.LockAccessDifficulty)
            Return
        EndIf
        If controller.RunActiveEscape(id,ACTION_PICK) != EFFORT_SUCCEEDED || !ValidEscape(id)
            Return
        EndIf
    ElseIf !ValidEscape(id)
        Return
    EndIf
    Int outcome = controller.RunLockpick(id,chance,opened,total)
    Debug.Trace("[Devious Mechanics] Pick " + id + " result=" + outcome)
    If ticket != id
        Return
    EndIf
    If outcome == EFFORT_UNSUCCESSFUL && !request
        Debug.Notification("$BSS_PickExpired")
    ElseIf outcome == EFFORT_SUCCEEDED && ValidEscape(id) && equipment.libs.IsLockJammed(wearer,equipment.zad_DeviousDevice) != 1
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
        BSSPickNative.ForgetEscape(original)
        ForgetSelection()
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
    serviceMode = SERVICE_ESCAPE
    picking = False
    cutting = False
    running = False
    ticket = 0
    releasing = False
EndFunction
