# U4.3 | Saved command

From [Survey.cmd](Survey.cmd), press **X** to open the rehearsal. Select Career or Theatre Command with **Tab**, then press **J** to start or resume that role. Check the heading says **Saved command**. Each role has one continuing branch. Starting a saved command always uses the standard roster. The five rehearsal presets have no effect on those files.

| Key | Saved command behavior |
|---|---|
| H | Commit Far Lantern if it has sufficient fuel and authority |
| A | Career requests Winter Sound. Theatre assigns it. The opening scenario grants eligible requests |
| N | Advance by up to an hour, stopping at the next decision |
| Enter | Advance to the next event. Without an assigned escort the order is deferred at deadline |
| F | Between orders, request one two-hour, 25 t transfer from Quiet Harbor to Far Lantern |
| M | Inspect the chart at the saved UTC. Enter toggles a paused 3D view. Return with M |
| F5 | Create another checkpoint without advancing time |
| C | Leave the saved role for rehearsal. To resume, choose the role and press J |
| X | Close command and return to the paused Caribbean bridge |

Saved mode is turn-based. No campaign time elapses while the game is closed. Viewing the map cannot advance or reverse a campaign. Civilian positions are reconstructed from the timetable at that UTC. The separate survey still runs freely. The command clock ends at the second deadline. Live command of individual ships, dynamic evidence and mission handoff are planned for U4.4. Outcomes use scripted reports and fixed mission fuel budgets. The fuel transfer models a reserved time window and stock movement, without rendezvous navigation or pump simulation.

## A reproducible journey

In a fresh Career, press H and N. Reopen with X and J after a restart. The lead should still be committed, with 48 t reserved. Enter settles the first order at 09:00 UTC and leaves 602 t aboard. Press F and N. An hour into service both inventories must be unchanged. Enter completes service at 11:00, leaving 627 t aboard the lead and 875 t aboard the supplier. Enter opens LW-02 at 03:00 the next day. A and Enter hand it to the relief ship. Winter Sound should have 444 t left and remain committed until 21:00. The first outcome stays uncertain.

In the other role, assigning relief to the first sailing instead blocks reassignment when LW-02 opens. The earlier reservation overlaps departure, even though it ends before the later deadline.

## Why recovery works

[Ledger.cpp](Source/Trident/Ledger.cpp) applies each action to a copy first. Only a successfully published generation replaces the active state. A rejected action cannot consume fuel. The journal records accepted actions. Its snapshot includes package identity, role, simulation time, pending assignment, service timing, roster, inventories and one receipt per settled order. Replay from the immutable starting definition must reproduce that snapshot exactly. This is why retrying a deadline after a crash cannot debit the same order twice.

The two alternating files per role live under Unreal/Saved/Campaigns. The writer reads back its staged file before replacing the older generation. Recovery ignores incomplete .pending files, replays both candidates in memory, checks the package and checksum, and selects the newest valid one. With no compatible generation the game preserves both files and reports the problem. This protects against accidental corruption. It does not authenticate files, migrate earlier definitions, synchronize multiple writers or guarantee storage durability on power loss. Back up both generations together. Avoid running two copies on the same saved role.

## Verification

[LedgerCheck.ps1](LedgerCheck.ps1) launches five fresh UE processes with a unique test folder under Saved/Tests/LongWake. [Input tests](Source/Trident/LedgerTests.cpp) cover active assignment, partial transfer, completed transfer, relief, deliberately truncated latest generation, abandoned staged write, retry and independent role histories. The test never modifies player saves. Captures are Saved/Ledger1.png through Ledger5.png. Run [CampaignCheck.ps1](CampaignCheck.ps1) separately to verify rehearsal isolation and [PacificCheck.ps1](PacificCheck.ps1) with and without -Local to test the two survey views.

The UE 5.7 development build passed all five restarts at 1024 by 640, including recovery to generation 9 and one settlement back to generation 10. The integrated build passed the campaign rehearsal, both Pacific suites and the standard U3 checks run individually, including the missing-file fixture, audit, voyage, spectral replay, watch, traffic, regional weather, atlas and survey. The optional scale run, paired GPU benchmark, packaged builds and power-loss durability were not tested.

### U4.4 checkpoint • LW1 preservation only

Editor Development 5.7.4 with Cesium 2.33.0. Baseline 198e958 and revised LedgerCheck.ps1 -Width 1024 -Height 640 both passed phases 1–5. The four final role/slot files matched by SHA-256. Local evidence under Saved/Base198-01a2d057-2f2f-78c6-804c-5cb6bbe9b85f/run and Saved/Tests/LongWake/B92DCE527B494471ACB132AD192C3DED. Phase 1 first failed with “Stale session replaced fallback generation” in StaleFailure.log in the baseline folder.

| Check | Observation | Status |
|---|---|---|
| WorldStudy → Ledger → CampaignHUD | Career H N reaches 04:00, generation 3. Enter F N resumes mid-transfer. After completion and opening, A Enter settles at 15:00 next day. Theatre A Enter Enter reaches 03:00 with relief occupied. A refused. | Legacy pass |
| LedgerTests phase 1 | Directory blocking pending file leaves generation 1 unchanged. Retry succeeds. Older desk copy cannot overwrite generation 2. | Pass |
| Ledger::Publish | Compare loaded package and both observed slot texts before staging. Reopen after external changes. An unreadable or empty existing slot blocks writes until backed up and repaired. | Sequential protection only. Concurrent writers remain unsupported. Package swap needs injection. |
| Ledger::Apply / CampaignHistory | Relief or second order still manufactures identification. Availability compares opening even after release. Lead releases at deadline. | Open. Isolate LW1 before changing outcomes. Test zero evidence and exact release. |
| PacificHUD / WorldStudy | Tab and H expose survey targets. Orra.pack starts 6 October 00Z with 120 hourly samples. | Open. Separate authorized views and test hour 119 plus one second. |

No LW2 migration or live watch yet. Preserve legacy receipts without interpreting them as observations.
