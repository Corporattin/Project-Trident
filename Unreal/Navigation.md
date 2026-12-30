# U3.3 | Steering and fuel

Launch Play.cmd. The Unreal passage opens paused in the regional scenario at an 18 kn order. Space starts the voyage. V toggles ship view. Use Tab to change the clock rate and the up and down arrows to order 1 to 24 kn. Orders change machinery demand, so the ship takes time to respond.

## Try a drift experiment

1. Start with M, Space. Press T for hold heading. Use comma or period for five-degree changes. The turquoise arrow shows where the bow points. The gold arrow shows motion over the ground.
2. Run at 60x for 20 real seconds. Watch cross-track error (XTE, positive to starboard). The ship drifts even when the bow holds a steady heading. T restores track steering. The ship turns back gradually. Use F5 to save during recovery and F9 to reload paused.
3. L cycles the chart layers. Y steps the forecast in three-hour increments through 24 hours or arrival, then returns to live conditions. The gold square marks the predicted fix. This changes the chart sample only. Left and right change the actual weather time.
4. Compare fuel used after the same leg at two speed orders from the same checkpoint. The forecast total includes fuel already burned. It refreshes every 30 simulated minutes and after order or weather changes. Hold heading, inadequate steering authority or an incomplete forecast suppresses ETA.

## Why speed and fuel diverge

A ship making 18 kn through the water in a 2 kn following current moves at 20 kn over ground. That extra speed comes from the moving water. Calculating propeller power at 20 kn would charge the engine for the current. Instead [Navigation.cpp](Source/Trident/Navigation.cpp) integrates engine thrust and resistance, adds wind leeway, then adds current once. Apparent wind uses ground motion. A favourable current usually saves fuel by shortening the journey. A headwind increases the resistance the propeller must overcome.

The loaded 290 m merchant uses a fictional 97,000 tonne effective surge mass, Reynolds-dependent hull friction, directional wind-sea and swell resistance, air density, frontal and lateral wind area, bounded lateral drift, a speed governor, 25 s shaft response, 32 MW limit and 68% propulsive efficiency. Fuel integrates a load-dependent specific consumption curve and a 720 kW auxiliary load. There is no bunker capacity or fuel starvation model. The ship starts underway. This is a gameplay estimate without sea-trial calibration.

The helm advances the actual fix in one-second local WGS84 steps. It compensates for set, leeway and lateral displacement with limited turn rate. The forecast runs the same model on a copy at 20 s intervals, refining near arrival, with a ten-day calculation budget. The regional weather is deterministic, so forecast error here measures numerical approximation, not real weather uncertainty. A failed step pauses at the last accepted fix. The coarse marine mask, 10 NM corridor, 500 m turn gates and 200 m arrival tolerance are simulation guards. They cannot resolve reefs, harbor obstacles or under-keel clearance.

The spectral ocean uses fixed phase seeds, directional weights and a water-relative path integral. Subtracting surface flow from ship motion before accumulating the sampling position advects the waves and wake with a locally uniform current. Spray uses apparent wind. This approximation omits shear, refraction and the effect of varying flow across the wake. The finite wavelengths limit very long wind seas. Regional KCP5 saves include the helm, fuel, integrated path and wake. Older regional saves initialize these at load. Legacy H and reference B/G comparisons follow their original fixed route. Returning from those comparisons begins a fresh regional fuel tally at the current route distance. Save before switching.

## Unreal verification

Run Unreal/RegionalCheck.ps1 and python Unreal/test_regional.py after building. The checks use Regional.u1, separate from the player's Passage.u1. They exercise vector addition, drift, cross-current compensation, a stronger reversing current, engine inertia, land and route limits, missed arrival, fuel comparisons, hold heading, recovery and reload. They also compare full helm states at 1x, 60x and 7200x and check spectral energy, direction, frequency and direct sums.

The 18 kn regional test forecast 108,891 s and 108,140.46 kg at departure. The voyage resumed in a second Unreal process at hour 16 and arrived after 108,887 s using 108,135.98 kg. In independent 18 NM calm-water fixtures, opposing and following 2 kn currents used 3,849.54 and 3,109.24 kg. Head and following winds of 15 m/s used 3,835.00 and 3,319.12 kg. These fixtures start with zero shaft power and an initial through-water speed equal to the order.
