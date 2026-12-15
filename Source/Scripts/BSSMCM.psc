Scriptname BSSMCM extends SKI_ConfigBase

Event OnConfigInit()
    ModName = "Devious Mechanics"
    BuildPages()
EndEvent

Int Function GetVersion()
    Return 5
EndFunction

Event OnVersionUpdate(Int a_version)
    BuildPages()
EndEvent

Function BuildPages()
    Pages = new String[4]
    Pages[0] = "$BSS_PageStruggle"
    Pages[1] = "$BSS_PageOrgasm"
    Pages[2] = "$BSS_PageHud"
    Pages[3] = "$BSS_PageStatus"
EndFunction

String Function Fixed2(Float value)
    Int scaled = Math.Floor(value * 100.0 + 0.5)
    Int decimalPart = scaled % 100
    String pad = ""
    If decimalPart < 10
        pad = "0"
    EndIf
    Return ((scaled / 100) as String) + "." + pad + decimalPart
EndFunction

Function AddZoneRow(String stateName, String label, Int zone)
    String total = Fixed2(BSSNative.GetZoneSensitivity(zone)) + " / " + Fixed2(BSSNative.GetZoneSensitivityCap(zone))
    String parts = Fixed2(BSSNative.GetZoneGearSensitivity(zone)) + " + " + Fixed2(BSSNative.GetZoneInteractSensitivity(zone))
    AddTextOptionST(stateName, label, "+" + total + " (" + parts + ")", OPTION_FLAG_DISABLED)
EndFunction

String[] Function MeterDisplayOptions()
    String[] choices = new String[3]
    choices[0] = "$BSS_MeterOff"
    choices[1] = "$BSS_MeterOn"
    choices[2] = "$BSS_MeterOnChange"
    Return choices
EndFunction

String Function LibraryStatus()
    Quest library = Game.GetFormFromFile(0xF624, "Devious Devices - Integration.esm") as Quest
    If library
        Int result = BSSMeterEvents.PlayerBinding(library, library.GetAlias(5) as ReferenceAlias)
        If result == 1
            Return "$BSS_RouteReady"
        ElseIf result > 1
            Return "$BSS_RouteMismatch"
        EndIf
    EndIf
    Return "$BSS_RouteUnknown"
EndFunction

Event OnPageReset(String page)
    SetCursorFillMode(TOP_TO_BOTTOM)
    If page == Pages[0] || page == ""
        SetCursorPosition(0)
        AddHeaderOption("$BSS_HdrStruggleTiming")
        AddSliderOptionST("StruggleStaminaCost", "$BSC_StruggleStaminaCost", BSSNative.GetSetting("StruggleStaminaCost"), "{1} /s")
        AddSliderOptionST("RecoveryPercent", "$BSC_RecoveryPercent", BSSNative.GetSetting("RecoveryPercent"), "{0}%")
        AddSliderOptionST("StruggleRollInterval", "$BSC_StruggleRollInterval", BSSNative.GetSetting("StruggleRollInterval"), "{2} s")
        AddSliderOptionST("KeySeconds", "$BSC_KeySeconds", BSSNative.GetSetting("KeySeconds"), "{0} s")
        AddSliderOptionST("SearchSeconds", "$BSC_SearchSeconds", BSSNative.GetSetting("SearchSeconds"), "{0} s")
        SetCursorPosition(1)
        AddHeaderOption("$BSS_HdrControls")
        AddKeyMapOptionST("CancelKey", "$BSC_CancelKey", BSSNative.GetSetting("CancelKey") as Int)
        AddEmptyOption()
        AddHeaderOption("$BSS_MaintenanceHeader")
        AddTextOptionST("ReloadIniConfig", "$BSS_ReloadIni", "$BSS_ReloadButton")
        AddTextOptionST("ResetAllDefaults", "$BSS_ResetDefaults", "$BSS_ResetButton")
    ElseIf page == Pages[1]
        SetCursorPosition(0)
        AddHeaderOption("$BSS_HdrOrgasmCore")
        AddToggleOptionST("OrgasmEnabled", "$BSC_OrgasmEnabled", BSSNative.GetSetting("OrgasmEnabled") > 0.0)
        AddSliderOptionST("IncreaseBaseSpeed", "$BSC_IncreaseBaseSpeed", BSSNative.GetSetting("IncreaseBaseSpeed"), "{2} /s")
        AddSliderOptionST("NaturalDecaySpeed", "$BSC_NaturalDecaySpeed", BSSNative.GetSetting("NaturalDecaySpeed"), "{1} /s")
        AddSliderOptionST("DecayFloorMax", "$BSC_DecayFloorMax", BSSNative.GetSetting("DecayFloorMax"), "{0}%")
        SetCursorPosition(1)
        AddHeaderOption("$BSS_HdrActiveResist")
        AddKeyMapOptionST("ResistKey", "$BSC_ResistKey", BSSNative.GetSetting("ResistKey") as Int)
        AddSliderOptionST("ResistStaminaCost", "$BSC_ResistStaminaCost", BSSNative.GetSetting("ResistStaminaCost"), "{1} /s")
        AddSliderOptionST("ResistBaseSpeed", "$BSC_ResistBaseSpeed", BSSNative.GetSetting("ResistBaseSpeed"), "{1} /s")
        AddSliderOptionST("ResistEfficiencyMin", "$BSC_ResistEfficiencyMin", BSSNative.GetSetting("ResistEfficiencyMin"), "{2}x")
        AddSliderOptionST("ResistHalfLifeSeconds", "$BSC_ResistHalfLifeSeconds", BSSNative.GetSetting("ResistHalfLifeSeconds"), "{0} s")
    ElseIf page == Pages[2]
        SetCursorPosition(0)
        AddHeaderOption("$BSS_HudHeader")
        String[] displayModes = MeterDisplayOptions()
        Int displayFlags = OPTION_FLAG_NONE
        If BSSNative.GetSetting("OrgasmEnabled") == 0.0
            displayFlags = OPTION_FLAG_DISABLED
        EndIf
        AddMenuOptionST("MeterDisplayMode", "$BSC_MeterDisplayMode", displayModes[BSSNative.GetSetting("MeterDisplayMode") as Int], displayFlags)
        AddToggleOptionST("MeterVertical", "$BSC_MeterVertical", BSSNative.GetSetting("MeterVertical") > 0.0)
        AddSliderOptionST("MeterX", "$BSC_MeterX", BSSNative.GetSetting("MeterX"), "{0} px")
        AddSliderOptionST("MeterY", "$BSC_MeterY", BSSNative.GetSetting("MeterY"), "{0} px")
        AddSliderOptionST("MeterWidth", "$BSC_MeterWidth", BSSNative.GetSetting("MeterWidth"), "{0} px")
        AddSliderOptionST("MeterHeight", "$BSC_MeterHeight", BSSNative.GetSetting("MeterHeight"), "{0} px")
        SetCursorPosition(1)
        AddHeaderOption("$BSS_HdrHudPresets")
        AddTextOptionST("PresetLeftVertical", "$BSS_PresetLeftVertical", "$BSS_ApplyButton")
        AddTextOptionST("PresetRightHorizontal", "$BSS_PresetRightHorizontal", "$BSS_ApplyButton")
    ElseIf page == Pages[3]
        SetCursorPosition(0)
        AddHeaderOption("$BSS_StatusOverviewHeader")
        AddTextOptionST("StatOrgasmMeter", "$BSS_StatusOrgasmMeter", Fixed2(BSSNative.GetOrgasmMeter()) + "%", OPTION_FLAG_DISABLED)
        AddTextOptionST("StatSensitivity", "$BSS_StatusSensitivity", Fixed2(BSSNative.GetSensitivity()) + "x", OPTION_FLAG_DISABLED)
        AddTextOptionST("StatVibratorMult", "$BSS_StatusVibratorMult", Fixed2(BSSNative.GetVibratorMultiplier()) + "x", OPTION_FLAG_DISABLED)
        AddTextOptionST("StatResistEff", "$BSS_StatusResistEff", Fixed2(100.0 * BSSNative.GetResistEfficiency()) + "%", OPTION_FLAG_DISABLED)
        AddTextOptionST("StatMenu", "$BSS_StatusMenu", BSSPickNative.MenuStatus(), OPTION_FLAG_DISABLED)
        AddTextOptionST("StatLibrary", "$BSS_StatusLibrary", LibraryStatus(), OPTION_FLAG_DISABLED)
        AddTextOptionST("StatIniConfig", "$BSS_StatusIniConfig", BSSNative.GetIniStatus(), OPTION_FLAG_DISABLED)
        SetCursorPosition(1)
        AddHeaderOption("$BSS_StatusZonesHeader")
        AddZoneRow("StatZone0", "$BSS_ZoneVaginal", 0)
        AddZoneRow("StatZone1", "$BSS_ZoneGenital", 1)
        AddZoneRow("StatZone2", "$BSS_ZoneBreast", 2)
        AddZoneRow("StatZone3", "$BSS_ZoneAnal", 3)
        AddZoneRow("StatZone4", "$BSS_ZoneMouth", 4)
        AddZoneRow("StatZone5", "$BSS_ZoneEye", 5)
    EndIf
EndEvent

State ResetAllDefaults
    Event OnSelectST()
        If ShowMessage("$BSS_ResetConfirm", True, "$Yes", "$No")
            BSSNative.ResetDefaults()
            ForcePageReset()
        EndIf
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpResetDefaults")
    EndEvent
EndState

State StruggleStaminaCost
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("StruggleStaminaCost"))
        SetSliderDialogDefaultValue(10.0)
        SetSliderDialogRange(1,50)
        SetSliderDialogInterval(1)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("StruggleStaminaCost",value)
        SetSliderOptionValueST(value,"{1}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("StruggleStaminaCost",10.0)
        SetSliderOptionValueST(10.0,"{1}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpStruggleStamina")
    EndEvent
EndState

State RecoveryPercent
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("RecoveryPercent"))
        SetSliderDialogDefaultValue(50.0)
        SetSliderDialogRange(10,100)
        SetSliderDialogInterval(1)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("RecoveryPercent",value)
        SetSliderOptionValueST(value,"{0}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("RecoveryPercent",50.0)
        SetSliderOptionValueST(50.0,"{0}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpRecoveryPercent")
    EndEvent
EndState

State KeySeconds
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("KeySeconds"))
        SetSliderDialogDefaultValue(10.0)
        SetSliderDialogRange(1,60)
        SetSliderDialogInterval(1)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("KeySeconds",value)
        SetSliderOptionValueST(value,"{0}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("KeySeconds",10.0)
        SetSliderOptionValueST(10.0,"{0}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpKeySeconds")
    EndEvent
EndState

State SearchSeconds
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("SearchSeconds"))
        SetSliderDialogDefaultValue(10.0)
        SetSliderDialogRange(1,60)
        SetSliderDialogInterval(1)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("SearchSeconds",value)
        SetSliderOptionValueST(value,"{0}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("SearchSeconds",10.0)
        SetSliderOptionValueST(10.0,"{0}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpSearchSeconds")
    EndEvent
EndState

State StruggleRollInterval
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("StruggleRollInterval"))
        SetSliderDialogDefaultValue(0.2)
        SetSliderDialogRange(0.1,1)
        SetSliderDialogInterval(0.1)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("StruggleRollInterval",value)
        SetSliderOptionValueST(value,"{2}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("StruggleRollInterval",0.2)
        SetSliderOptionValueST(0.2,"{2}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpRollInterval")
    EndEvent
EndState

State CancelKey
    Event OnKeyMapChangeST(Int code, String conflict, String otherMod)
        If code >= 0
            BSSNative.SetSetting("CancelKey",code)
            SetKeyMapOptionValueST(code)
        EndIf
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("CancelKey",14.0)
        SetKeyMapOptionValueST(14)
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpCancelKey")
    EndEvent
EndState

State OrgasmEnabled
    Event OnSelectST()
        Bool enabled = BSSNative.GetSetting("OrgasmEnabled") == 0.0
        BSSNative.SetSetting("OrgasmEnabled",enabled as Int)
        SetToggleOptionValueST(enabled)
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("OrgasmEnabled",1.0)
        SetToggleOptionValueST(True)
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpOrgasmEnabled")
    EndEvent
EndState

State ResistKey
    Event OnKeyMapChangeST(Int code, String conflict, String otherMod)
        If code >= 0
            BSSNative.SetSetting("ResistKey",code)
            SetKeyMapOptionValueST(code)
        EndIf
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("ResistKey",34.0)
        SetKeyMapOptionValueST(34)
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpResistKey")
    EndEvent
EndState

State ResistStaminaCost
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("ResistStaminaCost"))
        SetSliderDialogDefaultValue(2.5)
        SetSliderDialogRange(0,50)
        SetSliderDialogInterval(0.5)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("ResistStaminaCost",value)
        SetSliderOptionValueST(value,"{1}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("ResistStaminaCost",2.5)
        SetSliderOptionValueST(2.5,"{1}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpResistStaminaCost")
    EndEvent
EndState

State IncreaseBaseSpeed
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("IncreaseBaseSpeed"))
        SetSliderDialogDefaultValue(0.80)
        SetSliderDialogRange(0.1,10)
        SetSliderDialogInterval(0.05)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("IncreaseBaseSpeed",value)
        SetSliderOptionValueST(value,"{2}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("IncreaseBaseSpeed",0.80)
        SetSliderOptionValueST(0.80,"{2}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpIncreaseBaseSpeed")
    EndEvent
EndState

State ResistBaseSpeed
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("ResistBaseSpeed"))
        SetSliderDialogDefaultValue(6.5)
        SetSliderDialogRange(1,30)
        SetSliderDialogInterval(0.5)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("ResistBaseSpeed",value)
        SetSliderOptionValueST(value,"{1}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("ResistBaseSpeed",6.5)
        SetSliderOptionValueST(6.5,"{1}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpResistBaseSpeed")
    EndEvent
EndState

State ResistEfficiencyMin
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("ResistEfficiencyMin"))
        SetSliderDialogDefaultValue(0.8)
        SetSliderDialogRange(0.1,1)
        SetSliderDialogInterval(0.02)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("ResistEfficiencyMin",value)
        SetSliderOptionValueST(value,"{2}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("ResistEfficiencyMin",0.8)
        SetSliderOptionValueST(0.8,"{2}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpResistEfficiencyMin")
    EndEvent
EndState

State ResistHalfLifeSeconds
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("ResistHalfLifeSeconds"))
        SetSliderDialogDefaultValue(30.0)
        SetSliderDialogRange(5,180)
        SetSliderDialogInterval(5)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("ResistHalfLifeSeconds",value)
        SetSliderOptionValueST(value,"{0}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("ResistHalfLifeSeconds",30.0)
        SetSliderOptionValueST(30.0,"{0}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpResistHalfLife")
    EndEvent
EndState

State NaturalDecaySpeed
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("NaturalDecaySpeed"))
        SetSliderDialogDefaultValue(2.0)
        SetSliderDialogRange(0.1,20)
        SetSliderDialogInterval(0.1)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("NaturalDecaySpeed",value)
        SetSliderOptionValueST(value,"{1}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("NaturalDecaySpeed",2.0)
        SetSliderOptionValueST(2.0,"{1}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpNaturalDecaySpeed")
    EndEvent
EndState

State DecayFloorMax
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("DecayFloorMax"))
        SetSliderDialogDefaultValue(40.0)
        SetSliderDialogRange(0,80)
        SetSliderDialogInterval(1)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("DecayFloorMax",value)
        SetSliderOptionValueST(value,"{0}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("DecayFloorMax",40.0)
        SetSliderOptionValueST(40.0,"{0}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpDecayFloorMax")
    EndEvent
EndState

State MeterDisplayMode
    Event OnMenuOpenST()
        SetMenuDialogOptions(MeterDisplayOptions())
        SetMenuDialogStartIndex(BSSNative.GetSetting("MeterDisplayMode") as Int)
        SetMenuDialogDefaultIndex(2)
    EndEvent

    Event OnMenuAcceptST(Int index)
        String[] choices = MeterDisplayOptions()
        If index >= 0 && index < choices.Length && BSSNative.GetSetting("OrgasmEnabled") != 0.0
            BSSNative.SetSetting("MeterDisplayMode", index as Float)
            SetMenuOptionValueST(choices[index])
        EndIf
    EndEvent

    Event OnDefaultST()
        OnMenuAcceptST(2)
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpMeterDisplayMode")
    EndEvent
EndState

State MeterVertical
    Event OnSelectST()
        Bool vertical = BSSNative.GetSetting("MeterVertical") == 0.0
        BSSNative.SetSetting("MeterVertical",vertical as Int)
        SetToggleOptionValueST(vertical)
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("MeterVertical",1.0)
        SetToggleOptionValueST(True)
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpMeterVertical")
    EndEvent
EndState

State PresetLeftVertical
    Event OnSelectST()
        BSSNative.SetSetting("MeterVertical",1.0)
        BSSNative.SetSetting("MeterX",38.0)
        BSSNative.SetSetting("MeterY",540.0)
        BSSNative.SetSetting("MeterWidth",160.0)
        BSSNative.SetSetting("MeterHeight",18.0)
        ForcePageReset()
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpPresetLeftVertical")
    EndEvent
EndState

State PresetRightHorizontal
    Event OnSelectST()
        BSSNative.SetSetting("MeterVertical",0.0)
        BSSNative.SetSetting("MeterX",1120.0)
        BSSNative.SetSetting("MeterY",648.0)
        BSSNative.SetSetting("MeterWidth",220.0)
        BSSNative.SetSetting("MeterHeight",18.0)
        ForcePageReset()
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpPresetRightHorizontal")
    EndEvent
EndState

State MeterX
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("MeterX"))
        SetSliderDialogDefaultValue(38.0)
        SetSliderDialogRange(0,1280)
        SetSliderDialogInterval(2)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("MeterX",value)
        SetSliderOptionValueST(value,"{0}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("MeterX",38.0)
        SetSliderOptionValueST(38.0,"{0}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpMeterX")
    EndEvent
EndState

State MeterY
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("MeterY"))
        SetSliderDialogDefaultValue(540.0)
        SetSliderDialogRange(0,720)
        SetSliderDialogInterval(2)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("MeterY",value)
        SetSliderOptionValueST(value,"{0}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("MeterY",540.0)
        SetSliderOptionValueST(540.0,"{0}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpMeterY")
    EndEvent
EndState

State MeterWidth
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("MeterWidth"))
        SetSliderDialogDefaultValue(160.0)
        SetSliderDialogRange(80,500)
        SetSliderDialogInterval(5)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("MeterWidth",value)
        SetSliderOptionValueST(value,"{0}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("MeterWidth",160.0)
        SetSliderOptionValueST(160.0,"{0}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpMeterWidth")
    EndEvent
EndState

State MeterHeight
    Event OnSliderOpenST()
        SetSliderDialogStartValue(BSSNative.GetSetting("MeterHeight"))
        SetSliderDialogDefaultValue(18.0)
        SetSliderDialogRange(8,48)
        SetSliderDialogInterval(1)
    EndEvent
    Event OnSliderAcceptST(Float value)
        BSSNative.SetSetting("MeterHeight",value)
        SetSliderOptionValueST(value,"{0}")
    EndEvent
    Event OnDefaultST()
        BSSNative.SetSetting("MeterHeight",18.0)
        SetSliderOptionValueST(18.0,"{0}")
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpMeterHeight")
    EndEvent
EndState

State ReloadIniConfig
    Event OnSelectST()
        BSSNative.ReloadIni()
        ShowMessage("DeviousMechanics.ini: " + BSSNative.GetIniStatus(), False)
        ForcePageReset()
    EndEvent

    Event OnHighlightST()
        SetInfoText("$BSS_HelpReloadIni")
    EndEvent
EndState

State StatOrgasmMeter
    Event OnHighlightST()
        SetInfoText("$BSS_HelpStatMeter")
    EndEvent
EndState

State StatSensitivity
    Event OnHighlightST()
        SetInfoText("$BSS_HelpStatSensitivity")
    EndEvent
EndState

State StatVibratorMult
    Event OnHighlightST()
        SetInfoText("$BSS_HelpStatVibratorMult")
    EndEvent
EndState

State StatResistEff
    Event OnHighlightST()
        SetInfoText("$BSS_HelpStatResistEff")
    EndEvent
EndState

State StatMenu
    Event OnHighlightST()
        SetInfoText("$BSS_HelpStatMenu")
    EndEvent
EndState

State StatLibrary
    Event OnHighlightST()
        SetInfoText("$BSS_HelpStatLibrary")
    EndEvent
EndState

State StatIniConfig
    Event OnHighlightST()
        SetInfoText("$BSS_HelpStatIni")
    EndEvent
EndState

State StatZone0
    Event OnHighlightST()
        SetInfoText("$BSS_HelpStatZone")
    EndEvent
EndState

State StatZone1
    Event OnHighlightST()
        SetInfoText("$BSS_HelpStatZone")
    EndEvent
EndState

State StatZone2
    Event OnHighlightST()
        SetInfoText("$BSS_HelpStatZone")
    EndEvent
EndState

State StatZone3
    Event OnHighlightST()
        SetInfoText("$BSS_HelpStatZone")
    EndEvent
EndState

State StatZone4
    Event OnHighlightST()
        SetInfoText("$BSS_HelpStatZone")
    EndEvent
EndState

State StatZone5
    Event OnHighlightST()
        SetInfoText("$BSS_HelpStatZone")
    EndEvent
EndState
