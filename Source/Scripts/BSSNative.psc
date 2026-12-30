Scriptname BSSNative Hidden

Bool Function ReloadIni() Global Native
String Function GetIniStatus() Global Native

; --- 查询 ---
Float Function GetOrgasmMeter() Global Native
Float Function GetPlayerArousal() Global Native
Float Function GetVibrationGainPerSecond(Int aiStrength) Global Native
Float Function GetResistReductionPerSecond() Global Native
Float Function GetResistEfficiency() Global Native
Float Function GetStruggleLockpickMultiplier() Global Native
Bool  Function IsResisting() Global Native
Bool  Function IsBusyAction() Global Native
Bool  Function IsRecoveryGateActive() Global Native

; --- 外部刺激与控制（供子 mod 3 tease / grope / 调教规则）---
Function AddOrgasmProgress(Float afDelta) Global Native
Function SetExternalStimulation(String asKey, Float afRatePerSec) Global Native
Function ClearExternalStimulation(String asKey) Global Native
Function SetDenialOverride(Bool abDenied) Global Native
Function ResetOrgasmMeter(Bool abResetEfficiency = True) Global Native
Function NotifyExternalOrgasm(String asSource = "") Global Native

; --- 内部桥接（由 DD 覆盖脚本 / BSSCoreController / BSSMCM 调用）---
; Internal bridge only. Consumers should read GetPlayerArousal().
Function SetCachedArousal(Float afArousal) Global Native
Function NotifyPlayerVibrationStart(Int aiStrength, Float afDeviceMult) Global Native
Function NotifyPlayerVibrationStop() Global Native

Float Function GetSetting(String key) Global Native
Function SetSetting(String key, Float value) Global Native
Function ResetDefaults() Global Native
Function SetHudWidgetRoot(String asRoot) Global Native
Bool Function Reserve(Int id) Global Native
Function Release(Int id) Global Native
Function StartEffort(Int id, Int mode, Float chance) Global Native
Int Function Result(Int id) Global Native
Function SetPick(Int id, Int lockRefID, Int limit) Global Native
Bool Function ResumePick(Int id, Int lockRefID, Int before, Int after) Global Native
Function CloseMenu(String name) Global Native
Function ClosePickMenus(Int refID) Global Native
Function SetContext(Int sceneFaction, Int edgeOnly, Int edgeRandom) Global Native
Function EndPerformance() Global Native
Float Function GetSensitivity() Global Native
Float Function GetZoneSensitivity(Int aiZone) Global Native
Float Function GetZoneGearSensitivity(Int aiZone) Global Native
Float Function GetZoneInteractSensitivity(Int aiZone) Global Native
Float Function GetZoneSensitivityCap(Int aiZone) Global Native
Function AddZoneSensitivity(Int aiZone, Float afDelta) Global Native
Function ResetZoneSensitivity() Global Native
Float Function GetVibratorMultiplier() Global Native
Function SetOrgasmDeferred(Bool abDeferred) Global Native
Function SetInflationLevels(Int aiVaginal, Int aiAnal) Global Native
Function SetShockContext(Int aiShockSpell, Int aiShockOnFull, Int aiElectroStim) Global Native
Function NotifyPlayerShock(Bool abStrong = False) Global Native
Function SetDeviceKeywords(Int[] aiFormIDs) Global Native
Int Function BindPartner(Form owner, Actor who) Global Native
Bool Function ReleasePartner(Form owner, Int token) Global Native
Actor Function TrackedPartner() Global Native
Function CachePartnerArousal(Actor who, Float sample) Global Native
Float Function ActorMetric(Int token, Actor who, String key, Int index = 0) Global Native
Int Function StartPulse(Int token, Actor who, Int strength, Float seconds, Float minimumRate) Global Native
Int Function StartDeniedPulse(Int token, Actor who, Int strength, Float seconds, Float minimumRate) Global Native
Bool Function ConfirmPulse(Int token, Actor who, Int request) Global Native
Int Function PulseStatus(Int request, Actor who, Bool cancelOwned = False) Global Native
Int Function ApplyStimulus(Int token, Actor who, Int kind, Int zone, Float amount, Float bonus) Global Native
Int Function PartnerEffort(Int token, Int mode, Float chance, Float seconds) Global Native
Int Function ClaimEffort(Int token, Int request, Int mode, Bool interrupt) Global Native
Int Function EffortResult(Int token, Int request) Global Native
Int Function PartnerHold(Int token, Int kind, Int request = 0) Global Native
Float Function PartnerTouch(Int token, Actor who, Int zone, Float points) Global Native
Int Function PartnerProbe(Int token, Actor who, Int zone, Float points, Float bonus, Bool maximize) Global Native
Int Function ResumePartner(Form owner, Actor who, Int session, Int mode) Global Native
Int Function PartnerScene(Form owner, Int token, Actor who, Int generation, Int thread, Int ordinal) Global Native
Function SceneStarted(Int thread) Global Native
Bool Function StopEffortIf(Int token, Int request, Int mode) Global Native
