# Trident sound design | Blue Current

## Live mixer

Open **F7 Audio mix** on the home screen. During Blue Current press Escape to return home first. Pause with Space before opening the menu if the watch should stop. Click a segment or use minus and plus in ten-point steps. Zero silences a channel. Reset levels restores 100% without changing F8 mute. Escape closes the panel. Levels save immediately and carry into the exercises.

- Master scales the entire game. Environment covers water, wind and bow impacts. Machinery controls propulsion and console hum.
- Aircraft covers the helicopter and Kite motors. Interface covers physical switches and feedback. Alerts covers distress and radio. Combat covers all launchers, including a dedicated point-defense player.
- For a quieter bridge, try Environment 60%, Machinery 40%, Interface 70% and Alerts 100%. Percentages scale linear amplitude relative to the authored mix.

## Included effects and attribution

[Sound controller](../living/console_audio.gd) loads Ogg files directly from [living/sfx](../living/sfx). F8 toggles all effects. The main menu shows the setting. Console feedback and emergency alerts have separate players. One watch cannot replay earlier distress calls by loading an existing save. Eight continuous effects follow the listener. The Music channel carries three independent instrumental cues.

| Source | Game files and duration | Use and edits |
|---|---|---|
| [Kenney, Interface Sounds 1.0](https://kenney.nl/assets/interface-sounds), [CC0](https://creativecommons.org/publicdomain/zero/1.0/) | click_001 (100 ms), switch_002 (611 ms), select_003 (383 ms), confirmation_001 (290 ms), error_002 (165 ms), error_003 (533 ms) | Original Ogg files. Buttons, switches, selection, accepted and refused orders, then SOS. [Original license](../living/sfx/License.txt). |
| [jasinski, Beach Ocean Waves](https://opengameart.org/content/beach-ocean-waves), [original recording](https://freesound.org/people/jasinski/sounds/18363/), CC0 | alkaibeach_01 (4 s) | First FLAC excerpt transcoded to stereo Vorbis. A wave rising at the bow can trigger it above five knots. Six seconds minimum between starts. |
| [WuxiaScrub, Helicopter SFX](https://opengameart.org/content/helicopter-sfx), CC0 | rotor (7 s, looping from zero to end) | Excerpt of heli_0.ogg from 12 to 20 seconds with one second of equal-power overlap. Mono Vorbis. Helicopter only. Kite uses a separate motor recording. |
| [Michel Baradari, apollo-music.de, 4 projectile launches](https://opengameart.org/content/4-projectile-launches), [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) | flaunch (0.56 s), rlaunch (2.74 s) | WAVs attenuated, edges faded and transcoded to stereo Vorbis. Playback varies pitch. Keep this attribution in distributed builds. |

The two synthetic launch effects are placeholders for naval equipment. The short cue plays for the point-defense ship. The area-defense ship uses the longer cue. The coastal battery has its own original ignition transient. Live firing events trigger playback. Replays suppress launch events and retain quiet background ambience. A 240 ms real-time window groups salvos. Rotor volume depends on camera distance, chart view, pause and emergency priority. Pitch follows lift independently of tactical time. No real aircraft or weapon identification is implied.

## Soundtrack

- [Sundown](../living/sfx/sundown.ogg) — main title
- [Night Watch](../living/sfx/nightwatch.ogg) — Blue Current patrol
- [Late Light](../living/sfx/late_light.ogg) — victory and F7 preview

Late Light is an original OpenAI Sound instrumental made on 2026-12-24 with a text prompt and no reference recording. The direction keeps Sundown as the anchor and adds late-seventies pop harmonies, clean guitar layers and a more prominent bass melody.

> Original stereo instrumental, 100 seconds. Late 1970s sunlit coastal studio pop with a soft neon nocturnal undertone. At a relaxed 104 BPM, crisp real drums, light shaker, fluid melodic electric bass, warm electric piano and bright layered clean guitars. An affectionate memorable lead guitar phrase answered by a woodwind-like synth, lush overlapping instrumental harmonies widening through the chorus like waves, bittersweet bridge then a bright final reprise. Lively human groove, analog tape warmth, uncluttered polished mix, clean natural ending. No vocals, speech, sound effects or environmental sounds.

## Spatial mix and original score | 2026-12-24

Select **F7 → Music** at home. Use minus to reach zero to silence all tracks while keeping gameplay sounds. F8 silences everything. Blue Current plays **Sundown** during the title and briefing, then fades into **Night Watch** at patrol start. Both play once per visit at real speed. Returning to the menu or unmuting can start the current cue again. Pausing or receiving a distress alert reduces music by 12 dB. Southern Watch and Harbor Shield play Late Light after victory. Defeat and review do not trigger it. Select any track by name in the F7 panel to audition it or click the same name to restart. Closing the panel restores the title selection.

The active camera supplies left/right direction for helicopters, the nearest visible Kite, deck handling, spray and cinematic fleet events. The chart centers aircraft and deck sources. Fleet tactical audio uses the map relative to the followed ship. Launch and impact positions are sampled at the event. Distance reduces gain. Stereo panning does not simulate occlusion, acoustic travel time or surround. Island Passage has startup and shutdown cues without the full tracking model.

| Runtime Ogg | Source edit | Trigger |
|---|---|---|
| late_light | 100 s, seven-second fade, stereo Vorbis | Successful fleet debrief, warm layered coastal pop |
| sundown | First 61 s, unused quiet tail removed | Title and briefing, warm electric piano, melodic bass and guitar |
| nightwatch | 72 s with a four-second fade | Quieter patrol opening, leaves room for the radio |
| rainsteel, turbine | First 17 s each, 1.2 s overlap, 15.8 s loops | Squall exposure and propulsion load respectively |
| spray | First 5 s | Strong bow impacts above 12 knots, shared wash cooldown |
| spinup, spindown | 6 s and 9 s, shutdown reversed, softened edges | Successful takeoff and return, never retasking or loading an airborne save |
| dock | 4 s, softened edges | Either Kite safely returns, excluding battery loss |
| airburst | First 3 s | Successful interception, grouped over 270 ms |
| hullhit | First 4 s | Damage event, takes priority over group cooldown |

All ten assets are original OpenAI Sound generations from text alone. Edited as stereo 44.1 kHz Vorbis using the same gain limits as v1. No game files or outside recordings supplied as source audio. Private masters stay outside the repository.

<details>
<summary>Production prompts for the spatial mix and score</summary>

- **sundown** (86 s) Original instrumental video game main theme, Caribbean dusk on a naval patrol in 1985. Smooth melodic yacht rock meets neon synthwave, 100 BPM. Warm electric piano opening over a tight layered kick and soft syncopated percussion, expressive melodic bass and clean chorus guitar, airy analog pads. A singable lead synth hook rises into a brighter, wider chorus, then a relaxed guitar response, resolves gently with a short natural tail. Spacious polished stereo, no vocals or effects.
- **spray** (7 s) Single sharp rush of seawater bursting up against the bow of a fast boat close to the listener then a fine spray hissing back down into quiet, no engine or music.
- **rainsteel** (18 s) Field recording from an open ship deck in a sudden tropical shower. Dense rain patter on sheet steel and individual bright drops hitting metal, consistent from start to finish for looping. No thunder, speech or music.
- **turbine** (18 s) Steady turbine engine at constant cruising speed recorded near a ship funnel. Rich smooth mechanical whine over low continuous rushing exhaust, constant RPM, seamless loop, no voices or music.
- **spinup** (8 s) Helicopter starting up, turbine starter whine ramps from low to high and slow rotor slaps accelerate, close exterior perspective. No speech or music.
- **spindown** (9 s) Helicopter engine cuts off immediately, turbine whine rapidly descends and rotor beats slow to a quiet stop in nine seconds. No voices or music.
- **dock** (4 s) Small electric drone lands on metal deck with a light double clack, electric propellers spin down quickly into silence. No music.
- **hullhit** (6 s) Single heavy explosive impact against a large steel hull, sharp low boom, rattling metal debris clanging and settling into quiet, dry close perspective, no speech or music.
- **airburst** (4 s) A single distant aerial detonation over the ocean, crisp cracking pop followed by low brief hollow boom fading into quiet, no music.
- **nightwatch** (72 s) Original understated instrumental patrol underscore for an eighties Caribbean naval strategy game, 86 BPM. Spacious and slightly mysterious at dusk, soft analog synth pulse and warm electric piano, restrained syncopated yacht rock bass, brushed percussion, distant clean guitar harmonics. Open quietly, develop a gentle melodic refrain halfway, then strip back to an unhurried natural resolution. Light dynamics to leave room for radio alerts. No speech, vocals, sound effects or environmental noises.

</details>

## Original effects v1 | 2026-12-24

OpenAI Sound, text prompts only, no uploaded or extracted game recordings. These are designed effects, not measurements of named equipment. The [Norwegian ferry field recording description](https://freesound.org/people/hajohansen/sounds/758917/) informed the balance between water and mechanical noise. No samples from the reference. Runtime files are stereo Vorbis at 44.1 kHz. Masters remain outside the repository. The first marine and machinery sessions did not transfer and are excluded.

| Area | Active cues and controls | Next listening pass |
|---|---|---|
| Home, briefing and refit | Reduced cruising mix behind menus. Package switches use relay, speed controls use detent, camera and map use selector. | Check fatigue over repeated refits. Check the transition into Night Watch. |
| Blue Current and departure | Port water follows shelter. Submerged bow and propeller layers rise with speed. Air rush increases in squalls. | Compare rain on steel against quieter open water. |
| Chart and split view | Full chart lowers exterior levels 15 dB and brings up the equipment rack. One listener in split view. | Compare chart and deck levels on headphones. |
| Flight deck | Kite tracking opens the motor and slipstream mix. Following either aircraft attenuates hull noise. Helicopter remains distance based. | Add battery servicing and independent motors for simultaneous Kites. |
| Island Passage | Sheltered cruise or idle based on navigation state. F8 available. | Map throttle steps to actual speed and add boarding equipment. |
| Southern Watch and Harbor Shield | Tactical rack or cinematic exterior, harbor shelter on the coastal scenario. Ship movement uses a binary cruising approximation. Coastal ignition distinct from both ship launchers. | Check salvos against orders and impact tails. |
| Emergency and debrief | Radio squelch layered under new distress alerts. Emergency and pause each reduce beds 12 dB. | Add first identification, safe resolution and debrief cues without replaying old events. |

### Integrated asset register

Times are seconds in the corresponding master. Loops use a 1.2 s equal-power overlap and repeat the entire encoded file. One-shots have short edge fades. Gain targets RMS 0.105 with source peaks limited to 0.76 before encoding. No synthetic oscillators. Auditioned source excerpts and two joins of each encoded loop. Speaker and headphone signoff remains open.

| Master | Runtime Ogg stems | Edit |
|---|---|---|
| deskfx | selector, detent, relay, radio | 0–0.44, 0.9–1.44, 4–4.78, 8–8.8 |
| combat | battery | 0–4.25 |
| port | port | 2–20.9 → 17.7 loop |
| cic | cic | 3–16.8 → 12.6 loop |
| flight | flight | 1–16 → 13.8 loop |
| shaft | shaft | 0.2–16.9 → 15.5 loop |
| seafoam | seafoam | 2–20 → 16.8 loop |
| kite | kite | 0.25–7.95 → 6.5 loop |

<details>
<summary>Sound session prompts</summary>

Original stereo field recording sound effects library for a naval game. Separate isolated sounds in sequence, abrupt clean cuts exactly at section boundaries. Each section maintains a consistent level throughout and matches its own beginning and end for looping. No music, speech, voices or narration.

- **deskfx** (12 s) Close dry mechanical clicks of a heavy Bakelite rotary selector, spaced one second apart. Double metal latch clacks inside a steel relay cabinet on a ship, spaced well apart. Short isolated little bursts of analog radio squelch ending with push to talk switch clicks. No voices.
- **combat** (7 s) A single large rocket motor ignites abruptly nearby with a sharp punch and powerful roar, receding quickly into distant rumbling silence.
- **port** (21 s) Small sheltered Caribbean marina at dawn. Water gurgles under a wooden dock with occasional light halyard taps, distant indistinct port activity. No people.
- **cic** (17 s) Quiet electronics rack air cooling in a naval command center with subtle spinning hard disk chatter and electrical transformer hum.
- **flight** (18 s) Fast air rushing past an airborne glider camera at altitude, clean soft aerodynamic whistle, gentle fluctuating slipstream.
- **seafoam** (22 s) Underwater hydrophone perspective of a ship cutting through heavy seas. Continuous deep ocean swishing, bubbling and surging as a bow pushes through water, resonant low frequency submerged sound.
- **shaft** (17 s) Close underwater hydrophone recording of a spinning ship propeller. Constant rhythmic chopping with a deep mechanical rumble and dense cavitation bubbles, steady speed.
- **kite** (8 s) Small electric fixed wing model airplane makes one swift pass, approaching then receding, thin high pitched propeller buzz.

</details>

## Next original recordings

Compare cutter and destroyer propulsion, record more deck servicing variations and expand the two opening cues into a longer adaptive score. Preserve unscored stretches for situational awareness.

## First listening test

Start a watch aboard Gravely. At rest, hear water against steel and a low machinery bed. Plot a course. The console confirms it immediately, then propulsion builds as speed increases. Switch to the deck and hear more wind and water. At 60x a distress call must still cut through once, at natural speed. Stop the ship and let the wash recede.

Keep the ocean and machinery believable. Give the command console its own 1980s character with tactile switches, short electronic pulses and restrained radio noise. Leave space for the melodic yacht rock soundtrack. Avoid a constant radar ping.

## First asset list

| ID | Sound | Playback |
|---|---|---|
| sea_calm | Water lapping against a steel hull | Stereo loop, 30–45 s. Keep audible at rest |
| deck_wind | Open-air breeze without gusts that give away the loop | Stereo loop, 25–40 s. Fade up in deck view |
| aux_idle | Low ventilation and generator hum | Mono loop, 15–25 s. Persists when stopped |
| propulsion | Turbine and shaft under load | Mono loop, 15–25 s. Blend by actual speed and acceleration |
| stern_wash | Rolling white water | Stereo loop, 20–30 s. Follow speed with a short decay after stopping |
| select | Dry console key | Under 100 ms. Deliberate selection only |
| accepted | Firm relay with a short bright tail | Under 250 ms. Successful order only |
| rejected | Damped double click | Under 350 ms. Pair with reason on screen |
| identified | Clear electronic pulse | Under 500 ms. First positive ID on a watched lead |
| distress | Urgent radio squelch and distinct alert burst | Under 1.5 s. Once per new SOS, with visual alert |

These are the longer-term production targets. The table above lists the current implementation. Use original Sound effects or field recordings cleared for redistribution. Track source, rights, edits, duration and loop points per file. Do not distribute reference recordings. Keep original recordings separate from the runtime Ogg files. Test loading from Play.cmd on a clean checkout before relying on imported resources.

## Integration

1. Add one audio controller owned by the active scene. Maintain separate saved levels for each mixer group. Keep radio on Alerts. Keep headroom and briefly lower the beds for urgent calls.
2. In living/bridge.gd, blend the beds using actual speed, weather and camera. Split view uses one listener. Chart view softens exterior noise. Pause softens continuous sounds and leaves UI feedback available. Crossfade existing loops instead of restarting them.
3. Use structured outcomes from commands and living/world.gd events. Collect events across every simulation step before rendering so a later message cannot overwrite an SOS. Never infer an event from displayed text. Prioritize distress, group routine IDs during time compression and deduplicate by watch, event type and contact. Do not trigger selection and acceptance together for one click.
4. Use real time for playback, fades and rate limits. On restore, initialize from current state without replaying old alerts. Clear pending audio and release players on scene exit. A missing file should leave its channel silent and log one warning. Keep the simulation and visual cues fully usable when muted.

## Acceptance

- Replay the first listening test with mouse and keyboard at 1x and 60x. Check the event log for duplicates, missed SOS calls and rejected commands that sound successful.
- Test both hulls, pause, camera toggles, a blocked route, save and restore, watch restart and mute persistence. Use isolated saves. Run Verify.ps1 and check the existing scenarios.
- Listen to two complete loop cycles on headphones and speakers. Check seams, clipping, excessive bass and alert fatigue. Verify no hidden contact is revealed by sound.

## Following passes

Differentiate Gravely and Thetis propulsion. Refine squall intensity, rotor balance and Kite deck handling. Then add radio calls, combat alerts and distant effects, followed by adaptive music. Keep the original visual alerts and captions available.

## Sound palette and triggers

- Layer rough water and gusts by sea state. Keep distant thunder infrequent and soften exterior sounds in chart view.
- Track engine start, rotor buildup, nearby blade slap, flyby, shutdown and hangar handling separately. Give scouts a distinct motor whine and deck recovery cue. Test concurrent helicopter and scout operations.
- Reserve short radio acknowledgements and a distinct warning for a new route hazard. Allow captions and silent play. A routine revision should never drown out a rescue.
- For later combat scenarios, separate distant gun reports, close-in bursts, launches, impacts and damage alarms by distance and urgency. Cap overlapping voices.
- For the original score, pair an eighties synth pulse with melodic yacht-rock layers. Transition from harbor to patrol and rising tension without speeding playback with the simulation. Keep music independently adjustable.

## AI-generated original audio (ChatGPT / Codex)

Added to the production plan December 24, 2026. OpenAI announced sound generation on December 23: prompts can create stereo effects, ambience, instrumental music for projects and synthetic speech. It is rolling out to paid plans on web and desktop; use ChatGPT Work with higher reasoning or Codex. It is not available through the API, does not accept reference audio and cannot clone voices. See the [official sound-generation guide](https://help.openai.com/en/articles/20001764-generating-sound-in-chatgpt-and-codex).

Use this alongside the existing cleared recordings rather than replacing good assets indiscriminately. Generated audio is an asset-production step, not a dependency of the running game. This section is a proposed production backlog; no generated clips are included yet.

### Candidate assets and prompt library

Generate each layer separately, without music, narration or unrelated sounds unless explicitly requested. Request clean starts and tails for one-shots and consistent textures for loops; check actual output duration and loop quality after generation.

| Priority | Asset family | Example generation brief | Intended use |
|---|---|---|---|
| P0 | Sea and hull | Gentle open-ocean swell against a steel hull, soft sloshing and occasional small splashes; steady texture for 30–45 seconds, no birds or engine. | Calm-water bed and close exterior camera |
| P0 | Wake | Continuous foamy water rushing past a moving vessel, textured but even, no motor noise, 20–30 seconds. | Separate wake bed, fade with vessel motion |
| P0 | Deck wind | Open maritime breeze, soft broadband wind, occasional subtle movement, no microphone overload. | Exterior perspective |
| P0 | Machinery | Low, restrained fictional machinery room ambience, steady hum, subtle ventilation, no alarms, 20 seconds. | Idle bridge and interior atmosphere |
| P0 | Interface | Several isolated variations of a dry tactile console key, relay click and brief soft electronic confirmation, each distinct and short; no background. | 1980s-inspired menus, selections and feedback |
| P1 | Weather | Sustained rough-sea wind and fine rain on painted steel, no music, with an additional separate distant thunder one-shot. | Sea-state and weather transitions |
| P1 | Harbor | Quiet harbor air with gentle water, distant gulls and occasional indistinct dock machinery; separate elements where possible. | Harbor and training scenes |
| P1 | Mechanical detail | Individual fictional hatch latch, cable creak, winch motor, deck footsteps on metal and door movement, each isolated. | Close camera views, scene dressing and transitions |
| P1 | Radio texture | Brief analog radio static and squelch, no speech or recognizable transmission. | Communications atmosphere |
| P2 | Tutorial voices | Synthetic, calm and intelligible instructor delivering an original navigation tutorial line; dry voice without music or effects. | Optional narrated onboarding, with matching captions |
| P2 | Cinematic ambience | Distinct atmospheric harbor, nighttime bridge and open-water backgrounds with subtle mechanical texture. | Menu scenes and chapter transitions |

### Art direction and asset workflow

- Match the dense mechanical visuals and 1980s neon interface with tactile analog controls, soft relays and restrained electronic tones. Keep the ocean natural and spacious; a quiet bridge should not sound like an arcade.
- Generate two or three variants per important asset and audition against the existing cleared recordings. Prefer subtle, original sounds over imitation of a known game, artist, real voice or recording.
- Record the prompt, generation date, source/service, output filename, intended use, revision, provenance/rights review, edits and loop points in the asset register. Keep original masters separate from runtime Ogg files and preserve existing license credits. Review applicable terms and distribution rights before inclusion in a shared build.
- Prepare and audition the asset offline, then integrate the accepted version through the existing audio controller. Keep ambience, machinery, interface, alerts and optional narration independently adjustable. Keep the score separate from effects.
- The game must continue to run without internet access, API credentials or the sound-generation feature. If generation is unavailable, retain the existing cleared asset or silence until a suitable replacement is approved.

### Audio-only acceptance gates

1. First audition: calm sea, deck wind, engine-room bed and menu confirmation in a quiet scene. Each layer should be recognizable in isolation and sit comfortably in the mix.
2. Check two consecutive loop cycles for seams, pops, clipping, distracting repetition and excessive low-end buildup. Compare headphones and speakers.
3. Check that camera transitions, pause and mute change only the intended audio; no duplicate UI sound and no changes to gameplay logic. Confirm captions remain usable with audio muted.
4. Test from a clean checkout, with the network disconnected, and verify the runtime asset paths and credits. Mark each asset proposed, generated, auditioned, approved or integrated; do not mark it integrated on generation alone.

Next, prioritize listening tests across Harbor, Patrol and Watch before adding layers.
