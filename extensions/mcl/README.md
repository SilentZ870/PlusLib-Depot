# Monte Carlo Relocalization

**`mcl` · 0.1.0 · native-additive**

Recover a local position estimate while stationary with a known heading and clear views of two perpendicular walls. A 16×16 particle grid scores predicted wall distances against the selected readings. The search resamples likely positions, perturbs them slightly and waits for a compact, repeatable estimate. It does not run an EKF or change odometry.

## Install and try it

Once published, select only **Monte Carlo Relocalization** in Marketplace or run `pluslib install mcl --dry-run` and then `pluslib install mcl`. Use a backed-up LemLib 0.5.6 project on PROS 4.2.1 or 4.2.2 with Arm GNU 14.3.1. Clean and rebuild after a selection change. This feature has no add-on dependencies. Including the header starts no task and accesses no device.

The generated `pluslib/api.hpp` also exposes these names through `pluslib::addons::mcl`. The direct include below works on its own.

```cpp
#include "pluslib/addons/mcl/api.hpp"
namespace feature = lemlib::addons::mcl;
feature::Fix simulatedCorner() {
    static feature::Search search; // Keep the particle buffers off a small task stack.
    feature::Config config;
    config.sensors[0] = {0, 6, 0, 1};  // front
    config.sensors[1] = {6, 0, 90, 1}; // right
    const feature::Pose prior{9,-8,0};
    if (!search.start(prior, config, 12)) return {};
    for (unsigned ms=0; ms<=650; ms+=50)
        search.update(ms, prior, {66,66,0,0}); // synthetic independent readings
    auto fix = search.get(650);
    search.cancel();
    return fix;
}
```

## Behavior and limits

- On the robot, take a fresh measurement per period while stopped. See [the V5 adapter](../../examples/v5.hpp) for invalid distance and confidence handling. Do not reuse one measurement to simulate multiple readings. Pass actual millisecond timestamps, current X/Y in inches and heading in degrees clockwise from +Y. Suspend competing wall corrections during search. Each instance needs a single owning task.
- Supply measured inner field bounds, optical face offsets (right and forward positive, inches), clockwise yaw from the nose, and positive range sigma in inches. Mask bits 0–3 select array slots. Choose at least two. Change geometry, mask or prior with a fresh start. The square search extends ±radius inches from the initial pose along each axis. Radius must be 2–24, maxAngleDeg strictly between 0 and 45, periodMs 10–250, and cornerMargin nonnegative and smaller than half either field dimension. A bad configuration clears the search.
- Inputs to update are four distances in **inches**, in slot order. Use zero for an invalid or blocked beam. Ranges outside 20–2000 mm equivalent are discarded. A wall must be close enough to normal incidence. Hits near corners are excluded. Meaningful readings from both field axes are necessary. Correlated obstructions or a wrong heading can still produce a confident wrong estimate.
- Movement over 0.25 inch or 1 degree cumulatively ends the search. Calls within a sample period still check motion. A fresh fix needs repeated stable estimates, radial RMS spread ≤1.5 inches and clearance from the search boundary. Inspect ready, x, y, spread and sampleMs. A fix older than one period is unavailable through get. Read get again immediately before applying. Explicitly call `chassis.setPose(fix.x, fix.y, currentHeadingDeg)` only if the reading is fresh, plausible and still stationary. Cancel on disable, timeout or acceptance. Always bound the search in your routine.
- The search is local and heading-conditioned. It cannot infer a lost heading, unseen geometry or an arbitrary position across the field. It needs no installed Wall Localization package. Install that separately for continuous EKF correction.

## Public API

```cpp
namespace lemlib::addons::mcl {

struct Pose {
        float x, y, heading;
};

struct Sensor {
        float right = 0, forward = 0, yawDeg = 0, sigma = 1;
};

struct Config {
        std::array<Sensor, 4> sensors {};
        std::uint8_t mask = 3;
        float minX = -72, maxX = 72, minY = -72, maxY = 72, maxAngleDeg = 30, cornerMargin = 3;
        std::uint32_t periodMs = 50;
};

struct Fix {
        bool active = false, ready = false;
        float x = 0, y = 0, spread = -1;
        std::uint32_t sampleMs = 0;
};

class Search {
    public:
        bool start(Pose center, Config config, float radius = 12);
        Fix update(std::uint32_t now, Pose current, std::array<float, 4> inches);
        Fix get(std::uint32_t now) const;

        void cancel();
};

} // namespace lemlib::addons::mcl
```

## Remove and test

Stop calling the feature, remove its includes and run `pluslib remove mcl` or use the app's removal preview. Clean and rebuild. The installer owns the matching native archive and headers. Keep project code outside those managed paths.

The stationary test starts at (9, −8) with a true position of (0, 0). After 14 synthetic samples it reported (0.030, 0.015) inches with 0.646 inch spread. Tests also cover masked sensors, one-axis data, stale fixes, movement, rotation and cancellation. Run `python3 tests/autonomy/host.py` from the Depot checkout. See [test instructions](../../tests/autonomy/README.md) for isolated installs, mixed profiles and ARM consumer links on both kernels. These tests do not establish performance on a physical robot.

Bird’s Aren’t Real (RECF 3796B) · SilentZ870, with Codex assistance. Adapted from [PlusLib autonomy work](https://github.com/SilentZ870/PlusLib/commit/2241e65df2cec10e51accb815095c60e16fb7054). See [MIT license](../../LICENSE), [upstream credits](../../NOTICE.md) and [fmt license](../../LICENSE.fmt).
