# Devious Mechanics player API

Use the matching BSSNative.psc as a Papyrus compiler import. Leave the PSC, PEX and DLL to the Mechanics installation. The following read-only global functions require Devious Mechanics 1.1.1 or later. They take no actor argument and always describe the player.

| Function | Result |
| --- | --- |
| Float GetPlayerArousal() | Cached arousal from 0 to 100, including a valid zero. Returns 50 before initialization or on invalid data. The normal controller refreshes it even when the meter is disabled. Reading it never polls an arousal framework. |
| Float GetVibrationGainPerSecond(Int aiStrength) | Gross meter gain for integer strength 1 through 5, using the current equipment snapshot, sensitivity, arousal and settings. Works before vibration starts. Returns 0 for all other strengths, a missing or zero multiplier, or a disabled meter. Excludes external channels, resistance and decay. |
| Float GetResistReductionPerSecond() | Positive magnitude of potential reduction at the current base speed and fatigue. Returns 0 with the meter disabled. No key press is required. Does not check eligibility, spend stamina or change fatigue. |

Rates are meter percentage points per second of the meter simulation. It advances with the game's time multiplier and pauses during blocked updates. Actual changes also depend on available stamina, other inputs, caps and scene state. Allow the normal equipment scan to catch up after changing gear. The arousal cache resets on load and is repopulated by the player controller. These queries never start vibration, send events or reserve a scene.

## Example

\`\`\`papyrus
; Packed SKSE plugin version 1.1.1.0
If SKSE.GetPluginVersion("DeviousMechanics") >= 0x01010010
    Float arousal = BSSNative.GetPlayerArousal()
    Float gain = BSSNative.GetVibrationGainPerSecond(3)
    Float reduction = BSSNative.GetResistReductionPerSecond()
    Debug.Trace("Player arousal " + arousal + ", gain " + gain + ", resistance " + reduction)
EndIf
\`\`\`

A zero gain is ambiguous. Use BSSNative.GetSetting("OrgasmEnabled") to check the module separately. Keep the spelling and case of setting keys and stimulation channel names consistent.

## Existing consumers and internal calls

The 44 earlier signatures remain available. SetExternalStimulation sets the final rate on your own named channel. ClearExternalStimulation removes that channel. AddOrgasmProgress applies a final one-time meter delta. Mechanics does not reapply vibration multipliers to either input. Always clear your channel when ending or cancelling your activity.

SetCachedArousal is an internal controller bridge retained for compatibility. Third-party consumers should use GetPlayerArousal. Device keywords, DD vibration notifications, shock context, HUD registration and action reservations also belong to Mechanics. Do not simulate equipment, cache writes or key presses to request predictions.
