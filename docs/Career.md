# Career and scenarios | design proposal

**Status · Planned.** Blue Current, Island Passage, Southern Watch and Harbor Shield are playable today. Careers, points, a global map and cross-mission persistence have not shipped. The campaign direction is agreed. Starting platform, prices, progression thresholds and timing below are proposed playtest defaults.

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

**First implementation ticket:** C0 and C1 in a separate career slot. Use one existing Kingston patrol, one return boundary, an itemized report and a second mission offer. Defer fleet purchases until the single-ship round trip survives a restart. M9 survivability and M10 source records gate C3, not the first patrol.
