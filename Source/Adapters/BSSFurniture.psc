Scriptname BSSFurniture extends zadcFurnitureScript

; Per-reference state. The parent owns placement, occupation and the DD minigame.
Int openedLocks
Bool playerMenu
Bool checkingKey
Bool releasingActor

Bool Function OccupiedByPlayer()
    Return !releasingActor && !ScriptedDevice && libs && clib && user && user == libs.PlayerRef && clib.GetDevice(user) == Self
EndFunction

Function DeviceMenuUnlock()
    If !OccupiedByPlayer()
        Parent.DeviceMenuUnlock()
        Return
    EndIf
    BSSCoreController host = BSSCoreController.GetController()
    If host && host.IsBusy()
        Return
    EndIf
    playerMenu = True
    Parent.DeviceMenuUnlock()
    playerMenu = False
EndFunction

; DD checks its private manipulated-lock state before asking about the shield.
; Defer the ordinary branch to UnlockAttempt, without reading that private flag.
Bool Function CheckLockShield()
    If checkingKey
        checkingKey = False
        Return False
    EndIf
    Return Parent.CheckLockShield()
EndFunction

Bool Function UnlockAttempt()
    If !playerMenu || !OccupiedByPlayer() || !DeviceKey || !libs.zad_NonUniqueKey || !DeviceKey.HasKeyword(libs.zad_NonUniqueKey)
        Return Parent.UnlockAttempt()
    EndIf
    BSSCoreController host = BSSCoreController.GetController()
    If !host || host.PlayerRef != user || !host.PauseRecovery
        Return Parent.UnlockAttempt()
    EndIf
    If host.IsBusy()
        Return False
    EndIf
    checkingKey = True
    Bool direct = Parent.UnlockAttempt()
    Bool ordinary = !checkingKey
    checkingKey = False
    If direct || !ordinary || !OccupiedByPlayer()
        Return direct
    EndIf
    If !Parent.CheckLockShield()
        Return False
    EndIf
    Key matched = DeviceKey
    If !matched || !matched.HasKeyword(libs.zad_NonUniqueKey)
        Return False
    EndIf
    If user.GetItemCount(matched) < 1
        If zadc_OnNoKeyMSG
            zadc_OnNoKeyMSG.Show()
        Else
            Debug.Notification("$BSS_NoKey")
        EndIf
        Return False
    EndIf
    If LockAccessDifficulty >= 100.0
        Debug.Notification("$BSS_Unreachable")
        Return False
    EndIf
    If !OccupiedByPlayer()
        Return False
    EndIf
    Int id = host.Begin(Self)
    If !id
        Return False
    EndIf
    Bool freed = False
    If host.RunKey(id) && host.IsValid(id) && DeviceKey == matched && user.GetItemCount(matched) > 0 && OccupiedByPlayer()
        user.RemoveItem(matched,1,False)
        freed = CreditLock(host,id,False)
    EndIf
    BSSPickNative.Note("Furniture key " + id + " released=" + freed)
    host.Finish(id)
    Return freed
EndFunction

Function EscapeAttemptLockPick()
    If !playerMenu || !OccupiedByPlayer() || !AllowLockPick || LockPickEscapeChance <= 0.0 || AllowedLockPicks.Length > 0
        Parent.EscapeAttemptLockPick()
        Return
    EndIf
    BSSCoreController host = BSSCoreController.GetController()
    If !host || host.PlayerRef != user || !host.PracticeLock || !host.PauseRecovery || !libs.Lockpick
        Parent.EscapeAttemptLockPick()
        Return
    EndIf
    If host.IsBusy()
        Return
    EndIf
    If user.GetItemCount(libs.Lockpick) < 1
        Debug.Notification("$BSS_NoPick")
        Return
    ElseIf user.WornHasKeyword(libs.zad_DeviousHeavyBondage)
        Debug.Notification("$BSS_BoundHands")
        Return
    ElseIf LockAccessDifficulty >= 100.0
        Debug.Notification("$BSS_Unreachable")
        Return
    ElseIf BSSPickNative.Budget(host.Stamina()) < 1
        Debug.Notification("$BSS_RecoverFirst")
        Return
    EndIf
    Float chance = LockPickEscapeChance * CalculateDifficultyModifier(True)
    If !OccupiedByPlayer()
        Return
    EndIf
    Int id = host.Begin(Self)
    If !id
        Return
    EndIf
    Int EFFORT_SUCCEEDED = 1
    Int EFFORT_UNSUCCESSFUL = 0
    Int result = host.RunLockpick(id,chance,openedLocks,TotalLocks())
    BSSPickNative.Note("Furniture pick " + id + " result=" + result)
    If result == EFFORT_SUCCEEDED
        CreditLock(host,id,True)
    ElseIf result == EFFORT_UNSUCCESSFUL
        Debug.Notification("$BSS_PickExpired")
    EndIf
    host.Finish(id)
EndFunction

Int Function TotalLocks()
    If NumberOfKeysNeeded > 0
        Return NumberOfKeysNeeded
    EndIf
    Return 1
EndFunction

Bool Function CreditLock(BSSCoreController host, Int id, Bool picked)
    If !host.IsValid(id) || !OccupiedByPlayer()
        Return False
    EndIf
    Int total = TotalLocks()
    If openedLocks + 1 < total
        openedLocks += 1
        host.ShowProgressAfterMenu(openedLocks,total)
        Return False
    EndIf
    Actor occupant = user
    zadLibs api = libs
    UnlockActor()
    If user == occupant
        Return False
    EndIf
    If picked
        api.zadDeviceEscapeSuccessCount.SetValue(api.zadDeviceEscapeSuccessCount.GetValue() + 1)
    EndIf
    Return True
EndFunction

; Prevent the periodic ambient pose from replacing this action's package.
; Neither the Struggle menu choice nor the minigame is overridden.
Function StruggleScene(Actor akActor)
    If playerMenu && akActor == user && OccupiedByPlayer()
        BSSCoreController host = BSSCoreController.GetController()
        If host && host.IsBusy()
            Return
        EndIf
    EndIf
    Parent.StruggleScene(akActor)
EndFunction

Function UnlockActor()
    If releasingActor
        Return
    EndIf
    releasingActor = True
    openedLocks = 0
    If user && libs && user == libs.PlayerRef
        BSSCoreController host = BSSCoreController.GetController()
        If host
            host.Invalidate(Self)
        EndIf
    EndIf
    Parent.UnlockActor()
    releasingActor = False
EndFunction

; The menu bridge passes the actual DD reference. No script is attached to it.
Bool Function PlayerIn(zadcFurnitureScript device) Global
    If !device || device.ScriptedDevice || !device.libs || !device.clib
        Return False
    EndIf
    BSSFurniture bound = device as BSSFurniture
    If bound
        Return bound.OccupiedByPlayer()
    EndIf
    Actor p = Game.GetPlayer()
    Return p && device.user == p && device.libs.PlayerRef == p && device.clib.GetDevice(p) == device
EndFunction

Function AcceptFurnitureAction(zadcFurnitureScript device, Int request) Global
    If !device || (device as BSSFurniture) || request <= 0
        Return
    EndIf
    Int MENU_FURNITURE_PICK = 7
    Int MENU_FURNITURE_KEY = 8
    Int op = BSSPickNative.ClaimFurnitureAction(request,device)
    If (op != MENU_FURNITURE_PICK && op != MENU_FURNITURE_KEY) || !PlayerIn(device)
        Return
    EndIf
    BSSCoreController host = BSSCoreController.GetController()
    Actor p = device.user
    If !host || host.PlayerRef != p || !host.PauseRecovery || host.IsBusy()
        Return
    EndIf
    Bool picking = op == MENU_FURNITURE_PICK
    Key matched = device.DeviceKey
    If picking
        If !host.PracticeLock || !device.AllowLockPick || device.LockPickEscapeChance <= 0.0 || device.AllowedLockPicks.Length > 0
            Return
        EndIf
        If p.GetItemCount(device.libs.Lockpick) < 1
            Debug.Notification("$BSS_NoPick")
            Return
        ElseIf p.WornHasKeyword(device.libs.zad_DeviousHeavyBondage)
            Debug.Notification("$BSS_BoundHands")
            Return
        ElseIf BSSPickNative.Budget(host.Stamina()) < 1
            Debug.Notification("$BSS_RecoverFirst")
            Return
        EndIf
    Else
        If !matched || !matched.HasKeyword(device.libs.zad_NonUniqueKey) || !device.CheckLockShield()
            Return
        EndIf
        If p.GetItemCount(matched) < 1
            If device.zadc_OnNoKeyMSG
                device.zadc_OnNoKeyMSG.Show()
            Else
                Debug.Notification("$BSS_NoKey")
            EndIf
            Return
        EndIf
    EndIf
    If device.LockAccessDifficulty >= 100.0
        Debug.Notification("$BSS_Unreachable")
        Return
    EndIf
    If !PlayerIn(device)
        Return
    EndIf
    Int total = device.NumberOfKeysNeeded
    Int opened = 0
    If total < 1
        total = 1
    ElseIf total > 1
        If !device.SendDeviceModEvents
            Return
        EndIf
        opened = StorageUtil.GetIntValue(device,"BSS.WearableLocks")
        If opened < 0 || opened >= total
            opened = 0
        EndIf
    EndIf
    Int id = host.Begin(device)
    If !id
        Return
    EndIf
    Int EFFORT_INTERRUPTED = -1
    Int EFFORT_UNSUCCESSFUL = 0
    Int EFFORT_SUCCEEDED = 1
    Int result = EFFORT_INTERRUPTED
    If picking
        Float chance = device.LockPickEscapeChance * device.CalculateDifficultyModifier(True)
        result = host.RunLockpick(id,chance,opened,total)
        If result == EFFORT_UNSUCCESSFUL
            Debug.Notification("$BSS_PickExpired")
        EndIf
    ElseIf host.RunKey(id) && host.IsValid(id) && PlayerIn(device) && device.DeviceKey == matched && p.GetItemCount(matched) > 0
        p.RemoveItem(matched,1,False)
        result = EFFORT_SUCCEEDED
    EndIf
    If result == EFFORT_SUCCEEDED && host.IsValid(id) && PlayerIn(device)
        If opened + 1 < total
            StorageUtil.SetIntValue(device,"BSS.WearableLocks",opened + 1)
            host.ShowProgressAfterMenu(opened + 1,total)
        Else
            zadLibs api = device.libs
            device.UnlockActor()
            If device.user != p
                If total > 1
                    StorageUtil.UnsetIntValue(device,"BSS.WearableLocks")
                EndIf
                If picking
                    api.zadDeviceEscapeSuccessCount.SetValue(api.zadDeviceEscapeSuccessCount.GetValue() + 1)
                EndIf
            EndIf
        EndIf
    EndIf
    BSSPickNative.Note("Furniture menu " + request + " op=" + op + " action=" + id + " result=" + result)
    host.Finish(id)
EndFunction
