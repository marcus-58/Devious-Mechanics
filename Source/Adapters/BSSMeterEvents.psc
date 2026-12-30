Scriptname BSSMeterEvents Hidden

; Controller-only routing. BSSNative stays compatible with existing callers.
Function SceneOrgasm(Int threadID, Bool separate) Global Native
Function ExpectDeviceEcho() Global Native
Function DeviceOrgasm(Bool fromDefaultCall) Global Native
Int Function PlayerBinding(Quest library, ReferenceAlias playerAlias) Global Native
Function Ready() Global Native

; Internal DD bridge. No script callback or Wait inside native ownership changes.
Bool Function PresentPulse(Quest library, Int token, Actor who, Int request, Faction rankFaction, Sound clip, Float volume, String actorName, Bool restoring, Float[] records) Global Native
Bool Function ReplacePulse(Quest library, Actor who, Faction rankFaction, Bool stopping, Int duration, Float[] records) Global Native
Function EndPulse(Actor who, Int request, Bool replaced) Global Native
Function CancelPairPulses(Quest library, Int token, Actor who, Faction rankFaction, Float[] records) Global Native
Function CheckPulseRanks() Global Native
