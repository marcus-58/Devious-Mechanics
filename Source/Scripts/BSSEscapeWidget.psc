Scriptname BSSEscapeWidget extends SKI_WidgetBase

Event OnGameReload()
    RequireExtend = False
    Parent.OnGameReload()
EndEvent

Event OnWidgetReset()
    String[] displayModes = new String[3]
    displayModes[0] = "All"
    displayModes[1] = "StealthMode"
    displayModes[2] = "MovementDisabled"
    Modes = displayModes
    HAnchor = "left"
    VAnchor = "top"
    X = 0
    Y = 0
    Alpha = 100
    Parent.OnWidgetReset()
    BSSPickNative.SetEscapeRoot(WidgetRoot)
EndEvent

String Function GetWidgetSource()
    Return "DeviousMechanics/EscapeHUD.swf"
EndFunction

String Function GetWidgetType()
    Return "BSSEscapeWidget"
EndFunction
