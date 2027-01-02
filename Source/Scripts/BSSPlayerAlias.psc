Scriptname BSSPlayerAlias extends BSSWearablePick

Event OnInit()
    ListenForWearChanges()
    (GetOwningQuest() as BSSCoreController).RegisterController()
EndEvent

Event OnPlayerLoadGame()
    ; Retire any pose acquisition before the alias drops its action ticket.
    (GetOwningQuest() as BSSCoreController).ResetAfterLoad()
    ResetWearablePick()
    (GetOwningQuest() as BSSMeterWidget).OnGameReload()
    BSSEscapeWidget display = Game.GetFormFromFile(0x809,"DeviousMechanics.esp") as BSSEscapeWidget
    If display
        display.OnGameReload()
    EndIf
EndEvent

Event OnLocationChange(Location oldLoc, Location newLoc)
    (GetOwningQuest() as BSSCoreController).Sync()
EndEvent
