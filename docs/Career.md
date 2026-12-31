# Career and scenarios | design proposal

The [Unreal U4 plan](../Unreal/U4.md) sets the current direction. Career and Theatre Command share a campaign. Standalone exercises remain isolated. The prototype below is a regression reference.

## Playable Kingston alpha

From the opening menu choose **F10 Career**. You command USCGC Thetis (WMEC 910) with a boarding team and an MH-65. The cutter starts at an offshore service point. Both orders are repeatable. All point values, timings and service rules are fictional playtest defaults.

| Assignment | Primary | Rescue | Clean conduct | Recovery | Maximum |
|---|---|---|---|---|---|
| Kingston shakedown | 30 for reaching the 2 NM waypoint | — | 5 | 5 | 40 |
| Blue Current patrol | 55 × correct rulings / 3, rounded | 10 per call | 15 | 10 | 100 |

The shakedown plots both legs. **X** stops the cutter. **Replot course** restores the current leg. On patrol use **F1** for investigation and rescue controls. **P** then **Plot return** closes outstanding orders, recalls the embarked aircraft and plots Kingston. Completed work counts even on an early return. No progress earns zero. A collision or recorded error cancels clean conduct. Recovery requires a safe return with the aircraft accounted for. A lost Kite or exhausted helicopter earns no recovery bonus.

The normal deadline is 20:00. Return continues until the cutter is within 0.18 NM of the mooring with no sortie active. Fuel exhaustion, relief of command or exceeding the watch by four hours can trigger assistance. The ledger adds voyage time and either one hour for normal service or six for assistance. The next watch starts at 14:00 with fresh stores. Service time is cumulative, without a continuous calendar yet.

**Saving.** From the main watch view, **Esc** saves and opens the desk. **Enter** resumes paused. Use **Space** to continue, **F5** to checkpoint and **F9** to restore. Departure, the return order and each five minutes of simulation trigger saves. Closing the game directly can lose time since the last checkpoint. A failed settlement pauses for **F5** retry. Use **Esc** at the desk for the main menu.

The versioned career lives in two alternating Godot user files, `kingston-career0` and `kingston-career1`. Each contains the ledger and either an active watch or port state. The newest readable generation wins. Recovery can roll back one checkpoint. Two unreadable generations block departure and remain in place. The standalone version-1 patrol slot never supplies career points.

## Kingston shipyard

1. Finish a watch or start a career. At the port desk press **R**. Select a numbered station on the ship or in the list. S, M and L indicate the maximum module size. Smaller modules fit only if the station type also matches.
2. Select an alternative. Review the complete power budget, balance and rescue capability. Select additional stations to adjust the same draft. **Undo draft** resets all edits. **Esc** discards uninstalled changes.
3. Choose **Install modules**. Only new equipment costs points. An owned module stays available after removal. A failed write leaves the installed fit and balance unchanged. Refit is locked while underway.
4. Press **Esc**, select Blue Current patrol and try the new fit. With Kite, use **T** then click the sea for a patrol, **Q** to investigate a selected contact, **K** to follow and **G** to recover. **P** recalls the aircraft when you confirm the return order.

| Thetis station | Included fit (power) | Alternatives (CP / power) | Patrol consequence |
|---|---|---|---|
| 01 Hangar M | MH-65 (3) | Kite 40 / 1 | Trades air rescue for reconnaissance, a spare battery and two free power units |
| 02 Mast S | Patrol optics (1) | Stabilized optics 20 / 3 | Ship visual identification range increases 25%, from 6 to 7.5 NM in clear daylight |
| 03 Hold M | General stores (0) | Reserve tanks 15 / 0 or workshop 20 / 1 | Fuel percentage drains 20% slower or inspections take three minutes instead of four |
| 04 Foredeck S | Line launcher (1) | Rescue boat davit 15 / 2 | Ship assistance radius increases from 1.7 to 2.4 NM. Helicopter range stays at 1.7 NM |

Thetis has seven power units. For example, the helicopter, stabilized optics, workshop and line launcher require eight. Switch to general stores to retain air rescue or fit Kite and keep the faster inspections. A shakedown worth 40 CP can also fund optics and reserve tanks together with 5 CP left.

**Preview Gravely** opens an independent temporary fit with seven stations and 16 power units. Try a gun on the medium aft mount or missile cells on the large bow mount. The layout supports two sensor stations, two holds and a larger hangar. No purchase, deployment or weapon simulation occurs in this preview. The scenario weapon presets remain separate.

The ship identity and source links live in [the patrol catalogue](../living/catalogue.json). [Module definitions](../living/modules.gd) use fictional station placement, compatibility, power units, prices and effects. The schematic is illustrative. The two ships do not represent documented refit plans. Only the embarked aircraft changes on the 3D model. Schema 2 upgrades earlier careers to the included fit on read and records purchases at the price paid. The starter aircraft can always be reinstalled for free with a compatible power budget. Lost drones currently replenish between orders.

## Target design

The following sections describe the longer campaign. Hull purchases, other home ports, persistent damage and global operations are still planned.

## Two ways to play

| | Career / Campaign | Scenarios |
|---|---|---|
| Entry | New career or resume an existing command | Pick an exercise, era, allowed equipment and difficulty |
| Ownership | One ship with a fixed starting fit. Earn command points to expand a flotilla into a surface action group (SAG). | The scenario supplies all assets. No unlock requirements. |
| Consequences | Time, location, damage, stores, losses and rewards persist | Restart freely, replay or try another fit. No career payouts or losses. |
| End state | Continue through regional deployments toward global command | Debrief and return to scenario selection |

Keep Island Passage as optional training. Preserve the existing Blue Current patrol and F1, F2 and F6 entry points. Use the same mission definitions, controls, simulation and difficulty rules in both modes. Give scenarios their own save namespace. Any future editor exports a scenario definition, never a career save.

## What the player does

1. **Take command.** Begin off Kingston with USCGC Thetis, its existing patrol fit, boarding team, one MH-65, full fuel and no Kite. Use the current cutter preset with kit 0. This is a fictional mixed-service assignment. Do not silently add defensive weapons or make the starter fight a destroyer mission.
2. **Choose orders.** The port desk shows the region, time window, objective, forecast, minimum capability, potential reward and return options. Keep two feasible assignments available, including a lower-risk rescue or patrol. Show why other orders are locked.
3. **Prepare and sail.** Inspect ship condition, reserve fuel, aircraft, stores and crew. Choose a compatible package at a serviced port. Departure locks a manifest with stable ship and aircraft IDs. Plot a route on the existing chart. Preserve inset map, follow camera and time controls.
4. **Work the patrol.** Identify a contact, inspect evidence and decide whether to release or seize. If a distress call interrupts, send the helicopter or divert the ship. A correct release is as valuable as a justified seizure. A loss of contact or aborted boarding creates a partial result.
5. **React to events.** Later escort contracts can escalate while underway. Warn and reduce time compression, keep the selected ship, contact history, local weather, fuel and active sorties. Offer withdrawal, diversion or support when available. Resume the same voyage after the encounter.
6. **Bring the group home.** Recover or explicitly account for aircraft. Fight fires, control water and assess mobility. Choose a reachable port or request assistance. The last interception closes the raid only. An unsafe hull remains at risk until stabilized, towed, abandoned or lost.
7. **Settle once.** Debrief lists objectives, safety, casualties, expenditure, transit time, points and readiness by hull. Award points only on settlement. Permit a partial award for a rescued crew or protected civilian even if a ship is lost.
8. **Rebuild and expand.** Schedule repairs, replace lost equipment and decide whether to spend on the current ship or request another hull. Show the next usable date. Allow waiting, sailing with a reduced group or choosing another region when eligible.

### Worked progression

A commander completes a patrol and earns 80 points. They spend 40 on a compatible Kite package. Two later missions earn 90 and 80, giving 210. Assigning a second cutter for 200 leaves 10. The next mission lets one vessel shadow a contact while the other responds to a distress call. The new hull needs a unique identity and its own stores and deck queue. Never duplicate Thetis by name or share its aircraft.

| Proposed unlock | Cost in command points | Other conditions |
|---|---:|---|
| Reusable reconnaissance package | 40 | Compatible deck, port inventory and available operator |
| Additional patrol hull | 200 | Two settled qualifying missions and an available command slot |
| Guided-missile escort | 450 | Escort qualification, approved modern equipment record and supported port |
| Additional support or specialty ship | To tune | Qualified mission role, compatible era, logistics and command capacity |

Start with a single active hull. Open a second slot after two qualifying missions and a third after a successful two-ship escort. Count a qualifying mission only if its primary objective succeeds and the player returns safely. Keep command capacity, available hulls and ships actively deployed distinct. A SAG is a deployed group with shared orders and support, not a permanent bonus to every ship. Assign a flagship, group route, escort stations and optional delegated tasks. Let one ship detach, rejoin or assume command if the flagship is disabled. Keep individual orders accessible.

## A fair points economy

Proposed maximum of 100 points per assignment. Up to 55 for verified primary objectives, 20 for assigned secondary tasks, 15 for safe conduct and 10 for safe recovery. Publish the rubric before departure. Redistribute inapplicable weights before acceptance. Never reward a generated incident the player could not reach. Do not pay for raw kills, elapsed time, clicking inspect, or repeated attempts at the same objective.

- Compute the first two categories from unique completed objective IDs. Safety and recovery bonuses require meaningful objective progress. Clamp the total to 0–100 after penalties. A stand-down without progress earns zero. A wrongful seizure fails that case and removes its award. Show every adjustment.
- Keep points for command expansion. Routine fuel, repairs and rearming consume campaign time and supplies. Emergency assistance forfeits the recovery bonus. If no ship remains operational, offer a time-costed relief assignment with a loaned basic cutter. No resale or duplicate rewards for loaned assets.
- Track earned, spent and remaining balances in an append-only ledger. A settlement ID combines career, mission instance and settlement type. Reopening a report, replaying, loading a checkpoint or interrupting a write cannot issue another credit. Purchase requests also have unique IDs and reject insufficient funds or unavailable inventory.
- Measure time to first escort, frequency of unrecoverable states, rewards by mission type and how often a player chooses upgrades over hulls. Target the first meaningful upgrade after one successful patrol and a second hull around three good assignments. Tune with playtests.

## Connecting the existing code

| Current starting point | Change needed | Proof |
|---|---|---|
| [Bridge](../living/bridge.gd) begins a patrol and switches entire scenes | Add a session owner above scenes and a mode-aware menu. Keep one operation alive across map, bridge, combat and debrief views. | Switching cameras or opening the menu never respawns contacts or pays a reward. |
| [World](../living/world.gd) stores one own ship, two scouts and a six-hour watch | Extract per-hull state behind a selected-ship adapter. Split objective deadline from return deadline. Keep standalone watch behavior. | Reaching the time limit ends objective work but still permits recovery in Career. |
| [Catalogue](../living/catalogue.json) and [drone rules](DroneOperations.md) | Separate dated platform definitions, instance IDs and fitted inventory. Enforce deck, capacity, service, mission and era restrictions before departure. | A mixed fit cannot silently change at launch or after reload. |
| [Fleet](../fleet.gd) uses two escorts, optional Mercy, exercise coordinates and tick-based reloads | Extract contact, defense and group-order logic behind a roster interface. Keep the 1982 adapter for historical exercises. Add a modern mission only when its kit has a source record. | A patrol hull entering an encounter retains identity and condition. No substitution of legacy escorts. |
| [Damage](Damage.md) and [combat renderer](../combat_fx.gd) | Carry section state, damage-control jobs, stores and aircraft through encounter exit. Render from snapshots. | A disabled launcher stays disabled on the return leg and after reload. |
| [Navigation](Navigation.md) and [ocean](Ocean.md) | Store campaign positions geographically. Project into a local nautical-mile frame for simulation, metres for display. Keep exercise chart units isolated. | The same ship crosses a tile edge once without teleporting, duplicating or resetting fuel. |
| [Audio](Audio.md), logs and replay | Publish ordered events with mission, tick, ship, contact and sequence IDs. Drive audio, notices, replay and debrief from the same event stream. | Review is read-only. Restoring a mission does not replay old SOS calls, damage or credits. |

### State ownership and time

- **Career** owns schema version, calendar, region, port, qualifications, fleet, assignment board, workshop queue, point ledger and the current operation ID.
- **Operation** owns its seed and random state, objectives, deadlines, route, contact knowledge, weather, deployment manifest and pending events. During deployment only the operation mutates the assigned vessels. Port inventory is reserved until settlement.
- **Vessel** carries instance and class IDs, installed equipment revisions, position, heading, stores, crew, section damage, work orders, aircraft and deck availability. Maintain one authoritative record per instance. Define the event that changes each number and its units.
- **Clock** advances campaign time once per interval. Preserve the existing two-second patrol cadence and 20 Hz fleet logic through a shared scheduler. When combat is active, run 40 fleet ticks per two-second interval. Integrate movement, damage, fuel and aviation exactly once per owner. Split intervals at event boundaries. Pause freezes every timer. Reduce acceleration on urgent contact and bound work per rendered frame without dropping simulation time.
- **Persistence** uses a new versioned career slot under Godot user storage. Write a temporary snapshot, validate, atomically replace and retain the previous valid generation. Commit the point ledger, roster and mission outcome together. Keep the current version-1 Blue Current slot untouched. Reject unsupported saves with an explanation. Never infer a career balance from an old patrol score.

## From Jamaica to global operations

1. **One approach.** Use Kingston and existing patrol geography. Arrival is an offshore service boundary. Show that limitation explicitly. No dock simulation required for the first loop.
2. **Regional deployment.** Connect the three Jamaican sectors through a port graph. Estimate travel time, range, weather and alternate ports. Persist calendar and transit progress. Test crossing a sector seam in both directions.
3. **Second theater.** Add a distinct sourced coast and port network. Test a transfer with limited range, a missed assignment, a diversion and offline save recovery. A transfer advances time and consumes supplies. It never teleports the group for free.
4. **Global career.** Use a world chart with regional availability, port capabilities, seasonal traffic, notices and mission chains. Stream only relevant detailed tiles. Resolve distant travel in coarse steps and enter local simulation for consequential events. Unknown geography stays unavailable until coverage is verified. Optional live AIS and real advisories remain separate, read-only context. Synthetic traffic supports offline play.

## Delivery order and exit tests

| Increment | Deliverable | Required exit test |
|---|---|---|
| C0 | Session and mode boundary, no gameplay changes | Existing saves and scenario replays pass. A scenario cannot write career state. |
| C1 | One cutter, fixed fit, one patrol, return, settlement and new orders | Start fresh, save underway, reload, complete or abort, return, settle twice and receive at most one award. Relaunch into the same balance and hull. |
| C2 | Compatible refit, second hull and distinct group orders | Buy a package, reject an incompatible fit, earn a second hull, detach it and restore both ships with independent stores. |
| C3 | Modern escort encounter and post-raid survival | Interruption during an airborne sortie preserves its fuel. Resolve the raid, save while damaged, reload, divert and repair. A second run loses the flagship and continues with the escort. |
| C4 | Regional and global expansion | Cross sectors, transfer theaters and resume mid-transit. Verify resource accounting, replay isolation and disconnected play. |

Run the existing [verification suite](Verification.md) for every playable build. Add headless ledger and time-accounting checks, input-driven journeys and rendered captures at each increment. Tests must cover interrupted saves, full storage, loss of every ship, depleted supplies and an unavailable destination. Record the expected balance before testing rollback.

**Next ticket · C2b.** Give each acquired hull its own instance ID, station inventory and saved fit. Require simultaneous ships to reserve separate copies. Before activating weapon modules, connect each mount to its own ammunition, fire control, power, damage zone and repair status. Validate arcs, displacement, crew and deck access separately. Keep campaign balances independent of exercise previews.
