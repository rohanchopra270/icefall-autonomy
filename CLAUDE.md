# Working rules for Claude in this repo

Background: `docs/BUILD_SPEC.md`. Where it differs from this file, this file wins.

## Goal
Rohan must be able to explain and justify every line in a technical interview.
He knows some Python, Java and C# and is learning C++.
Clear code matters more than clever or fast code.

## Scope: only build steps 1 and 2
1. **Repo:** C++20, CMake, GoogleTest, GitHub Actions, devcontainer for Codespaces.
   Done when it compiles and one test passes on every push.
2. **One drone:** sweeps a flat field with one simulated beacon.
   Done when the terminal prints the path and the position of the strongest signal.

Do NOT build: battery logic, fine search, a web viewer, MAVLink, several drones,
JSON mission logs, or anything else from later steps.

## Design
- `LocalPosition` struct: `east_m`, `north_m`, `up_m`.
- `VehicleState` struct: `position` only for now (battery and link come in step 3).
- `IVehicle` interface: `state()`, `goTo()`, `hold()`, `returnHome()`.
- `SimpleDrone` implements `IVehicle`: straight line, constant speed, `step(dt_s)` advances time.
- `IBeaconReceiver` interface: `read()` returns `std::optional<BeaconReading>`.
- `BeaconReading`: `strength` only, no bearing (see docs/DECISIONS.md).
- `SimulatedBeacon` implements `IBeaconReceiver`: holds a `const IVehicle&`;
  strength = 1 / distance^3 with a minimum distance; no reading beyond range.
- `makeSweepPath()`: plain function, back-and-forth waypoints covering a rectangle.
  **Rohan writes it.**
- `SearchMission`: knows only the two interfaces. `main` drives time: each tick it
  calls `drone.step(dt_s)` then `mission.update()`. The mission stores the vehicle
  position with each reading. **Rohan writes the strongest-reading logic.**
- End of the sweep depends on the outcome (decision D18): if any reading was found,
  the drone flies to the strongest-reading position and hovers there (never lands);
  if nothing was found, it returns home.
- `main.cpp`: creates the objects, runs the mission, prints the path and the result.
- `Config` struct holds all defaults: field 200 m x 100 m, strip spacing 40 m,
  height 5 m, speed 5 m/s, beacon range 50 m, time step 0.1 s.

## Code rules
- Use only: structs, classes, simple interfaces, const, references, std::vector,
  std::optional, and unique_ptr only if truly needed.
- All engine code lives in `namespace icefall` (decision D13). Never `using namespace`
  in a header.
- Do not use: custom templates, macros, threads, global variables, raw new/delete,
  or inheritance beyond the two interfaces.
- GoogleTest is the only third-party library.
- Units in names (`speed_mps`, `height_m`). Short functions with one job each.
- No randomness: the same inputs always give the same output.
- `-Wall -Wextra -Werror` on our targets; AddressSanitizer on for the build.

## Comment rules
- Comments explain WHY, not what the line does. Keep them short.
- Comments starting `// ROHAN:` are Rohan's. Never edit, move or delete them.
  If one is wrong, say so in chat and let him fix it.
- Above each class and important function, leave an empty `// ROHAN: ` line.

## How we work
1. Plan first; write no code until Rohan says "go".
2. Build one small piece at a time, each building on the last.
3. After each piece, run the tests and show the real output. Then explain:
   what it does in plain English; why this way and one rejected alternative;
   any new C++ idea compared with Python, Java or C#; two interview questions.
4. Stop and wait for "next". If Rohan answers the questions, correct him honestly.
5. For `makeSweepPath()` and the strongest-reading logic: give the signature,
   failing tests and a hint. No solution unless he asks.
6. If you disagree with a design, say so before building it.
7. Commit after each piece with a clear message. Never claim something works
   unless you ran it.
8. One feature branch per piece (e.g. `feature/simple-drone`), branched from `main`.
   Rohan merges into `main` himself.

## Required tests
- The drone reaches a waypoint and does not overshoot.
- The sweep stays inside the field and leaves no gap wider than the strip spacing.
- Signal gets stronger as the drone gets closer; no reading out of range.
- The mission's strongest reading is within half a strip spacing of the beacon
  (horizontal distance) plus one time step of travel.
- With no beacon in range, the mission finishes and reports nothing found.
- After a find, the drone ends hovering over the strongest-reading position;
  after no find, it ends at home.

## Must be raised at later steps (do not build now)
Bring each item up with Rohan at the start of the step named, before any code.
- **Step 3: give way to manned aircraft.** Rescue helicopters and fixed-wing
  aircraft always have priority. Add an override, above every other one, that
  clears the airspace (move away, descend or land in a safe spot) on operator
  command. It must beat "hover over the victim": the helicopter is likely to be
  coming to exactly that spot.
- **Step 3: stop the sweep at a clear detection**, then fine search (spec).
- **Step 7: keep drones apart.** Separate areas per drone, separate transit
  heights, minimum-distance check, staggered launch and return.
- **Step 7: no find means continue**, not return home: take the next unsearched
  strip if one is left.

## Documents to keep updated
- `CLAUDE.md`: these rules.
- `docs/DECISIONS.md`: one entry per decision: Decision, Why, Alternative rejected,
  Downside, and "In my words:" left blank for Rohan.
- `README.md`: build and run, a diagram of the parts, and an honest list of what
  the simulation simplifies.

## Build and test
```bash
cmake -S . -B build && cmake --build build --parallel && ctest --test-dir build --output-on-failure
```
In a Claude cloud sandbox the GitHub archive download is blocked; clone
googletest v1.15.2 and pass `-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=<path>`.
