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
- Prepare and audition the asset offline, then integrate the accepted version through the existing audio controller. Keep ambience, machinery, interface, alerts and optional narration independently adjustable. Optional instrumental score remains a separate later pass, never baked into sound effects.
- The game must continue to run without internet access, API credentials or the sound-generation feature. If generation is unavailable, retain the existing cleared asset or silence until a suitable replacement is approved.

### Audio-only acceptance gates

1. First audition: calm sea, deck wind, engine-room bed and menu confirmation in a quiet scene. Each layer should be recognizable in isolation and sit comfortably in the mix.
2. Check two consecutive loop cycles for seams, pops, clipping, distracting repetition and excessive low-end buildup. Compare headphones and speakers.
3. Check that camera transitions, pause and mute change only the intended audio; no duplicate UI sound and no changes to gameplay logic. Confirm captions remain usable with audio muted.
4. Test from a clean checkout, with the network disconnected, and verify the runtime asset paths and credits. Mark each asset proposed, generated, auditioned, approved or integrated; do not mark it integrated on generation alone.

Start with the P0 marine ambience and interface pack. These have the broadest immediate benefit across Harbor, Patrol and Watch without requiring new gameplay mechanics.
