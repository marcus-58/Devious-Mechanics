Scriptname BSSOSLBridge Hidden

; Called only for an active OSL installation. Preserve the v1.0 float getter.
Float Function ReadArousal(Actor who) Global
    Return OSLAroused_ModInterface.GetArousal(who)
EndFunction
