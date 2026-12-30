# Trident | playable alpha | 24 December 2026

## Unreal development · 29 December 2026

[Caribbean survey](../Unreal/README.md) · [Technical roadmap](../Unreal/ROADMAP.md). The new runtime includes a [continuous merchant voyage](../Unreal/README.md) from Kingston to offshore Colon. The gameplay matrix below describes the Godot alpha.

## World prototype · 29 December 2026

[Offline atlas](../world/Atlas.html) · [research and limits](World.md) · [weather](MarineWeather.md) · [civilian models](Merchants.md). This separate prototype does not change the playable features listed below. The active world milestone is a continuous voyage. C2b remains the next career milestone.

The most complete player journey is Blue Current. The newest systems are in the two fleet exercises. A player cannot yet take a configured Blue Current patrol group through a fleet engagement and carry the damage home.

| Area | Playable today | Largest gap |
|---|---|---|
| Kingston career | Thetis shakedown and patrol, return, helicopter recovery, itemized command points, separate checkpoints and next assignment | One cutter, one port, no persistent damage yet |
| Shipyard | Four Thetis stations, shared power budget, equipment purchases and free reinstallation, seven-station Gravely preview | Destroyer deployment and weapon module effects remain planned |
| Blue Current | Regional patrol, departure choices, moving civilian traffic, classification, interception, rescue, boarding, release or seizure, saves and debrief | Continuous voyages, validated traffic distributions, live AIS and incident feeds |
| Island Passage | Introductory interdiction exercise | Separate controls and older presentation |
| Southern Watch | Linked escort orders, loadout choices, layered defense, replay and damage control | Limited raid diversity and engagement balance |
| Harbor Shield | Relief convoy, shore battery, coastal raids, escort and loss states | Fictional harbor, no geographic route planning |
| Aviation | Helicopter, Kite pair, reconnaissance patrols, manual control, return, deck queues, battery service | More aircraft, surface and underwater drones, carrier operations |
| Presentation | Ocean swell, relative motion, wakes, inset chart, visible battle effects, stereo audio, mixer and three original tracks | Fleet UI alignment, performance profiling, model and historical validation |

## Damage milestone

See [Damage](Damage.md) for controls, source distinctions and exact assumptions. In the limited-stores playthrough Glasgow survived two forward hits with 13% residual strength, a disabled launcher and feed, working radar and reduced drive. The mission ended with a fire and leak still active. This is the clearest reason to add a survival phase after the last threat.

## Next playable milestone

The next [career](Career.md) step is a second hull with independent stores, equipment and orders. Keep standalone exercises independent.

The damage build passed 31 automated runs. The Southern Watch matrix recorded 31 victories across 32 combinations of two seeds and paired equipment fits. That is a balance warning, not a general survival estimate.

## Recommended combat sequence

1. Require the group to contain flooding and fires after the last raid. Score mobility, protection of the convoy and safe return separately. Add a scenario that can be won or lost through crew allocation alone.
2. Build separate source cards and equipment layouts for the two escorts and Mercy. Validate plausible dependencies, damaged-side visuals, and power and firefighting redundancy. Keep measured facts distinct from tuning.
3. Expand the existing seed and package tests to cover more raid timings and a wider range of initial conditions. Record casualty rates and crew choices, not just wins.
4. Bring the same state into a Blue Current escort mission with a save migration and return-to-port repair. Then add platforms and drone roles against that shared model.

The [task ledger](../TASKS.md) tracks the broader backlog. The [verification matrix](Verification.md) describes automated and manual checks.
