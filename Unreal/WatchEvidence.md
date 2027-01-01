# Watch verification log

All results here are automated Windows tests. No independent participant has evaluated the menus. The original checkpoint is 2211efc. Evidence stays outside Git in Unreal/Saved. Unreal 5.7.4, Cesium for Unreal 2.33.0, Development, seed 17 unless specified.

| Requirement and test | Expected | Observed | Evidence relative to Saved |
|---|---|---|---|
| Original LW1 generations and two roles | No serialized change | Pass, all four equal to 198e958 by SHA-256 | Base198-01a2d057-2f2f-78c6-804c-5cb6bbe9b85f/run and Ledger.md |
| Launch with delayed machinery | Reject conflicting timetable | First run stopped. Retiming 42031 by 30 minutes passed the subsequent checks. | Tests/Watch/397CAC017F6742B2828B263CA5B900EB/phase1.log and Tests/Watch/563EA1D69BE148B2B7A108D18A1D43D1/phase1.log |
| Enter local bridge from isolated desk | No survey dependency | Failed in Ocean.cpp when the wake looked up an empty survey. After repair, passed with assigned escort and local water | Tests/Watch/DF65B3717DD040448A50080A91B86AD9/phase2.log and Tests/Watch/D2A724654854466EB0BC3EE0D5E155B6/Watch2-005.png |
| C1 Career | Direct assignment denied. Request authorized after 900 s. Quit at 03:20 and reopen. Relief still busy on day two. | Pass. Reuse rejected at 03:00 on day two. Far Lantern took LW-02. Transfer stocks cancel across fleet. | Tests/Watch/D2A724654854466EB0BC3EE0D5E155B6/phase1.log and phase2.log |
| F3 | Stand down lookouts for both assignments. No confirmation. | Pass, both uncertain. Visual age boundaries and release boundary checked separately. | Tests/Watch/C25AA5E8290543109821D05861894825/phase3.log |
| LW1 continuation | Copy Career generation 10 and Theatre generation 4. Save again, repeat import. | Pass. Reopened advanced copies, original records unchanged. No sensor records reconstructed. | Tests/Watch/C25AA5E8290543109821D05861894825/phase4.log |
| Theatre | Assign Winter Sound directly. Return from local view, change to Far Lantern. | Pass | Tests/Watch/F49F19C6159C42139D8C9E0EB19FF774/phase5.log |
| Late aid and uncertainty | Refusal on LW-01. Keep 240 unresolved. On LW-02 distinguish acceptance from sighting. | First test tried acknowledgment before a visual. Correct denial. Retry after sighting passed. | Tests/Watch/F49F19C6159C42139D8C9E0EB19FF774/phase6.log and Tests/Watch/B0E57E78E44D4C8EB1E1EFB342CFD254/phase6.log |
| Failure injection and group rules | Block pending file, retry, damage latest generation, revert, restore weather, test unavailable escorts, group and paced clocks | Phase 7 passed. Controlled state copies. Tested 300 seconds at all rates with bounded catch-up and an explicit pause. | Tests/Watch/F91354C7F271402EAB0439A2973F5171/phase7.log |
| Windows package smoke | Stage loose tiles and raw game data and pass Pacific survey | Initial Game compilation failed on DrawTextW and editor-only slot name. Repaired build passed 245 trips, 24 queued, 10,000 weather queries in 1.69 ms. This early packaging smoke predates the live menu. | Smoke-01a2d076-febf-7848-b534-585a378cd707/Smoke.log |

## Recordings

Tests/Watch/1C9C711D575E4A848E445CB100519C9F contains Career.mp4 (40.50 s, 486 frames) and Theatre.mp4 (33 s, 396 frames). H.264, 1920 by 1080 at 12 fps. Full decode verified with ffmpeg. Representative decoded frames inspected. Rendered Unreal controller-input journeys on the development tree based on 2211efc, before adding continuous pacing and optional second escort. One sample per captured frame, 18 frames per input. Career cuts across process restart at 10.5 s. No game time passes over that cut. Both use explicit time jumps. Silent. These runs are excluded from benchmarks.

## Outstanding acceptance checks

A delayed radio relay cannot count as a sighting. Radio conflict still uses authored cues. Independent corroboration, a staffed relief transfer between moving escorts, flexible routes, service interruption during movement, exactly-once recovery after a failed post-promotion read, focus restoration, rebinding, pointer-only and human evaluation need further checks. Theoretical station time and a direct transit range do not guarantee interception. The simulation uses minute integration and a bounded command recipe. It has no claim of operational navigation fidelity.


## Paired crowd comparison

WatchPerformance.ps1 -Baseline ../../TridentBase2211/Unreal -Pairs 3. Files in Saved/Pairs-01a2d286-612a-7c22-ba34-ce7a6430b716. Development editor, RTX 3070 Ti with driver 621.01, 1920 by 1080, offscreen, no VSync. Baseline detached 2211efc with Windows packaging compilation repairs. After is the live desk build with groups and pacing before the K handoff. Both run the same U36Scale crowd code with 100 moving ships. No video capture. The fixed comparison image precedes frame 60. ScaleStep samples frames 61 through 360. These are thread timings, not combined frame times.

| Pair and order | Game p95 / p99 ms | Render p95 / p99 ms | RSS MiB | Wall ticks/s |
|---|---|---|---|---|
| 1 before | 19.433 / 21.204 | 141.460 / 162.360 | 2602.1 | 14.3 |
| 1 after | 22.482 / 24.297 | 3.483 / 6.449 | 2603.0 | 53.4 |
| 2 after | 20.226 / 21.807 | 140.089 / 161.342 | 2605.2 | 7.5 |
| 2 before | 20.113 / 22.609 | 139.721 / 158.998 | 2641.3 | 8.1 |
| 3 before | 20.693 / 22.467 | 153.973 / 194.741 | 2600.7 | 8.6 |
| 3 after | 20.651 / 22.516 | 139.624 / 158.098 | 2611.2 | 8.3 |

Median game p95 rose 2.7%. The first pair's increase above 10% did not recur. Render p95 exceeded 139 ms in five of six runs. Two point samples during testing showed 100% GPU utilization and 7373–7770 MiB of 8192 MiB in use across the machine. That does not establish causality or attribution. No claim of improvement. Pairs 2 and 3 matched pixel for pixel. Pair 1 mean absolute channel change 0.054/255 with 569 pixels differing by more than four levels. Per-frame GPU timing, worst hitch, median frame time, tile counters, per-process VRAM and attribution remain unmeasured. This performance is not release quality.

### Handoff and restart follow-up

* Saved/Tests/Watch/B3BB0D13EB49430F9E4C15EDEB19143F and 34864B86CA5446999DD82C82654E0850 caught the original transfer failure. At 14,400 seconds after opening the receiver was 3,135.91 m away and had no sight. At 11,400 seconds the earlier attempt at original speed was still 3,678.56 m away (E85A3277D3EC45B6AB4D652BE799933E).
* Tests/Watch/2AC454613C1245688AC586AF2D161130 phase 7 passed after adding a close formation and commanding 22 kn. The receiving escort had a visual at 2,852.53 m at 11,400 s. Verified acknowledgment, release, failed handoff when lookout is down and original dusk rejection. Phase 4 also passed cancel and repeat legacy import. Use O to adjust group spacing. The handoff is modeled in the offshore rules. Detailed formation avoidance is not simulated.
Latest editor input run at 1280 by 800 passed phases 1, 2, 3, 5 and 6 in Saved/Tests/Watch/8F19F8D68E2B42888C92F9D4515E65E8. The isolated earlier build at Downloads/WatchValidation-01a2d28a-953e-71ab-86ff-ae70cdea27ac passed CampaignCheck, both Pacific checks, LedgerCheck and the seven watch phases.
