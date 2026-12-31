# Civilian ships | regional evidence and model sheets

Open the [offline atlas](../world/Atlas.html) in a WebGL 2 browser. Select a region, then any vessel. Drag its water view to inspect the model. [Builder](../world/merchants.py) · [region metadata](../world/regions.json) · [complete transit tables](../world/traffic.json).

See [U3.4b](../Unreal/Fleet.md) for the seven additional original hulls, AIS-based route fitting and the current simulation.

## Four original studies

Measurements below are design inputs in metres, in length × beam × nominal immersed depth order. Forward is local +X. Water is at height zero. The aft bridge, hatch, manifold, container and towing geometry is procedural. These are single-detail visual studies with simplified underwater bodies. No logos, photo textures, copied ship meshes, certified loading plans or performance estimates. The dimensions imply no transit clearance.

| GLB | Envelope | Recognition features and next revision |
|---|---|---|
| [Container](../world/container.glb) | 290 × 32.2 × 11.5 | Aft house, stepped stacks, up to 13 boxes across. Add lashing bridges, cell guides, reefers, more varied stack plans and ballast variants. A feeder and a wider New Panamax design need different hulls. |
| [Product tanker](../world/tanker.glb) | 228 × 32.2 × 11 | Low freeboard, longitudinal pipes, center walkway, midships loading manifolds and hose derricks. Add valves, deck vents and cargo-specific piping. Avoid assigning this hull to every chemical, LNG or crude trade. [Stena fleet list](https://stena.com/app/uploads/2025/04/stena-fleet-list-31-december-2024.pdf) separates tanker categories. |
| [Dry bulk](../world/bulk.glb) | 229 × 32.26 × 11.8 | Seven broad hatches, no container stacks. Inspired by the length and trade of the [Tsuneishi Kamsarmax family](https://www.tsuneishi.co.jp/english/products/kamsarmax/). Use separate geared Handysize and larger ore carrier families. |
| [Harbor tug](../world/tug.glb) | 27.6 × 12.9 × 4.4 | Short wide hull, wraparound fender and elevated wheelhouse. Principal length and breadth informed by [Damen ASD 2813](https://www.damen.com/vessels/tugs/asd-tugs/asd-tug-2813). Add tow pins, working lines, drives and high-visibility crew zones. |

Panamax refers to dimensions and transit constraints. A chemical tanker, bulker and container ship can all be Panamax. The [ACP 2025 vessel requirements, definitions and section 1](https://pancanal.com/wp-content/uploads/2021/08/N01-2025-Vessel-Requirements-Rev-2.pdf#page=9) list a Panamax envelope of 294.13 × 32.31 m and 12.04 m tropical freshwater draft and a Neopanamax definition up to 370.33 × 51.25 m and 15.24 m. Apply type-specific limits, current restrictions, loaded freshwater draft, protrusions and air clearance as separate scenario data. The lock used by a ship does not identify its exact class. Leave eligibility unknown whenever an essential field is missing.

## Photographic reference board

These open the original photo pages with the author, date, full-resolution viewer and rights statement. No photographs were copied into the game. Use multiple angles to study proportions. For any redistribution, recheck the precise license, retain attribution, link it, identify changes and respect share-alike where applicable. [Commons reuse guidance](https://commons.wikimedia.org/wiki/Commons:Contact_us/Reuse).

| Study | Source and credit | Look for |
|---|---|---|
| Container / canal | [Container vessel in Panama Canal](https://commons.wikimedia.org/wiki/File:Container_Vessel_in_Panama_Canal.jpg) · Paul Harrison · CC BY-SA 4.0 | Stack edge, freeboard, bridge height relative to locks |
| Lock exit | [APL Jade at Gatun](https://commons.wikimedia.org/wiki/File:Panama_Canal_-_%22APL_Jade%22_Leaves_Gatun_Locks_%285693424354%29.jpg) · Roger W · CC BY-SA 2.0 | Bow profile, approach scale and surroundings |
| Bulker | [Sabrina I](https://commons.wikimedia.org/wiki/File:Sabrina_I.jpg) · Nsandel · public domain dedication | Geared bulk silhouette and spacing |
| Cargo deck | [Hatch covers](https://commons.wikimedia.org/wiki/File:Hatch_covers_on_bulk_carrier.jpg) · Danny Cornelissen · custom attribution terms | Coamings, seams, deck paths |
| Tanker / Colón | [Stride, Panama](https://commons.wikimedia.org/wiki/File:Oil_Tanker_Stride_in_Colon_Panama_2016_0698.jpg) · Paul Harrison · CC BY-SA 4.0 | Sheer, tank deck and aft house scale |
| Tanker detail | [Oil tanker deck](https://commons.wikimedia.org/wiki/File:Oil_tanker_deck.jpg) · Hervé Cozanet · CC BY-SA 3.0 option | Catwalks, manifold and pipe bundles |
| LPG | [Gaschem Isar](https://commons.wikimedia.org/wiki/File:Gaschem_Isar.jpg) · Tvabutzku1234 · public domain dedication | Distinguish gas handling equipment from oil lines |
| Port operations | [Miraflores tug](https://commons.wikimedia.org/wiki/File:Panama_Canal_tugboat%2C_Miraflores_Locks.jpg) · David Brossard · CC BY-SA 2.0 | Fender placement, working deck, towing equipment |
| Vehicle carrier | [Eukor car carrier](https://commons.wikimedia.org/wiki/File:Panama_Canal_-_Eukor_Car_Carrier.jpg) · Roger Wollstadt · CC BY-SA 2.0 | Wall-sided upper hull and vehicle access |

## What should appear near Panama?

Use [ACP FY2025 annual report, Graph 6 on printed page 46](https://pancanal.com/wp-content/uploads/2026/02/Informe-2025Eng.pdf#page=48) as a dated prior for transit events. Of 13,404 transits, containers accounted for 2,893, tankers 2,662, dry bulk 2,230 and LPG 1,805. This makes LPG the most important missing cargo model in this prototype.

For lock-conditioned mix use a different sample, [ACP Table 14, cumulative through December of FY2025](https://pancanal.com/wp-content/uploads/2025/01/Cumulative-Monthly-Panama-Canal-Transits-by-Market-Segment-December-FY-2025.pdf). It includes only large commercial transits.

| Lock group | Total | Chemical tanker | Crude / product | Dry bulk | Container | LPG |
|---|---:|---:|---:|---:|---:|---:|
| Panamax | 2,204 | 543 | 84 | 531 | 267 | 202 |
| Neopanamax | 827 | 2 | 8 | 27 | 472 | 282 |

The largest original-lock segment here is chemical tankers. Nearly 57% of the newer-lock sample is container traffic. Keep the reporting windows distinct. Run separate populations for Balboa and Cristóbal port calls, through movements, waiting areas, fishing, pilot boats, ferries and tugs. A ship waiting 18 hours contributes more visible vessel-hours than one crossing a cell in ten minutes.

## Regional generation

The atlas has eight regional evidence cards. Panama and Suez have measured class tables. The others identify candidates using the linked regional sources, with no invented probabilities. [Suez Table 3](https://www.suezcanal.gov.eg/English/Downloads/DownloadsDocLibrary/Navigation%20Reports/Annual%20Reports%E2%80%8B%E2%80%8B%E2%80%8B/2024.pdf#page=7) shows why the year matters. From 2023 to 2024 annual traffic declined from 26,434 to 13,213, and container movements fell from 5,847 to 1,748. These years should be independent scenario profiles.

| Area | Initial population and evidence | Do not infer |
|---|---|---|
| Kingston | Feeder/container and local assist craft. [Jamaica visits and current generator](Navigation.md) | Offshore concurrency from facility calls |
| Singapore | Product and crude tankers, containers, bunker barges. [MPA arrivals by type](https://www.mpa.gov.sg/who-we-are/newsroom-resources/research-and-statistics/port-statistics) and [tanker series](https://data.gov.sg/collections/391/datasets/d_eb1c7c0c9ee013f9be42cc8abf523326/view) | Through traffic from port arrivals |
| Port Hedland | Large ore carriers, tugs and pilots. [December 2025 exports](https://www.pilbaraports.com.au/about-pilbara-ports/news%2C-media-and-statistics/news/2026/january/december-2025-shipping-figures) | Vessel count fraction from tonnage |
| Rotterdam | Oil, chemicals, containers, bulk and inland feeders. [Throughput](https://www.portofrotterdam.com/sites/default/files/2026-02/throughput-port-of-rotterdam-2025.pdf) | River movements from ocean throughput |
| Los Angeles | Container, vehicle, cruise and assist craft. [Port facts](https://portoflosangeles.org/business/statistics/facts-and-figures) | Combined San Pedro Bay totals from one port |
| Santos | Grain, sugar, containers and pilots. [Cargo statistics](https://www.portodesantos.com.br/wp-content/uploads/Movimentacao-Novembro-2025.pdf) | Year-round distributions from a seasonal commodity |

### From observations to moving ships

1. Use [World Bank / IMF global shipping density](https://datacatalog.worldbank.org/search/dataset/0037580/global-shipping-traffic-density) to locate candidate corridors. The six layers count hourly AIS positions from January 2015 to February 2021. They cannot distinguish every cargo type, tell direction, or represent current traffic. Check distribution rights before incorporating data.
2. For Europe compare against [EMODnet vessel-hours per area](https://emodnet.ec.europa.eu/sites/emodnet.ec.europa.eu/files/public/HumanActivities_20231101_VesselDensityMethod.pdf). Add licensed historical tracks for direction, speed, dwell, visits, length and draft distributions. The [IMO carriage rules](https://www.imo.org/en/ourwork/safety/pages/ais.aspx) help explain why small craft are underrepresented.
3. Record region, reporting boundary, year, month, activity, vessel family, size, loaded draft, direction, port pair, count unit, source and confidence. Model calls, transits, offshore work and port service separately. A route graph connects approach gates, anchorages, berths and lock queues. Author and validate the two canal entrances separately. Never draw a straight passage over the isthmus.
4. Sample an event time and class conditioned on that region, season and operation. Pick a compatible hull, schedule and directional path. For initial occupancy use arrival rate per hour × mean hours present by class. Simulate service vessels as tasks attached to arrivals. Include fishing grounds and daily return windows separately. Keep fictional IDs and deterministic event seeds across saves and tile handoffs.
5. Compare against held-out weeks by class count, traffic density, speed, waiting time and simultaneous occupancy. Log sample size and residual error. Reject double-counted events, invalid draft, routes crossing land or gaps and duplicate module identities. Expose unknown coverage in the editor.

The [Unreal U3.4 schedule](../Unreal/Traffic.md) uses the annual transit mix and original models for simulated Caribbean traffic. The earlier 45-contact generator remains separate.
