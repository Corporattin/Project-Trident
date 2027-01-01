# U4.0 and U4.1 | Command rehearsal

For a persistent career, use [saved command](Ledger.md). The instructions below cover the disposable rehearsal.

Launch [Survey.cmd](Survey.cmd). From the regional bridge, press **X**. The voyage pauses. Press X again to discard the rehearsal and return paused. Space resumes the voyage. In the rehearsal, Space, F5 and F9 cannot operate the voyage.

## Two journeys

| Input from a fresh rehearsal | What to check |
|---|---|
| A, A, H | Career requests Winter Sound. With approval it has 492 t remaining and cannot start the next order at 03:00 UTC. Its release is at 09:00. The second request fails without spending fuel. Far Lantern takes the sailing and has 554 t left. |
| Tab, H, A | Theatre Command retains Far Lantern on the uncertain report. Winter Sound takes the second sailing and finishes with 444 t. The first report stays uncertain. |
| P, A, H, A | Delayed assistance misses the first watch. Keep the lead and obtain relief for the second. |
| P twice, A, H, H | Declined assistance leaves the original escort responsible for both watches. |
| P three or four times, H, A | Low reserves or loss prevent the lead from taking the order. Defer, then assign or request the other escort. |

R resets the same case. Tab and P restart with a different role or case. F7 changes contrast for the preview. C reloads the campaign and resets the rehearsal. These actions discard temporary outcomes. Each order settles at its deadline with a scripted report. The opening watch assumes an accepted relief request supplies confirmation. In real play an assignment alone must never identify a contact.

## Inspect an atlas draft

K loads the [offshore Kingston example](Content/Campaigns/Kingston.json). It uses the save handler in [atlas.js](../world/atlas.js), with a container vessel suggestion, hour zero and the initial voyage coordinates. To inspect another export, put Trident-area.json in Unreal/Saved and press I. The importer reads that file only on request. It accepts trident.study-area.1 up to 32 KiB and eight nesting levels. Use named center_deg coordinates. The weather label and elapsed time are provenance. Camera zoom, vessel suggestion, snapshot and navigationChecked cannot approve a start.

The inspection is a stationary point exercise. Left and right shift the start by six hours. Up and down change duration by one hour. The default is six hours from 20 January 2024 at 00:10 UTC. The existing Caribbean water mask and authored weather provider supply independent checks at the start and end. Move offshore if the center is dry. Shorten the window or move it earlier if it extends beyond day 30. No route, bathymetric clearance, harbor navigation or Pacific weather is implied.

## Structure and limits

[LongWake.json](Content/Campaigns/LongWake.json) is the immutable briefing for the [campaign](LongWake.md). Version 1 accepts exactly two ordered assignments, two escorts and a support ship. The support ship is recorded only. Calendar offsets are seconds from the UTC start. Expenditure is a fictional per-order allowance in kilograms pending integration with movement. The availability check includes the protected reserve. No ship is replenished between assignments.

[Campaign.cpp](Source/Trident/Campaign.cpp) reads definitions and checks references before replacing the old definition. [CampaignHistory.cpp](Source/Trident/CampaignHistory.cpp) handles a separate mutable copy. This separation lets us repeat an order with low fuel without changing the starting inventory or touching the actual voyage. The number of completed orders identifies the only order eligible for settlement. A receipt prevents a duplicate fuel debit within this rehearsal. A release exactly at the next start permits reuse. A fresh report received exactly at deadline counts.

[CampaignHUD.cpp](Source/Trident/CampaignHUD.cpp) draws the summary. Coverage checks run on input. Opening the desk suspends live ship updates and creates no additional fleet actors. Press M for the [U4.2 strategic survey](Pacific.md) or O to check an atlas draft against the fictional Orra layer. Saved command is available separately. Live order observations are planned for U4.4. No general editor, scripted combat or full Pacific simulation ships with this preview.

## Verification

Build TridentEditor in UE 5.7. Run CampaignCheck.ps1 for [input journeys and rule checks](Source/Trident/CampaignTests.cpp), then WatchCheck.ps1 for the existing bridge and restart. The first check stages its own atlas file in Saved/CampaignTest, compares the live save fingerprint, and requires six fresh screenshots under Saved/Campaign*.png. It logs the time for 1,000 repeated in-memory Kingston validations. That measurement excludes disk and rendering. It cannot establish frame rate or large fleet performance.

Development verification on 31 December 2026 passed the Unreal campaign checks at 1280 by 800 and 1440 by 900. Reviewed opening, second order, results, high contrast, atlas and bridge captures. The final 1440 run took 20.14 ms for 1,000 warm validations. WatchCheck passed reports, controls, arrival and restart. Only the affected Unreal suites were run. Packaged play, full U3 regression and paired graphics benchmarks remain unverified for this change.
