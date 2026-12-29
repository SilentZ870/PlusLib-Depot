# Combining the autonomous add-ons

Use the minimum set your robot needs. Each add-on works on its own. No add-on automatically wraps an existing LemLib move, reads your device ports or starts a task. Only the example below combines them.

| To do this | Select |
| --- | --- |
| Build a timed curve or compute wheel commands | [motion-profile](../extensions/motion-profile/README.md) |
| Track any timed pose reference | [ramsete](../extensions/ramsete/README.md) |
| Gate a pair of commands on motion progress | [stall-recovery](../extensions/stall-recovery/README.md) |
| Request a stationary position estimate | [mcl](../extensions/mcl/README.md) |
| Log movement and visualize it | [drive-telemetry](../extensions/drive-telemetry/README.md) |
| Select active beams or read EKF standard deviations | [wall-localization 1.1.0](../extensions/wall-localization/README.md) |

## Run the example without a robot

From the Depot root, use Python 3.9+ and a C++23 compiler with sanitizers. Run `python3 tests/autonomy/host.py corner.csv`. Open [the viewer](../tools/drive-telemetry/replay.html) locally and select the CSV. See [capture and replay](../tools/drive-telemetry/README.md) for live use.

The synthetic drivetrain uses a 12-inch track, 52 in/s full speed, no slip and 30 ms first-order lag. The path starts at (0,0,0), passes through (0,34,0) and (12,46,90), and finishes at (48,46,90). X is right, Y forward, angles clockwise degrees from +Y. With a 120 command ceiling and 6.5-second deadline, the normal run took 4.37 s with 0.636 inch position error. A 610 ms initial block triggered one pause and ended at 4.67 s with 0.686 inch error. The tests also check permanent blockage, cancellation and disable. No physical robot performance is implied.

## Use the optional example on V5

After owner publication, use **Check for Updates** in Marketplace and install the selected add-ons in a backed-up stock LemLib 0.5.6 project (PROS 4.2.1 or 4.2.2). Inspect each change and clean-rebuild. Keep your existing chassis, odometry and driver controls. The two headers in this folder are example code outside the packages. For this complete example only, select all six entries above and put both headers together in a new user-owned include directory. Leave existing files alone.

[autonomy.hpp](autonomy.hpp) implements a command step that is also exercised in simulation. [v5.hpp](v5.hpp) adds a V5 loop with a competition-state check, manual cancellation, optional EKF telemetry and a two-beam distance adapter. Use callable objects for the hardware-specific parts. Keep this as the sole drive writer during the motion. Do not run it in parallel with another chassis motion. A disabled robot or a stopped task must have its outputs cleared by the robot's normal competition handling.

```cpp
#include "v5.hpp"
#include <utility>
static team_example::dt::Recorder recorder;

// Supply callbacks in your robot project and use a new motion ID for every run.
template <class Encoders, class Motors, class Cancel>
team_example::Result driveCorner(pluslib::Chassis& chassis, unsigned id,
                                 Encoders encoders, Motors motors, Cancel canceled) {
    using namespace team_example;
    constexpr float width = 12; // replace with the measured track width in inches
    auto route = mp::Trajectory::plan(
        {{0,0,0},{0,34,0},{12,46,90},{48,46,90}}, width, {42,60,45,16});
    Drive driver(route, recorder);
    if (!driver.start(id, pros::millis(), 6500, {.windowMs=180, .retryPauseMs=120}, {}, {}, 120)) {
        motors(0,0);
        return Result::Invalid;
    }
    return run(driver, chassis, width, encoders, motors, canceled);
}
```

- `encoders()` must return `std::pair<float,float>` with signed, cumulative left/right surface travel in inches, both positive forward. Convert according to the gearing and units on your sensors. Treat sensor faults as cancellation. The example estimates forward travel and turn before pose corrections from these wheel distances. Spinning wheels can hide a blockage. Independent tracking wheels or inertial data may improve the measurement.
- `motors(float left,float right)` must apply both PROS commands immediately and respect your robot's disable logic. `canceled()` returns true for operator override or failure. Use a timeout that fits the autonomous period. Handle results explicitly and only attempt scoring on `Result::Reached`. The stall policy allows at most one retry. The retry rewinds the timed reference without extending the deadline. There is no automatic reversal.
- Calibrate, measure and set a real starting pose before calling the function. Tune low speeds first. In the example the command limit and gains assume the simulator drivetrain. Adjust motion limits and feedforward using repeatable field runs. A motion can time out if its reference runs ahead of achievable wheel speeds. Ground truth needs independent measurement.
- Logging is off until you enable the recorder. Use [a separate writer](../tools/drive-telemetry/README.md) with the same recorder instance. EKF data appears only if you separately configure and enable Wall Localization.

## Recover at a known corner

Stop the drive. Check for two clear perpendicular walls and a trusted heading. Pause active wall corrections and preserve the previous selection. Configure measured front and right mounts and actual inner field bounds. This example uses the first two slots and explicitly accepts a fresh estimate. The caller decides whether the location is plausible.

```cpp
bool recover(pluslib::Chassis& chassis, std::uint8_t front, std::uint8_t right) {
    using namespace team_example;
    static mc::Search search;
    mc::Config cfg;
    cfg.sensors[0] = {0,6,0,1};
    cfg.sensors[1] = {6,0,90,1};
    auto p = chassis.getPose();
    const auto mode = pros::competition::get_status();
    if ((mode & COMPETITION_DISABLED) || !search.start({p.x,p.y,p.theta},cfg)) return false;
    const auto start = pros::millis();
    bool applied = false;
    while (pros::millis()-start < 1200 && mode == pros::competition::get_status()) {
        const auto fix = observeCorner(search,chassis,front,right);
        if (!fix.active) break;
        if (fix.ready && search.get(pros::millis()).ready && mode == pros::competition::get_status()) {
            chassis.setPose(fix.x,fix.y,chassis.getPose().theta);
            applied = true;
            break;
        }
        pros::delay(cfg.periodMs);
    }
    search.cancel();
    return applied;
}
```

Restore the desired wall correction state after the attempt. A false return leaves the pose untouched by this example. A plausible but obstructed reading can still give a wrong answer. Use independent field constraints before committing a correction.
