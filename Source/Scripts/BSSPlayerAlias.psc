Scriptname BSSPlayerAlias extends BSSWearablePick

Event OnInit()
    ListenForWearChanges()
    (GetOwningQuest() as BSSCoreController).RegisterController()
EndEvent

Event OnPlayerLoadGame()
    ResetWearablePick()
    (GetOwningQuest() as BSSCoreController).ResetAfterLoad()
    (GetOwningQuest() as BSSMeterWidget).OnGameReload()
EndEvent

Event OnLocationChange(Location oldLoc, Location newLoc)
    (GetOwningQuest() as BSSCoreController).Sync()
EndEvent
