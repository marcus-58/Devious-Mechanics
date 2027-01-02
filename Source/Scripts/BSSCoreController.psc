Scriptname BSSCoreController extends Quest

; Native stage results. Success need not mean the device has been removed.
Int Property EFFORT_RUNNING = -2 AutoReadOnly
Int Property EFFORT_INTERRUPTED = -1 AutoReadOnly
Int Property EFFORT_UNSUCCESSFUL = 0 AutoReadOnly
Int Property EFFORT_SUCCEEDED = 1 AutoReadOnly

; Execution modes and user actions are separate contracts. Papyrus optional
; operation parameters below require the literal default for ACTION_STRUGGLE.
Int Property EFFORT_PROBABILITY = 1 AutoReadOnly
Int Property EFFORT_KEY = 2 AutoReadOnly
Int Property EFFORT_SEARCH = 3 AutoReadOnly

Int Property ACTION_STRUGGLE = 1 AutoReadOnly
Int Property ACTION_CUT = 2 AutoReadOnly
Int Property ACTION_PICK = 3 AutoReadOnly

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
        Return BSSNative.GetSetting("AutoStruggleCost")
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
Int activeID
Bool takingPose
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
    If locked && who == PlayerRef && activeID
        Finish(activeID)
    EndIf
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
    If !PlayerRef.HasSpell(PauseRecovery)
        PlayerRef.AddSpell(PauseRecovery, False)
    EndIf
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
    If !target && retryAfter > 0.0 && retryAfter <= 0.55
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
    If kind == "escape" || kind == "forget" || kind == "empty"
        If sender != PlayerRef
            Return
        EndIf
        BSSWearablePick session = GetAlias(0) as BSSWearablePick
        If kind == "escape"
            If session
                session.TryEscape(value as Int)
            EndIf
            BSSPickNative.EndPress(value as Int)
        ElseIf kind == "empty"
            Debug.Notification("$BSS_NoEscapeTarget")
        ElseIf session
            session.ForgetSelection()
        EndIf
        Return
    EndIf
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
    takingPose = False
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

Function StartAnimation(Int id, Bool recoveryHeld = False)
    Bool interactive = activeID == id
    If !IsValid(id)
        Return
    EndIf
    If furnitureDevice
        zadcNGEscapeMinigame gameQuest = furnitureDevice.zadcNGEscapeMinigameQuest
        If gameQuest && gameQuest.IsRunning() && !gameQuest.IsSuspended()
            gameQuest.SuspendMinigame()
        EndIf
    EndIf
    If interactive && (ownedPose || resistPaused || updatingResist)
        SetResistPresentation()
    EndIf
    If interactive && (!Owns(id) || BSSNative.Result(id) != EFFORT_RUNNING)
        Return
    EndIf
    If !recoveryHeld
        PlayerRef.AddSpell(PauseRecovery, False)
    EndIf
    If interactive && !Owns(id)
        Return
    EndIf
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
        zadEquipScript device = wornDevice
        If !device
            Return
        EndIf
        String idleEvent = StruggleIdle(device)
        If idleEvent != ""
            zadLibs pose = device.libs
            Int previousCamera = Game.GetCameraState()
            If interactive
                Bool moving = Game.IsMovementControlsEnabled()
                ; DD's idle lookup may outlive a short press. A missing or busy
                ; pose leaves the visible round playable without taking controls.
                If pose.IsAnimating(PlayerRef) || !IsValid(id) || BSSNative.Result(id) != EFFORT_RUNNING
                    Return
                EndIf
                takingPose = True
                If !Owns(id)
                    takingPose = False
                    Return
                EndIf
                restoreMovement = moving
                settleID = id
            EndIf
            animationLibs = pose
            cameraState = new Bool[2]
            cameraState[0] = previousCamera == 0
            If cameraState[0]
                Game.ForceThirdPerson()
            EndIf
            pose.DisableControls()
            pose.SetAnimating(PlayerRef, True)
            effortMotion = idleEvent
            If interactive
                takingPose = False
                If !Owns(id) || BSSNative.Result(id) != EFFORT_RUNNING || pose != animationLibs
                    Return
                EndIf
            EndIf
            pose.SendDDAnimationEvent(idleEvent, PlayerRef)
            If interactive && (!Owns(id) || BSSNative.Result(id) != EFFORT_RUNNING || pose != animationLibs || effortMotion != idleEvent)
                Return
            EndIf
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

Int Function AwaitEffort(Int id, Int mode, Float chance, Int operation = 1)
    Bool probabilityEffort = mode == EFFORT_PROBABILITY
    Bool searching = mode == EFFORT_SEARCH
    Bool hadMovement = probabilityEffort && Game.IsMovementControlsEnabled()
    ; Auto and furniture pause regeneration through both search and native picking.
    StartAnimation(id)
    If !IsValid(id) || BSSNative.Result(id) != EFFORT_RUNNING
        Return EFFORT_INTERRUPTED
    EndIf
    If searching
        Float access
        If wornDevice
            access = wornDevice.LockAccessDifficulty
        ElseIf furnitureDevice
            access = furnitureDevice.LockAccessDifficulty
        Else
            Return EFFORT_INTERRUPTED
        EndIf
        Float seconds = BSSWearable.SearchSeconds(BSSNative.GetSetting("SearchSeconds"),access)
        If !BSSPickNative.Search(id,seconds)
            Return EFFORT_INTERRUPTED
        EndIf
    Else
        If probabilityEffort && operation != ACTION_STRUGGLE
            BSSPickNative.StartAutoEscape(id,operation,chance)
        Else
            BSSNative.StartEffort(id,mode,chance)
        EndIf
        ; All Auto probability efforts, including repair, signal the wearable event.
        If probabilityEffort && wornDevice && Owns(id) && BSSNative.Result(id) == EFFORT_RUNNING
            SendModEvent("BSS_WornStruggleStarted",id as String)
        EndIf
    EndIf
    Float nextSound = Utility.GetCurrentRealTime()+4.0
    While IsValid(id)
        Int outcome = BSSNative.Result(id)
        If outcome != EFFORT_RUNNING
            If probabilityEffort && (outcome == EFFORT_UNSUCCESSFUL || outcome == EFFORT_SUCCEEDED) && wornDevice && animationLibs
                EndStruggle(id,outcome,hadMovement)
                If !Owns(id)
                    Return EFFORT_INTERRUPTED
                EndIf
            ElseIf searching && outcome == EFFORT_SUCCEEDED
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
    Return EFFORT_INTERRUPTED
EndFunction

; Input and billing live in native code. The alias retains the selected device
; across rounds, while this quest owns DD controls only for this attempt.
Int Function RunActiveEscape(Int id, Int operation)
    If !Owns(id)
        Return EFFORT_INTERRUPTED
    EndIf
    activeID = id
    ; BeginEscape accepted the real attempt. The sweep and native lock
    ; share this pause, even if the first frame precedes the DD pose.
    Bool picking = operation == ACTION_PICK
    If picking
        PlayerRef.AddSpell(PauseRecovery, False)
    EndIf
    While BSSPickNative.AwaitingHud(id)
        Utility.WaitMenuMode(0.01)
    EndWhile
    If !IsValid(id)
        Return EFFORT_INTERRUPTED
    EndIf
    If BSSNative.Result(id) == EFFORT_RUNNING
        If operation == ACTION_STRUGGLE || operation == ACTION_CUT
            SendModEvent("BSS_WornStruggleStarted",id as String)
        EndIf
        StartAnimation(id,picking)
    EndIf
    Float nextSound = Utility.GetCurrentRealTime() + 4.0
    While Owns(id)
        Int outcome = BSSNative.Result(id)
        If outcome != EFFORT_RUNNING
            If Owns(id)
                If picking
                    ; Return only the pose. Failure goes directly to Finish.
                    If outcome == EFFORT_SUCCEEDED
                        StopAnimation()
                    EndIf
                Else
                    StopEffort()
                EndIf
            EndIf
            Return outcome
        EndIf
        If Utility.GetCurrentRealTime() >= nextSound
            PlayEffortSound()
            nextSound = Utility.GetCurrentRealTime() + 4.0
        EndIf
        Utility.WaitMenuMode(0.05)
    EndWhile
    Return EFFORT_INTERRUPTED
EndFunction

Int Function RunStruggle(Int id, Float chance, Int operation = 1)
    Return AwaitEffort(id,EFFORT_PROBABILITY,chance,operation)
EndFunction

Bool Function RunKey(Int id)
    Return AwaitEffort(id,EFFORT_KEY,0.0) == EFFORT_SUCCEEDED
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
    ; Active already found the lock. Keep that ticket and result until SetPick.
    If id == activeID
        If !IsValid(id) || BSSNative.Result(id) != EFFORT_SUCCEEDED
            Return EFFORT_INTERRUPTED
        EndIf
    ElseIf AwaitEffort(id,EFFORT_SEARCH,0.0) != EFFORT_SUCCEEDED
        Return EFFORT_INTERRUPTED
    EndIf
    If !IsValid(id) || !CanStillPick()
        Return EFFORT_INTERRUPTED
    EndIf
    Int limit = BSSPickNative.Budget(Stamina(),id == activeID)
    If UI.IsMenuOpen("Lockpicking Menu")
        Return EFFORT_INTERRUPTED
    ElseIf limit < 1
        ; Resistance can consume the remaining budget during the sweep.
        If id == activeID && IsValid(id) && BSSNative.Result(id) == EFFORT_SUCCEEDED
            Debug.Notification("$BSS_RecoverFirst")
        EndIf
        Return EFFORT_INTERRUPTED
    EndIf
    ObjectReference anchor = Game.GetFormFromFile(0x00000808, "DeviousMechanics.esp") as ObjectReference
    Cell lockCell = Game.GetFormFromFile(0x00000807, "DeviousMechanics.esp") as Cell
    If !anchor || !lockCell || !PracticeLock || anchor.GetParentCell() != lockCell || !IsValid(id)
        Return EFFORT_INTERRUPTED
    EndIf
    BSSPickReference box = anchor.PlaceAtMe(PracticeLock,1,False,True) as BSSPickReference
    If !box
        Return EFFORT_INTERRUPTED
    EndIf
    If !IsValid(id)
        box.Retire(False)
        Return EFFORT_INTERRUPTED
    EndIf
    pickRef = box
    If !box.OpenFor(Self,id,PlayerRef,BSSWearable.LockLevel(effectiveChance),limit)
        Return EFFORT_INTERRUPTED
    EndIf
    Int result = TrackPick(box,id,opened,total)
    If !OwnsPick(box,id)
        Return EFFORT_INTERRUPTED
    EndIf
    pickRef = None
    box.Retire(True)
    ; Release before any lock progress message or passive furniture pose.
    If Owns(id) && !BSSNative.IsResisting()
        StopEffort()
    EndIf
    ; Search already dropped the effort pose before the lock menu opened.
    ; Reassert the passive package after the game resumes if still restrained.
    If furnitureIdle && (result != EFFORT_SUCCEEDED || opened + 1 < total)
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
    Int pendingResult = EFFORT_RUNNING
    Int result = pendingResult
    While OwnsPick(box,id) && result == pendingResult
        result = BSSNative.Result(id)
        If !seen
            If BSSPickNative.IsOurMenu(id,refID)
                seen = True
                String field = "_root.LockpickingMenu_mc.BottomBar_mc.InfoRect_mc.LockLevelText.text"
                String label = UI.GetString("Lockpicking Menu",field)
                If label != "" && label != "undefined" && BSSPickNative.IsOurMenu(id,refID)
                    UI.SetString("Lockpicking Menu",field,label + " (" + opened + "/" + total + ")")
                EndIf
            ElseIf ticks >= 60 && result == pendingResult
                Return EFFORT_INTERRUPTED
            EndIf
            ticks += 1
        EndIf
        If seen && result == pendingResult
            ; Do not wait indefinitely or bill another lock if the UI target changes.
            If BSSPickNative.IsOurMenu(id,refID)
                missing = 0
            Else
                missing += 1
                If missing >= 60
                    Return EFFORT_INTERRUPTED
                EndIf
            EndIf
        EndIf
        If result == pendingResult
            Utility.WaitMenuMode(0.05)
        EndIf
    EndWhile
    If result == EFFORT_SUCCEEDED && (!OwnsPick(box,id) || box.IsLocked())
        Return EFFORT_INTERRUPTED
    EndIf
    Return result
EndFunction

Function Finish(Int id)
    If !Owns(id)
        Return
    EndIf
    cleaningUp = True
    Bool interactive = activeID == id
    activeID = 0
    BSSNative.Release(id)
    ; Only the short control acquisition can overlap a DD removal or finish.
    While takingPose
        Utility.WaitMenuMode(0.01)
    EndWhile
    BSSPickReference lockRef = pickRef
    pickRef = None
    If lockRef
        lockRef.Retire(True)
    EndIf
    ; A live resistance can outlast the sweep. Leave the shared spell
    ; in place while returning the effort pose, then recheck its owner.
    Bool transfer = interactive && BSSNative.IsResisting()
    ; RunLockpick already released the pause on normal exit. Early returns
    ; and interruptions still come here with the spell present.
    If transfer || !PlayerRef.HasSpell(PauseRecovery)
        StopAnimation()
    Else
        StopEffort()
    EndIf
    wornDevice = None
    furnitureIdle = None
    furnitureDevice = None
    target = None
    cleaningUp = False
    ; The resist start event may have arrived during the old pose's release.
    If interactive && !target && BSSNative.IsResisting()
        SetResistPresentation()
    EndIf
    If transfer && !resistPaused && !target && id == actionID
        PlayerRef.RemoveSpell(PauseRecovery)
    EndIf
EndFunction

