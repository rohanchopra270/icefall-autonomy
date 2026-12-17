# Icefall Operations: End-to-End Build Spec

Dec 7, 2026 · @Rohan

## Overview

Icefall Operations v1 is a browser-based mission orchestration system that finds a simulated avalanche victim with drones, phones and rescuers, and proves it is faster than a manual search. It is built in two releases: a portfolio demo (Dec 2026 to Mar 2027) and a training-mode pilot product (Apr to Nov 2027).

**Goals**

1. Locate a simulated buried victim end to end: detection, fine search, "dig here" marker, rescuer dispatch.
2. Combine any mix of sensors and vehicles through one common data model, whatever the brand.
3. Give resorts a drill mode that runs without live drones and shows where time was lost.

**In scope for v1**

- Simulation of terrain, debris, victims and sensors (beacon, phone, RECCO, camera)
- ArduPilot SITL drones over MAVLink, plus one fake "vendor B" asset
- Search planning, multi-drone allocation and a probability (fusion) map
- C++ autonomy engine on each simulated drone, with the same mission logic on two vehicle types
- Operator web console and a rescuer phone app (web for the demo, native for the pilot)
- Natural-language intent to tasks
- Offline-tolerant sync, event log, replay and metrics

**Out of scope for v1**

- Live flights of real drones beyond line of sight
- DJI, RECCO or commercial beacon-receiver integrations (planned for v2 with a partner)
- Ground-penetrating radar, TETRA radio integration, autonomy without a human in the loop

**Success measures**

| Measure | Target |
| --- | --- |
| Time from avalanche report to "dig here" marker, single beacon victim, simulated | Under 5 minutes |
| Location error of the final marker | Within 3 m in 90% of simulated runs |
| Drones plus rescuers vs rescuers only | Measurably faster across 50 seeded runs |
| Drill mode used by a pilot resort | At least 1 resort, 4 drills, winter 2027–28 |

The time and accuracy targets are design goals to test, not measured results.

## Constraints

Every design choice below follows from four constraints: browser-only tools, 2–5 hours a week, near-zero running cost, and a human always making the final call.

- **Browser-only workflow.** Development runs in GitHub Codespaces on an older Mac with nothing installed locally. Anything heavy (SITL, the backend, tests) runs in the Codespace or the cloud.
- **Time budget.** 2–5 hours a week. Each milestone is sized to 4–6 sessions and ends in something demonstrable.
- **Cost.** Free tiers wherever possible: Codespaces free hours, Supabase free plan, Vercel or Netlify hobby hosting, a small LLM API budget (under £10 a month). A resort pilot needs some paid plans (see Costs).
- **Safety position.** The system is decision support. It recommends search plans and dig locations; a human approves every task sent to a vehicle or rescuer.
- **Simulation first.** No real drone flies until v2. All v1 claims are about simulated performance and drills.

## System architecture

Devices never talk to the core directly: adapters translate them into the common schema, the core fuses and plans, and clients only ever see shared state.

*Diagram: Every device reaches the core only through an adapter (System architecture · devices, adapters, core, clients, storage)*

The core runs on the team leader's laptop and works with no internet; the fusion engine is the product's differentiator, turning every sensor's readings into one "dig here" estimate. In simulation, the simulator supplies the sensor readings that real payloads would supply in the field.

## Tech stack

C++ runs the autonomy on board each drone; Python runs the core, adapters, physics and planning; TypeScript runs everything people look at; SQLite stores events on the laptop, and Supabase syncs them to the cloud.

| Layer | Choice | Why |
| --- | --- | --- |
| Dev environment | GitHub Codespaces (Ubuntu container) | Browser-only, runs SITL and backend |
| Vehicle simulation | ArduPilot SITL (ArduCopter, ArduPlane, Rover) | Free, realistic autopilots, speaks MAVLink |
| Vehicle link | MAVSDK (C++), called by the onboard engine; pymavlink as fallback | One simple library for MAVLink control and telemetry, with no Python layer in the drone's control path |
| Onboard autonomy | C++20, CMake, GoogleTest | Fast, predictable control loop that can later run on a drone's own computer |
| Sensor and world sim | Python with NumPy, Shapely, rasterio | Terrain sampling, polygons, signal models |
| Core service | FastAPI + asyncio, WebSockets | Low-latency state streaming to clients |
| Planning and fusion | Python: NumPy grid filter, OR-Tools for allocation | Probability map, strip generation, task assignment |
| Data store and sync | SQLite on the laptop; Supabase (Postgres + Realtime + Auth) in the cloud | The local event log is a single file that works offline; Supabase adds cloud sync and sign-in |
| Operator console | React + Vite + TypeScript, MapLibre for 2D and 3D terrain (CesiumJS as fallback) | One free library for both views, enough for a single valley |
| Rescuer app | Web app (PWA) for the demo; React Native with Expo for the pilot | The web app needs no app store; the native app can report position with the screen locked |
| AI intent | LLM API with JSON tool-calling, schema-validated | Turns operator speech or text into tasks |
| Terrain data | Copernicus DEM (30 m) or SRTM tile of a French Alps valley | Free elevation data |
| CI and tests | GitHub Actions, pytest, GoogleTest, Playwright | Runs seeded scenario tests on every push |
| Hosting (demo) | Vercel or Netlify (frontend), Fly.io or Render (backend) | Free for the demo; a pilot needs paid plans |

## Costs

The demo costs close to nothing. A resort pilot costs about $32 a month at minimum, or about $90 a month with every paid service below, plus AI use. Prices are in US dollars, may exclude VAT, and were checked on Dec 15, 2026.

| Item | Demo | Pilot or business |
| --- | --- | --- |
| C++, Python, React, MapLibre, MAVSDK, SQLite, FastAPI, ArduPilot | $0 | $0 (open source) |
| [GitHub Codespaces](https://docs.github.com/en/billing/concepts/product-billing/github-codespaces) | $0 for about 60 hours a month on a 2-core machine | $0.18 an hour beyond that |
| [Supabase](https://supabase.com/pricing) | $0; pauses after a week without activity | From $25 a month |
| Backend on [Render](https://render.com/pricing.md) | $0; sleeps when idle | $7 a month |
| Website on [Vercel](https://vercel.com/pricing) | $0 | $20 a month, or $0 as a static site on Render |
| Map tiles from [MapTiler](https://www.maptiler.com/cloud/pricing/) | $0 | $30 a month, or $0 with self-hosted tiles for one valley |
| AI commands ([Claude API](https://platform.claude.com/docs/en/about-claude/pricing) as the example) | Under $10 | About $0.45 to $9 per 1,000 commands, depending on the model |
| [Apple](https://developer.apple.com/support/enrollment/) and Google app stores | $0 as a web app | Apple $99 a year; Google $25 once |

- **Minimum pilot:** Supabase and Render only, with the website and map tiles on the $0 options. It excludes AI use and app store fees.
- **AI estimate:** assumes 3,000 input and 300 output tokens per command.
- **Not included:** drones, sensors, insurance and legal costs.
- **Business use:** [Vercel's free plan](https://vercel.com/docs/plans/hobby) is for non-commercial use only, and MapTiler describes its free plan as for testing or non-commercial use. Check the terms before any pilot, even an unpaid one.
- **ArduPilot licence (GPL):** changes to ArduPilot that are given to customers must be shared under the same licence.

## Common data schema

Every adapter translates its device into six shared entities, and every change is written as an append-only event; this schema is the product's core and is built before any other part of the core.

| Entity | Key fields | Written by |
| --- | --- | --- |
| Mission | id, name, status (planning, active, closed), started\_at, last\_seen\_point, debris\_polygon, mode (live or drill) | Operator console |
| Asset | id, kind (multirotor, fixed\_wing, rover, rescuer, relay), vendor, capabilities \[beacon\_rx, phone\_rx, recco\_rx, camera, thermal\], position {lat, lon, alt\_msl, alt\_agl}, battery\_pct, link\_quality, status, last\_update | Adapters |
| Task | id, asset\_id, type (search\_strip, fine\_search, goto, hold, probe\_area, relay\_station), geometry, params, state (proposed, approved, active, done, failed), approved\_by | Planner, AI layer, operator |
| Detection | id, asset\_id, sensor (beacon, phone, recco, camera, thermal, dog, probe), position\_of\_sensor, measurement {rssi, bearing\_deg, range\_m, confidence}, timestamp | Adapters |
| Target | id, estimated\_position, uncertainty\_m, probability, source\_detections\[\], state (suspected, confirmed, dig, recovered) | Fusion engine |
| Event | id, mission\_id, ts, actor, type, payload (JSON) | Everything, append-only |

**Rules**

- Positions are WGS84 lat/lon with altitude above sea level and above ground; times are UTC with millisecond precision.
- Nothing is updated in place except `Asset.position` and `Asset.battery_pct`; all else changes through events, so any mission can be replayed exactly.
- Each entity has a JSON Schema in `/schema`, shared by Python (Pydantic) and TypeScript (generated types).
- `capabilities` is how the planner decides which asset can do which task, so new hardware needs no planner changes.

## Simulation engine

The simulator is a seeded Python service that owns the "truth" (where victims are, what each sensor would read) and only ever reveals it through simulated sensor readings.

**World**

- **Terrain:** one Copernicus or SRTM tile clipped to a French Alps valley, resampled to a 5 m grid; slope and aspect precomputed.
- **Debris field:** generated from a start-zone polygon on 30–45° slopes, flowing down the fall line to a deposition zone; stored as a polygon with a depth raster.
- **Victims:** 1–4 per scenario, placed with higher probability near the toe, in terrain traps and along the flow line; depth 0.3–2.5 m. Each victim has a kit profile: beacon (on or off), phone (on, battery level), RECCO reflector (yes or no), surface clue (glove, ski, none).
- **Hazards:** wind field (speed and direction per 50 m cell), secondary-avalanche zones, cloud base, temperature affecting battery drain.

**Sensor models** (each returns a Detection with noise; parameters live in `/sim/sensors.yaml`)

| Sensor | Model | Main error sources simulated |
| --- | --- | --- |
| 457 kHz beacon receiver | Dipole field: strength falls with roughly the cube of distance; flux-line direction; receive range around 50–70 m | Antenna orientation, noise, drone electrical interference |
| Phone detector | Signal strength vs range plus angle of arrival from a directional antenna; snow attenuation by depth | Multipath, attenuation, phone off or flat |
| RECCO detector | Detection if reflector present and within range; returns strength only | Range limits, no bearing |
| Camera with AI | Probability of detecting a surface clue by altitude and clue size | Missed and false detections |
| Thermal | Detects surface or partly buried only | Snow insulation |
| Dog, probe (rescuer inputs) | Manual Detection entered via the rescuer app | Human timing |

**Determinism:** every scenario is defined by a seed and a YAML file, so the same avalanche can be replayed with and without drones for comparison runs.

## Adapter layer

Each adapter is a small Python process that implements one interface, so a new vehicle or sensor is a new adapter and nothing else changes.

```python
class Adapter(Protocol):
    def describe(self) -> AssetInfo: ...          # kind, vendor, capabilities
    async def telemetry(self) -> AsyncIterator[AssetState]: ...
    async def detections(self) -> AsyncIterator[Detection]: ...
    async def execute(self, task: Task) -> TaskResult: ...
    async def abort(self) -> None: ...             # return to hold or home
```

| Adapter | v1 status | How it works |
| --- | --- | --- |
| MAVLink (ArduPilot SITL, later PX4 or real ArduPilot) | Build first | Passes approved tasks to the C++ engine, which flies the drone through MAVSDK; attaches simulated sensor payloads |
| Fake "vendor B" drone | Build second | Different REST plus JSON API and units, to prove the common schema really is vendor-neutral |
| Rescuer phone | Build third | Phone app posts GPS, status (en route, probing, digging) and manual detections over WebSocket |
| DJI (Cloud API or Mobile SDK) | v2 | Telemetry and waypoint missions via a DJI Dock or pilot app bridge |
| Commercial beacon, phone or RECCO payloads | v2, partner only | Read payload output through the drone's serial or network link, or the vendor's API |

Adapters never make decisions. They report state, report detections and carry out approved tasks; if their link drops they finish the current task safely, then hold or return home (see Comms and offline behaviour).

## Onboard autonomy (C++)

A small C++ engine on each drone carries out one approved task at a time and decides how to fly it; the Python core still decides which drone does what. It is the first part of Icefall to be built, and it runs on its own in simulation before it joins the core.

**What the engine does**

1. **Search:** fly the strips in an approved search task.
2. **Detect:** report a Detection when the beacon signal crosses the threshold, then hold.
3. **Refine:** once a fine-search task is approved, follow the increasing signal, then fly a small grid.
4. **Mark:** report the estimated position; the fusion engine combines it with other readings and sets the dig marker.
5. **Return:** fly home or wait for the next task.

In the standalone simulation a script approves each task, as approve-all does in drill mode.

**What overrides the task, highest priority first**

1. **Operator abort:** stop the task and hold, or return home if told to.
2. **Low battery:** return home while there is still enough charge to get there.
3. **Lost link:** finish the current strip, hold, then return home after a timeout.

**Vehicle and sensor interfaces**

The mission logic sees only these two interfaces, so a new drone type needs a new `IVehicle` class and no change to the search behaviour.

```cpp
struct LocalPosition { double east_m, north_m, up_m; };
struct VehicleState  { LocalPosition position; double battery_pct; bool link_ok; };
struct BeaconReading { double strength; double bearing_deg; };

class IVehicle {                       // one implementation per drone type
public:
    virtual ~IVehicle() = default;
    virtual VehicleState state() const = 0;
    virtual void goTo(const LocalPosition& target) = 0;
    virtual void hold() = 0;
    virtual void returnHome() = 0;
};

class IBeaconReceiver {                // simulated in v1
public:
    virtual ~IBeaconReceiver() = default;
    virtual std::optional<BeaconReading> read() = 0;
};
```

**How it joins the core**

- The engine reads Tasks and writes Detections and Events as JSON lines that match `/schema`. The adapter passes tasks down and readings up, and still makes no decisions.
- Standalone runs write the same JSON lines to a mission log file, which the replay view can load.
- The engine works in local metres; the adapter converts to and from WGS84.
- The first vehicle is a lightweight kinematic model, so no SITL is needed. A MAVLink vehicle built on MAVSDK then flies ArduPilot SITL drones. MAVSDK was designed around PX4, so test takeoff, one waypoint and landing first; if ArduPilot is unreliable, switch the simulator to PX4.

**Build steps**

| Step | Build | Done when |
| --- | --- | --- |
| 1. Repo | C++20 project in Codespaces with CMake, GoogleTest and GitHub Actions | It compiles and one test passes on every push |
| 2. One drone | Grid sweep over a flat field with one simulated beacon | The terminal prints the path and where the signal was found |
| 3. Decisions | Search, detect, refine, mark and return, plus the three overrides | A test covers every step and every override |
| 4. Viewer | Small web page that replays the mission log on a 2D map | A full search can be watched in the browser |
| 5. SITL drone | MAVLink vehicle that uses MAVSDK to fly ArduPilot SITL | It takes off, reaches a waypoint and lands, then flies the search strips |
| 6. Second vehicle | A "vendor B" drone with different units and commands | The same mission passes on both vehicles with no change to the mission logic |
| 7. Several drones | Three drones share the strips, and one drops out mid-search | The remaining drones cover the whole area |
| 8. Seeded runs | Python script that runs 100 seeded missions | It plots time to find and area covered |

Steps 1 and 2 are the first milestone, steps 3 to 6 fit within Release 1, and steps 7 and 8 feed the multi-drone milestone. The "First drone search" milestone needs step 5. In step 7 a simple rule hands out the strips; the core's OR-Tools planner takes over once the engine is connected.

## Planning and fusion

A single probability map of the debris field drives everything: the planner sends assets where probability is high and coverage is low, and every detection updates the map.

**1. Probability map (fusion engine)**

- 2 m grid over the debris polygon; each cell holds the probability that a victim is there.
- **Prior:** weighted by distance down the flow line from the last seen point, the toe and terrain traps, and depth.
- **Update:** each Detection applies a likelihood using its sensor model (a signal-strength ring, a bearing cone, a camera footprint); a sweep with no detection lowers the probability under its footprint (negative information).
- **Triangulation falls out of this:** readings from many drone positions, or several drones at once, multiply into one sharp peak. Drone position comes from GPS (RTK when available) and height from a downward rangefinder.
- **Targets:** a peak above a threshold becomes a Target with an uncertainty radius.

**2. Search planning**

1. **Coarse:** cover the debris polygon with parallel strips; spacing = sensor receive width (about 40 m for beacon receivers, wider for phone detection); strips follow contour lines; altitude 5–10 m above ground for beacon search.
2. **Allocation:** OR-Tools splits strips across available assets by capability, battery and distance; replans when an asset drops, a strip finishes or the map changes.
3. **Fine search:** when a Detection crosses a threshold, the nearest capable drone switches to a homing pattern (follow increasing signal, then a small grid) until uncertainty is under 3 m.
4. **Marker:** the Target is set to "dig" and a dig marker appears on every screen.

**3. Handoff to rescuers**

- The nearest available rescuer (by walking time over terrain, not straight-line distance) receives a probe-area task with the marker and uncertainty circle.
- The rescuer app reports "probe strike" or "not here"; both feed back into the map.
- The operator approves every task before it is sent; a "one tap approve all" mode exists for drills.

## Operator UI and rescuer app

There are two screens: a tablet console for the team leader that answers "how many minutes until we dig?", and a phone app for rescuers that shows only their next action.

**Operator console (tablet or laptop, landscape)**

- **Map (70% of screen):** 3D terrain, debris polygon, probability heat map, assets with heading and battery, strips colour-coded by state, dig markers.
- **Survival clock:** large timer from the reported avalanche time, always visible, with the key times logged (first detection, marker, first probe strike).
- **Task queue:** proposed tasks with Approve, Edit, Reject; one-tap approve-all in drill mode.
- **Command bar:** typed or spoken intent (see AI intent layer).
- **Asset panel:** each asset's link quality, battery, current task, abort button.
- **Mission setup:** draw debris polygon, drop last seen point, choose live or drill mode.

**Rescuer app (phone, portrait, gloves on)**

- One large card with the current task ("Probe here: 2.5 m radius"), compass arrow and distance to the marker.
- Three big buttons: Probe strike, Not here, Need help.
- Status chips: En route, Probing, Digging, Available.
- Caches the map tile and last task for offline use. The demo web app reports position only while it is open on screen; the pilot's native app also reports it with the screen locked.

**Design rules:** high-contrast for bright snow, touch targets at least 56 px, no more than one tap for any action during a search.

## AI intent layer

The LLM translates what the operator says into proposed Tasks, and never commands a vehicle directly: its output is validated against the schema and waits for human approval.

**Flow**

1. Operator types or speaks: "Signal search zone A with two drones, keep the relay above the col, team 2 stand by at the toe."
2. The service sends the LLM the message plus a compact mission snapshot (assets, capabilities, named zones, current tasks).
3. The LLM replies only through tool calls such as `propose_search(zone, asset_count, sensor)`, `propose_station(asset, place)`, `propose_hold(asset_or_team, place)`.
4. The backend validates each call (asset exists, has the capability, zone exists, no no-fly or hazard conflict) and turns it into Tasks in the "proposed" state.
5. The console shows the proposals with a one-line explanation; the operator approves or edits.

**Guardrails**

- Unknown names or impossible requests return a clarifying question, never a guess.
- The planner, not the LLM, generates geometry (strips, routes); the LLM only picks what and who.
- Works without the LLM: every proposal can be made from buttons, so a dead link never blocks a search.
- All prompts, tool calls and outcomes are logged as Events for replay and audit.

## Comms and offline behaviour

The field laptop is the source of truth during a search, so the system keeps working with no internet and syncs to the cloud when a link returns.

**Deployment shape**

- **Edge node:** the core service, fusion engine, planner and a local SQLite database run on the team leader's laptop (Docker). Phones and drones connect to it over the local network.
- **Cloud:** Supabase holds the master event log, drill history and dashboards; receives events when a link is up.

**Links treated as interchangeable pipes**

| Link | Carries | v1 handling |
| --- | --- | --- |
| Local Wi-Fi from the laptop or a field router | Everything | Primary in simulation |
| Satellite terminal (e.g. Starlink) | Cloud sync, video | Optional uplink |
| LoRa or mesh radios | Positions and short status only | Simulated as a low-bandwidth, lossy link |
| Drone control radio | Telemetry, tasks | Via the vehicle adapter |

**Rules**

- Messages are small, prioritised and idempotent: positions and detections first, video never required.
- Each message carries an event id, so duplicates from retries are dropped.
- **Lost link:** a drone finishes its current strip, then holds; after a timeout it returns home. A rescuer app keeps showing its last task and queues inputs.
- **Rejoin:** queued events replay in timestamp order; conflicts resolve with "operator wins" for tasks and "newest wins" for positions.
- The simulator can inject link loss, delay and packet drops so this is tested, not assumed.

## Training mode, replay and metrics

Drill mode is the same system with simulated victims hidden on a real slope, so a resort team rehearses with their own phones and gets a scored replay afterwards.

**Drill mode**

- The drill leader picks a slope on the map or stands on it; the simulator places hidden victims and their kit profiles inside a drawn debris area.
- Rescuers walk the real slope with the phone app; when they come within range, the app plays a simulated beacon or phone signal, so they practise the real search pattern.
- Simulated drones can join the drill on screen, so teams rehearse the drone handoff without flying one.
- Difficulty presets: one beacon victim; two victims; no-beacon victim (phone or RECCO only); comms loss mid-drill.

**Replay**

- Any mission or drill replays from the event log on a scrubbable timeline: map, tasks, detections and the probability map at every second.
- Bookmarks are created automatically at key moments (first detection, marker, probe strike, recovery).

**Metrics (per mission and as trends per team)**

| Metric | Definition |
| --- | --- |
| Time to first detection | Avalanche time to first Detection above threshold |
| Time to marker | Avalanche time to first "dig" Target |
| Time to strike | Avalanche time to first probe strike |
| Marker error | Distance from final marker to true victim position (drill and sim only) |
| Coverage rate | Debris area searched per minute |
| Idle time | Minutes assets or rescuers spent without a task |

The debrief view shows each metric against the team's previous drills, which is the evidence a resort needs that the drills are improving.

## Milestones

Release 1, the portfolio demo, runs December to March; the April gate decides whether Release 2, the training-mode pilot, goes ahead from May.

*Diagram: The April gate decides whether the demo becomes a pilot product (Milestones Dec 2026 to Nov 2027 · 9 steps, 1 gate)*

Each milestone is done only when its acceptance line is met, its tests pass and a short screen recording exists.

## Testing and verification

Every claim the product makes is backed by a seeded scenario test that runs in CI, so the demo numbers can be reproduced on demand.

| Level | What is tested | Tool | When |
| --- | --- | --- | --- |
| Unit | Sensor models, fusion updates, strip generation, schema validation | pytest | Every push |
| Onboard autonomy | Each behaviour step, the override order, and the same mission on both vehicle types | GoogleTest with AddressSanitizer | Every push |
| Adapter contract | Each adapter passes the same contract suite (describe, telemetry, execute, abort) | pytest + SITL in CI | Every push |
| Scenario | 20 seeded avalanches run headless end to end; checks time to marker and marker error against targets | pytest + SITL, GitHub Actions | Nightly |
| Comparison | Same 50 seeds with and without drones; produces the "minutes saved" chart | Batch script | Before each demo |
| Fault injection | Link loss, drone dropout, false detections, LLM unavailable | Scenario flags | Weekly |
| UI | Operator and rescuer flows on desktop and phone sizes | Playwright | Every push |
| Field drill | Real people with phones on a real slope, simulated victims | Drill mode | Pilot season |

**Definition of done for any milestone:** tests pass, a 60-second screen recording shows the feature, and the scenario metrics are written to the event log.

## Risks and open questions

The biggest technical risk is that simulated sensor models are optimistic; the biggest product risk is that resorts value drills less than live search.

| Risk | Effect | Mitigation |
| --- | --- | --- |
| Sensor models don't match real hardware | Demo accuracy claims fail in the field | Parameters from published specs and papers; validate with one real beacon and phone in a drill |
| SITL too heavy for free Codespaces | Slow development | Run one vehicle at a time; use a lightweight kinematic sim for multi-drone tests |
| MAVSDK is unreliable with ArduPilot | First SITL flight slips | Test a short flight first; switch the simulator to PX4 if it fails |
| 3D terrain is slow on older hardware | Laggy console | Switch MapLibre to its 2D view with hillshade |
| LLM misreads intent | Wrong tasks proposed | Schema validation, human approval, button fallback |
| Scope creep | Nothing finished | Each milestone ships a recording; v2 list is frozen until April decision |
| C++ engine adds work to Release 1 | Other December to March milestones slip | Stop after step 2 if time runs short; a simple pymavlink adapter can fly the demo without the engine |
| No hardware partner by v2 | Live product stalls | Approach drone-beacon and phone-detection makers during interviews |

**Open questions**

- [ ] Which valley and DEM tile to use as the reference scenario?
- [ ] What do piste safety teams use today for drills, and how often do they drill?
- [ ] Which beacon or phone-detection maker is most open to an integration partnership?
- [ ] Does drill mode need to work fully offline on the phone, or is resort Wi-Fi enough?
