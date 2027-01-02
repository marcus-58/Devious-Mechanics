# Devious Mechanics player and paired actor API

## Wearable escape modes (1.3.0)

Active mode selects one standard wearable and one action. Selection reserves no action and clears on load, switching to Auto or losing the selected device. Struggle and Cut send `BSS_WornStruggleStarted` once per live effort with its negative ID. A return stroke stays in that effort. Struggle and both Cut inputs use the last confirmed HUD marker. Pick reveals its target on entry and hands a successful search to the native lock interface. Selection is free and leaves regeneration alone. Starting a search requires a budget of at least one second at that mode's Pick rate. The search costs no stamina but pauses regeneration through the handoff. Resistance keeps its own cost. The native lock checks the remaining budget again using the same rate, divisor and current modifier.

Unlock and Untie share timing and stamina settings. A key opens one lock per completed effort. Untying a keyless restraint consumes no key and cannot jam a lock. A successful repair clears the selection and jam, preserving opened locks. Only confirmed device removal produces an escape receipt. Furniture keeps its existing Auto paths. `IsRecoveryGateActive` remains callable and returns false.

The five rates per mode use the prefixes `Active` and `Auto` with `StruggleCost`, `CutCost`, `PickCost`, `RepairCost` and `KeyCost`. Missing Auto rates inherit the old shared configuration value when present. The legacy `StruggleStaminaCost` accessor addresses Auto Struggle. Existing `KeySeconds` and `SearchSeconds` configure Auto. Active uses `ActiveKeySeconds` and `ActiveSearchSeconds`. Paired attempts retain their original request and claim modes. The selected probability method uses the matching Auto rate and the existing NPC bounds. `ActivePickBreakCost` and `AutoPickBreakCost` apply once per broken pick in a Mechanics-managed player lock. They do not change the minimum time budget or NPC efforts.

## Wearable escape (1.2.0.3)

The DD player menu uses `BaseEscapeChance` for Struggle and `CutDeviceEscapeChance` for Cut Open. Both share the existing real-time effort, `BSS_WornStruggleStarted` event and confirmed removal path.

For `BSSDeviceLibrary.EscapeMethod`, route 2 means at least one of those chances is positive. A paired actor starting that route uses the higher chance, preferring Struggle on ties. The start call returns the effort ID. Free removal still takes priority and simulated picking is considered only when neither probability is positive.

## Equipment queries (1.2.0.2)

The matching Playtime build checks packed version 0x01020002, the DD adapter and pairapi 6. Earlier version notes below describe the builds that introduced each feature. All 67 BSSNative declarations remain available. No field has been added to SavedMeter or SavedPair.

- ActorMetric with key effective returns the equipped source count when the current equipment weight is positive and zero otherwise. For a fresh physical count, sources still requests an immediate equipment update, even when weights are zero.
- ActorMetric with key limited reads forced edge and shock-on-full from the last equipment update including base enchantment effects, then checks live denial and active magic. The original blocked field remains a direct check. The two new fields reject stale or zero bindings, other actors, restoring pairs and uninitialized equipment with -1. Neither field forces another inventory read. Use the actual start and confirmation receipts to decide whether a pulse was accepted.
- BSSDeviceLibrary.EquipmentAPI identifies the matching adapter. LayerBlocks retains the no-layer and no-opening fast paths. WornLayerBlocks tests each matching worn armor independently. A missing layer after the initial positive check cannot grant access. DeviceChannel still returns -1, 0 or 1.
- PartnerIdleDue only checks the next opportunity. PartnerIdleSeconds still consumes the opportunity and owns the random roll and duration.

Use the matching BSSNative.psc as a Papyrus compiler import. Leave the PSC, PEX and DLL to the Mechanics installation. The following read-only global functions require Devious Mechanics 1.1.1 or later. They take no actor argument and always describe the player.

| Function | Result |
| --- | --- |
| Float GetPlayerArousal() | Cached arousal from 0 to 100, including a valid zero. Returns 50 before initialization or on invalid data. The normal controller refreshes it even when the meter is disabled. Reading it never polls an arousal framework. |
| Float GetVibrationGainPerSecond(Int aiStrength) | Gross meter gain for integer strength 1 through 5, using the current equipment snapshot, sensitivity, arousal and settings. Works before vibration starts. Returns 0 for all other strengths, a missing or zero multiplier, or a disabled meter. Excludes external channels, resistance and decay. |
| Float GetResistReductionPerSecond() | Positive magnitude of potential reduction at the current base speed and fatigue. Returns 0 with the meter disabled. No key press is required. Does not check eligibility, spend stamina or change fatigue. |

Rates are meter percentage points per second of the meter simulation. It advances with the game's time multiplier and pauses during blocked updates. Actual changes also depend on available stamina, other inputs, caps and scene state. Allow the normal equipment scan to catch up after changing gear. The arousal cache resets on load and is repopulated by the player controller. These queries never start vibration, send events or reserve a scene.

## Example

```papyrus
; Packed SKSE plugin version 1.1.1.0
If SKSE.GetPluginVersion("DeviousMechanics") >= 0x01010010
    Float arousal = BSSNative.GetPlayerArousal()
    Float gain = BSSNative.GetVibrationGainPerSecond(3)
    Float reduction = BSSNative.GetResistReductionPerSecond()
    Debug.Trace("Player arousal " + arousal + ", gain " + gain + ", resistance " + reduction)
EndIf
```

A zero gain is ambiguous. Use BSSNative.GetSetting("OrgasmEnabled") to check the module separately. Keep the spelling and case of setting keys and stimulation channel names consistent.

## Existing consumers and internal calls

The 44 earlier signatures remain available. SetExternalStimulation sets the final rate on your own named channel. ClearExternalStimulation removes that channel. AddOrgasmProgress applies a final one-time meter delta. Mechanics does not reapply vibration multipliers to either input. Always clear your channel when ending or cancelling your activity.

SetCachedArousal is an internal controller bridge retained for compatibility. Third-party consumers should use GetPlayerArousal. Device keywords, DD vibration notifications, shock context, HUD registration and action reservations also belong to Mechanics. Do not simulate equipment, cache writes or key presses to request predictions.

## 1.2.0 paired actor API

Requires packed version 0x01020000. The original 47 declarations, player callbacks and BSS1 version 2 save layout are unchanged. Sixteen paired actor and scene functions are preserved. StopEffortIf and PartnerTouch are part of the current contract. See Source/Scripts/BSSNative.psc and Source/Release/BSSNative.api. Check flatTouch before using PartnerTouch. Use the matching BSSNative and BSSDeviceLibrary compiler imports. Do not ship either in a consumer mod. The loader accepts BSS1 v1 (9 bytes) and v2 (33 bytes). Paired sessions use BSS1 v3. Runtime leases and request IDs are transient.

1. Check that the actor is an eligible adult follower, both participants are available, and the DD library casts to BSSDeviceLibrary. Call BSSNative.BindPartner(owner, who) with your quest as owner. A positive lease is required. A second bind returns zero. TrackedPartner() returns the current Actor or None. The lease is a capability, keep it private. ReleasePartner(owner, lease) checks both inputs. Repeated and stale releases fail without changing a later binding.
2. ActorMetric(lease, who, key, index) accepts the player or the bound actor and returns -1 for unknown fields or stale leases. Field names are ASCII case-insensitive. Strength is 0 while idle and 1 to 5 during a pulse. The fields level, arousal, weight, sensitivity, zone (index 0 to 5), gain (strength 1 to 5), resist, stamina (fraction), cost (mode 0 resistance, 1 struggle, 2 simulated pick), strength, resisting, busy, cooldown, blocked, interrupted and elapsed are read-only. Elapsed, interrupted and effort (current effort ID) refer to the binding. Elapsed advances on unblocked partner updates while loaded. Cost modes are query indices, distinct from PartnerEffort commands. Blocked covers denial, forced edging and shock on full. The finishes, edges and starts counters observe actual settlements and resistance transitions. Snapshot at the beginning of a challenge and compare deltas. CachePartnerArousal is an internal bridge. Zero is valid. DD pressure globals remain player-only.
3. Use library.BeginOwnedPulse(lease, who, power, seconds, minimumRate) with 1 to 5 power, 1 to 126 seconds and a zero floor for ordinary pulses. A positive request means started. The optional floor adds only a shortfall against the initial equipment prediction. The library owns both native startup calls. PulseStatus(request, who) returns 1 active, 2 finished, 3 during restore, 4 provisionally reserved, -1 cancelled or -2 stale/unknown. Only the last stopped ID is retained. Use library.EndOwnedPulse(who, request) for stop and before release to clear audio and the DD rank. A normal DD replacement cancels the old pulse. DD names never serve as authorization.
4. library.DirectedShock(lease, who, kind) uses -1 or -2 for explicitly punitive light or heavy input. Positive 1 and 2 respect ElectroStim. False means refused, including cooldown. It applies the native change once before the spell. ApplyStimulus with kind 0 takes a zone, base amount and sensitivity increment. It returns the accepted request ID or zero. All scaling stays in Mechanics.
5. library.EscapeMethod(who, inventoryArmor, True) inspects a candidate. With planning false it requires actual wear and access. Results are 0 unavailable, 1 free removal, 2 probability effort or 3 simulated lock. After a 2 or 3, call again with planning false and the lease to start one attempt and obtain the effort ID. EffortResult(lease, id) returns -2 running, -1 interrupted/stale, 0 exhausted or 1 successful. PartnerEffort(lease, 0, 0, 0) retires effort and resistance. Command modes 1 and 2 are the struggle and simulated lock requests used by EscapeMethod. Command mode 3 requests resistance. Check resisting for the actual state. A successful attempt alone does not remove an item. Recheck wear, access and session before applying removal. No inventory tools or player menus are involved. EscapeRevision on the library changes after confirmed player wearable menu removal during a binding in BSSWearablePick.RemoveAndConfirm. An equip event alone proves nothing.
6. BSS_Partner uses the actor as sender, kind as string and the stimulus request as the numeric argument for orgasm, edge, shock or fullShock. The lowercase resist and release transitions use the binding ID. Check sender and ID. Count settlements via counter deltas to tolerate multiple finishes from a sustained request. The partner has no global HUD takeover or player input. Playtime uses counter deltas for verdicts. Exact follower metrics are available on its MCM Debug page. Its standard menus show actionable progress and qualitative cues.

7. After binding, require ActorMetric(token, who, "pairapi") >= 6 for Playtime 2.0.0. Earlier development DLLs can report the same packed version and return 4, 3 or -1 for this key. Check this on entry and recovery. Use the matching BSSDeviceLibrary and native DLL together. ActorMetric(token, who, "sources") refreshes the worn armor scan and returns the number of vibrating armors including effect keywords. It is independent of configured slot weights.
8. PartnerHold(token, kind, request = 0) returns a positive handle or 0 on refusal. Kind 0 acquires a follower natural-decay hold. It contributes no gain and does not block other effects. Kind 1 scopes the CustomMenu pause to this binding's wheel and covers both actors, action costs and signal clocks. Pass the same kind and positive handle to release. Kind 2 takes an active follower pulse ID and arms a kind 0 hold for its normal completion. It returns that ID as the handle. On pulse stop, release commanded resistance immediately. Cancellation discards the armed hold. Release either an armed or acquired decay hold with kind 0 and its exact handle. Stale releases fail. Release clears all holds. Loading restores an armed or active decay hold with a new handle. Wheel holds expire.
9. PartnerProbe(token, who, zone, points, bonus, maximize) accepts only the bound follower. A positive receipt applies the specified final points once, without scaling, and raises the interaction contribution by bonus or to the configured zone cap. Existing equipment and total caps still apply. Returns 0 without mutation for invalid inputs, unsafe or occupied states and requests that would reach 100 before a final pulse. ApplyStimulus keeps its existing scaled behavior.

Stop owned pulses and effort before releasing a binding. The DD layer owns audio, vibration ranks and start/stop notifications. The consumer owns its animation, equipment and quest cleanup. Releasing a token alone cannot unwind these side effects. On load, recover with the handshake below. Never bind over a restored pair.

### Checking the source of a result

That earlier build kept pairapi 5 and the 63 native signatures. The following two read-only ActorMetric keys return -1 on earlier builds. Use the matching DLL and DD bridge.

- `effectkind` describes the most recently accepted effect for this actor and binding. Values are 0 for no evidence, 1 for ConfirmPulse, 2 for a scaled ApplyStimulus, 3 for a shock and 4 for PartnerProbe. Reserve, reject and cancel leave the previous receipt intact. Serialize operations per actor. Match the current session, participant, operation and phase, require exactly one increment over the pre-command effects snapshot, and compare its kind. Also check the returned ID and pulse or lastpulse for a vibration. A counter change by itself gives no ownership. A later effect can supersede the stored evidence.
- `finishpulse` returns the runtime pulse ID responsible for the most recent meter finish on this actor when the integrating tick had a positive vibration input and no other positive channel. A pre-existing full meter, delayed settlement, mixed positive input, new binding or load yields 0. A pulse can already be complete when read. Match both the new finishes delta and the actual current request before attributing a result. This field records the crossing tick only. It supplies no ordering between different actors.
- `library.ConfirmedEscape(revision, follower, inventory)` checks the exact inventory armor and current follower against one confirmed player menu removal since the supplied prior EscapeRevision. Check actual wear and the item's role separately. A different removal, several intervening revisions, missing witness or changed follower yield false. Only BSSWearablePick calls RecordEscape after the rendered armor is unequipped and absent.

## Partner presentation and timing in 1.2.0

- Int library.DefaultVibrationSeconds() samples the same inclusive 5 to 20 second range used by the default DD vibration path. Store the result once per request. Spell-linked durations can depend on cast cost.
- Bool library.PartnerCovered(Actor who, Int zone) checks the tracked follower using DD permissions and worn keywords. Indices 0 through 5 are vaginal, external genital, breast, anal, oral and eyes. The result selects presentation only. Always check the binding and require a positive ApplyStimulus receipt first.
- Bool library.DeviceAccessible(Actor who, Keyword slot) checks physical access for a player or follower during device insertion, removal and recovery. Each worn belt must allow the corresponding plug channel. A belt blocks genital piercings even with a plug opening. Every bra must allow nipple piercings. Other slots still require the caller's item, ownership and availability checks. EscapeMethod additionally checks hands and escape restrictions. PartnerCovered checks touch separately, including suits for external contact. Install the matching BSSDeviceLibrary script with this Playtime revision. The native pairapi remains 5.
- String library.PartnerIdle(Actor who, Armor item, String reaction) selects a DD animation event for the tracked follower. Struggle requires the inventory device and prefers its hobble-specific list when applicable. Horny, Edged, Orgasm and OutOfBreath use DD selection. An empty result means no event. The caller checks scene safety and owns playback and cleanup. This query never spends stamina, starts an escape attempt or settles a meter event.

For Dom play, Playtime requires both actors to have loaded 3D and to be within
[Minigames] fPairDistance (default 2048, range 2048–10000). Indoors they must share a
valid cell. Outdoors they must share a valid worldspace, so adjacent exterior cells
are allowed. Sub play uses its own fDomNearbyDistance.

In Playtime 2.0.0, distance alone does not request ResumePartner mode 2. Playtime checks
proximity for new interactions. Public Play closes visitor registration while away
and allows an active round to resolve under the existing pair clock. Engine
availability, explicit holds, combat and interruption checks still apply.

When the pair clock advances, PartnerEffort modes 1 and 2 continue through ordinary
dialogue and other non-pausing menus. Player action and input guards remain
independent. Playtime decides when a queued command may execute after the page
closes. The paired API and save layout are unchanged.
Unresolved Dom Escape Wager and Edge Gamble end without a winner on separation. Ordinary separation has no automatic loss or 15-second timeout. Player actions and the independent player meter continue during mode 2. After load the player meter resumes when its own context is ready. The player can struggle, pick and cancel independently of the binding. A held paired signal contributes no gain, floor or finish credit until its duration can advance. A loaded, eligible follower resumes after binding reconciliation even outside interaction range. Proximity still gates new interactions in the consumer. Combat, death, lost references and a disabled meter require separate handling. Revalidate the actor before continuing.

Use `library.BlocksDevice(rendered, slot)` to preview whether one proposed outer renderer would block access to the target slot. The shared `DeviceChannel(who, rendered, slot)` helper expects either one actor or one renderer. It returns -1 for unknown inputs, 0 for clear access and 1 for a blocking layer. A missing key required for the check cannot authorize access or prove a barrier. Always recheck actual wear with DeviceAccessible before issuing a removal or insertion.

## Paired adapter revision

Use the matching DLL, BSSNative, BSSMeterEvents and BSSDeviceLibrary. The packed version and pairapi 5 are unchanged. After binding, require ActorMetric(token, who, "pulsebridge") == 1 for the new adapter and ActorMetric(token, who, "stopeffortif") == 1 before calling StopEffortIf(token, request, mode). Unknown or negative is unavailable. Release a newly acquired unsupported binding without starting work.

StopEffortIf retires only the matching numbered attempt under the native lock. Mode 1 is struggle and mode 2 is simulated lock. False leaves the current work unchanged. Resistance (mode 3) has no request number. Reserve PartnerEffort mode 0 for cancellation of all work on an authorized binding.

PresentPulse publishes the DD rank, confirmation, audio and event within a single non-tasklet native call. The library retains DD rank, signal and session evidence for each role. BSS1 is unchanged. Runtime audio is never recovered by saved ID. CancelRestoredPair is for whole-binding cleanup. EndOwnedPulse targets one request. ForgetSavedAudio remains callable for old scripts.

## Owned pulse startup (pairapi 5)

Use the positive return of BeginOwnedPulse for immediate success. For recovery, check the per-actor receipt as described above. A later cancellation of a confirmed pulse preserves that receipt. A temporary scene or separation suspends the shared pulse clock. Combat interrupts work even while separated. Loss of the last weighted source retires the pulse before its minimum-rate supplement can accrue another tick.

| Internal step | Observable result |
| --- | --- |
| StartPulse | Reserves an ID and parameters for this binding and actor. Pending status is 4. No meter gain, duration, hold, last pulse or effect count is published. |
| DD rank check | The adapter verifies availability again, writes the requested rank and verifies it. A replacement invalidates the provisional owner even at the same rank. |
| ConfirmPulse(token, who, request) | Revalidates identity, actor state and source, then publishes the active pulse and increments effects together under the native lock. An invalid or repeated confirmation returns false. |
| Cancellation before confirmation | Retires the reservation without audio, start event, gain or receipt. Preserves the previous last pulse and any incoming DD effect. |

Reservations expire with the runtime binding. BSS1 v3 saves only confirmed native pulse state and existing effect counts. A saved provisional DD rank is reconciled against the restored actor before restoring audio. Consumers keep their original queue snapshot and never reuse a saved request ID. Historical v3 saves produced by older DLLs cannot distinguish an already recorded false start from a real start followed by cancellation.

The 368-byte BSS1 v3 record uses the previously zeroed SavedMeter.values[14] word for each actor's effectkind. Earlier v3 readers ignore this finite field. Earlier saves load with kind 0 and retain their counters. Resolve legacy pending actions using independent evidence from their own phase and actor. Runtime IDs, including finishpulse, stay transient.

## Owned two-actor scene (pairapi 4 and later)

Use one existing binding. Only the owner starts a scene. Check both participants, consent, available animations, positions, equipment and thread ownership in the caller. Revalidate the model, unique hook, cast, actual animation, session and generation before reporting any result. Thread zero is valid.

`PartnerScene(Form owner, Int token, Actor who, Int generation, Int thread, Int ordinal)` returns 1 on acceptance, 0 for a covered count and -1 on rejection. Pass the bound follower as who for control operations.

| Ordinal | Operation |
| --- | --- |
| 0 | Open a strictly newer positive generation before starting the owned thread. Only one can be active. |
| Positive | Report the cumulative count for this actor on this thread. The player and follower have separate counters. A jump of more than 128 is rejected. |
| -1 | Close the exact generation and thread. Fence the legacy player listeners before disabling results and stopping an owned model. |
| -2 | During recovery only, fence a verified saved model with the fresh mode 4 token. This never opens or replays a scene. |

Track the follower before AddActor. Join the actor and TID from tracking with the actor and ordinal from SexLabOrgasm. A stage change, a thread-level result or an end event alone supplies no actor count. The legacy player listeners ignore an open or just-closed owned thread. SceneStarted(thread) is the controller bridge for subsequent player animation starts, allowing a reused thread ID to follow its normal path. Unregister only the caller's own listeners and follower hook.

Each accepted increment clears level, resistance time, edge time and interaction sensitivity for that actor. Equipment contributions remain. Player settlement sends BSS_Orgasm with source sexlab. Follower settlement sends BSS_Partner with kind sceneOrgasm and the cumulative count. Neither requests an additional DD performance, stamina debit or vibration. Zero results preserve both meters. Already settled effects persist. Model references, generation state and thread fences are transient in the native module.

## Paired recovery (pairapi 5)

Persist the initial positive lease as the session correlation key. Keep it separate from the working token after load. ResumePartner(owner, who, session, mode) requires the same resolved owner and actor and the same session key. Negative means missing or mismatched, zero means pending, and positive returns the current lease.

- Mode 0 waits for MeterReady, keywords and loaded 3D and refreshes equipment. Recovery holds paired work. Do not wait for interaction range to reconcile a ready, valid binding. Returning to range alone does not require a second commit. Mode 3 reports zero while a load still needs reconciliation. Mode 4 retrieves a matching token for cleanup before DD, keywords or 3D are ready. Mode 2 suspends the pair during separation. While paused or restoring, new pulse, stimulus, probe and effort requests are rejected. Effort cancellation remains available.
- For emergency exit during a load, invalidate saved sound instance IDs using ForgetSavedAudio before rebuilding presentation. With a positive mode 4 token, CancelRestoredPair(token, who) retires the DD mirrors and stops the current native requests. ReleasePartner(owner, token) must succeed or a new identity check must show that the session has gone. A temporary failure requires preserving the key and actor for retry. Never use a saved token or release a different owner or actor. A missing DD bridge must not block release of the native pair.
- Rebuild local DD presentation with RestoreOwnedPulse for each actor. A non-cancelling PulseStatus query returns 3 during recovery. Never stop old sound handles or restart the gain. Use ActorMetric fields session, effects (accepted pulse, stimulus and probe count per actor), pulse, lastpulse, remaining, effort and hold to reconcile the saved action. No additional start event is due. Mode 1 resumes after reconciliation and clears the interruption flag outside combat.
- The v3 wire record stores participant references, independent levels and zone contributions, transition counters, cooldowns, pulse duration and supplement, effort clock, cost and stamina remainders. Actor values stay with Skyrim. There is no wall-clock catch-up. V1 and V2 records cannot reconstruct a partner. The paired format requires matching consumer scripts.

### Paired flat touch and end-of-pulse sampling

Check ActorMetric(token, partner, "flatTouch") == 1 on a valid pairing before use.
PartnerTouch(token, partner, zone, points) applies finite positive points up to 100
without a sensitivity multiplier and returns the resulting level, or -1 on rejection.
A reading of 100 still requires normal meter resolution. Use finishes for a real result.
ActorMetric(token, partner, "completedLevel", request) reads the sample taken before
decay at normal completion of the most recent pulse. Other requests and interrupted
pulses return -1. This sample is transient. Pair API 5 and BSS1 are unchanged.

## Paired follower idle opportunity

The matching BSSDeviceLibrary script adds
`Float Function PartnerIdleSeconds(Int token, Actor who, Int request, Bool free)`.
Use only for the current follower and the confirmed request returned by BeginOwnedPulse.
The presentation owner supplies whether its animation channel is free, including menu
and other action restrictions. A blocked opportunity is consumed. Positive seconds
allow one immediate attempt, subject to a fresh ownership check before playing and
after DD returns. Zero grants nothing. No start, stop, gain, queue or event is implicit.

The adapter uses paired elapsed time, strength and current arousal. It checks once at
start and then at most once per effective second, without catch-up. DD-style defaults
are grouped beside the method. Initial and sustained rolls use divisors 10 and 33.
Running or sprinting requires exposure above 75 and 90 respectively. A pose ends
at the earlier of its own duration or loss of the request or actor. The caller
owns cancellation and must not reset an animation taken over by another owner.
The existing native contract, independent player path and save format are unchanged.

## Temporary denial for a paired follower

Use the matching library and plugin. For the current paired follower,
`ActorMetric(token,who,"denialpulse")` returns zero when supported and inactive,
or the positive request ID while its effect is live. A negative result cannot
authorize this operation (including player, stale token and older plugin).
`library.StartOwnedSignal(token,who,power,seconds,minimumRate,True)` uses
`StartDeniedPulse` instead of `StartPulse` for the reservation only. It
uses the same PresentPulse / ConfirmPulse path and duration, floor and
Stop semantics as BeginOwnedPulse. Reservation alone grants no denial.
Only the matching active follower pulse takes the existing edge path at
threshold. Stop, replacement and release drop the effect. No player
SetDenialOverride or saved meter flag is changed. This request flag is
runtime-only. On load, cancel restored pair work before resuming the
session rather than replaying that pulse. BSS1 and pair API 5 are unchanged.

### Paired effort receipt and denial feedback

For the current follower, ActorMetric field `pickrate` returns the fraction
of full stamina spent per second by simulated picking, including the active
divisor and follower cost bounds. A negative value is unusable. The matching
library's `PickStartFraction(token, who, item, reserve)` uses the same per-lock
DD access and pick duration as EscapeMethod. Query after a valid method 3.
It returns a fraction including the reserve, negative on invalid inputs, or
above one if full stamina cannot cover both cost and reserve. No effort starts.

`ClaimEffort(token, request, mode, interrupt)` checks the effort ID and
mode (1 struggle or 2 pick) while holding the same lock used by the action.
A live poll returns -2 without taking it. Interrupting a running effort
retires it with -1. A matching terminal result is taken exactly once even
when interrupting (1 success, 0 exhausted, -1 interrupted). A mismatch
returns -1 without retiring another effort. The existing EffortResult,
StopEffortIf and player paths are unchanged.

ActorMetric field `deniededge` is the follower edge count at the most
recent edge due to a temporary denial pulse in this runtime binding.
Compare only with a newly observed edge count. It is not an active flag.
It survives natural pulse completion for the last observation but is not
saved or carried into another binding. The original addition required pairapi 5. Mechanics 1.2.0.2 reports 6 and retains the same BSS1 layout.
