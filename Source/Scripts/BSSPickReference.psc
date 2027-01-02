Scriptname BSSPickReference extends ObjectReference

Int Property EFFORT_RUNNING = -2 AutoReadOnly
Bool retired

Bool Function OpenFor(BSSCoreController listener, Int id, Actor playerRef, Int level, Int limit)
    ; Never move a practice lock into a shop or another owned cell.
    Cell lockCell = Game.GetFormFromFile(0x00000807, "DeviousMechanics.esp") as Cell
    If !lockCell || GetParentCell() != lockCell
        Return False
    EndIf
    Lock(True)
    SetLockLevel(level)
    If !listener.OwnsPick(Self, id)
        Return False
    EndIf
    Enable()
    If !listener.OwnsPick(Self, id)
        Return False
    EndIf
    If retired || GetParentCell() != lockCell || GetActorOwner() || GetFactionOwner()
        Debug.Trace("[Devious Mechanics] Refusing to activate a misplaced or owned lock.", 1)
        Return False
    EndIf
    If !IsLocked() || UI.IsMenuOpen("Lockpicking Menu") || !listener.CanStillPick() || !listener.OwnsPick(Self,id)
        Return False
    EndIf
    BSSNative.SetPick(id,GetFormID(),limit)
    If BSSNative.Result(id) != EFFORT_RUNNING || !listener.OwnsPick(Self,id)
        Return False
    EndIf
    ; Activation can queue the lockpicking menu without completing the container interaction.
    If !Activate(playerRef)
        Debug.Trace("[Devious Mechanics] Container activation returned false. Waiting for the lockpicking menu.")
    EndIf
    Return True
EndFunction

Function Retire(Bool closeMenu)
    If retired
        Return
    EndIf
    retired = True
    If closeMenu
        BSSNative.ClosePickMenus(GetFormID())
    EndIf
    ; Queue deletion after disabling. No latent Disable() inside the action cleanup.
    DisableNoWait()
    Delete()
EndFunction
