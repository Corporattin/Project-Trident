# Unreal campaign acceptance record

The test target is a private, Windows-only development build. Automated play is evidence of game behavior under the stated conditions. New-author usability, screen-reader access, native high-DPI behavior and learning time need human evaluation.

## Evidence

Paths beginning with a run ID are under Unreal/Saved/Tests/Watch. Other evidence is under Unreal/Saved unless indicated. WatchJourney.ps1 records the exact process arguments in phaseN.txt and captures phaseN.log for Development. Use the inner executable in Trident/Binaries/Win64 with -Package. Phase numbers are ordered within a profile. The default seed is 17. Keep 1 then 2 and 12 through 17 together. The outer Trident.exe is for normal play.

| Requirement | Build and action | Expected and observed | Status and artifact |
|---|---|---|---|
| Live campaign | c0129ef Development, 1024 by 640, roles and failure journeys | Career request survives restart, second hull changes, uncertain plays stay unresolved, missing weather and interrupted writes recover | Passed 9064E143FE5D473796FE63C91E0996FF |
| LW1 | c0129ef isolated packaged profile, four historical slots | Cancel, copy, advance and reopen keep both originals | Passed 4BA2B52069AB4295A6CD27570E9C673A phase 4 |
| Creator | e8155e8, edit title then publish Career and import into Theatre | Two receipts per role. Shuffled three-order revision and rollback in phase 9 | Passed 693C051B538C4DB9BFA20D6FCD213F2F, AADB1500457543D0AD9890E9139CF5C3 phase 9 and 990C247B599448DFBFB38596D07DB2D3 phase 10. Earlier phase 10 checked for launch on entering the editor and failed there |
| Date line | 1fc142f, synthetic one-second steps, 1024 by 640 | Same 72 ordered events and final digest 2171783494 at 1, 60 and 7200 steps per batch. UTC ends at 2592000 s. Ten services, 297372797 g consumed, 283518258 g supplied, 446145461 g remaining | Passed 8A3927DD9E584DB794B7875738F495CC phases 11 through 17 |
| Seam persistence | Separate processes, same ship | East 179.9000457 to -179.8999533, west -179.9000379 to 179.8999795. Reservation at second 233654, one 28.94209 t top-up at 251654 | Passed same run |
| Packaged data | 1fc142f Development fresh build, spaces, 1024 by 640 | All 17 phase markers and unchanged 56-file installation. Missing dynamic credits widget generated repeated failed spawns. Missing SunPosition icon too | Gameplay passed, asset audit failed. Release-01a2d3e5-6080-7b0c-a9c1-18568d9f3f8a. Supersede this build |
| Clock cost | Same Development phase 11 | 0.052252, 0.046361 and 0.046806 wall seconds. About 49.6 to 55.9 million synthetic seconds per wall second | Logic loop only, no rendering or service contention during timed loop. Separate compile in background |
| Rehearsal and activation | Follow-up editor 1024 by 640 | Prior loss, depletion, lookout off and two normal roles leave no preview slots. Publication interrupted before switching active index retains old branch. Bad import and absent dependency rejected | Passed 70F94CB1B033486AA99F8FDA33BDFA9E phases 8, 9, 11, 18. Initial screenshot caught invalid month formatting |
| Desk input | Follow-up editor 1280 by 800 | Real Slate hit tests on both role desks, two receipts per role, alternate assignments. Remap round trip and supplier reserve check | Passed 8EB065925D6A49FDBB8CF9BCF7192EAE phases 7, 19 and 20. Synthetic pointer at button centers. Bridge pointer control excluded |

### Recordings

The 1080p Career and Theatre clips in 1C9C711D575E4A848E445CB100519C9F show an earlier live watch development build before the final handoff changes. Career joins two processes at 10.5 s. Creator and Passage in E4879702FE444786AAAFFA906F2C623A show 1fc142f at 1280 by 800. Creator uses a controlled edit box value and simulated commands. The first passage clip predates the route chart and date fix. All are silent Unreal screenshots sampled each rendered frame with input holds, encoded to 12 fps, accelerated simulation jumps and no claim of real-time playback speed. Verified full decode and sampled frames. B11233FA49A04C17B0C3C77F9958D623 timed out during GPU contention and is excluded.

### Regression context

See [paired evidence](WatchEvidence.md). The earlier isolated WatchValidation-01a2d28a-953e-71ab-86ff-ae70cdea27ac snapshot also passed VerifyU3 -Scale and FleetPerformance -Pairs 3. The scale log reports game p95/p99 in ms of 36.503/54.542 without extras, 24.210/29.586 with 100 extras and 24.482/25.194 with 10000 scheduled trips. RSS samples were 2603, 2640 and 2614 MiB respectively. 12 misses in the schedule case. These are existing scale scenarios, not 10000 Northlight vessels. Raw versus grouped fleet median game p95 was 22.396 versus 23.504 ms while render p95 varied sharply. Other GPU and build work overlapped. Treat these as diagnostic measurements only.

### Reproduction

Run BuildWindows.ps1 -Workspace with a fresh path. Use ReleaseCheck.ps1 -Install with a Windows output directory, -LegacyFixtures pointing at the four original LW1 test files and -ImportFile pointing at the published phase 8 exercise. Run AuditPack.ps1 separately to extract and compare campaign data. Run WatchJourney.ps1 -Measure -Scenario 1,2 separately from recording. Pass its output directory to python watch_timings.py. The script excludes opening menu samples and uses nearest-rank percentiles. Hitches over 33.33 ms and 100 ms are counted. Input timers include command validation, persistence and UI refresh.

### Packaging failure and correction

The initial Development package omitted a dynamically loaded Cesium credit Blueprint. The desk still opened, but a failed spawn recurred every frame. The project now cooks the plugin content excluding tests, includes the SunPosition icon and treats missing runtime resources and failed actor spawns as test failures. The editor lacks optional VisionOS launcher icons on this Windows installation. Only that icon directory is exempted.

An intermediate attempt to reuse the secondary build directory failed in AStudyPawn::InitTrip at the first FString assignment. Symbolized crash evidence is in 96DA3E0A3DAC4650AA57F8A9051B3702. The compile log omitted Passage.cpp despite a change to the pawn layout. Shipping linked old object files without newly added functions. Copying files with preserved timestamps into an active build directory let old and new object code disagree on where fields live. In the corrective build all project translation units and generated glue were forced through compilation. Use a fresh directory for reproduction, as in BuildWindows.ps1. Do not use the intermediate Candidate or Debug folders.

The replacement chart film is ADE9CD1F5259458F840875BF44A1966A/Passage.mp4, 180 frames in 15 s. At 5 s the decoded frame shows 2017-10-07 08:36:38 UTC and 2017-10-06 20:36 ship time at 179.89995 W. B088BF876AA841ABACB1D716F4DBDEDE passed imported Career and the enlarged-text guidance and bridge return at 1024 by 640. Guide content requires vertical scrolling there.

## Windows verification

The corrected builds live under Downloads/Trident Release 1fc142f in Verified Development/Windows and Verified Shipping/Windows. The parent directory carries the earlier base revision. The Verified packages contain the follow-up sources in this report. Their final-Development.log and final-Shipping.log show successful UAT and zero cook errors and warnings. Development occupies 635419689 bytes in 56 files. Shipping occupies 432031906 bytes in 41 files. Allow 1 GiB per install plus space for local profiles, recordings and traces.

AuditPack verified the extracted project config and all nine campaign file hashes. See Saved/Pak-01a2d3ed-bc4d-7dc4-b6cd-11887ca4be51 and Pak-01a2d3ef-0807-7753-a5e1-028607bd8a7e. UFS manifests include the credit widget, SunPosition icon, Entry map, English engine localization, plugin descriptor, shaders, data and materials. The watch menu itself is native UMG. Trident text remains English only. The Win64 executables integrate the runtime plugin. Packaging was performed from an isolated project and used installed UE tools, shared system caches and the local plugin. No personal profiles were staged. The inventory covers loose files and container bytes. It cannot certify absence of every possible embedded string or redistribution rights.

Both configurations ran from paths with spaces, using new GUID sandbox profiles via -UserDir. The game used the installed local Corridor tileset with no supplied network credentials. No OS networking, firewall or other application settings were changed. This is evidence of local data paths on a network-capable development machine. A disconnected machine without Unreal installed remains untested. Do not distribute this as an offline-certified release.

The 17 corresponding LW2 files in the earlier c0129ef package and the rebuilt Development profile matched by SHA-256 after phases 1, 2, 3, 5, 6 and 7. This covers identical scripted commands and recovery fixtures. It does not guarantee compatibility with every possible third-party revision.

## U5 technical decision

Hold expansion. The narrow interfaces worth keeping are role-independent watch commands, explicit UTC adaptation, observation eligibility by original time and delivery, replay-validated journal generations, separately pinned authored branches, and a renderer-independent passage step. The date-line trial is separate from the Orra campaign. Sharing a menu and coordinate conventions does not merge their service queues.

| Milestone | Demonstrated | Blocking broader acceptance |
|---|---|---|
| U4.4 | Two distinct authority paths, alternate escort use, live visual aging, uncertainty, delegation, service, spacing and receiving-unit checks. Journal restoration, archive copies and denial cases | No general local helm routing or diversion planner. Simplified radio and acknowledgment model, no exhaustive hidden-world equivalence, limited search and after-action timeline. Finite journal. Remapping limited to desk shortcuts |
| U4.5 | Reusable Orra template and blank form, field editing, atlas center, dry validation, disposable role and adverse rehearsals, publication, import, revision rollback, three sequential orders with shuffled hulls | Fixed three capability slots and one corridor at a time. No general prerequisites graph, bounded recurrence, full geography search, force marketplace, coverage inspector, removal workflow or independent new-author study |
| U4.6 | Strategic WGS84 line, repeated east and west crossing, provider-bounded clock, checkpoint replay, once-only replenishment and 30-day synthetic equality | No continuous strategic-to-local handoff, multi-agent berth arbitration, alternate pack recovery in the passage UI, asynchronous origin and eviction stress test, or combined 100-visible plus 10000-scheduled proof. The exercise tests a fixed hold and clock limit. It cannot establish operational routing |
| U4.7 | Two local build configurations, package integrity checks, archived output, isolated journeys and recordings | New-machine offline test, high DPI and live resizing, full pointer bridge, tracing attribution, distribution review and human accessibility still open. No performance clearance |

First proposed U5 slice after closing the gates is one delayed relief run from an existing save. Let a player choose a substitute, approach the station under the same UTC authority, switch to the bridge, lose sight and reacquire, then reconcile a shared berth once across a restart. Accept only if both roles see authorized information, the calendar and stock match without rendering, and enlarged controls work at the smallest resolution. Keep combat, damage, broader patrol migration, multi-vessel AI, aviation, drones, economics and promotions outside this slice.

## Rendering follow-up

The Verified Development run in Saved/Tests/Watch/9AC07A57112C4F7EB5D0572E0686C926 used 1280 by 800, -NoVSync and CPU, frame, GPU, file, bookmark and load-time traces without screenshots. The full-screen desk still rendered the underlying scene. Median tick intervals were 66.199 ms on first posting and 65.876 ms across restart, bridge and return. The latter had p95 110.626, p99 112.447, worst 144.344 ms and 68 intervals above 100 ms. Unreal Insights frame scopes confirmed p95 of 110.602 ms game, 110.606 render and 110.459 graphics queue. These scopes can include waits and overlap. Do not add them or attribute all of a queue interval to active hardware work. Machine-wide GPU utilization sampled at 100 percent.

The Play builds suppress world rendering only while the opaque desk is on screen. The bridge and exiting the desk restore the original viewport behavior. Toggle -DrawBehind in WatchJourney for a controlled comparison. The original role and navigation steps passed at 1024 by 640 in 330DA720A2694B44AAC0755888F16692 after this change. A single-frame preview missed the final word until auto-wrap settled. The follow-up 51017BCE8F2641C5A84237CD477639BC frame 68 shows the full warning and buttons. Recreate the profile using -Scenario 1,2,18 -Measure, then run ExportWatch.ps1 -Folder <run> followed by python watch_timings.py <run>. Export uses the installed Unreal Insights in headless mode and a path without spaces for the trace folder. Top-level trace scopes omit the first 26 frames and may include two additional startup or closing frames relative to the pawn samples.

Play Development and Play Shipping are the intended test installs. Their parent folders include documentation, Cesium notices and a reference inventory. The binaries use the same game sources as this follow-up. The earlier Verified packages are comparison points only. No public release approval.

| Windows run | Expected and observed | Saved evidence |
|---|---|---|
| Verified Development | 21 phases passed at 1280 by 800. Zero log warnings in the gameplay suite. Includes pointer journeys, enlarged guide, repeated seam restarts, LW1, both imported roles and independent exercise branch | Release-01a2d3ed-bf0f-7b94-a932-5c8d3ce1e3fa |
| Verified Shipping | 10 short-suite phases passed by process status and durable markers. Shipping logs disabled | Release-01a2d3ef-0aa6-7231-acba-0705621a5747 |
| Play Development | 10 phases including Career process restart, Theatre, interrupted saves, workshop, 30 days, round trip, LW1 and separate import sessions. 56 files, 635420713 bytes, identical after testing | Release-01a2d3f3-af53-7e6b-941f-047095969179 |
| Play Shipping | Same 10 phases with successful Shipping markers and exits. 41 files, 432027298 bytes, identical after testing | Release-01a2d3f4-bf9e-7d02-9ce6-26e645207a1f |

Both final play packages logged zero cook errors and warnings. Use the Play Shipping folder under Downloads/Trident Release 1fc142f. Extracted config and data checks are under Saved/Pak-01a2d3f3-acf4-7bc5-9386-5b44c37da4f1 and Saved/Pak-01a2d3f4-bd85-7610-a0d5-1503bf3ef705. The full 21-phase run preceded the rendering-only change. The short suite uses phases 1, 2, 5, 7, 9, 11, 18, 4 and a separate profile for 10 and 21. System-wide resource contention during some build and smoke runs makes those runs unsuitable for benchmarking.

### Measured results on Play Development

CompareDesk.ps1 used 1280 by 800, seed 17, identical production assets, fixed phase 1 commands and 155 non-menu tick intervals per run. The order alternated Behind/Desk, Desk/Behind, Behind/Desk. The only change was drawing the hidden world under the same opaque widget. Keep traces in Saved/Desk-01a2d3f6-55aa-774b-b5e6-a2a3d52e4d3b. The graphics device was also in use by another game. No benchmark included simultaneous Trident builds, recording or package tests in this series.

| Median of three run statistics | Draw behind desk | Suppress hidden world |
|---|---:|---:|
| p50 ms | 66.282 | 21.739 |
| p95 ms | 127.499 | 36.284 |
| p99 ms | 144.737 | 92.071 |
| Worst across three runs ms | 210.836 | 101.838 |
| Total intervals above 100 ms | 38 | 1 |

The paired change applies only to the desk. See also the earlier 100-hull comparison with 2211efc in WatchEvidence.md. Its median p95 changed from 20.113 to 20.651 ms. No comparable final-build 100-hull improvement has been established.

Saved/Tests/Watch/BF2A57ADBFCD4039921A1B3A037E0063 contains phase1, phase2 and phase18 .utrace files, CSV exports and report.txt. Phase 2 resumes, enters the bridge, changes speed, advances five minutes and returns to the desk. Phase 18 exercises the date line. Results are absolute timings for accelerated, rendered input fixtures with no screenshot capture.

| Section | p50 / p95 / p99 / worst ms | Over 33.33 / 100 ms | Peak / last 20 median RSS MiB |
|---|---|---|---|
| Fresh posting | 21.70 / 74.33 / 94.84 / 95.34 | 10 / 0 | 1547 / 1527 |
| Resume and bridge journey | 21.86 / 111.65 / 202.88 / 244.75 | 99 / 67 | 1696 / 1585 |
| Bridge subset | 110.37 / 202.88 / 244.75 / 244.75 | 77 / 64 | 1696 / 1650 |
| Passage | 21.84 / 23.39 / 86.79 / 100.58 | 9 / 1 | 1535 / 1525 |

The combined phase 2 game, render and GPU frame p95 values were 111.721, 111.698 and 111.373 ms respectively. Peak graphics scope at trace time 5.31655 s was 289.87 ms. SceneRender took 223.90 ms including 120.71 ms in BasePass. Repeat 2A50FE5EF1E14C8EAEE1F5D03E5AC169 bridge p50/p95/worst were 110.20/181.31/215.12 ms. The repeat confirms a material tail-latency problem. A dedicated GPU run is needed before assigning causality or accepting the bridge. Do not reduce traffic or visual quality to pass.

Command-path costs in phase 2 included 64.25 ms for resume, 60.25 ms entering the bridge, 0.87 ms returning and 3.47 to 6.84 ms for the two main assignment confirmations and settlement actions. These include validation, UI and storage. The LW2 pair and passage checkpoint together occupied 760 bytes. Cold boot, isolated disk latency, per-process VRAM, CPU load, bytes read, active tile counts and region cache churn remain unmeasured in this run.
