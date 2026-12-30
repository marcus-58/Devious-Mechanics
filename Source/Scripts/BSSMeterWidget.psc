Scriptname BSSMeterWidget extends SKI_WidgetBase

Event OnGameReload()
    RequireExtend = False
    Parent.OnGameReload()
EndEvent

Event OnWidgetReset()
    ; Keep DialogueMode available for sHiddenMenus edits without re-registering the widget.
    String[] hudModes = new String[7]
    hudModes[0] = "All"
    hudModes[1] = "StealthMode"
    hudModes[2] = "Swimming"
    hudModes[3] = "HorseMode"
    hudModes[4] = "WarHorseMode"
    hudModes[5] = "DialogueMode"
    hudModes[6] = "MovementDisabled" ; DD disables movement during resist.
    ; Some meters map WarHorseMode to WarhorseMode. Seed only this widget's holder.
    ; Assigning Modes may immediately invoke setModes on a ready widget.
    String root = WidgetRoot
    If root != ""
        UI.SetBool(HUD_MENU, root + "._parent.WarHorseMode", True)
    EndIf
    Modes = hudModes

    HAnchor = "left"
    VAnchor = "top"
    X = BSSNative.GetSetting("MeterX")
    Y = BSSNative.GetSetting("MeterY")
    Alpha = 0.0
    Parent.OnWidgetReset()

    Float[] numberArgs = new Float[6]
    numberArgs[0] = BSSNative.GetSetting("MeterWidth")
    numberArgs[1] = BSSNative.GetSetting("MeterHeight")
    numberArgs[2] = 15149045.0 ; 0xE727F5 (UD Primary)
    numberArgs[3] = 16217599.0 ; 0xF775FF (UD Secondary)
    numberArgs[4] = 16711868.0 ; 0xFF00BC (UD Flash)
    numberArgs[5] = BSSNative.GetOrgasmMeter() / 100.0
    UI.InvokeFloatA(HUD_MENU, WidgetRoot + ".initNumbers", numberArgs)

    String[] stringArgs = new String[1]
    stringArgs[0] = "right"
    UI.InvokeStringA(HUD_MENU, WidgetRoot + ".initStrings", stringArgs)

    UI.Invoke(HUD_MENU, WidgetRoot + ".initCommit")
    BSSNative.SetHudWidgetRoot(WidgetRoot)
EndEvent

String Function GetWidgetSource()
    Return "skyui/meter.swf"
EndFunction

String Function GetWidgetType()
    Return "SKI_MeterWidget"
EndFunction
