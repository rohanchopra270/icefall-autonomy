# Decisions

One entry per decision. "In my words" is for Rohan to fill in.

---

## D1. CMake with GoogleTest fetched at a pinned version

**Decision:** CMake downloads GoogleTest v1.15.2 at configure time with `FetchContent`.

**Why:** Works the same in Codespaces, CI and any Linux machine with no install step,
and every build uses exactly the same GoogleTest version.

**Alternative rejected:** Installing `libgtest-dev` with apt. The version then depends
on the machine's Ubuntu release, and each environment needs an extra setup step.

**Downside:** The first configure needs internet and takes longer.

**In my words:**

---

## D2. AddressSanitizer on for the whole build by default

**Decision:** Option `ICEFALL_ENABLE_ASAN` (default ON) adds `-fsanitize=address` to every
target, GoogleTest included.

**Why:** Tests catch memory bugs (out-of-bounds, use-after-free) on every run without
anyone remembering a flag. Instrumenting everything avoids false alarms from mixing
instrumented and uninstrumented code.

**Alternative rejected:** Sanitizer only on the test executable. The library code it
tests would then not be checked.

**Downside:** Slower, bigger binaries, and the simulator also runs under ASan.
Turn it off with `-DICEFALL_ENABLE_ASAN=OFF`.

**In my words:**

---

## D3. Warnings as errors only on our own targets

**Decision:** `-Wall -Wextra -Werror` is set per target, not globally.

**Why:** Our code must be warning-free, but a new compiler warning inside GoogleTest
should not break our build.

**Alternative rejected:** Global `add_compile_options(-Werror)`. It would also apply to
third-party code we do not control.

**Downside:** Each new target must remember to add the warning flags.

**In my words:**

---

## D4. `main` drives time; the mission is updated once per tick

**Decision:** Only `SimpleDrone` has `step(dt_s)`. Each tick, `main` calls
`drone.step(dt_s)` and then `mission.update()`.

**Why:** A real drone (ArduPilot through MAVSDK, step 5) moves on its own clock;
the mission only gives commands and checks progress. Keeping `step()` out of `IVehicle`
means a real drone can replace `SimpleDrone` with no change to the mission.

**Alternative rejected:** Adding `step(dt_s)` to `IVehicle` so the mission runs the
whole loop itself. Simpler now, but it puts simulation time into the interface a real
drone would also have to implement.

**Downside:** Whoever runs the mission (main, tests) must write the tick loop.

**In my words:**

---

## D5. `VehicleState` holds only the position for now

**Decision:** `VehicleState { LocalPosition position; }`. No battery or link fields yet.

**Why:** Battery and link logic are out of scope until step 3. Keeping the struct means
`state()` already has the shape the spec describes, so adding fields later does not
change any callers.

**Alternative rejected:** Adding `battery_pct` and `link_ok` now with fixed values.
Fields nothing reads are hard to justify and can be mistaken for working features.

**Downside:** Step 3 must add fields and the logic that uses them.

**In my words:**

---

## D6. `BeaconReading` has no bearing yet

**Decision:** `BeaconReading { double strength; }`, without the spec's `bearing_deg`.

**Why:** A sweep that remembers the strongest signal needs only strength. A bearing
needs an antenna-direction model, which this simulation does not have.

**Alternative rejected:** Including `bearing_deg` and always setting it to 0. A fake
value could later be read as real data.

**Downside:** Fine search (step 3) will need bearing, so this struct will change.

**In my words:**

---

## D7. `SimulatedBeacon` reads the drone's position through `const IVehicle&`

**Decision:** The simulated receiver holds a const reference to the vehicle and the
beacon's true position, and computes distance on each `read()`.

**Why:** A real receiver is on the drone, so its reading depends on where the drone is.
A const reference shows it only reads the vehicle and never commands it.

**Alternative rejected:** Passing the position into `read(position)`. That changes the
interface just for the simulation; a real receiver does not need to be told where it is.

**Downside:** The vehicle must outlive the beacon, or the reference dangles.
`main` creates the drone first to guarantee this.

**In my words:**

---

## D8. The mission saves the vehicle position with each reading

**Decision:** When `read()` returns a reading, the mission pairs it with
`vehicle.state().position`.

**Why:** The result must say *where* the signal was strongest, and only the mission
knows both the reading and the position.

**Alternative rejected:** Putting the position inside `BeaconReading`. A receiver
measures signal; it does not know where it is.

**Downside:** The position and the reading must be taken in the same tick, or they
will not match.

**In my words:**

---

## D9. The accuracy test measures horizontal distance

**Decision:** The strongest-reading test checks horizontal distance to the beacon:
at most half the strip spacing (20 m) plus one time step of travel (5 m/s x 0.1 s = 0.5 m).

**Why:** The beacon is buried at ground level and the drone flies at 5 m, so the 3D
distance can never be smaller than 5 m. The question is where to dig, which is a
horizontal position.

**Alternative rejected:** 3D distance. It would mix flight height into a ground
position error.

**Downside:** Needs a second distance function alongside the 3D one.

**In my words:**

---

## D10. One feature branch per piece

**Decision:** Each piece is built on its own branch from `main`, and Rohan merges it.

**Why:** Small reviewable changes, and CI shows each piece is green before it lands.

**Alternative rejected:** Committing straight to `main`. Quicker, but there is no review
step and no history of each piece as its own change.

**Downside:** A merge is needed before the next piece starts.

**In my words:**

---

## D11. Distance is a free function, and `LocalPosition` is plain data

**Decision:** `distance_m(a, b)` and `horizontalDistance_m(a, b)` are free functions;
`LocalPosition` is a struct with three public fields and no methods.

**Why:** Distance is between two positions; neither one "owns" it, so `distance_m(a, b)`
reads as symmetric. A plain struct can be built with `{east, north, up}` and has no
hidden behaviour to explain.

**Alternative rejected:** A member function `a.distanceTo(b)`, as in Java or C#. It works,
but suggests `a` is special, and it would grow the struct into a class with no need.

**Downside:** The functions are not listed "inside" the type, so a reader must find
them in the header.

**In my words:**

---

## D12. One static library shared by the tests and the simulator

**Decision:** Engine code compiles into `icefall_core`; `icefall_tests` (and later
`icefall_sim`) link to it.

**Why:** The tests check exactly the code the simulator runs, and each source file is
compiled once.

**Alternative rejected:** Listing the `src/` files in each executable. Each file would
be compiled twice, and the two lists could drift apart.

**Downside:** One more CMake target to understand.

**In my words:**

---

## D13. All engine code lives in `namespace icefall`

**Decision:** Every type and function in the engine is declared inside
`namespace icefall { ... }`, and so are the tests.

**Why:** Step 5 adds MAVSDK, and the step 1–2 names (`distance_m`, `IVehicle`,
`Config`) are generic. A namespace keeps our names separate from any library's, the way
a Java package or C# namespace does. Adding it now changes three files; adding it later
would change all of them.

**Alternative rejected:** No namespace, with a prefix on each name (`IcefallConfig`).
Longer names everywhere, and it only works if every library is just as careful.

**Downside:** Code outside the namespace (`main.cpp`) must write `icefall::Config` or
add a `using` line.

**In my words:**

---

## D14. Settings live in a plain `Config` struct that is passed in, not in globals

**Decision:** `Config` is a struct whose fields carry the agreed defaults. Code that
needs a setting is given a `Config` (or the one value it needs).

**Why:** A test can make its own `Config`, change one field and run, with no shared
state between tests. Every number that shapes a run is in one file.

**Alternative rejected:** Global constants such as `constexpr double kSpeedMps = 5.0;`.
Simple, but a test cannot change them, and the code rules forbid global variables.

**Downside:** The config has to be passed down to whatever needs it.

**In my words:**

---

## D15. The beacon's true position is not in `Config`

**Decision:** `Config` holds only settings the search is allowed to know. Where the
beacon really is gets set separately by `main` and by each test.

**Why:** In real life the drone does not know where the victim is. Keeping that "truth"
out of `Config` means the mission cannot accidentally read the answer.

**Alternative rejected:** A `beacon_position` field in `Config`. Convenient, but any
code holding the config could "cheat".

**Downside:** `main` and tests set up the beacon position themselves.

**In my words:**

---

## D16. On the last step the drone lands exactly on the waypoint, then holds

**Decision:** If the remaining distance is no more than one step's travel, `step()` puts
the drone exactly on the target and clears the target.

**Why:** Without this the drone would step past the waypoint and then wobble back and
forth around it, and "has it arrived?" would need a tolerance. Clearing the target means
an arrived drone stays still until it is given a new command.

**Alternative rejected:** Always moving a full `speed_mps * dt_s` and checking arrival
within a tolerance. More like a real drone, but it overshoots by up to one step, and
tests could only say "roughly there".

**Downside:** The last step is shorter than the others, so the drone seems to slow down
for one tick. A real drone does arrive within a tolerance; step 5 must allow for that.

**In my words:**

---

## D17. The drone's target is a `std::optional<LocalPosition>`

**Decision:** `target_` is empty while holding and holds a position while flying.

**Why:** One member says both "is there a target?" and "where is it?", so the two can
never disagree.

**Alternative rejected:** A `bool has_target_` plus a `LocalPosition target_`. Two fields
that must be kept in step by hand, and the position is meaningless while the bool is false.

**Downside:** Reading the target needs `*target_`, which is undefined if it is empty, so
every read must check first (as `step()` does).

**In my words:**

---

## D18. What the drone does at the end of the sweep depends on the outcome

**Decision:** When the last waypoint is reached:
- **Signal found** (at least one reading): fly to the position of the strongest reading,
  at search height, and hover there. Never land.
- **Nothing found:** return home.

**Why:** A hovering drone marks the spot for rescuers and can still move or take a new
task. Landing on debris risks the drone (unstable blocks, snow in the motors), and the
rotor wash blows snow around the very spot where rescuers will probe and dig.
With nothing found and only one strip set in step 2, there is nothing left to search,
so going home is the safe end.

**Alternative rejected:** Always holding wherever the sweep ends. Simplest, but after a
find the drone would hover at the end of the last strip, which marks nothing; after no
find it would hang over the debris for no reason.

**Downside:** "Found" means any reading at all, with no threshold, and the drone hovers
over the strongest *sample*, not a refined estimate. Step 3 adds a threshold and fine
search. Hovering over the victim also puts the drone exactly where a rescue helicopter
will want to be: step 3 must add a "clear the airspace" override that beats it.

**In my words:**

---

## Open items for later steps

Not decisions yet: each needs its own entry when its step starts.

- **Step 3: give way to manned aircraft.** Helicopters and fixed-wing aircraft always
  have priority. An override, above all others, must clear the airspace on operator
  command, including when hovering over a find.
- **Step 3: stop the sweep at a clear detection** instead of finishing every strip.
- **Step 7: keep drones apart:** separate areas, separate transit heights, a
  minimum-distance check, staggered launch and return.
- **Step 7: no find means continue** with the next unsearched strip, if any.
