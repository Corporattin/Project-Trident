# Project Trident | Earth and regional operations

**Decision, 29 December 2026.** Use Unreal Engine 5.7 with Cesium for the [first coastal voyage](../Unreal/ROADMAP.md). The existing Godot career stays playable. The [atlas](../world/Atlas.html) is an independent browser experiment. The [weather study](MarineWeather.md), [civilian reference board](Merchants.md) and [build instructions](../world/README.md) accompany it.

## Explore the build

Open the local HTML file in Chrome or Edge with WebGL 2 enabled. No server, login or network required. Drag to rotate Earth, scroll to zoom, double-click to center, or enter decimal latitude and longitude under **Go to**. South and west are negative. The coordinates at the bottom and **Save area** refer to the crosshair. The regional evidence panel stays on the last selected study when you pan. Choose **Focus region** to return to it. **Global** resets the camera.

Try Panama, compare both lock groups, then choose Suez and change the year. Rotate the civilian model. Switch from the buoy record to a hypothetical squall. **Save area** exports a JSON draft with location, zoom, vessel study and weather sample. It can represent any selected point including land. The game does not load this draft yet.

This is rendered relief on a sphere. It has no satellite texture, buildings, route solver, drivable canal, live contacts or global free sailing. Shaded bathymetry reveals continental shelves and ridges. Apparent offshore lines can be survey artifacts. The grid is too coarse for safe passage or navigation.

## What the precedents teach us

* [Microsoft Flight Simulator 2024](https://news.xbox.com/en-us/2024/09/19/microsoft-flight-simulator-2024-preview/) streams detail along the flight path. That reduces the initial install by moving storage and processing elsewhere. Budget for cache misses, latency and data permissions. Ships usually move slowly enough to prefetch coastlines. An aircraft or an instant tactical camera jump can exhaust that advantage.
* [FableFlight's own README](https://github.com/FableFlightTeam/FableFlight/blob/main/README.md) documents offline cache use, optional keyed Google 3D Tiles and several independent data providers. We can borrow the architecture of replaceable providers and graceful degradation.
* [MicroProse's Sea Power globe development note](https://www.microprose.com/news/sea-power/sea-power-public-beta-new-3d-globe-and-map-rework) discusses the globe, local projection, high latitudes and date line. For Trident keep our own interface and interaction design. Aim for a selectable globe, orders on a nautical chart, one-click follow to deck or aircraft, pause, time compression and a scenario editor using the same clock and contacts. Avoid cloning protected screens or assets.
* [Google Map Tiles policies](https://developers.google.com/maps/documentation/tile/policies) restrict unauthorized extraction, storage and offline use. Do not rip Google Earth meshes, use its imagery to build our own derived database or distribute a cache. If explored later, keep an authorized online viewer isolated from gameplay, with applicable attribution, terms and costs reviewed. There is no Google dependency here.

## Data choices

| Layer | Source, role and resolution | Handling |
|---|---|---|
| Global relief | [NOAA NCEI ETOPO 2022](https://www.ncei.noaa.gov/products/etopo-global-relief-model) ice surface, 60 arcseconds worldwide plus 15 arcseconds in the Panama inset | Used now. Cell centers on WGS 84. The source GeoTIFFs identify EGM2008 heights. At the equator a cell spans roughly 1.85 km or 463 m respectively. East-west distance shrinks with latitude. |
| Seabed confidence | [GEBCO 2025 and TID](https://www.gebco.net/data-products-gridded-bathymetry-data/gebco2025-grid) | Compare the type identifier and grid to existing relief. Do not assume a denser grid means a recent sounding. Preserve provenance, survey date where known and uncertainty instead of silently averaging. |
| Near coast | [Copernicus DEM GLO-30](https://dataspace.copernicus.eu/explore-data/data-collections/copernicus-contributing-missions/collections-description/COP-DEM) and [product license](https://documentation.dataspace.copernicus.eu/APIs/SentinelHub/Data/DEM/resources/license/License-COPDEM-30.pdf) | Candidate 30 m surface model including vegetation and structures. Clip to visible coastal land and islands. Observe notice requirements. It cannot supply underwater channels. |
| Color and vegetation | [ESA WorldCover 2021](https://esa-worldcover.org/en/data-access) 10 m, CC BY 4.0 | Assign material families from classes, slope, climate and elevation. Use seasonal color, procedural tree clusters, cliffs, urban lights and haze. Explicitly credit and note modifications. Avoid placing trees and buildings twice when starting from a surface model. |
| Coasts and harbors | [Natural Earth](https://www.naturalearthdata.com/about/terms-of-use/) public domain overview, local surveyed data with permission, [NOAA hydrographic specifications](https://nauticalcharts.noaa.gov/publications/documents/HSSD_2025-0-01.pdf) as a US reference | Treat shoreline, structures, dredged corridors, inland lakes, tidal levels and locks separately. NOAA specifications do not provide a Panama survey. No verified harbor channel is in this build. |
| Weather and shipping | [Weather inputs](MarineWeather.md) and [regional data](Merchants.md) | Dated layers with explicit clocks, missing values, evidence and scenario overrides. Restrict raw third-party feeds to their permitted use. |

NOAA National Centers for Environmental Information (2022), *ETOPO 2022 15 Arc-Second Global Relief Model*, [DOI 10.25921/fd45-gt74](https://doi.org/10.25921/fd45-gt74), including the 60″ derivative. Accessed 29 December 2026. [User guide and usage terms](https://www.ngdc.noaa.gov/mgg/global/relief/ETOPO2022/docs/1.2%20ETOPO%202022%20User%20Guide.pdf). Trident applies its own color ramps, exaggerated shade, resampling, cropping and integer rounding. NOAA has not endorsed the project. [Input hashes and reference samples](../world/sources.json).

## Measured storage

Decimal MB, this build. The two source elevation files total 489.28 MB. They are kept outside Git. The global overview is 4,320 × 2,160. Zooming past 5× requests up to four nearby 1,800 × 1,800 visual tiles. The ten-entry cache discards older textures. The Panama inset covers 85°W–75°W, 5°N–13°N. The vignette near its edge blends back into the coarser view.

| Component | Size | Where it is needed |
|---|---:|---|
| HTML, library, globe overview, Panama inset, four GLBs and replay | about 4.96 MB | Initial open |
| 72 optional 30° relief tiles including base64 wrappers | 37.51 MB | Higher zoom, loaded locally on demand |
| Four separate reusable GLBs | 1.00 MB | Modeling and engine imports. Already embedded in the viewer |
| Numerical relief + block index | 208.88 MB | Separate simulation input for development. The browser does not need it |

A small visual atlas is possible because it discards information. It cannot recover a trustworthy depth from a pixel. The separate numeric pack retains whole-metre elevations in 2,592 global 5° blocks and 80 regional 1° blocks. The same 233,280,000 global cells at int16 need 466.56 MB before compression. The initial regional-plus-global compressed pack measured 280.26 MB. Storing successive differences before compression reduced it to 208.80 MB without changing integer heights. A full-world 15″ grid alone would take 7.46 GB at int16 before compression. Keep the best resolution regional.

Storage and RAM differ. One 1,800² RGBA texture with mipmaps costs about 17 MB in GPU memory. The viewer caches up to ten detail textures plus its overview, inset, scene buffers and browser resources. Profile residency before adopting this policy for the game. The viewer reads local scripts containing WebP payloads for direct file use. For production use [Cloud Optimized GeoTIFF](https://gdal.org/en/stable/drivers/raster/cog.html) for source processing, compact indexed numeric blocks for simulation and [PMTiles](https://docs.protomaps.com/pmtiles/) or versioned texture packs for chart layers. Use HTTP range reads only with a compatible server and rights-cleared sources. Cap disk and GPU caches separately. A low-detail parent must remain resident while children load.

## From this globe to a playable world

1. **Canonical coordinates.** Store geodetic latitude, longitude, altitude/depth reference, identity and UTC in double precision. Use ellipsoidal geodesics for time and distance. Use Earth-centered Cartesian coordinates for global transformations and an east/north/up frame near the viewer. Rebase models, wakes and audio together without changing simulated position. Split chart lines across ±180°. A polar view needs a stable reference meridian. The current spherical preview is a visualization.
2. **Keep physics independent.** Generate a multiresolution numerical pyramid, conservative land mask, water connectivity, shoreline distance, slope and provenance. Synthesize fine shore materials from it. Missing depth stays unknown. Sea-level zero alone cannot distinguish a lake, low-lying land, an ice surface and open sea. Never mix EGM2008, chart datum and a modeled tide without a documented transformation. A renderer dropping a tile must never strand a vessel or change a recorded route.
3. **Draw only what matters.** Use screen-space error and nested terrain meshes around ship and aircraft cameras. Share edge samples, morph between levels and hide residual cracks with skirts. Supply highest detail at ports and recognizable headlands. At sea prioritize atmospheric scattering, cloud shadows, horizon curvature, wakes and wave reflections. Use a separate chart level for icons and bearings. Keep distant commercial voyages as scheduled records and instantiate models as cameras approach.
4. **Operate anywhere with honest limits.** A draft should acquire a UTC date, radius in nautical miles, scenario seed, era-specific ports, objectives, vessel states and weather source version. Warn when a region has only background relief. Permit open-water setup wherever coverage supports it. Require validated local channels before harbor starts. Save portable scenario data without protected imagery or personal saves.
5. **First playable crossing.** Use Kingston to an offshore point near Colón. Check the 15°N data handoff, plus the separate edge of the Panama inset at 13°N. Continue one merchant, one aircraft, the same UTC and a weather system while switching chart, ship and drone views. Save before the boundary, resume beyond it, disable the network and compare results. Test another crossing near 180°, high latitude, a missing tile and a deliberately blocked approach. Simulate the canal later as a network with water levels, gates, queues and transit service.

## Original engine options and measurement plan

| Candidate | Why test it | Primary risk |
|---|---|---|
| Existing Godot 4.8 | Keeps tested career, fleet, ocean and GDScript. Use local floating origins with global scalar state. [Godot precision guidance](https://docs.godotengine.org/en/stable/tutorials/physics/large_world_coordinates.html) | Our team must build globe terrain streaming and precision transitions. A double-precision engine build has its own cost. |
| Unreal + [Cesium for Unreal](https://cesium.com/learn/cesium-unreal/ref-doc/) | Strong competing test for WGS84, terrain streaming and 3D Tiles. Test self-hosted data first. | Porting gameplay, packaging, shader work, changing coordinate frames and separating plugin terms from data and hosted-service terms. |
| Browser + [Three.js](https://threejs.org/manual/pages/loading-3d-models.html) | Works now for inspection, source QA and rapid scenario UI. | Does not prove long-session simulation performance or replace the game engine. |

Run identical geometry, weather and contact seeds on the same PC at the same viewport. Log cold startup, installed bytes, p95/p99 frame times, RAM, VRAM, cache misses, requests and position jumps. Compare 1 ship, 100 nearby and 10,000 scheduled contacts with 1× and accelerated simulation. A proposed test target is p95 below 16.7 ms at 1080p during ordinary sailing with no lost contacts or save divergence. Use visual comparisons at sea, coast and port. No engine benchmark has been run yet. The project owner selected Unreal with Cesium. Use these measurements to guide migration and set budgets.
