# The Long Wake • offshore watch

Start **Survey.cmd**. In the Unreal development build choose **1 Career** or **2 Theatre**. The two roles keep separate histories. The first order opens at 03:00 UTC on 7 October 2017. All hulls, staffing, operating limits, radio traffic and passenger counts here are fictional.

## Try the two watches

* In Career try D. Direct assignment is refused. A previews a request for Winter Sound. Y submits it. E advances to headquarters' response. A request made after the first part of the decision window may be withheld.
* In Theatre A and Y assign Winter Sound directly. H and Y use Far Lantern instead. Before accepting, compare the release date with tomorrow's 03:00 opening. Booking both hulls may leave no spare at that opening.
* E advances to a decision. T advances five minutes and N advances up to one hour. Each stops at the next order boundary. A visual observation needs one minute to reach the desk. B acknowledges the watch while the escort can see the movement. L toggles the lookout. U explicitly reports uncertainty.
* M opens the assigned escort's local view. Left and right rotate the view. F8 toggles a steady camera. V changes the speed limit. T moves five minutes. M returns. A speed limit is an upper bound. The vessel can wait offshore or slow down behind the passenger movement.
* After the first deadline, F and Y attempt a 25 t transfer from Quiet Harbor at East Haven. Advance one hour and reopen to check the service in progress. Both stocks change together only on completion. C cancels a pending request or an unfinished transfer.
* Advance to 8 October. Try to reuse yesterday's ship. It is occupied until 09:00 UTC. Choose the free ship or delay. On completion the two decisions stay available in the review. There is no combat phase.
* G opens the guide. P changes print size. F7 changes contrast. X from the desk returns to role selection. Choose 3 for training or X from role selection for the Caribbean bridge. From that bridge X opens rehearsal and W opens the watch menu.

## Saves and rollback

Keep a backup of the entire Saved/LiveWatches folder. An editor launch uses Unreal/Saved. A packaged launch uses the game's Saved directory under its selected profile. Do not run simultaneous writers on a branch. A desktop file move does not promise durability through power loss.

The LW2.1 opening recipe includes the role, seed and content identity. Each accepted action extends a bounded journal (4,096 actions, file reader capped at 32 KiB). Replaying the journal must reproduce the saved time, fuel accounting, commitments, receipts and report digest. The two-order scenario has bounded duration. New rules need a new revision before release. A checksum detects accidents, not deliberate tampering.

LW1 training continues with its original scripted evidence and fixed debits. Keys 4 and 5 inspect each role's archive. Y opens a separate continuation in LiveWatches/LW1. Z cancels. Returning to training and J opens the original branch. Never infer real observations from a historical LW1 outcome. New live watches start at the opening.

## Simulation assumptions

One minute is the integration interval. The epoch is the campaign start. UTC seconds convert to Orra hours from 6 October 00:00 UTC, independently of Caribbean time. The last historical interpolation sample is hour 119. Movement follows the pack's checked offshore polyline. Along-track current, headwind and significant wave height affect progress. Hotel load applies while stopped. The fictional propulsion term varies as the cube of speed through water with a wave penalty. State records kg multiplied by 3,600 so fractional fuel survives a save. At a fixed power coefficient, doubling speed multiplies the propulsion term by eight. The 48 and 96 t figures are planning allowances only.

The route strip is distance along the route, not a geographic navigation chart. Departures, port approaches, guest passenger loads and service are abstractions. The exercise uses a single checked ferry route. It does not provide collision avoidance for independently navigated groups.

| Movement | Original departure, berth, free in pack hours | Watch change with seed 17 |
|---|---|---|
| 42008 | 30.000, 33.622, 35.122 | Machinery loss adds 29 minutes. Berth 34.106, free 35.606. Movement 42031 waits 30 minutes. |
| 42015 | 58.000, 61.301, 62.801 | Larger sailing with 480 passengers. No added machinery delay. |

Civilian tracks are checked against shared terminal occupation and continuous closest approach. Delayed tracks preserve their existing leg durations. Recomputing their through-water speeds under new forcing remains open. Identification comes from a delivered visual on this watch, never the order index or hull choice. Radio and relay traffic alone cannot identify. A visual older than the order limit is ineligible. An acknowledged watch needs 15 minutes of close contact. The desk keeps passengers pending until the modeled destination report. These are game rules.

## Verification

Run WatchJourney.ps1 with -Width 1024 -Height 640 -Seed 17. The test chooses a new GUID under Saved/Tests/Watch. Phases 1 and 2 run in separate processes sharing only that test folder. Phase 3 disables both lookouts. Phase 5 is Theatre and phase 6 exercises a late request. Supply -LegacyFixtures pointing to the original four disposable saves for phase 4. Never pass a personal campaign folder. The packaged test uses -Package with a direct game executable and an isolated UserDir. Record with -Record -Scenario 1,2,5 -Width 1920 -Height 1080 and encode with EncodeWatch.ps1 -Folder pointing to the printed directory. The automation injects Unreal controller key events. It is not a new-player usability study.

## Reference decisions • reviewed 1 January 2027 on the build machine

* [UE 5.7 subsystem lifetime](https://dev.epicgames.com/documentation/en-us/unreal-engine/programming-subsystems-in-unreal-engine?application_version=5.7) supports the game-instance owner. Installed UE 5.7.4 InputKeyEventArgs.h provides CreateSimulated.
* Installed Cesium for Unreal 2.33.0 CesiumGeoreference.h describes longitude, latitude and height conversion. The watch uses local marine coordinates. It does not claim Cesium terrain coverage in fictional Orra.
* [IMO AIS overview](https://www.imo.org/en/ourwork/safety/pages/ais.aspx) informs the separation of broadcast identity and sighting. The latency and criteria are fictional.
* [Microsoft XAG 112](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/112) informs keyboard and focus testing. Human accessibility verification remains open.
* No new third-party geographic or sensor dataset was imported. See Pacific.md for the existing offline pack. Reference pages are linked for study only.


### Additional watch controls

Q cycles 1x, 60x and 7200x. Space starts and pauses the desk clock. Progress commits at one-minute boundaries. The maximum catch-up per rendered frame is four minutes. T, N and E also work while paused. Opening a plan pauses the watch. R delegates acknowledgment of a delivered sighting. In Theatre, J attaches the second escort at East Haven or detaches it. K requests a transfer of watch after both escorts arrive. A two-minute response is required and loss of visual contact can prevent transfer. The group follows the authored offshore legs. G lists coordinates and the last delivered visual, when present.

The arrival report in this exercise is a fictional five-minute delay after offshore docking. The route display is a distance strip with labels and ship positions. Remaining gaps include flexible geographic routing, measured fallback speed on diverted legs and fully configurable controls.

Choose R on the posting menu to swap two desk shortcuts. Z restores defaults. X closes settings. The editor and bridge keep fixed keys. Shortcut swaps do not change the saved command history. In the guide, current is signed along the track and speed through water excludes projected current.
