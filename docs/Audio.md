# Trident sound design | Blue Current

## Included effects and attribution

[Sound controller](../living/console_audio.gd) loads Ogg files directly from [living/sfx](../living/sfx). F8 toggles all effects. The main menu shows the setting. Console feedback and emergency alerts have separate players. One watch cannot replay earlier distress calls by loading an existing save. No music or continuous environmental beds ship in this pass.

| Source | Game files and duration | Use and edits |
|---|---|---|
| [Kenney, Interface Sounds 1.0](https://kenney.nl/assets/interface-sounds), [CC0](https://creativecommons.org/publicdomain/zero/1.0/) | click_001 (100 ms), switch_002 (611 ms), select_003 (383 ms), confirmation_001 (290 ms), error_002 (165 ms), error_003 (533 ms) | Original Ogg files. Buttons, switches, selection, accepted and refused orders, then SOS. [Original license](../living/sfx/License.txt). |
| [jasinski, Beach Ocean Waves](https://opengameart.org/content/beach-ocean-waves), [original recording](https://freesound.org/people/jasinski/sounds/18363/), CC0 | alkaibeach_01 (4 s) | First FLAC excerpt transcoded to stereo Vorbis. A wave rising at the bow can trigger it above five knots. Six seconds minimum between starts. |
| [WuxiaScrub, Helicopter SFX](https://opengameart.org/content/helicopter-sfx), CC0 | rotor (7 s, looping from zero to end) | Excerpt of heli_0.ogg from 12 to 20 seconds with one second of equal-power overlap. Mono Vorbis. Recorded effect stands in for both aircraft types. |
| [Michel Baradari, apollo-music.de, 4 projectile launches](https://opengameart.org/content/4-projectile-launches), [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) | flaunch (0.56 s), rlaunch (2.74 s) | WAVs attenuated, edges faded and transcoded to stereo Vorbis. Playback varies pitch. Keep this attribution in distributed builds. |

The two synthetic launch effects are placeholders for naval equipment. The short cue plays for the point-defense ship. The area-defense ship and coastal battery use the longer cue with distinct playback rates. Live firing events trigger playback. Replays remain silent. A 240 ms real-time window groups salvos. Rotor volume depends on camera distance, chart view, pause and emergency priority. Pitch follows lift independently of tactical time. No real aircraft or weapon identification is implied.

## Next original recordings

Create original continuous beds as separate tracks. Record or generate clean hull wash, open-deck wind, distant machinery and propulsion separately. Check each loop for audible seams over two repeats, then blend by camera, speed and weather. Keep the future instrumental score independently adjustable. Start with a restrained 1980s synth pulse, warm electric piano, melodic bass, clean guitar and layered yacht-rock percussion. Reserve the high frequencies for alerts and keep music out of equipment recordings.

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

1. Add one audio controller owned by the active scene. Give Master, Environment, Machinery, Interface and Alerts independent saved volume and mute controls. Reserve Radio and Music for later. Keep headroom and briefly lower the beds for urgent calls.
2. In living/bridge.gd, blend the beds using actual speed, weather and camera. Split view uses one listener. Chart view softens exterior noise. Pause softens continuous sounds and leaves UI feedback available. Crossfade existing loops instead of restarting them.
3. Use structured outcomes from commands and living/world.gd events. Collect events across every simulation step before rendering so a later message cannot overwrite an SOS. Never infer an event from displayed text. Prioritize distress, group routine IDs during time compression and deduplicate by watch, event type and contact. Do not trigger selection and acceptance together for one click.
4. Use real time for playback, fades and rate limits. On restore, initialize from current state without replaying old alerts. Clear pending audio and release players on scene exit. A missing file should leave its channel silent and log one warning. Keep the simulation and visual cues fully usable when muted.

## Acceptance

- Replay the first listening test with mouse and keyboard at 1x and 60x. Check the event log for duplicates, missed SOS calls and rejected commands that sound successful.
- Test both hulls, pause, camera toggles, a blocked route, save and restore, watch restart and mute persistence. Use isolated saves. Run Verify.ps1 and check the existing scenarios.
- Listen to two complete loop cycles on headphones and speakers. Check seams, clipping, excessive bass and alert fatigue. Verify no hidden contact is revealed by sound.

## Following passes

Differentiate Gravely and Thetis propulsion. Add squall wind and rain, helicopter rotor transitions, Kite motors and deck handling. Then add radio calls, combat alerts and distant effects, followed by adaptive music. Keep the original visual alerts and captions available.

## Sound palette and triggers

- Layer rough water and gusts by sea state. Keep distant thunder infrequent and soften exterior sounds in chart view.
- Track engine start, rotor buildup, nearby blade slap, flyby, shutdown and hangar handling separately. Give scouts a distinct motor whine and deck recovery cue. Test concurrent helicopter and scout operations.
- Reserve short radio acknowledgements and a distinct warning for a new route hazard. Allow captions and silent play. A routine revision should never drown out a rescue.
- For later combat scenarios, separate distant gun reports, close-in bursts, launches, impacts and damage alarms by distance and urgency. Cap overlapping voices.
- For the original score, pair an eighties synth pulse with melodic yacht-rock layers. Transition from harbor to patrol and rising tension without speeding playback with the simulation. Keep music independently adjustable.
