# RAMSETE Trajectory Tracking

**`ramsete` · 0.1.0 · native-additive**

Follow a timed path with nonlinear RAMSETE feedback. Each call converts the current error into left and right wheel speed targets. Bring any timed reference, from your own table or a separately selected planner. The tracker has no assumptions about your motor ports or command conversion.

## Install and try it

Once published, select only **RAMSETE Trajectory Tracking** in Marketplace or run `pluslib install ramsete --dry-run` and then `pluslib install ramsete`. Use a backed-up LemLib 0.5.6 project on PROS 4.2.1 or 4.2.2 with Arm GNU 14.3.1. Clean and rebuild after a selection change. This feature has no add-on dependencies. Including the header starts no task and accesses no device.

The generated `pluslib/api.hpp` also exposes these names through `pluslib::addons::ramsete`. The direct include below works on its own.

```cpp
#include "pluslib/addons/ramsete/api.hpp"
namespace feature = lemlib::addons::ramsete;
feature::Output sampleTracking() {
    feature::Tracker tracker;
    if (!tracker.start({.trackWidth=12}, 1000, 4000)) return {tracker.state()};
    // 10 ms later the reference is 0.2 inches forward, moving at 20 in/s.
    auto out = tracker.update(1010, {0,0,0}, {0,0.2f,0,20,0});
    tracker.cancel();
    return out; // Inspect this calculation only. Cancellation stops subsequent updates.
}
```

## Behavior and limits

- Keep one tracker per motion, owned by one task. `start` resets state and dwell. Give a measured track width in inches and an absolute unsigned millisecond clock. Timeout must be 1–2147483647 ms and exceed settleMs. All six floating configuration values must be positive and finite.
- Call `update` at a consistent rate, e.g. 10 ms, sampling the reference at that elapsed time. Supply actual and reference X, Y in inches and heading in clockwise degrees from +Y. Reference velocity is signed in/s and omega is clockwise rad/s. The controller wraps heading error and projects position error into forward and right components. b uses inverse square metres internally. zeta is dimensionless damping.
- Output is requested wheel speed in in/s. Positive rotation drives the left side faster. Both targets scale together to wheelSpeed. Convert speeds to commands using a measured wheel controller. Do not feed these speeds directly to a voltage or power API.
- At the final reference pass `true` each cycle. RAMSETE loses steering authority at rest, so the finish stage corrects forward and heading errors with bounded commands. It requires the configured XY radius and heading tolerance throughout settleMs. A large pure lateral error at rest can time out. Dwell resets when out of band.
- Every non-running state returns zero wheel speeds. Invalid samples fail closed. Cancel on disable, mode change or override and explicitly stop both motors. The timeout is checked on calls. This object does not run if the caller stops ticking. Model error, delayed odometry, tire slip, battery limits or a poor start pose can prevent tracking.

## Public API

```cpp
namespace lemlib::addons::ramsete {

struct Pose {
        float x, y, heading;
};

struct Reference {
        float x, y, heading, velocity, omega;
};

struct Config {
        float trackWidth, wheelSpeed = 48, b = 2, zeta = 0.7f, positionTolerance = 1, headingTolerance = 3;
        std::uint32_t settleMs = 100;
};
enum class State { Idle, Running, Reached, TimedOut, Canceled, Invalid };

struct Output {
        State state;
        float left = 0, right = 0;
};

class Tracker {
    public:
        bool start(Config config, std::uint32_t now, std::uint32_t timeout);
        Output update(std::uint32_t now, Pose actual, Reference reference, bool atEnd = false);
        void cancel();

        State state() const;
};

} // namespace lemlib::addons::ramsete
```

## Remove and test

Stop calling the feature, remove its includes and run `pluslib remove ramsete` or use the app's removal preview. Clean and rebuild. The installer owns the matching native archive and headers. Keep project code outside those managed paths.

Tests cover reverse, wraparound, lateral misses, caps, timeout, cancellation and invalid inputs. With the [combined example](../../examples/README.md) the simulated corner settled in 4.37 s with 0.636 inch XY error at 30 ms motor lag. Run `python3 tests/autonomy/host.py` from the Depot checkout. See [test instructions](../../tests/autonomy/README.md) for isolated installs, mixed profiles and ARM consumer links on both kernels. These tests do not establish performance on a physical robot.

Bird’s Aren’t Real (RECF 3796B) · SilentZ870, with Codex assistance. Adapted from [PlusLib autonomy work](https://github.com/SilentZ870/PlusLib/commit/2241e65df2cec10e51accb815095c60e16fb7054). See [MIT license](../../LICENSE), [upstream credits](../../NOTICE.md) and [fmt license](../../LICENSE.fmt).
