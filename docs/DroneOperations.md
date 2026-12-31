# Trident | Fleet drone operations

See the [Unreal design browser](../Unreal/Watch.md) for the current 24 fictional studies, stowage budgets and checkpointed planning manifest.

**M6A design proposal · 23 December 2026 · No runtime changes**

A destroyer should feel different with a rescue helicopter and two scouts than it does with a hangar full of drones. The player chooses what stays aboard, which stations to keep covered and when a recovery matters more than a launch. The defining test is sustained service through disruption, not a spectacular first launch.

[Ship designs and model shortlist](Flagships.md) · [Roadmap](../ROADMAP.md)

## First playable watch

Start at Kingston on seed 62123 with the existing Gravely and Seahawk. Give the modern exercise an optional light scout detachment. Preserve the current helicopter-only preset and all historical fixtures.

1. In the briefing, compare the existing complement with the mixed preset. Show equipment moving into the hangar and an estimated watch timeline. Reserve the helicopter for rescue.
2. Select T01 and assign **Recon patrol**. A scout identifies the vessel; the ship still has to hail and send the boarding team. Show which sensor saw it and when. The scout cannot board, seize, or rescue survivors.
3. When an SOS arrives, dispatch the Seahawk without losing the active case, changing the ship's route, or deleting the scout's assignment. Show both missions and both recovery reservations simultaneously.
4. Move the ship, close the deck briefly and reopen it. A returning scout waits or diverts according to its orders. Give the helicopter priority when needed. Show the coverage gap before it occurs.
5. Recover, service and relaunch the same scout. Save in mid-service and restore. Debrief with contact continuity, rescues, losses, resource use and any interventions. A relief arriving early does not double the credit.

Repeat with the smaller Thetis, then the new cutter. The coastal carrier is a later stress test of the same system.

## Loadout rules

These are **fictional balance units** for the first prototype. Dimensions, role certifications, service times, costs and weapon compatibility must be separately authored per variant. Do not infer them from ship displacement, a model's bounding box, or a real ship's name.

| Family | Storage | Launch and return | Allowed jobs |
|---|---:|---|---|
| L • compact rechargeable VTOL | 1 air | Small clear pad and charger | Spot, recon patrol, relay, search for survivors |
| M • reusable helicopter UAV | 4 air | Medium pad, hangar access and fuel support | Long watch, shadow, relay, utility. Fire Scout-inspired baseline is reconnaissance only |
| F • folding short-deck aircraft | 3 air | Certified lane, clear approach, elevator or direct stowage | Wide-area recon or communications. Dedicated fictional fighter variant may fly CAP |
| H • crewed rescue helicopter | 6 air | Large spot and crew support | Rescue, investigation support and surveillance |
| S • reusable surface scout | 2 wet | Ramp or davit rated for the craft | Harbor patrol, search, relay, observation |
| U • survey submersible | 1 wet | Compatible cradle, handling equipment and charger | Depth survey, inspection, possible mine contact reports |
| E • expendable detachment | 1 air per sealed pack | Certified mission module. No landing reservation | Separate one-way and loitering role cards for combat exercises only |

Air and wet storage are separate pools. Each deployed reusable uncrewed vehicle occupies one supervisory channel in the prototype. Crewed aircraft use crew availability instead. A stowed aircraft needs no channel. An aircraft in service still occupies space. A detached mission kit consumes its own slot. A busy resource delays departure without invalidating a legal fit.

### Validation in order

1. Scenario era, faction, hull variant and allowed mission packages. Offer a visible fictional retrofit switch rather than silently backdating equipment.
2. Stowage by pool, folded footprint, hangar door, elevator, cradle, total supported mass and module sockets. Count spare vehicles, rescue boats and maintenance gear. Do not leave a required rescue boat behind to make a dry-run fit look viable.
3. Deployed clearance and approved launch **and** recovery method. A large landing pad need not imply overnight storage. A runway is not a collection of free VTOL spots. A platform may accept a visiting vehicle without being able to service it.
4. Services, compatible stores, operator skills, charging, fuel, parts, crew shifts and channel limits. Validate required mission capabilities against the whole roster. If a mission requires lifting survivors, a camera alone is insufficient.
5. Preview a six-hour schedule using the same scheduler as play. Show green for valid, amber for workable with interruptions, red for impossible. Explain the first conflict and suggest a reversible edit. Never silently remove a player choice.

**Examples.** A DDG with ten air units fits H + M or H + four L. H + M + L needs eleven. Offer to replace M with small scouts, or to transfer a vehicle to a qualified ship. A corvette with three units can carry three L but still cannot operate F without a lane. A carrier packing eight F has used 24 units even while its runway is empty. Presets save model IDs, quantities, kits and policies, never runtime fuel or damage.

## A vehicle is a persistent object

Every craft has a unique ID, home unit, current host, assigned recovery site, variant, fitted kit, remaining energy, consumables, condition, task, authority mode, route progress, observations and outstanding reservations. Separating home from current host supports a diverted landing without duplicating the craft. A control handoff and a physical transfer are different events.

| Phase | Rules and visible feedback |
|---|---|
| Stowed / ready | Validate serviceability, crew, stores, clearance, host and weather. Show a specific block such as “No compatible charger aboard.” |
| Preparing / queued | Reserve equipment, control capacity, handling crew and the first legal launch window. Cancellation releases unspent reservations once. Show position and planned departure. |
| Launching / outbound | Lock conflicting deck zones. Complete the launch animation from simulation events. A blocked departure stays aboard. On release, free the spot and begin energy consumption. |
| On station | Work only inside the mission's allowed area and capability list. Keep separate travel, coverage and recovery clocks. A confirmed observation ages when its source leaves. |
| Returning / waiting | Re-evaluate a moving host, weather, damage and queue after relevant events. Show predicted recovery time, remaining margin and alternate. Preserve the original task for possible relief. |
| Recovering | Lock the compatible spot and necessary clear areas. A cancelled approach returns to waiting or diversion. Only confirmed recovery restores the vehicle to the host manifest. |
| Inspecting / servicing | Inspect, repair if permitted, refuel or recharge, replenish an authorized kit when compatible, verify readiness, then release the service bay. Each job lists its missing resource and ETA. |
| Ready / grounded | Return to reserve or re-enter an approved patrol rotation. Without parts, stock or qualified support, stay grounded with an explicit remedy. |
| Lost / expended | Close reservations and reconcile stores exactly once. Distinguish missing, confirmed loss and expendable use. A one-way craft never enters the reusable service loop. |

### Return, refuel and rearm

**RTB** normally means return to the assigned moving ship. A player may select a qualified friendly ship or a shore base. Show four separate permissions for landing, parking, servicing and relaunching. A fuel-only stop cannot replenish missing stores. A parked visitor needs space before departure from its original base, except when resolving an emergency.

- Track estimated travel, queue, recovery and a game reserve against remaining endurance. Show the margin as time, not just fuel percentage. Refresh on route changes, deck closures, damage and weather. Avoid perpetual circling when the home unit disappears.
- Schedule recoveries with least remaining margin first, then mission priority, request time and immutable ID. Reserve an emergency slot when appropriate. Do not interrupt an action already committed to the deck. Routine launches wait. Separate the landing area from maintenance so a refueling aircraft need not block every recovery.
- A shared fuel pool, charged batteries, spare parts and kit-specific stores are finite per ship. Reserve each requested item once. Debit on actual transfer, release unused quantities on cancellation and retain completed work. Do not refill by reselecting a preset or saving and loading.
- **Example game clock.** A reusable medium drone touches down at 15:00, clears the pad at 15:02, passes inspection at 15:06 and finishes refueling at 15:14. A sensor-only variant can finish checks at 15:16. A compatible fictional armed variant with an approved replenishment job might finish at 15:22. If stores are missing, show “Fuel full • payload empty” and offer an eligible unarmed role. These are tuning examples, not actual servicing procedures.
- A rechargeable scout can swap a charged battery if one is available. The spent battery joins the ship's charge queue. A USV returns to the moving recovery point. A UUV uses its programmed rendezvous and can report only the data it has delivered. Unrecovered survey data stays uncertain.
- If the deck closes, freeze only affected operations. Show wait, divert, emergency recovery if allowed, or declared loss. The original ship may be unable to recover even after weather improves. No teleportation or invisible replenishment.

### What the references establish

[NAVAIR's Fire Scout overview](https://www.navair.navy.mil/news/MQ-8C-Fire-Scout-achieves-initial-operational-capability/Mon-07082019-1039) supports a shipborne rotary reconnaissance role alongside crewed aviation. [Marine Corps refueling account](https://www.3rdmaw.marines.mil/Media-Room/Stories/News-Article-Display/Article/3500492/a-first-in-us-navy-and-marine-corps-history-hmh-361-refuels-mq-8c-unmanned-heli/) documents an MQ-8C refueling event. Neither establishes routine shipboard rearming for every Fire Scout. Represent rearming as an explicit capability of suitable fictional variants. [NAVSEA integration trials](https://www.navsea.navy.mil/Media/News/Article-View/Article/1739552/mine-countermeasures-mission-package-completes-integration-testing-of-unmanned/) demonstrate the value of modeling handling systems and communications separately. [WHOI REMUS](https://www.whoi.edu/what-we-do/explore/underwater-vehicles/auvs/remus/) motivates preplanned underwater surveys with recorded data rather than a continuous omniscient video feed.

## Optional automation

Default to **Manual** for first deployment. Save a preferred mode per mission. Control over a mission is independent of authority to spend a store. Basic vehicle stabilization, collision checks and the display of consequences apply in every mode.

| Mode | What the player controls | What the game may do |
|---|---|---|
| Manual | Choose craft, launch, route, job, recovery and service request | Execute issued commands and warn. No unsolicited sortie, replacement, retask or expenditure |
| Assisted | Approve or edit a proposed plan and each change | Preview valid candidates, blocked resources, returns and relief windows. Declining preserves the existing plan |
| Delegated | Choose goal, boundaries, coverage, reserves, end time and allowed hosts | Run authorized noncombat rotations, routine returns and services. Ask for exceptions or relaxations |

Provide a separate, explicit **return on reserve** toggle. With it off, warn and optionally pause before the margin is exhausted. If the player elects to continue, loss is possible. Manual takeover must be available from the chart, deck or roster. Takeover cancels pending automated replacements for that craft and preserves committed recovery work. Releasing control requires choosing whether to resume the old task. Never let an automation retry silently override a manual hold.

**Patrol editor.** Pick a role, draw an area or select an escort, specify duration and how many craft must be on station, choose eligible hulls and reserve count, preview expected gaps, then confirm. Show unavailable roles with reasons. A one-off search ends after the named task. A continuous patrol owns a rotation independently of any one vehicle.

| Order | Eligibility and end condition |
|---|---|
| Recon patrol | Camera or suitable sensor. Sweep the assigned zone, refresh tracks and hand over observations until recalled or the watch ends |
| Shadow | Maintain observation of one live or last-known track. Report confidence decay and request search permission if lost |
| Combat air patrol (CAP) | Only a fictional air-defense variant with an approved air-to-air loadout. Maintain the assigned watch, report contacts and request player authorization. No automatic attack. Empty aircraft leave CAP eligibility |
| Relay / search and rescue | Relay supports an assigned area. A search drone locates and marks survivors. A separate rescue-capable asset completes the rescue |
| Surface patrol | Stay on navigable water, respect harbor closures and yield to shipping. Return to ramp or assigned berth |
| Underwater survey | Follow a bounded survey assignment, flag depth conflicts, return or synchronize findings. Avoid claiming certainty where the seabed is poorly known |
| Loiter / one-way | Combat scenarios only. Display a finite timer, player confirmation, cancellation limits and terminal accounting. No autonomous release on lost contact or link loss |

### Make delegation trustworthy

Use the same orders, sensor information and inventory checks as the player. On a task change, loss, low reserve, completion or deck change, recompute feasible assignments. Keep valid assignments first. Rank remaining candidates by coverage continuity, disruption of other commitments and time available. Break ties by persistent ID. A relief must actually arrive before the original is considered relieved. If continuous coverage is impossible, show the gap and its cause.

- **Prevent oscillation.** Keep the current assignment unless it becomes invalid, the player intervenes or a meaningful improvement persists. Explicit priorities and cooldowns prevent units swapping jobs every tick.
- **Respect boundaries.** No stealing the rescue helicopter, using the last reserve or changing the ship's course unless permitted. Never treat a lost link as permission to pursue or engage. Use a preselected contingency of wait, return or rendezvous. Mark stale reports with their time and source.
- **Explain actions.** Show current mode, next action and reason on each card. Example “Scout 2 ready • relieving Scout 1 at 15:12 • deck reserved.” Group repeated warnings, preserve urgent alarms and offer an event log with the decision and rejected alternative.
- **Measure it.** Compare identical seeded watches in all three modes. Log coverage minutes, gaps, service queues, player input count, duplicate launches, emergency losses and unexplained task changes. First targets are zero unauthorized actions, zero overlapping exclusive bookings, zero inventory duplication and no preventable loss on scripted feasible returns. On feasible benign patrols target at least 90% of the coverage of a curated manual replay with at most half its routine inputs. These are goals, not measured results.

[NASA's automation brief](https://www.nasa.gov/wp-content/uploads/2023/12/ochmo-tb-017-automated-and-robotic-systems.pdf#page=3) informs mode visibility and override. [Command's mission discussion](https://ftp.matrixgames.com/pub/CommandModernOperations/CMO%20manual%20EBOOK.pdf#page=215) and [ready-time design notes](https://command.matrixgames.com/?page_id=3262) are genre precedents for separating repeated tasks from sortie availability. [Boeing's MQ-28 demonstration](https://investors.boeing.com/investors/news/press-release-details/2025/Boeing-RAAF-Achieve-CCA-Missile-Fire-from-MQ-28-Ghost-Bat/default.aspx) is an air-combat analogy only. It does not establish short-deck compatibility or make Fire Scout a fighter.

## Build order and interconnected work

Start with a playable command decision. Defer bulk asset purchases and campaign persistence until a mixed deck works under accelerated time. Each item below is a separately verifiable change.

| Order | Work | Why it matters and when to proceed |
|---|---|---|
| 1 · Roster and saves | Add hull facility profiles, kit compatibility and persistent vehicles. Convert the existing helicopter first | A version 1 patrol restored in flight, returning, in deck check or at port behaves identically. Do not replace a user's save to test conversion |
| 2 · Briefing and deck | Make a draggable roster with a click and keyboard alternative. Show used capacity, hangar footprint, deck conflicts, missing services, reserve and readiness timeline | Apply, undo and compare two legal fits. Reject an impossible one with a useful reason. No automatic swaps |
| 3 · Manual mixed watch | Give Gravely one light drone and the existing helicopter, one shared deck, two missions and simultaneous map symbols | Complete the Kingston diversion, inspection, rescue, service and relaunch. Verify the same journey on Thetis with restricted facilities |
| 4 · Patrol delegation | Add mission areas, manual takeover, return preferences, relief scheduling, queue explanations and post-watch metrics | Pass recovery conflict, weather closure, disappearing host, delayed relief, exhausted stores and player override cases |
| 5 · Fleet and surface boats | Generalize home, host and controller. Add visitor parking, constrained ramps, traffic avoidance and patrol polygons | Transfer a scout without moving the parent ship. A USV waits for a rescue boat to clear the ramp. Verify replay state |
| 6 · Underwater survey | Improve coastal bathymetry, separate seabed uncertainty from navigation depth, build depth-aware tracks and delayed reporting | No crossing land or emerging through the bottom. A recovered survey updates only the observed area. Unknown terrain stays marked |
| 7 · Combat exercises | Extend Harbor Shield with fictional CAP, expendable and loitering roles, opposing drone traffic and independent ship defense controls | Rehearse loss of coverage, denied release, low stores, return and cancellation. Replays cannot change live state. Blue Current stays unarmed |
| 8 · Carrier and campaign | Prove short-lane operations on Shoal, then add replenishment, repairs, fatigue, replacement costs and transfer between watches | A damaged lift reschedules only dependent jobs. Remaining stock, service history and losses carry forward correctly |

**Interface work runs alongside stages 1–4.** Reuse Blue Current's chart, paired framing, priority filter, compact plot and signal strip. Put roster actions in a separate selection context from the investigation lead. A vehicle row needs host, call sign, mission, phase, margin, status and a single next action. Selecting a queued craft should highlight the conflicting booking. Preview affected tasks before a refit or cancellation. Use text and shape as well as color for grounded, recovering and out of contact. Keep a visible escape back to the selected case. Test narrow and wide screens before adding the carrier roster.

### Where to change Trident

| Current boundary | Proposed change |
|---|---|
| living/catalogue.json and world.gd ships() | Keep historical craft metadata. Add separate profiles for hull facilities, vehicle variants, kits and scenario permissions. Stable string IDs survive list changes |
| living/world.gd aircraft(), launch(), recall(), search_area() | Replace the single s.sortie, s.air, s.air_left and s.ready_at record with a vehicle array. Provide a compatibility adapter for L and R acting on the default helicopter. Keep the existing 240-second deck check for the legacy preset |
| living/world.gd step() and sense() | Preserve two-second simulation ticks. Advance ship and traffic, reconcile orders and deck claims, advance vehicles, merge time-stamped observations, then publish events. Extra sensors improve provenance, not duplicate score or instant certainty |
| living/world.gd assist(), port(), score() and end-watch checks | Use capability and actual position for aid. Distinguish fuel, battery and payload stock. Account for recovery, approved transfers, spent craft and loss separately. Never block completion on an intentionally expended vehicle |
| living/world.gd save_slot() and load_slot() | Version 2 stores IDs, host, task, authority, stock, pending work, reservations, order sequence and clock. Migrate version 1 sentinel states -1 aboard, -2 returning, -3 orbit, or a nonnegative track ID. Preserve existing fuel and remaining times. Validate all references before replacing live state |
| living/bridge.gd, living/chart.gd and ocean.gd | Replace the single helicopter camera target with a selected vehicle ID. Drive visible deck occupancy and aircraft positions from simulation state. Keep camera motion and rotor animation independent of the simulation clock |
| fleet.gd and watch.gd | Adapt the same roster events to exercise time. Do not pass chart pixels into nautical navigation. Snapshot only replay-visible state, avoid live object references and make review read-only |
| Verify.ps1 and living/playthrough.gd | Retain all 17 checks, add isolated saves and a seeded multi-vehicle replay. Run the same timestamped orders at 1x, 5x and 60x with pause and restore. Compare simulation events, not screen frame counts |

### Scope and failure tests

- At a shared landing spot, issue simultaneous launch and return requests. Confirm exactly one exclusive owner, documented order and no lost reservation on quick-load.
- Manually take a scout away from a delegated patrol. A replacement requires spare capacity and explicit permission. An infeasible task must report a gap once and wait for a relevant change.
- Reuse a traffic slot after the old contact exits. A previous shadow assignment must not silently attach to a different vessel. Add a contact-generation ID.
- If an alternate host changes course or is lost, recompute feasibility and notify the player. Reject incompatible landing, service or recovery requests without deducting stores.
- Save during a battery swap, refueling, recovery and an interrupted survey. Restore without duplicate credits, spurious alerts, elapsed service while paused or retroactive observations.
- Run failures as well as perfect patrols. Verify that the theater map, results, log, replay and saved watch agree on vehicles launched, returned, transferred, expended or missing.

**First implementation checkpoint.** Ship the roster and compatibility readout with existing helicopter behavior unchanged. In the same development cycle add the first reusable scout, manual return and one real resupply cycle. Do not mark drone gameplay complete based on a menu alone.
