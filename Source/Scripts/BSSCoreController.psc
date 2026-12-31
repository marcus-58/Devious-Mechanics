Scriptname BSSCoreController extends Quest

Actor Property PlayerRef Auto
Spell Property PauseRecovery Auto
zadLibs libs
Bool ownedPose
Bool firstPerson
Bool keywordsSynced
Bool useOSL
Bool useSLO
Bool warnedArousal
Bool checkedBinding
Bool resistPaused
Bool updatingResist
Bool handingOffResist
Int resistRevision
Float resistPoseAt = -1.0
Container Property PracticeLock Auto
Message Property LockProgress Auto

Float Property StaminaCost
    Float Function Get()
        Return BSSNative.GetSetting("StruggleStaminaCost")
    EndFunction
EndProperty

ObjectReference target
zadEquipScript wornDevice
zadcFurnitureScript furnitureDevice
Int actionID
Bool cleaningUp

zadLibs animationLibs
String effortMotion
Int settleID
Bool restoreMovement
Bool[] cameraState
Package furniturePose
Package furnitureIdle

BSSPickReference pickRef

BSSCoreController Function GetController() Global
    Return Game.GetFormFromFile(0x800,"DeviousMechanics.esp") as BSSCoreController
EndFunction

Function ShowProgress(Int opened, Int total) Global
    BSSCoreController controller = GetController()
    If controller
        controller.ShowProgressAfterMenu(opened, total)
    EndIf
EndFunction

Function ShowProgressAfterMenu(Int opened, Int total)
    Int id = actionID
    ; The HUD can still be hidden when the native lockpicking close event fires.
    Utility.Wait(0.1)
    If IsValid(id) && LockProgress
        LockProgress.Show(opened, total)
    EndIf
EndFunction

Function RegisterController()
    UnregisterForUpdate()
    checkedBinding = False
    keywordsSynced = False
    warnedArousal = False
    useOSL = Game.GetModByName("OSLAroused.esp") != 255 && SKSE.GetPluginVersion("OSLAroused") != -1
    useSLO = SKSE.GetPluginVersion("SexlabArousedNG") != -1
    libs = Quest.GetQuest("zadQuest") as zadLibs
    RegisterForModEvent("DDC_DeviceEvent","OnFurnitureChange")
    RegisterForModEvent("BSS_Internal","OnNative")
    RegisterForModEvent("HookAnimationStart","OnSceneStarted")
    RegisterForModEvent("DDI_AnimationStarted","OnDDMotion")
    RegisterForModEvent("HookOrgasmStart","OnSL")
    RegisterForModEvent("SexLabOrgasmSeparate","OnSeparate")
    RegisterForModEvent("DeviceActorOrgasmEx","OnDevice")
    Sync()
    RegisterForSingleUpdate(1.0)
EndFunction

Event OnFurnitureChange(Form who, Form source, Bool locked)
    If who != PlayerRef || !source || (source as BSSFurniture)
        Return
    EndIf
    zadcFurnitureScript d = source as zadcFurnitureScript
    If d && d.NumberOfKeysNeeded > 1
        StorageUtil.UnsetIntValue(d,"BSS.WearableLocks")
    EndIf
EndEvent

Function Sync()
    If !libs
        libs = Quest.GetQuest("zadQuest") as zadLibs
    EndIf
    ; Keep the player cache available even when the meter or DD context is unavailable.
    SyncArousal()
    Actor other = BSSNative.TrackedPartner()
    If other
        BSSNative.CachePartnerArousal(other, ReadArousalFor(other))
    EndIf
    BSSDeviceLibrary bridge = libs as BSSDeviceLibrary
    If bridge
        bridge.MaintainOwnedPulses()
    EndIf
    If libs && PlayerRef && PlayerRef == Game.GetPlayer() && libs.PlayerRef == PlayerRef
        If !checkedBinding
            checkedBinding = BSSMeterEvents.PlayerBinding(libs, libs.GetAlias(5) as ReferenceAlias) != 0
        EndIf
        If !libs.zadInflatablePlugStateVaginal || !libs.zadInflatablePlugStateAnal
            Return
        EndIf
        BSSNative.SetInflationLevels(libs.zadInflatablePlugStateVaginal.GetValue() as Int, libs.zadInflatablePlugStateAnal.GetValue() as Int)
        ; RegisterController invalidates the complete context on init and load.
        If !keywordsSynced
            If !libs.SexLab || !libs.SexLab.AnimatingFaction || !libs.ShockEffect || !libs.zad_EffectEdgeOnly || !libs.zad_EffectEdgeRandom || !libs.zad_EffectShockOnFullArousal || !libs.zad_EffectElectroStim
                Return
            EndIf
            If !libs.zad_DeviousPlugVaginal || !libs.zad_DeviousPlugAnal || !libs.zad_DeviousPiercingsNipple || !libs.zad_DeviousPiercingsVaginal
                Return
            EndIf
            Int[] ids = new Int[20]
            ids[0] = libs.zad_DeviousPlugVaginal.GetFormID()
            ids[1] = libs.zad_DeviousPlugAnal.GetFormID()
            ids[2] = libs.zad_DeviousPiercingsNipple.GetFormID()
            ids[3] = libs.zad_DeviousPiercingsVaginal.GetFormID()
            ids[4] = libs.zad_DeviousClamps.GetFormID()
            ids[5] = libs.zad_DeviousGag.GetFormID()
            ids[6] = libs.zad_DeviousGagLarge.GetFormID()
            ids[7] = libs.zad_DeviousGagPanel.GetFormID()
            ids[8] = libs.zad_DeviousBlindfold.GetFormID()
            ids[9] = libs.zad_DeviousHood.GetFormID()
            ids[10] = libs.zad_kw_InflatablePlugVaginal.GetFormID()
            ids[11] = libs.zad_kw_InflatablePlugAnal.GetFormID()
            ids[12] = libs.zad_EffectVibratingVeryStrong.GetFormID()
            ids[13] = libs.zad_EffectVibratingStrong.GetFormID()
            ids[14] = libs.zad_EffectVibrating.GetFormID()
            ids[15] = libs.zad_EffectVibratingWeak.GetFormID()
            ids[16] = libs.zad_EffectVibratingVeryWeak.GetFormID()
            ids[17] = libs.zad_EffectVibratingRandom.GetFormID()
            ids[18] = libs.zad_EffectVibrateOnSpellCast.GetFormID()
            ids[19] = libs.zad_EffectChaosPlug.GetFormID()
            If ids.Find(0) != -1
                Return
            EndIf
            BSSNative.SetDeviceKeywords(ids)
            BSSNative.SetContext(libs.SexLab.AnimatingFaction.GetFormID(),libs.zad_EffectEdgeOnly.GetFormID(),libs.zad_EffectEdgeRandom.GetFormID())
            BSSNative.SetShockContext(libs.ShockEffect.GetFormID(), libs.zad_EffectShockOnFullArousal.GetFormID(), libs.zad_EffectElectroStim.GetFormID())
            BSSMeterEvents.Ready()
            keywordsSynced = True
        EndIf
    EndIf
EndFunction

; The OSL-only type is isolated from the always-loaded controller.
; Redux GetActorArousal recalculates exposure-related state and fires callbacks.
; Read its last published faction value instead of forcing a scan every second.
Float Function ReadArousalFor(Actor who)
    Float sample = -1.0
    If who
        If useOSL
            sample = BSSOSLBridge.ReadArousal(who)
        ElseIf libs && libs.Aroused
            If useSLO
                sample = libs.Aroused.GetActorArousal(who) as Float
            Else
                Faction rankSource = libs.Aroused.slaArousal
                If rankSource
                    sample = who.GetFactionRank(rankSource) as Float
                EndIf
            EndIf
        EndIf
    EndIf
    Return sample
EndFunction

Function SyncArousal()
    Float sample = ReadArousalFor(PlayerRef)
    If !(sample >= 0.0 && sample <= 100.0)
        sample = 50.0
        If !warnedArousal
            warnedArousal = True
            Debug.Trace("[Devious Mechanics] No valid arousal sample. Using 50 until the next valid reading.", 1)
        EndIf
    EndIf
    BSSNative.SetCachedArousal(sample)
EndFunction

Event OnUpdate()
    If settleID && !target && !cleaningUp
        RetryStruggle()
    EndIf
    Sync()
    RegisterForSingleUpdate(1.0)
EndEvent

Event OnDDMotion(String motion, Form who)
    If who == PlayerRef && motion != effortMotion
        effortMotion = ""
    EndIf
EndEvent

Event OnSceneStarted(Int tid, Bool hasPlayer)
    If hasPlayer
        effortMotion = ""
        BSSNative.SceneStarted(tid)
    EndIf
EndEvent

Event OnSL(Int tid, Bool hasPlayer)
    If hasPlayer && PlayerRef
        BSSMeterEvents.SceneOrgasm(tid, False)
    EndIf
EndEvent

Event OnSeparate(Form who, Int tid)
    If who && who == PlayerRef
        BSSMeterEvents.SceneOrgasm(tid, True)
    EndIf
EndEvent

Event OnDevice(Form source, Form who, Int arousal)
    If who && who == PlayerRef
        BSSMeterEvents.DeviceOrgasm(source && source == libs && arousal == -1)
    EndIf
EndEvent

Function StartResist()
    resistPaused = True
    PlayerRef.AddSpell(PauseRecovery, False)
    If !libs.config.clibs.GetDevice(PlayerRef) && !libs.IsAnimating(PlayerRef)
        String resistIdle = libs.AnimSwitchKeyword(PlayerRef, "Horny")
        ; DD lookups can span a very short tap. Never start a late pose.
        If resistIdle != "" && !target && BSSNative.IsResisting()
            firstPerson = Game.GetCameraState() == 0
            If firstPerson
                Game.ForceThirdPerson()
            EndIf
            ownedPose = True
            libs.DisableControls()
            libs.SetAnimating(PlayerRef, True)
            If !target && BSSNative.IsResisting()
                Debug.SendAnimationEvent(PlayerRef, resistIdle)
                resistPoseAt = Utility.GetCurrentRealTime()
            EndIf
        EndIf
    EndIf
    If BSSNative.IsResisting()
        libs.Moan(PlayerRef)
    EndIf
EndFunction

Function StopResist(Bool transition)
    If resistPaused
        resistPaused = False
        If !target
            PlayerRef.RemoveSpell(PauseRecovery)
        EndIf
    EndIf
    If ownedPose
        ownedPose = False
        If !transition && resistPoseAt >= 0.0 && !animationLibs
            Debug.SendAnimationEvent(PlayerRef, "IdleForceDefaultState")
        EndIf
        resistPoseAt = -1.0
        If !animationLibs
            libs.SetAnimating(PlayerRef, False)
            libs.UpdateControls()
        EndIf
    EndIf
    If firstPerson && !transition
        If Game.GetCameraState() != 3
            Game.ForceFirstPerson()
        EndIf
        firstPerson = False
    EndIf
EndFunction

Function SetResistPresentation(Bool transition = False)
    ; A start can yield inside AddSpell, camera changes or DD. Queue the
    ; release behind that short setup, never behind a timed animation.
    While updatingResist
        Utility.WaitMenuMode(0.01)
    EndWhile
    updatingResist = True
    Float retryAfter = 0.0
    If transition
        handingOffResist = True
        resistRevision += 1
        StopResist(True)
    ElseIf !handingOffResist
        If BSSNative.IsResisting() && !target
            If !resistPaused
                resistRevision += 1
                StartResist()
            EndIf
        ElseIf resistPaused || ownedPose || firstPerson
            If ownedPose && resistPoseAt >= 0.0 && !animationLibs
                ; Time the single fallback from idle entry, not key release.
                retryAfter = 0.55 - (Utility.GetCurrentRealTime() - resistPoseAt)
            EndIf
            StopResist(False)
        EndIf
    EndIf
    Int revision = resistRevision
    Int lastAction = actionID
    updatingResist = False

    ; Like a fast struggle win, the graph can still be entering the idle at
    ; release. Controls and stamina recovery have already been restored.
    If retryAfter > 0.0 && retryAfter <= 0.55
        Utility.Wait(retryAfter)
        If revision == resistRevision && !target && !ownedPose && !handingOffResist && !BSSNative.IsResisting()
            If PlayerRef.Is3DLoaded() && !PlayerRef.IsDead() && !PlayerRef.GetCurrentScene() && !libs.IsAnimating(PlayerRef) && !libs.PlayerIsInCancellableAnimation && !libs.config.clibs.GetDevice(PlayerRef)
                If revision == resistRevision && lastAction == actionID && !target && !updatingResist && !BSSNative.IsResisting()
                    Debug.SendAnimationEvent(PlayerRef, "IdleForceDefaultState")
                    BSSPickNative.Note("Resist short release " + revision + " movement=" + Game.IsMovementControlsEnabled())
                EndIf
            EndIf
        EndIf
    EndIf
EndFunction

Event OnNative(String eventName, String kind, Float value, Form sender)
    If !libs
        libs = Quest.GetQuest("zadQuest") as zadLibs
        If !libs
            Return
        EndIf
    EndIf
    If kind == "start" || kind == "stop"
        SetResistPresentation()
    ElseIf kind == "sound" && BSSNative.IsResisting()
        libs.Moan(PlayerRef)
    ElseIf kind == "shock"
        libs.ShockActor(PlayerRef)
    ElseIf kind == "edge"
        libs.Moan(PlayerRef)
        libs.SendEdgeEvent(PlayerRef)
    ElseIf kind == "finish"
        If target
            Finish(actionID)
        EndIf
        SetResistPresentation(value == 0)
        If value == 0
            BSSMeterEvents.ExpectDeviceEcho()
            libs.ActorOrgasm(PlayerRef)
            StopResist(False)
            handingOffResist = False
            BSSNative.EndPerformance()
        Else
            libs.Moan(PlayerRef)
            If value == 1
                Debug.Notification("$BSS_OrgasmFatigue")
            EndIf
        EndIf
    EndIf
EndEvent

Function ResetAfterLoad()
    resistRevision += 1
    updatingResist = False
    handingOffResist = False
    cleaningUp = False
    resistPaused = False
    StopResist(False)
    If target
        Finish(actionID)
    Else
        PlayerRef.RemoveSpell(PauseRecovery)
        RetryStruggle()
    EndIf
    RegisterController()
EndFunction

Bool Function IsBusy()
    Return target != None || cleaningUp
EndFunction

Bool Function IsRecovering()
    If BSSNative.IsRecoveryGateActive()
        Debug.Notification("$BSS_RecoverFirst")
        Return True
    EndIf
    Return False
EndFunction

Float Function Stamina()
    Return PlayerRef.GetActorValue("Stamina")
EndFunction

Int Function SecondsAvailable(Float rate, Float multiplier = 1.0)
    Return Math.Floor(Stamina() / rate * multiplier)
EndFunction

Int Function Begin(ObjectReference device)
    If IsBusy() || !device || !PlayerRef || !PauseRecovery
        Return 0
    EndIf
    If settleID
        RetryStruggle()
        If settleID || IsBusy()
            Return 0
        EndIf
    EndIf
    target = device
    actionID -= 1
    If actionID >= 0
        actionID = -1
    EndIf
    If !BSSNative.Reserve(actionID)
        target = None
        Return 0
    EndIf
    wornDevice = device as zadEquipScript
    furnitureDevice = device as zadcFurnitureScript
    Return actionID
EndFunction

Bool Function Owns(Int id)
    Return id != 0 && id == actionID && target != None && !cleaningUp
EndFunction

Bool Function IsValid(Int id)
    If !Owns(id) || PlayerRef.IsDead()
        Return False
    EndIf
    If wornDevice
        Return PlayerRef.IsEquipped(wornDevice.deviceRendered)
    EndIf
    Return furnitureDevice && furnitureDevice.user == PlayerRef && furnitureDevice.clib.GetDevice(PlayerRef) == furnitureDevice
EndFunction

Function Invalidate(ObjectReference device)
    If target == device && !cleaningUp
        Finish(actionID)
    EndIf
EndFunction


String Function StruggleIdle(zadEquipScript device)
    If device.libs.IsAnimating(PlayerRef) || !PlayerRef.Is3DLoaded() || PlayerRef.IsWeaponDrawn() || PlayerRef.IsSwimming()
        Return ""
    EndIf
    String[] idles = device.SelectStruggleArray(PlayerRef)
    If idles.Length < 1
        Return ""
    EndIf
    Return idles[Utility.RandomInt(0,idles.Length - 1)]
EndFunction

Function StartAnimation(Int id)
    If !IsValid(id)
        Return
    EndIf
    If furnitureDevice
        zadcNGEscapeMinigame gameQuest = furnitureDevice.zadcNGEscapeMinigameQuest
        If gameQuest && gameQuest.IsRunning() && !gameQuest.IsSuspended()
            gameQuest.SuspendMinigame()
        EndIf
    EndIf
    PlayerRef.AddSpell(PauseRecovery, False)
    ; Wearables close only their original inventory when QueueEscape accepts the action.
    If furnitureDevice && UI.IsMenuOpen("InventoryMenu")
        BSSNative.CloseMenu("InventoryMenu")
    EndIf
    If furnitureDevice
        If furnitureDevice.StrugglePose.Length > 0
            furniturePose = furnitureDevice.PickRandomStruggle()
            If furniturePose
                ; Remember only the passive pose of this contraption.
                Package previous = PlayerRef.GetCurrentPackage()
                If previous && furnitureDevice.BoundPose.Find(previous) >= 0
                    furnitureIdle = previous
                EndIf
                ActorUtil.AddPackageOverride(PlayerRef,furniturePose,100)
                PlayerRef.EvaluatePackage()
            EndIf
        EndIf
    Else
        String idleEvent = StruggleIdle(wornDevice)
        If idleEvent != ""
            animationLibs = wornDevice.Libs
            cameraState = new Bool[2]
            Int previousCamera = Game.GetCameraState()
            cameraState[0] = previousCamera == 0
            If cameraState[0]
                Game.ForceThirdPerson()
            EndIf
            animationLibs.DisableControls()
            animationLibs.SetAnimating(PlayerRef, True)
            effortMotion = idleEvent
            animationLibs.SendDDAnimationEvent(idleEvent, PlayerRef)
            Debug.SendAnimationEvent(PlayerRef, idleEvent)
        EndIf
    EndIf
    PlayEffortSound()
EndFunction

Function PlayEffortSound()
    If animationLibs
        animationLibs.Pant(PlayerRef)
    ElseIf furniturePose
        furnitureDevice.Libs.Pant(PlayerRef)
    EndIf
EndFunction


Function RestoreFurnitureIdle(Int id)
    zadcFurnitureScript device = furnitureDevice
    If !device || id != actionID || !BSSFurniture.PlayerIn(device) || PlayerRef.IsDead() || device.clib.IsAnimating(PlayerRef)
        Return
    EndIf
    Package restPose = furnitureIdle
    If !restPose && device.BoundPose.Length > 0
        ; DD also records its choice for the eventual UnlockActor cleanup.
        restPose = device.PickRandomPose()
    EndIf
    If id != actionID || device != furnitureDevice || !BSSFurniture.PlayerIn(device)
        Return
    EndIf
    If restPose
        furnitureIdle = restPose
        ActorUtil.AddPackageOverride(PlayerRef,restPose,99)
    EndIf
    PlayerRef.EvaluatePackage()
    BSSPickNative.Note("Furniture idle " + id + " pose=" + restPose)
EndFunction

Function StopAnimation()
    If furniturePose
        Int id = actionID
        Package effortPose = furniturePose
        furniturePose = None
        ActorUtil.RemovePackageOverride(PlayerRef,effortPose)
        RestoreFurnitureIdle(id)
    ElseIf animationLibs
        zadLibs owner = animationLibs
        Bool[] saved = cameraState
        Int pending = settleID
        Int disposition = 1
        If pending
            disposition = StruggleState(owner)
            ; Finish may run during the wait or a DD query. Only one caller can hand back this pose.
            If disposition < 0 || actionID != pending || settleID != pending || owner != animationLibs
                Return
            EndIf
            If !effortMotion
                disposition = 0
            EndIf
        EndIf
        animationLibs = None
        cameraState = None
        settleID = 0
        If disposition == 1
            owner.EndThirdPersonAnimation(PlayerRef, saved, True)
            If pending && restoreMovement && !Game.IsMovementControlsEnabled() && StruggleState(owner,True) == 1 && effortMotion && actionID == pending && !animationLibs
                owner.UpdateControls()
            EndIf
        EndIf
    EndIf
EndFunction

; 0 = handed off, -1 = temporarily unsafe, 1 = ours. Finish also calls this while cleaningUp.
Int Function StruggleState(zadLibs pose, Bool released = False)
    If !effortMotion || PlayerRef.IsDead()
        Return 0
    EndIf
    If !PlayerRef.Is3DLoaded() || PlayerRef.IsDisabled()
        Return -1
    EndIf
    If PlayerRef.IsOnMount() || PlayerRef.GetSitState() || pose.PlayerIsInCancellableAnimation || pose.config.clibs.GetDevice(PlayerRef) || PlayerRef.IsInFaction(pose.SexLab.AnimatingFaction)
        Return 0
    EndIf
    If (released && pose.IsAnimating(PlayerRef)) || (!released && !PlayerRef.IsInFaction(pose.zadAnimatingFaction))
        Return 0
    EndIf
    Scene activeScene = PlayerRef.GetCurrentScene()
    If activeScene && activeScene.IsPlaying()
        Return -1
    EndIf
    Return 1
EndFunction

; A transient scene or unloaded 3D can outlast Finish. Reuse the existing sync tick.
Function RetryStruggle()
    If !target && !cleaningUp && settleID && settleID == actionID
        cleaningUp = True
        StopAnimation()
        cleaningUp = False
    EndIf
EndFunction

Function EndStruggle(Int id, Int outcome, Bool hadMovement)
    zadLibs pose = animationLibs
    If !pose || !Owns(id)
        Return
    EndIf
    restoreMovement = hadMovement
    settleID = id
    If StruggleState(pose) == 1 && effortMotion && Owns(id)
        Debug.SendAnimationEvent(PlayerRef,"IdleForceDefaultState")
    EndIf
    Utility.Wait(0.15)
    If Owns(id)
        StopEffort()
    EndIf
    BSSPickNative.Note("Struggle end " + id + " result=" + outcome + " pending=" + (settleID == id) + " moving=" + Game.IsMovementControlsEnabled() + " animating=" + pose.IsAnimating(PlayerRef))
EndFunction

Int Function AwaitEffort(Int id, Int mode, Float chance)
    Bool hadMovement = mode == 1 && Game.IsMovementControlsEnabled()
    StartAnimation(id)
    If !IsValid(id) || BSSNative.Result(id) != -2
        Return -1
    EndIf
    If mode == 3
        Float access
        If wornDevice
            access = wornDevice.LockAccessDifficulty
        ElseIf furnitureDevice
            access = furnitureDevice.LockAccessDifficulty
        Else
            Return -1
        EndIf
        Float seconds = BSSWearable.SearchSeconds(BSSNative.GetSetting("SearchSeconds"),access)
        If !BSSPickNative.Search(id,seconds)
            Return -1
        EndIf
    Else
        BSSNative.StartEffort(id,mode,chance)
        ; Only a live wearable effort, never a reservation, furniture, key or lockpick.
        If mode == 1 && wornDevice && Owns(id) && BSSNative.Result(id) == -2
            SendModEvent("BSS_WornStruggleStarted",id as String)
        EndIf
    EndIf
    Float nextSound = Utility.GetCurrentRealTime()+4.0
    While IsValid(id)
        Int outcome = BSSNative.Result(id)
        If outcome != -2
            If mode == 1 && (outcome == 0 || outcome == 1) && wornDevice && animationLibs
                EndStruggle(id,outcome,hadMovement)
                If !Owns(id)
                    Return -1
                EndIf
            ElseIf mode == 3 && outcome == 1
                StopAnimation()
            Else
                StopEffort()
            EndIf
            Return outcome
        EndIf
        If Utility.GetCurrentRealTime() >= nextSound
            PlayEffortSound()
            nextSound = Utility.GetCurrentRealTime()+4.0
        EndIf
        Utility.Wait(0.05)
    EndWhile
    Return -1
EndFunction

Int Function RunStruggle(Int id, Float chance)
    Return AwaitEffort(id,1,chance)
EndFunction

Bool Function RunKey(Int id)
    Return AwaitEffort(id,2,0.0) == 1
EndFunction

Function StopEffort()
    Int id = actionID
    PlayerRef.RemoveSpell(PauseRecovery)
    If id == actionID
        StopAnimation()
    EndIf
EndFunction

Bool Function CanStillPick()
    If wornDevice
        Return BSSWearable.EscapeBlock(PlayerRef,wornDevice,wornDevice.deviceInventory,wornDevice.deviceRendered,True) == ""
    EndIf
    Return furnitureDevice && furnitureDevice.AllowLockPick && furnitureDevice.LockPickEscapeChance > 0.0 && furnitureDevice.LockAccessDifficulty < 100.0 && furnitureDevice.AllowedLockPicks.Length == 0 && PlayerRef.GetItemCount(furnitureDevice.libs.Lockpick) > 0 && !PlayerRef.WornHasKeyword(furnitureDevice.libs.zad_DeviousHeavyBondage)
EndFunction

Bool Function OwnsPick(BSSPickReference box, Int id)
    Return box && pickRef == box && IsValid(id)
EndFunction

; The caller owns progress, DD removal and Finish. Only this stack polls the lock.
Int Function RunLockpick(Int id, Float effectiveChance, Int opened, Int total)
    If AwaitEffort(id,3,0.0) != 1 || !IsValid(id) || !CanStillPick()
        Return -1
    EndIf
    Int limit = BSSPickNative.Budget(Stamina())
    If limit < 1 || UI.IsMenuOpen("Lockpicking Menu")
        Return -1
    EndIf
    ObjectReference anchor = Game.GetFormFromFile(0x00000808, "DeviousMechanics.esp") as ObjectReference
    Cell lockCell = Game.GetFormFromFile(0x00000807, "DeviousMechanics.esp") as Cell
    If !anchor || !lockCell || !PracticeLock || anchor.GetParentCell() != lockCell || !IsValid(id)
        Return -1
    EndIf
    BSSPickReference box = anchor.PlaceAtMe(PracticeLock,1,False,True) as BSSPickReference
    If !box
        Return -1
    EndIf
    If !IsValid(id)
        box.Retire(False)
        Return -1
    EndIf
    pickRef = box
    If !box.OpenFor(Self,id,PlayerRef,BSSWearable.LockLevel(effectiveChance),limit)
        Return -1
    EndIf
    Int result = TrackPick(box,id,opened,total)
    If !OwnsPick(box,id)
        Return -1
    EndIf
    pickRef = None
    box.Retire(True)
    StopEffort()
    ; Search already dropped the effort pose before the lock menu opened.
    ; Reassert the passive package after the game resumes if still restrained.
    If furnitureIdle && (result != 1 || opened + 1 < total)
        Utility.Wait(0.1)
        If IsValid(id)
            RestoreFurnitureIdle(id)
        EndIf
    EndIf
    Return result
EndFunction

Int Function TrackPick(BSSPickReference box, Int id, Int opened, Int total)
    Int refID = box.GetFormID()
    Int ticks = 0
    Int missing = 0
    Bool seen = False
    Int result = -2
    While OwnsPick(box,id) && result == -2
        result = BSSNative.Result(id)
        If !seen
            If BSSPickNative.IsOurMenu(id,refID)
                seen = True
                String field = "_root.LockpickingMenu_mc.BottomBar_mc.InfoRect_mc.LockLevelText.text"
                String label = UI.GetString("Lockpicking Menu",field)
                If label != "" && label != "undefined" && BSSPickNative.IsOurMenu(id,refID)
                    UI.SetString("Lockpicking Menu",field,label + " (" + opened + "/" + total + ")")
                EndIf
            ElseIf ticks >= 60 && result == -2
                Return -1
            EndIf
            ticks += 1
        EndIf
        If seen && result == -2
            ; Do not wait indefinitely or bill another lock if the UI target changes.
            If BSSPickNative.IsOurMenu(id,refID)
                missing = 0
            Else
                missing += 1
                If missing >= 60
                    Return -1
                EndIf
            EndIf
        EndIf
        If result == -2
            Utility.WaitMenuMode(0.05)
        EndIf
    EndWhile
    If result == 1 && (!OwnsPick(box,id) || box.IsLocked())
        Return -1
    EndIf
    Return result
EndFunction

Function Finish(Int id)
    If !Owns(id)
        Return
    EndIf
    cleaningUp = True
    BSSNative.Release(id)
    BSSPickReference lockRef = pickRef
    pickRef = None
    If lockRef
        lockRef.Retire(True)
    EndIf
    StopEffort()
    wornDevice = None
    furnitureIdle = None
    furnitureDevice = None
    target = None
    cleaningUp = False
EndFunction

