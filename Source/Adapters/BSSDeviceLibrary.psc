Scriptname BSSDeviceLibrary extends zadLibs

Int Property PAIRED_PULSE_PLAYING = 1 AutoReadOnly
Int Property DD_SIGNAL_REJECTED = -2 AutoReadOnly
Int Property DD_SIGNAL_COMPLETED = 0 AutoReadOnly
Int Property PLAYER_PULSE_INTERRUPTED = -1 AutoReadOnly
Int Property PLAYER_PULSE_REFUSED = 0 AutoReadOnly
Int Property PLAYER_PULSE_COMPLETED = 1 AutoReadOnly

; The reservation lasts through the stop event. A replacement must not start
; between removal of the DD faction and delivery of the old stop to Playtime.
Bool bssInPulse
Bool bssInterrupted
; An unpaired client may reserve one non-preempting player request.
; The ordinary DD path owns the shared execution slot until its stop event.
Form soloOwner
Int soloNumber
Int soloSequence
Int playingSolo
Int liveSignal
Int soloSeconds
Bool soloCancelled
; Only successful, confirmed actions on the existing wearable menu path increment this.
Int Property EscapeRevision Auto Hidden
Actor escapeFollower
Armor escapeInventory

; Called only by RemoveAndConfirm after actual removal on the player menu path.
; Publish the revision last. Legacy saves have no witness for past revisions.
Function RecordEscape(Actor follower, Armor inventory)
    If follower && inventory && follower == BSSNative.TrackedPartner()
        escapeFollower = follower
        escapeInventory = inventory
        EscapeRevision += 1
    EndIf
EndFunction

Bool Function ConfirmedEscape(Int revision, Actor follower, Armor inventory)
    Return follower && inventory && follower == BSSNative.TrackedPartner() && revision + 1 == EscapeRevision && follower == escapeFollower && inventory == escapeInventory
EndFunction

Int pairedPlayer
Int pairedOther
Actor pairedActor
Int playerSound
Int otherSound
Float playerSignal
Float otherSignal

; Original save fields are read only for old paired saves. Never resume a sound ID.
Int stagingPlayer
Int stagingOther
Actor stagingActor
Int stagingPlayerSeconds
Int stagingOtherSeconds

; One DD rank, event signal and session per participant. No runtime handle.
; A negative rank represents an old, unconfirmed write pending cleanup.
Float[] pulseRanks
Float[] Function RankRecords()
    If !pulseRanks
        Float[] records = new Float[6]
        Actor follower = BSSNative.TrackedPartner()
        If pairedOther && pairedActor == follower
            records[0] = stagingOtherSeconds
            records[2] = otherSignal
        ElseIf stagingOther && stagingActor == follower
            records[0] = -stagingOtherSeconds
        EndIf
        If pairedPlayer
            records[1] = stagingPlayerSeconds
            records[3] = playerSignal
        ElseIf stagingPlayer
            records[1] = -stagingPlayerSeconds
        EndIf
        If !pulseRanks
            pulseRanks = records
        EndIf
    EndIf
    Return pulseRanks
EndFunction

Bool Function BSSHandlesPlayer(Actor who)
    Return who && who == PlayerRef && who == Game.GetPlayer() && BSSNative.GetSetting("OrgasmEnabled") > 0.0
EndFunction

; Internal SKSE hooks for the optional minimum. No extra save properties.
Int Function StagePlayerSignal(Int request) Global Native
Bool Function BeginPlayerSignal(Int ticket, Int strength, Float minimum) Global Native
Bool Function EndPlayerSignal(Int request, Int ticket) Global Native

Int Function PlayerPulseAPI()
    Return 1
EndFunction

; Live signal only. A reservation, DD's start event and the ordinary
; vibration path are not evidence that this owner's meter input started.
Bool Function PlayerPulseRunning(Form owner, Int request)
    Return owner && request > 0 && owner == soloOwner && request == soloNumber && request == playingSolo && !soloCancelled && !bssInterrupted && request == liveSignal
EndFunction

Int Function ReservePlayerPulse(Form owner)
    If !owner || !BSSHandlesPlayer(PlayerRef) || !zadVibratorFaction || !zadNGEdgedFaction || BSSNative.TrackedPartner() || IsVibrating(PlayerRef) || soloNumber || bssInPulse
        Return 0
    EndIf
    soloSequence += 1
    If soloSequence <= 0
        soloSequence = 1
    EndIf
    soloOwner = owner
    soloNumber = soloSequence
    soloCancelled = False
    Return soloNumber
EndFunction

Function CancelPlayerPulse(Form owner, Int request, Bool reload = False)
    If !owner || request <= 0 || soloNumber != request || soloOwner != owner
        Return
    EndIf
    If playingSolo == request
        soloCancelled = True
        BSSDeviceLibrary.EndPlayerSignal(request,0)
        liveSignal = 0
        If !reload
            ; Its own live stack will retire its signal and audio.
            Return
        EndIf
        ; Native transient state and sound handles have already expired.
        If !bssInterrupted && playingSolo == request
            Parent.StopVibrating(PlayerRef)
        EndIf
        If playingSolo != request
            Return
        EndIf
        playingSolo = 0
        bssInPulse = False
    EndIf
    soloOwner = None
    soloNumber = 0
EndFunction

; 1 completed, 0 refused, -1 interrupted. Unlike DD replacement, never
; wait for or stop another vibration before attempting to enter.
Int Function PlayPlayerPulse(Form owner, Int request, Int strength, Int seconds)
    Return PlayPlayerPulseAtLeast(owner,request,strength,seconds,0.0)
EndFunction

Int Function PlayPlayerPulseAtLeast(Form owner, Int request, Int strength, Int seconds, Float minimum)
    If !owner || request <= 0 || owner != soloOwner || request != soloNumber || playingSolo
        Return PLAYER_PULSE_REFUSED
    EndIf
    Int status = PLAYER_PULSE_REFUSED
    If strength >= 1 && strength <= 5 && seconds >= 1 && seconds <= 126
        Bool[] sites = BSSSites()
        Float weight = BSSSignalWeight(sites)
        If weight > 0 && BSSHandlesPlayer(PlayerRef) && IsValidActorV2(PlayerRef,False) && BSSNative.GetVibrationGainPerSecond(strength) > 0 && !BSSNative.TrackedPartner() && !IsVibrating(PlayerRef) && owner == soloOwner && request == soloNumber && !bssInPulse
            status = RunPlayerSignal(PlayerRef,strength,seconds,False,False,sites,weight,request,minimum)
        EndIf
    EndIf
    If request == soloNumber && owner == soloOwner && !playingSolo
        soloOwner = None
        soloNumber = 0
    EndIf
    If status == DD_SIGNAL_REJECTED
        Return PLAYER_PULSE_REFUSED
    EndIf
    Return status
EndFunction

; Keep both DD request wrappers, including the async receiver, on the parent.
; teaseOnly belongs to the DD random decision. It is not a denial override.
Int Function VibrateEffectV2(Actor akActor, Int vibStrength, Int duration, Bool teaseOnly = false, Bool silent = false, Bool AllowActorInScene = false)
    If !BSSHandlesPlayer(akActor) || !zadVibratorFaction || !zadNGEdgedFaction
        Return Parent.VibrateEffectV2(akActor, vibStrength, duration, teaseOnly, silent, AllowActorInScene)
    EndIf
    If !IsValidActorV2(akActor, AllowActorInScene)
        Return DD_SIGNAL_REJECTED
    EndIf
    Bool[] sites = BSSSites()
    Float weight = BSSSignalWeight(sites)
    If weight <= 0.0 || !BSSWaitForTurn()
        Return DD_SIGNAL_REJECTED
    EndIf
    If !BSSHandlesPlayer(akActor)
        Return Parent.VibrateEffectV2(akActor, vibStrength, duration, teaseOnly, silent, AllowActorInScene)
    EndIf
    If !IsValidActorV2(akActor, AllowActorInScene) || bssInPulse
        Return DD_SIGNAL_REJECTED
    EndIf
    Return RunPlayerPulse(akActor,vibStrength,duration,silent,AllowActorInScene,sites,weight,0)
EndFunction

Int Function RunPlayerPulse(Actor akActor, Int vibStrength, Int duration, Bool silent, Bool AllowActorInScene, Bool[] sites, Float weight, Int request)
    Return RunPlayerSignal(akActor,vibStrength,duration,silent,AllowActorInScene,sites,weight,request,0.0)
EndFunction

Int Function RunPlayerSignal(Actor akActor, Int vibStrength, Int duration, Bool silent, Bool AllowActorInScene, Bool[] sites, Float weight, Int request, Float minimum)
    If bssInPulse || (request && request != soloNumber)
        Return DD_SIGNAL_REJECTED
    EndIf
    bssInPulse = True
    playingSolo = request
    bssInterrupted = False
    If duration == 0
        duration = DefaultVibrationSeconds()
    EndIf
    Int ticket = 0
    If request
        If minimum > 0
            ticket = BSSDeviceLibrary.StagePlayerSignal(request)
        EndIf
        If (minimum > 0 && !ticket) || BSSNative.TrackedPartner() || IsVibrating(akActor) || soloCancelled || bssInterrupted || request != playingSolo
            If ticket
                BSSDeviceLibrary.EndPlayerSignal(request,ticket)
            EndIf
            If request == playingSolo
                playingSolo = 0
                soloOwner = None
                soloNumber = 0
                bssInPulse = False
            EndIf
            Return PLAYER_PULSE_REFUSED
        EndIf
        soloSeconds = duration
        Parent.SetVibrating(akActor,duration)
    Else
        SetVibrating(akActor, duration)
    EndIf
    If request != playingSolo
        Return PLAYER_PULSE_INTERRUPTED
    EndIf
    Float signal = weight * vibStrength
    SendModEvent("DeviceVibrateEffectStart", akActor.GetLeveledActorBase().GetName(), signal)
    If request != playingSolo
        Return PLAYER_PULSE_INTERRUPTED
    EndIf
    If ticket
        If !BSSDeviceLibrary.BeginPlayerSignal(ticket,vibStrength,minimum)
            If request == playingSolo
                soloCancelled = True
            EndIf
        EndIf
    Else
        BSSNative.NotifyPlayerVibrationStart(vibStrength, weight)
    EndIf
    If request && request == playingSolo && !soloCancelled && !bssInterrupted
        liveSignal = request
    EndIf
    If !silent && (!ticket || liveSignal == request)
        NotifyPlayer(BuildVibrationString(akActor, vibStrength, sites[0], sites[1], sites[2], sites[3]))
    EndIf
    If request == playingSolo && (!ticket || liveSignal == request)
        BSSPlayPulse(vibStrength, weight, AllowActorInScene)
    EndIf
    If request != playingSolo
        Return PLAYER_PULSE_INTERRUPTED
    EndIf
    If request && liveSignal == request
        liveSignal = 0
    EndIf
    If ticket
        If !BSSDeviceLibrary.EndPlayerSignal(request,ticket) && request == playingSolo
            soloCancelled = True
        EndIf
    Else
        BSSNative.NotifyPlayerVibrationStop()
    EndIf
    If !bssInterrupted && request == playingSolo
        Parent.StopVibrating(akActor)
    EndIf
    If !silent
        NotifyPlayer(BuildPostVibrationString(akActor, vibStrength, sites[0], sites[1], sites[2], sites[3]))
    EndIf
    If request != playingSolo
        Return PLAYER_PULSE_INTERRUPTED
    EndIf
    SendModEvent("DeviceVibrateEffectStop", akActor.GetLeveledActorBase().GetName(), signal)
    If request != playingSolo
        Return PLAYER_PULSE_INTERRUPTED
    EndIf
    Int result = DD_SIGNAL_COMPLETED
    If request
        result = PLAYER_PULSE_COMPLETED
        If soloCancelled || bssInterrupted
            result = PLAYER_PULSE_INTERRUPTED
        EndIf
        playingSolo = 0
        soloOwner = None
        soloNumber = 0
    EndIf
    bssInPulse = False
    UpdateArousalTimeRate(akActor, signal)
    Aroused.GetActorArousal(akActor)
    ; No DD-internal orgasms. Mechanics reports its own results via BSS events.
    Return result
EndFunction

Bool[] Function BSSSites()
    Bool[] sites = new Bool[4]
    AcquireAndSpinlock()
    sites[0] = PlayerRef.WornHasKeyword(zad_DeviousPlugVaginal)
    sites[1] = PlayerRef.WornHasKeyword(zad_DeviousPlugAnal)
    sites[2] = PlayerRef.WornHasKeyword(zad_DeviousPiercingsVaginal)
    sites[3] = PlayerRef.WornHasKeyword(zad_DeviousPiercingsNipple)
    DeviceMutex = False
    Return sites
EndFunction

; DD's event/exposure weight includes the blindfold. Native meter gain instead
; uses the equipped vibrator keywords and the user's four INI weights.
Float Function BSSSignalWeight(Bool[] sites)
    Float weight = 0.0
    If sites[0]
        weight += 0.70
    EndIf
    If sites[1]
        weight += 0.30
    EndIf
    If sites[3]
        weight += 0.25
    EndIf
    If sites[2]
        weight += 0.50
    EndIf
    If PlayerRef.WornHasKeyword(zad_DeviousBlindfold)
        weight *= 1.15
    EndIf
    Return weight
EndFunction

Bool Function BSSWaitForTurn()
    If !IsVibrating(PlayerRef) && !bssInPulse
        Return True
    EndIf
    If IsVibrating(PlayerRef)
        SetVibrating(PlayerRef, 0)
    EndIf
    Int remaining = 30
    While remaining > 0 && (bssInPulse || IsVibrating(PlayerRef) || PlayerRef.IsInFaction(zadNGEdgedFaction))
        Utility.Wait(1.0)
        remaining -= 1
    EndWhile
    Return !bssInPulse && !IsVibrating(PlayerRef)
EndFunction

; External cancellations and DD load maintenance remove the faction immediately.
; Never remove a subsequent caller's faction in the interrupted pulse's tail.
Function StopVibrating(Actor akActor)
    Int interrupted = playingSolo
    If bssInPulse && akActor == PlayerRef
        bssInterrupted = True
        If interrupted
            BSSDeviceLibrary.EndPlayerSignal(interrupted,0)
        EndIf
    EndIf
    If !BSSMeterEvents.ReplacePulse(Self,akActor,zadVibratorFaction,True,0,RankRecords())
        Parent.StopVibrating(akActor)
    EndIf
EndFunction

Bool Function BSSPulseActive(Int elapsed, Bool allowScene)
    If bssInterrupted || !IsValidActorV2(PlayerRef, allowScene) || GetVibrating(PlayerRef) <= elapsed
        Return False
    EndIf
    Return PlayerRef.WornHasKeyword(zad_DeviousPlug) || PlayerRef.WornHasKeyword(zad_DeviousPiercingsVaginal) || PlayerRef.WornHasKeyword(zad_DeviousPiercingsNipple)
EndFunction

Function BSSPlayPulse(Int strength, Float weight, Bool allowScene)
    Int request = playingSolo
    Int audio = GetVibrateSound(strength).Play(PlayerRef)
    Sound.SetInstanceVolume(audio, Config.VolumeVibrator)
    Int intensity = Math.Ceiling(0.6 * Aroused.GetActorExposure(PlayerRef))
    ApplyExpression_v2(PlayerRef, SexLab.RandomExpressionByTag("Pleasure"), 15, intensity, False)
    Int interval = 6 - strength
    If interval < 1
        interval = 1
    EndIf
    Int elapsed = 0
    While BSSPulseActive(elapsed, allowScene) && request == playingSolo && (!request || !soloCancelled)
        If elapsed % interval == 0 && !PlayerRef.IsInCombat()
            UpdateExposure(PlayerRef, weight * 5.0, True)
        EndIf
        If elapsed % 2 == 0
            PlayerRef.CreateDetectionEvent(PlayerRef, strength * 10)
        EndIf
        Utility.Wait(1.0)
        elapsed += 1
    EndWhile
    If request != playingSolo
        Return
    EndIf
    If request && elapsed < soloSeconds
        soloCancelled = True
    EndIf
    Sound.StopInstance(audio)
    If IsValidActorV2(PlayerRef, allowScene)
        ResetExpressionRaw(PlayerRef, 15)
    EndIf
EndFunction

Function ShockActor(Actor akActor)
    If BSSHandlesPlayer(akActor)
        ; Queue the heavy input before the spell's individual magic effects.
        BSSNative.NotifyPlayerShock(True)
    EndIf
    Parent.ShockActor(akActor)
EndFunction

Function BSSRefreshPressure()
    BSSNative.SetInflationLevels(zadInflatablePlugStateVaginal.GetValue() as Int, zadInflatablePlugStateAnal.GetValue() as Int)
EndFunction

Function SendInflationEvent(Actor who, Bool PlugisVaginal, Bool WasInflated, Int PlugState)
    Parent.SendInflationEvent(who, PlugisVaginal, WasInflated, PlugState)
    If !WasInflated && who && who == PlayerRef
        BSSRefreshPressure()
    EndIf
EndFunction

Function InflateAnalPlug(Actor akActor, Int amount = 1)
    If BSSHandlesPlayer(akActor)
        BSSInflate(False, amount, zad_kw_InflatablePlugAnal, zadInflatablePlugStateAnal)
    Else
        Parent.InflateAnalPlug(akActor, amount)
    EndIf
EndFunction

Function InflateVaginalPlug(Actor akActor, Int amount = 1)
    If BSSHandlesPlayer(akActor)
        BSSInflate(True, amount, zad_kw_InflatablePlugVaginal, zadInflatablePlugStateVaginal)
    Else
        Parent.InflateVaginalPlug(akActor, amount)
    EndIf
EndFunction

; The public event only has the final pressure. At 5 it cannot distinguish
; reaching the cap from an extra pump. Capture that distinction at entry.
Function BSSInflate(Bool vaginal, Int amount, Keyword inflatable, GlobalVariable pressure)
    If !PlayerRef.WornHasKeyword(inflatable)
        Return
    EndIf
    Int level = pressure.GetValue() as Int
    Float gain = 4.0
    Int zone = 3
    If vaginal
        gain = 6.0
        zone = 0
    EndIf
    If level >= 5
        gain *= 1.5
    Else
        level += amount
        If level > 5
            level = 5
        EndIf
        pressure.SetValue(level)
    EndIf
    If vaginal
        LastInflationAdjustmentVaginal = GameDaysPassed.GetValue()
    Else
        LastInflationAdjustmentAnal = GameDaysPassed.GetValue()
    EndIf
    SendInflationEvent(PlayerRef, vaginal, True, level)
    Aroused.UpdateActorExposure(PlayerRef, 15)
    BSSRefreshPressure()
    BSSNative.AddZoneSensitivity(zone, 0.02)
    Float delta = gain * BSSNative.GetSensitivity()
    BSSNative.AddOrgasmProgress(delta)
    BSSPickNative.Note("inflation zone=" + zone + " level=" + level + " delta=" + delta)
    If !PlayerRef.IsInCombat()
        Notify("Your plug makes you more horny...")
        SexlabMoan(PlayerRef)
    EndIf
EndFunction

; A normal DD request replaces this explicit pulse. Never clear the incoming rank.
Function SetVibrating(Actor akActor, Int duration)
    Int interrupted = playingSolo
    If interrupted && interrupted == playingSolo && akActor == PlayerRef
        ; DD writes zero to request a stop, then waits for faction removal.
        ; A positive replacement owns the rank and must keep it.
        If duration == 0
            soloCancelled = True
        Else
            bssInterrupted = True
        EndIf
        BSSDeviceLibrary.EndPlayerSignal(interrupted,0)
    EndIf
    If !BSSMeterEvents.ReplacePulse(Self,akActor,zadVibratorFaction,False,duration,RankRecords())
        Parent.SetVibrating(akActor,duration)
    EndIf
EndFunction

; Same zero-duration roll used by DD fire-and-forget vibration.
Int Function DefaultVibrationSeconds()
    Return Utility.RandomInt(5, 20)
EndFunction

; Query DD's device-specific struggle idles without launching the DD escape
; routine (the active Mechanics request owns costs and the result).
String Function PartnerIdle(Actor who, Armor item, String reaction)
    If !who || who == PlayerRef || who != BSSNative.TrackedPartner()
        Return ""
    EndIf
    If reaction == "Struggle" && item
        String[] idles
        If who.WornHasKeyword(zad_DeviousHobbleSkirt) && !who.WornHasKeyword(zad_DeviousHobbleSkirtRelaxed)
            idles = zadNativeFunctions.GetPropertyStringArray(item,"struggleIdlesHob")
        EndIf
        If !idles || !idles.Length
            idles = zadNativeFunctions.GetPropertyStringArray(item,"struggleIdles")
        EndIf
        If idles && idles.Length
            Return idles[Utility.RandomInt(0,idles.Length - 1)]
        EndIf
        If who.WornHasKeyword(zad_DeviousBondageMittens)
            Return "ft_struggle_gloves_1"
        ElseIf who.WornHasKeyword(zad_DeviousBelt)
            Return "DDChastityBeltStruggle01"
        ElseIf who.WornHasKeyword(zad_DeviousArmbinder)
            Return "DDRegArmbStruggle01"
        EndIf
        Return AnimSwitchKeyword(who,"Horny")
    ElseIf reaction == "Horny" || reaction == "Orgasm" || reaction == "Edged" || reaction == "OutOfBreath"
        Return AnimSwitchKeyword(who,reaction)
    EndIf
    Return ""
EndFunction

 ; Partner idle pacing is presentation-only. Never opens or extends a pulse.
Int idleSignal
Float idleNext
Bool idleFirst
; DD NG style: chance = strength * exposure / divisor. One roll per opportunity.
Int Property StartDivisor = 10 AutoReadOnly
Int Property SustainDivisor = 33 AutoReadOnly
Int Property StartMovingAbove = 75 AutoReadOnly
Int Property SustainMovingAbove = 90 AutoReadOnly
Float Property IdleInterval = 1.0 AutoReadOnly
Int Property IdleBaseSeconds = 5 AutoReadOnly
Int Property ExposurePerSecond = 10 AutoReadOnly

; A read-only early out before the caller inspects posture. Only
; PartnerIdleSeconds consumes an opportunity or draws a random number.
Bool Function PartnerIdleDue(Int token, Actor who, Int request)
    Return request > 0 && request == idleSignal && who && who != PlayerRef && BSSNative.ActorMetric(token,who,"elapsed") >= idleNext
EndFunction

Float Function PartnerIdleSeconds(Int token, Actor who, Int request, Bool free)
    If !request || request != idleSignal || !who || who == PlayerRef
        Return 0.0
    EndIf
    Float now = BSSNative.ActorMetric(token,who,"elapsed")
    If now < idleNext || request != idleSignal || BSSNative.PulseStatus(request,who) != PAIRED_PULSE_PLAYING
        Return 0.0
    EndIf
    Int divisor = SustainDivisor
    Int movingAbove = SustainMovingAbove
    If idleFirst && now < idleNext + IdleInterval
        divisor = StartDivisor
        movingAbove = StartMovingAbove
    EndIf
    ; Consume even a blocked opportunity. No catch-up after a menu or a busy action.
    idleFirst = False
    idleNext = now + IdleInterval
    If !free || EnableVRSupport || who.IsInCombat() || IsAnimating(who) || BSSNative.ActorMetric(token,who,"busy") || BSSNative.ActorMetric(token,who,"effort")
        Return 0.0
    EndIf
    Int exposure = BSSNative.ActorMetric(token,who,"arousal") as Int
    If exposure < 0 || ((who.IsRunning() || who.IsSprinting()) && exposure <= movingAbove)
        Return 0.0
    EndIf
    Int strength = BSSNative.ActorMetric(token,who,"strength") as Int
    If strength > 0 && Utility.RandomInt(0,100) <= strength * exposure / divisor && request == idleSignal && BSSNative.PulseStatus(request,who) == PAIRED_PULSE_PLAYING
        Return (IdleBaseSeconds + exposure / ExposurePerSecond) as Float
    EndIf
    Return 0.0
EndFunction

Int Function BeginOwnedPulse(Int token, Actor who, Int power, Int seconds, Float minimumRate = 0.0)
    Return StartOwnedSignal(token,who,power,seconds,minimumRate,False)
EndFunction

Int Function StartOwnedSignal(Int token, Actor who, Int power, Int seconds, Float minimumRate, Bool deny)

    If !who || !zadVibratorFaction || IsVibrating(who) || (who == PlayerRef && bssInPulse)
        Return 0
    EndIf
    If !IsValidActorV2(who,False)
        Scene current = who.GetCurrentScene()
        If who == PlayerRef || who != BSSNative.TrackedPartner() || !current || current.IsPlaying() || !IsValidActorV2(who,True)
            Return 0
        EndIf
    EndIf
    If who.IsInCombat()
        Return 0
    EndIf
    Int request
    If deny
        request = BSSNative.StartDeniedPulse(token,who,power,seconds,minimumRate)
    Else
        request = BSSNative.StartPulse(token,who,power,seconds,minimumRate)
    EndIf
    If !request
        Return 0
    EndIf
    ; Prepare assets without a lock. Only PresentPulse may commit this reservation.
    If BSSMeterEvents.PresentPulse(Self,token,who,request,zadVibratorFaction,GetVibrateSound(power),Config.VolumeVibrator,who.GetLeveledActorBase().GetName(),False,RankRecords())
        If who != PlayerRef && BSSNative.PulseStatus(request,who) == PAIRED_PULSE_PLAYING
            idleNext = BSSNative.ActorMetric(token,who,"elapsed")
            idleFirst = True
            idleSignal = request
        EndIf
        Return request
    EndIf
    Return 0
EndFunction

Function EndOwnedPulse(Actor who, Int request, Bool replaced = False)
    If who && request > 0
        BSSMeterEvents.EndPulse(who,request,replaced)
    EndIf
EndFunction

; Compatibility entry. New handles are runtime-only and discarded on load.
Function ForgetSavedAudio()
    idleSignal = 0
    playerSound = -1
    otherSound = -1
EndFunction

Function CancelRestoredPair(Int token, Actor who)
    BSSMeterEvents.CancelPairPulses(Self,token,who,zadVibratorFaction,RankRecords())
EndFunction

Function RestoreOwnedPulse(Int token, Actor who)
    Int request = BSSNative.ActorMetric(token,who,"pulse") as Int
    If request < 0 || !who
        Return
    EndIf
    Int power = BSSNative.ActorMetric(token,who,"strength") as Int
    Sound clip
    If power > 0
        clip = GetVibrateSound(power)
    EndIf
    BSSMeterEvents.PresentPulse(Self,token,who,request,zadVibratorFaction,clip,Config.VolumeVibrator,who.GetLeveledActorBase().GetName(),True,RankRecords())
EndFunction

Function MaintainOwnedPulses()
    BSSMeterEvents.CheckPulseRanks()
EndFunction

Bool Function DirectedShock(Int token, Actor who, Int kind)
    If !ShockEffect || !kind || !BSSNative.ApplyStimulus(token, who, kind, 0, 0.0, 0.0)
        Return False
    EndIf
    ; The native cooldown is armed before any of the spell effects arrive.
    ShockEffect.RemoteCast(who, who, who)
    Return True
EndFunction

; Check the actual worn layers, including composite renderers occupying
; nonstandard slots. A permit never applies to a different armor.
Bool Function WornLayerBlocks(Actor who, Keyword layer, Keyword opening) Global Native

Bool Function LayerBlocks(Actor who, Keyword layer, Keyword opening)
    If !who || !layer || !who.WornHasKeyword(layer)
        Return False
    ElseIf !opening
        Return True
    EndIf
    Return BSSDeviceLibrary.WornLayerBlocks(who,layer,opening)
EndFunction

Int Function EquipmentAPI()
    Return 1
EndFunction

; Use the same rule for one proposed renderer and all actually worn layers.
; -1 unknown (cannot authorize access or prove a barrier), 0 clear, 1 blocked.
Int Function DeviceChannel(Actor who, Armor rendered, Keyword slot)
    If !slot || (!who && !rendered) || (who && rendered)
        Return -1
    EndIf
    Keyword layer = zad_DeviousBelt
    Keyword opening = None
    If slot == zad_DeviousPlugVaginal
        opening = zad_PermitVaginal
    ElseIf slot == zad_DeviousPlugAnal
        opening = zad_PermitAnal
    ElseIf slot == zad_DeviousPiercingsNipple
        layer = zad_DeviousBra
        opening = zad_BraNoBlockPiercings
    ElseIf slot != zad_DeviousPiercingsVaginal
        ; A missing channel key on a legacy instance cannot identify an
        ; unrecognized slot as unrelated. Known channels remain independent.
        If !zad_DeviousPlugVaginal || !zad_DeviousPlugAnal || !zad_DeviousPiercingsVaginal || !zad_DeviousPiercingsNipple
            Return -1
        EndIf
        Return 0
    EndIf
    ; Genital piercings deliberately have no pass-through opening.
    If !layer || (!opening && slot != zad_DeviousPiercingsVaginal)
        Return -1
    EndIf
    If who
        Return LayerBlocks(who,layer,opening) as Int
    EndIf
    Return (rendered.HasKeyword(layer) && (!opening || !rendered.HasKeyword(opening))) as Int
EndFunction

; Physical access only. The caller separately checks hands and escape odds.
Bool Function DeviceAccessible(Actor who, Keyword slot)
    Return DeviceChannel(who,None,slot) == 0
EndFunction

Bool Function BlocksDevice(Armor rendered, Keyword slot)
    Return DeviceChannel(None,rendered,slot) == 1
EndFunction

Float Function EscapeDifficultyFactor()
    Float difficulty = 1.0
    Int median = (Config.EsccapeDifficultyList.Length - 1) / 2
    If median > 0
        difficulty += (Config.EscapeDifficulty - median) * (0.75 / median)
    EndIf
    Return difficulty
EndFunction

Float Function PickSeconds(Float pick, Float access, Float difficulty)
    Return BSSWearable.SearchSeconds(BSSNative.GetSetting("SearchSeconds"),access) + BSSWearable.LockLevel(pick * difficulty) * 0.12
EndFunction

; Fraction of full stamina needed for this one lock, including the caller's reserve.
Float Function PickStartFraction(Int token, Actor who, Armor item, Float reserve)
    Float rate = BSSNative.ActorMetric(token,who,"pickrate")
    Float pick = zadNativeFunctions.GetPropertyFloat(item,"LockPickEscapeChance",0.0)
    Float access = zadNativeFunctions.GetPropertyFloat(item,"LockAccessDifficulty",0.0)
    If rate < 0 || !item || pick <= 0 || access >= 100
        Return -1.0
    EndIf
    Return reserve + rate * PickSeconds(pick,access,EscapeDifficultyFactor())
EndFunction

; Method codes describe routes during planning or inspection. With a token,
; starting a paired effort instead returns its request ID (zero on rejection).
Int Property METHOD_NONE = 0 AutoReadOnly
Int Property METHOD_FREE_PLUG = 1 AutoReadOnly
Int Property METHOD_PROBABILITY = 2 AutoReadOnly
Int Property METHOD_PICK = 3 AutoReadOnly

; PartnerEffort modes are independent of player execution modes.
Int Property PARTNER_STRUGGLE = 1 AutoReadOnly
Int Property PARTNER_PICK = 2 AutoReadOnly

Int Function EscapeMethod(Actor who, Armor item, Bool planning = False, Int token = 0)
    Armor rendered = zadNativeFunctions.GetRenderDevice(item)
    Keyword slot = zadNativeFunctions.GetPropertyForm(item, "zad_DeviousDevice") as Keyword
    If (token && who != BSSNative.TrackedPartner()) || !who || !item || !slot || !rendered || item.HasKeyword(zad_QuestItem) || rendered.HasKeyword(zad_QuestItem) || item.HasKeyword(zad_BlockGeneric) || rendered.HasKeyword(zad_BlockGeneric)
        Return METHOD_NONE
    EndIf
    If !planning
        If !who.IsEquipped(rendered)
            Return METHOD_NONE
        EndIf
        If who.WornHasKeyword(zad_DeviousHeavyBondage)
            If !rendered.HasKeyword(zad_DeviousHeavyBondage) && !item.HasKeyword(zad_DeviousHeavyBondage)
                Return METHOD_NONE
            EndIf
        ElseIf who.WornHasKeyword(zad_DeviousBondageMittens) && !rendered.HasKeyword(zad_DeviousBondageMittens) && !item.HasKeyword(zad_DeviousBondageMittens)
            Return METHOD_NONE
        EndIf
        If !DeviceAccessible(who,slot)
            Return METHOD_NONE
        EndIf
    EndIf
    If (slot == zad_DeviousPlugVaginal || slot == zad_DeviousPlugAnal) && !zadNativeFunctions.GetPropertyForm(item, "deviceKey")
        Return METHOD_FREE_PLUG
    EndIf
    ; METHOD_PROBABILITY only signals availability. The player picks a method in DD.
    ; A paired actor chooses the better legal chance, preferring struggle on ties.
    Float struggle = zadNativeFunctions.GetPropertyFloat(item,"BaseEscapeChance",0.0)
    Float cut = zadNativeFunctions.GetPropertyFloat(item,"CutDeviceEscapeChance",0.0)
    If struggle > 0.0 || cut > 0.0
        If token && !planning
            If cut > struggle
                Return BSSPickNative.PartnerCut(token, cut * EscapeDifficultyFactor() / 100.0)
            EndIf
            Return BSSNative.PartnerEffort(token, PARTNER_STRUGGLE, struggle * EscapeDifficultyFactor() / 100.0, 0.0)
        EndIf
        Return METHOD_PROBABILITY
    EndIf
    Float pick = zadNativeFunctions.GetPropertyFloat(item,"LockPickEscapeChance",0.0)
    Float access = zadNativeFunctions.GetPropertyFloat(item,"LockAccessDifficulty",0.0)
    If zadNativeFunctions.GetPropertyFormArray(item,"AllowedLockPicks").Length > 0 || pick <= 0.0 || access >= 100.0 || !zadNativeFunctions.GetPropertyBool(item,"AllowLockPick",True) || IsLockJammed(who,slot) == 1
        Return METHOD_NONE
    EndIf
    If token && !planning
        Float seconds = PickSeconds(pick,access,EscapeDifficultyFactor())
        Return BSSNative.PartnerEffort(token, PARTNER_PICK, 0.0, seconds)
    EndIf
    Return METHOD_PICK
EndFunction

; Daily expression only. Ask DD for actor-specific openings, including panel gags.
Bool Function PartnerCovered(Actor who, Int zone)
    Quest root = Self
    zadBQ00 filter = root as zadBQ00
    If !who || who != BSSNative.TrackedPartner()
        Return False
    ElseIf zone == 5
        Return who.WornHasKeyword(zad_DeviousBlindfold)
    ElseIf zone == 1
        Return LayerBlocks(who,zad_DeviousBelt,zad_PermitVaginal) || LayerBlocks(who,zad_DeviousSuit,zad_PermitVaginal)
    ElseIf filter
        If zone == 0
            Return filter.IsBlockedVaginal(who)
        ElseIf zone == 2
            Return filter.IsBlockedBreast(who)
        ElseIf zone == 3
            Return filter.IsBlockedAnal(who)
        ElseIf zone == 4
            Return filter.IsBlockedOral(who)
        EndIf
    EndIf
    Return False
EndFunction
