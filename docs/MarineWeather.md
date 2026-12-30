# Weather drives the sea | Trident

## Try two experiments

Open [World atlas](../world/Atlas.html), choose a vessel, and use the weather menu below the water view. The weather experiment is intentionally independent of the selected geographic region.

* **Caribbean replay** uses 240 hourly observations at minute 10, 20–29 January 2024 UTC. Source [NOAA NDBC 42058 archive](https://www.ndbc.noaa.gov/data/historical/stdmet/42058h2024.txt.gz) · [station history](https://www.ndbc.noaa.gov/histsearch.php?station=42058) · [field definitions](https://www.ndbc.noaa.gov/faq/measdes.shtml). The initial sample on Jan 24 at 12:10 has 13 m/s wind, 4.76 m significant height, 10 s dominant period and waves arriving from 090° true. By Jan 29 at 23:10 the height is 1.55 m. Wind speed here is the station measurement at sensor height. Do not silently equate it to a gridded 10 m wind. The hourly selection discards intermediate reports.
* **Simulated squall** is a fictional near-day sequence of 240 ten-minute samples. Press Play. Wind peaks at hour 9.4. Two hours later the wind has eased from 22.0 to 17.5 m/s while combined significant height rises from 5.97 to 6.51 m. This lag is intentional. Try the tug and the large container ship. The time slider changes conditions while local waves continue moving at viewing speed. The cyan line is the height history.

A wind speed alone cannot tell us the sea state. A distant storm can deliver swell on a calm day. A sheltered bay can have a much smaller wind sea than an exposed coast. A single scalar sea-state slider loses direction, period, duration and crossing seas. The [NOAA WAVEWATCH III overview](https://polar.ncep.noaa.gov/waves/wavewatch.shtml) describes the more complete spectral approach, including depth and currents. Trident should ingest the outputs of such models where practical.

## How the prototype works

The free surface is a sum of traveling sine waves. A wavelength grows roughly with the square of period in deep water. The viewer uses k = ω²/g for each component. Its local east axis is +X and north is −Z. The direction field here describes where waves come **from**. Motion is opposite the input bearing. A 090° observation travels west. Direction interpolation follows the short angular arc. Squared heights interpolate as energy proxies.

For a set of independent wave amplitudes aᵢ, the target variance is Σaᵢ²/2 = (Hs/4)². Distribute amplitude in proportion to the frequency weights divided by √8 times their Euclidean norm. Nine waves approximate a directional band. This does not reconstruct an observed waveform. The buoy's dominant period differs from a mean period. [NDBC wave calculations](https://www.ndbc.noaa.gov/faq/wavecalc.shtml) · [Tessendorf's course notes](https://jtessen.people.clemson.edu/reports/papers_files/coursenotes2004.pdf).

The fictional squall relaxes a wind-sea energy proxy toward min(8, 0.016 U²)². At each step apply the fraction 1 − exp(−Δt/τ) of the gap. The illustrative rise and decay times are 2 and 6 hours. It adds a tenth component, 1.15 m significant swell from 115° at 12 s. Independent partitions add as Hs = √(Hwind² + Hswell²). Never add a forecast's combined height to its component heights. The constants, turning wind, period evolution and fixed swell are tuning choices. The model has no shoreline shelter, explicit fetch, rain, real forecast or validated vessel dynamics.

Both shader and hull sampler read the same wave coefficients. The five-point hull estimate averages surface elevation and estimates pitch and roll from differences at bow, stern and sides. It omits inertia, resonance, damping and loading condition. The displayed clock compresses weather progression independently from wave phase. An exported area records the environment selection and sample time. It does not persist a gameplay state or exact wave phase.

## Production feeds

| Mode | Preferred source | Integration contract |
|---|---|---|
| Historical operation | [ERA5 single-level time series](https://cds.climate.copernicus.eu/datasets/reanalysis-era5-single-levels-timeseries?tab=download) | Use selected points to prototype and gridded subsets for theaters. Capture UTC times, surface wind components, pressure, precipitation, temperature and wave quantities. Reanalysis is a model estimate constrained by observations. Record product edition and license. |
| Forecast atmosphere | [ECMWF Open Data](https://www.ecmwf.int/en/forecasts/datasets/open-data) | Request a single run, 10 m U/V and the relevant surface fields. Wave products include swh, mwp and mwd. Check actual field availability and forecast steps by stream. Credit ECMWF, note modifications and follow its terms and CC BY 4.0. Archive permitted scenario inputs before the rolling window expires. |
| Higher-resolution wave partitions | [Copernicus Marine GLOBAL_ANALYSISFORECAST_WAV_001_027](https://data.marine.copernicus.eu/product/GLOBAL_ANALYSISFORECAST_WAV_001_027/description) | Global 1/12° product with total sea, wind waves, primary and secondary swell. The catalog lists hourly resolution while its narrative also describes three-hour fields. Read timestamps and variable metadata directly. Record the selected product's license and required acknowledgment. |
| Offline hypothetical | Versioned deterministic scenario file | Prescribe moving wind and pressure fields, front, visibility, rain and cloud. Maintain separate advected swell and local energy. Calibrate against independent buoy windows. Keep scenario author overrides explicit. |

## Connect it to the current simulation

1. Preprocess outside the renderer. Convert GRIB/NetCDF into versioned regional blocks indexed by UTC valid time, issued run, grid cell, units, missing mask and source. A 256²-cell patch of 12 int16 fields over nine timestamps needs 13.5 MiB before compression. Cache adjacent frames and one neighbor border. Never treat a land or missing cell as calm water.
2. Interpolate U and V rather than compass headings. For wave bearings convert from/to and true/grid north according to field metadata. Weight vectors by partition energy. At cancellation retain separate crossing systems. Use period-specific methods for mean and peak values. Blend run changes in energy over a bounded interval, with an explicit stale state. Never overwrite a saved scenario with a later forecast.
3. At the coast, calculate upwind water distance on a validated shoreline mask, then use fetch and duration to limit local wind waves. Apply depth-dependent dispersion ω² = gk tanh(kh) only where bathymetry and water level are compatible. Add refraction, breaking and diffraction later. Preserve offshore swell until it is shadowed or dissipated. Avoid an abrupt wind reset at a tile boundary.
4. Feed the same local sample to [Trident's existing spectral ocean](SpectralOcean.md), whitecaps, spray, audio, visibility, ship motion, deck handling and rescue gameplay. Keep the deterministic low-frequency band on the simulation clock. GPU ripples can remain cosmetic. Measure encounter frequency as a vessel changes course. Fit per-hull response curves from length, draft, loading and heading before claiming realistic roll.
5. Validate calm, storm arrival, sudden wind reversal, 359° to 1°, opposing swell, island shadow, accelerated time, missing forecasts, paused save, tile crossing and resumed replay. Compare reconstructed 20-minute Hs, peak frequency and direction against held-out buoy data. Compare CPU and GPU surface heights at fixed coordinates. Report errors by region and conditions. A smooth-looking ocean alone does not establish physical accuracy.

No online data calls occur while using the atlas. The old game weather remains unchanged.
