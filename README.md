# icefall-autonomy
Mission orchestration Demo that finds a simulated avalanche victim with drones, phones and rescuer.. It is built in two releases: a portfolio demo (Dec 2026 to Mar 2027) and a training-mode pilot product (Apr to Nov 2027).

This repo is the C++ onboard autonomy engine. Right now it covers build steps 1 and 2
from [docs/BUILD_SPEC.md](docs/BUILD_SPEC.md): one simulated drone sweeps a flat field
and finds the strongest signal from one simulated beacon.

## Build and test

In GitHub Codespaces, the devcontainer builds and runs the tests when it is created.
To do it yourself:

```bash
cmake -S . -B build
```

```bash
cmake --build build --parallel
```

```bash
ctest --test-dir build --output-on-failure
```

Requires CMake 3.24+ and a C++20 compiler. GoogleTest is downloaded automatically.
AddressSanitizer is on by default; turn it off with `-DICEFALL_ENABLE_ASAN=OFF`.

## Run

Coming in a later piece: `./build/icefall_sim` will print the path and the strongest signal.

## Parts

Planned for step 2. `SearchMission` sees only the two interfaces.

```
                 main.cpp  (owns the objects, runs the tick loop)
                    |
                    v
              SearchMission ---- uses ----> makeSweepPath()  (waypoints)
               |         |
       IVehicle         IBeaconReceiver      <- interfaces
          ^                    ^
          |                    |
     SimpleDrone  <--reads-- SimulatedBeacon
     (moves at constant     (strength = 1/d^3,
      speed, step(dt_s))     nothing beyond range)
```

## What the simulation simplifies

- **Flat ground:** no terrain or slopes; the beacon is at height 0.
- **Perfect position:** the drone always knows exactly where it is.
- **No wind:** the drone flies exact straight lines at constant speed.
- **Instant speed changes:** no acceleration, braking or turning time.
- **No noise:** every reading is exact.
- **No antenna direction:** signal depends only on distance, and there is no bearing.
- **Hard range cut-off:** full signal at 49.9 m, none at 50.1 m.
- **One beacon, one drone, no battery, no lost link.**
- **Empty sky:** no other drones, helicopters or fixed-wing aircraft, so the drone
  never has to give way. A real one must always be ready to clear the airspace
  (planned as a step 3 override; see CLAUDE.md).
- **"Found" means any reading at all:** there is no detection threshold or
  confirmation yet.

## Documents

- [docs/DECISIONS.md](docs/DECISIONS.md): every design decision and the alternative rejected.
- [docs/BUILD_SPEC.md](docs/BUILD_SPEC.md): the full product spec.
- [CLAUDE.md](CLAUDE.md): working rules for AI-assisted sessions.
