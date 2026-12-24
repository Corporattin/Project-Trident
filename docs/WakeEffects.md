# Foam, bow spray and persistent wakes | Technical plan

## Gameplay goal

From a normal deck camera with the HUD hidden, a player should distinguish a stopped cutter, a passing merchant and a destroyer accelerating out of a turn. Three different visual signals matter. The bow shows where energy is entering the water now. The stern records where the ship has been. Swell and drifting whitecaps give the eye a reference that belongs to neither ship.

[The Technical Art of Sea of Thieves](https://history.siggraph.org/wp-content/uploads/2022/09/2018-Talks-Ang_The-Technical-Art-of-Sea-of-Thieves.pdf) discusses foam from wave peaks, intersections, weather and temporal dispersion. Our current implementation reconstructs foam from a small history of vessel motion. It needs no scene depth copy and retains the Compatibility renderer.

## Implemented pipeline

| Signal | Source | Lifetime and cost |
| --- | --- | --- |
| Open-water whitecaps | Height of the combined wave field, local noise and rain | Baked advected crest history and live modulation |
| Waterline contact | Soft hull footprint aligned to each heading | Exists at rest, separate from the cast shadow |
| Bow shoulders | Local hull coordinates, speed and noise | Immediate, fades quickly astern |
| Player wash | 16 stored stern observations at 6 s intervals | Up to 96 simulated seconds, fades by 94 s |
| Contact wash | Eight observations per eligible surface contact, six displayed histories | Up to 48 simulated seconds, sampled by distance to successive segments |
| Spray | 180 instanced quads per bow, player plus six contacts | Presentation time, gated by speed and camera range |

### History and visibility

[Bridge](../living/bridge.gd) records at six-second simulation boundaries inside the two-second step loop. This catches samples even when a single 60× frame crosses multiple boundaries. Record true stern position in chart coordinates using ship length and heading. Each entry retains time, speed and direction. Convert to ship-local metres only when assembling the current draw. Reordering the six slots does not swap histories because the underlying keys are contact IDs.

Remove history when a contact is unknown, no longer live or no longer rendered. Reject large jumps and exclude aircraft. A held vessel contributes zero new power. History is transient and cleared on new games and restore. These rules deliberately sacrifice continuity across lost contacts so foam cannot disclose a hidden vessel's route. The camera prioritizes the selected visible ship and then nearest eligible ships. Traffic beyond those six has no rendered wake. At 60× an entire contact trail can age out in 0.8 seconds of wall time.

### Surface reconstruction

[Sea shader](../sea.gdshader) projects each fragment onto consecutive sample segments. Clamp the projection to the segment, protect the denominator against zero length, and retain the closest position with interpolated age and strength. Increase width with age, soften the outer edge and attenuate intensity. The historical contribution and the current short stern strip use a maximum to avoid a white seam. The bow ridges still follow present heading. A stopped ship can retain a patch of old foam behind it.

The packed history contains 48 four-float vectors, or 768 bytes of contact samples before any driver padding. Six eligible contacts can cost up to 48 segment projections per fragment in addition to the player's 16. An 800 m rejection radius skips distant calculations. Draw time depends on covered pixels and overlapping trails. It cannot be inferred from ship polygon count.

Known errors include an old trail pivoting near the stern during sudden turns, a nearest-segment discontinuity at self-crossings, disappearing history when a contact is culled, and a held vessel rotating before an observation. Fixed sample spacing is coarse for small fast boats. Crest foam itself has no memory. Histories do not push hulls or affect identification.

### Spray

[Ocean controller](../ocean.gd) samples local bow height and compares it with the pitched hull. A bounded impact term modulates a smooth speed ramp. At rest spray is hidden. The current emitter also hides beyond 850 m. The [spray shader](../living/spray.gdshader) varies launch phase, size, side and lifespan per instance. A parabolic visual arc and lateral spread make droplets rise and fall. These are procedural trajectories attached to the bow. Individual droplets do not retain world velocity after a turn.

[Godot MultiMesh](https://docs.godotengine.org/en/stable/classes/class_multimesh.html) batches identical geometry. A fixed emitter pool bounds transparency cost and avoids a scene node per droplet. Render after the translucent sea with depth testing against opaque ships. Verify that the far-side spray does not show through the bow and that transparent water never draws spray below the surface. Current small droplets can read as a soft white patch from a distance.

## Next pass, in order

1. **Keep the strongest motion cues at all distances.** Use projected hull size for spray intensity and fade over a band around the distance cutoff. Add slot hysteresis so similarly distant contacts do not alternate. Preserve immediate removal for a lost track. Cut fine spray before sacrificing the selected ship's wake.
2. **Improve the path.** Sample by travelled metres and heading change with a time cap. Add a sample on stopping or a hard turn. Keep a separate last-moving direction and detach old foam from the current bow. Use shorter spacing on a fast launch. Bound history per hull and simplify nearly straight sections. Test a 90-degree turn, a loop, an abrupt stop, formation sailing and a sector wrap.
3. **Move repeated work out of the sea shader if profiling warrants it.** Build a ribbon along the recorded stern path with age, width and strength in vertex attributes. Miter shallow joins and bevel tight turns. Evaluate the same height field at ribbon vertices. Test transparent sorting, seams, camera crossings and z-fighting against the existing integrated shader. Keep the cheaper result per hardware class.
4. **Prototype true foam persistence.** Use two 512² single-channel masks covering 512 m around the camera. One metre per texel gives a soft wake envelope. Two R8 masks need 512 KiB if supported as render targets, or 2 MiB for RGBA8. Snap the origin to cells and reproject the previous mask by the camera offset. Clear exposed borders and reset on teleports or restore. Keep a separate visible-only mask for contacts if the gameplay visibility rules require selective removal.
5. **Evolve rather than stamp every frame.** Backtrace by local current and wind over a bounded time step. Apply a small blur and exponential decay, then composite new crest and hull sources without saturating overlapping wakes. Evaluate at 15–30 Hz near the camera. Above normal time rates reconstruct the track from recorded segments instead of advancing hundreds of substeps. Freeze on pause. Keep the history path if the extra targets or read/write ordering prove unreliable.
6. **Tune spray by vessel.** Store bow location, beam, emergence height and response scale in the hull catalogue. Let a cutter kick up short bursts while a heavy destroyer sustains shoulders. Emit spray on closing vertical velocity as the bow meets the water. Add a leeward bias and carry droplets in world space for their short lifetimes. Restrict additional emitters to a small visible budget.
7. **Connect sound after the image is stable.** Feed a smoothed intensity value into the future wash bus. Use a cooldown for distinct bow impacts. Pause, aerial view, time compression and hidden-contact rules must match [Audio](Audio.md). No audio assets are added here.

## Acceptance

- Run the existing wake, relative-motion and new spectrum replays. Verify old foam survives a stop and clears, a new journey does not inherit a trail, and the spray freezes when paused.
- With labels hidden, show ten randomized clips of one moving and one stopped vessel. Proposed gate is correct identification in at least nine clips within three seconds. Repeat with a cutter, tanker and cargo hull, including dusk. This human test is pending.
- Capture port and starboard views in clear and rough water, binocular zoom, split chart, aircraft follow and late sun. Check for flashing, straight streaks through turns, dark waterline rectangles, visible slot changes and wake clues from hidden ships.
- Measure the six-contact scene before adding more capacity. If the slower-frame cost exceeds the [budget](SeaArt.md), first remove distant segment evaluations and reduce spray overdraw. Preserve chart accuracy, deterministic saves and player commands.


Traffic spray follows each visible ship's heading and local wave height within 1,200 m. Optics keep the selected emitter active at longer ranges. Spray fades out below two knots. The crest memory loops with the baked sea. Ship wash uses separate trajectory samples and cannot displace the surrounding wave field.
