Scriptname BSSDeviceLibrary extends zadLibs

; The reservation lasts through the stop event. A replacement must not start
; between removal of the DD faction and delivery of the old stop to Playtime.
Bool bssInPulse
Bool bssInterrupted

Bool Function BSSHandlesPlayer(Actor who)
    Return who && who == PlayerRef && who == Game.GetPlayer() && BSSNative.GetSetting("OrgasmEnabled") > 0.0
EndFunction

; Keep both DD request wrappers, including the async receiver, on the parent.
; teaseOnly belongs to the DD random decision. It is not a denial override.
Int Function VibrateEffectV2(Actor akActor, Int vibStrength, Int duration, Bool teaseOnly = false, Bool silent = false, Bool AllowActorInScene = false)
    If !BSSHandlesPlayer(akActor) || !zadVibratorFaction || !zadNGEdgedFaction
        Return Parent.VibrateEffectV2(akActor, vibStrength, duration, teaseOnly, silent, AllowActorInScene)
    EndIf
    If !IsValidActorV2(akActor, AllowActorInScene)
        Return -2
    EndIf
    Bool[] sites = BSSSites()
    Float weight = BSSSignalWeight(sites)
    If weight <= 0.0 || !BSSWaitForTurn()
        Return -2
    EndIf
    If !BSSHandlesPlayer(akActor)
        Return Parent.VibrateEffectV2(akActor, vibStrength, duration, teaseOnly, silent, AllowActorInScene)
    EndIf
    If !IsValidActorV2(akActor, AllowActorInScene) || bssInPulse
        Return -2
    EndIf
    bssInPulse = True
    bssInterrupted = False
    If duration == 0
        duration = Utility.RandomInt(5, 20)
    EndIf
    SetVibrating(akActor, duration)
    Float signal = weight * vibStrength
    SendModEvent("DeviceVibrateEffectStart", akActor.GetLeveledActorBase().GetName(), signal)
    BSSNative.NotifyPlayerVibrationStart(vibStrength, weight)
    If !silent
        NotifyPlayer(BuildVibrationString(akActor, vibStrength, sites[0], sites[1], sites[2], sites[3]))
    EndIf
    BSSPlayPulse(vibStrength, weight, AllowActorInScene)
    BSSNative.NotifyPlayerVibrationStop()
    If !bssInterrupted
        Parent.StopVibrating(akActor)
    EndIf
    If !silent
        NotifyPlayer(BuildPostVibrationString(akActor, vibStrength, sites[0], sites[1], sites[2], sites[3]))
    EndIf
    SendModEvent("DeviceVibrateEffectStop", akActor.GetLeveledActorBase().GetName(), signal)
    bssInPulse = False
    UpdateArousalTimeRate(akActor, signal)
    Aroused.GetActorArousal(akActor)
    ; No DD-internal orgasms. Mechanics reports its own results via BSS events.
    Return 0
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
    If bssInPulse && akActor == PlayerRef
        bssInterrupted = True
    EndIf
    Parent.StopVibrating(akActor)
EndFunction

Bool Function BSSPulseActive(Int elapsed, Bool allowScene)
    If bssInterrupted || !IsValidActorV2(PlayerRef, allowScene) || GetVibrating(PlayerRef) <= elapsed
        Return False
    EndIf
    Return PlayerRef.WornHasKeyword(zad_DeviousPlug) || PlayerRef.WornHasKeyword(zad_DeviousPiercingsVaginal) || PlayerRef.WornHasKeyword(zad_DeviousPiercingsNipple)
EndFunction

Function BSSPlayPulse(Int strength, Float weight, Bool allowScene)
    Int audio = GetVibrateSound(strength).Play(PlayerRef)
    Sound.SetInstanceVolume(audio, Config.VolumeVibrator)
    Int intensity = Math.Ceiling(0.6 * Aroused.GetActorExposure(PlayerRef))
    ApplyExpression_v2(PlayerRef, SexLab.RandomExpressionByTag("Pleasure"), 15, intensity, False)
    Int interval = 6 - strength
    If interval < 1
        interval = 1
    EndIf
    Int elapsed = 0
    While BSSPulseActive(elapsed, allowScene)
        If elapsed % interval == 0 && !PlayerRef.IsInCombat()
            UpdateExposure(PlayerRef, weight * 5.0, True)
        EndIf
        If elapsed % 2 == 0
            PlayerRef.CreateDetectionEvent(PlayerRef, strength * 10)
        EndIf
        Utility.Wait(1.0)
        elapsed += 1
    EndWhile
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
