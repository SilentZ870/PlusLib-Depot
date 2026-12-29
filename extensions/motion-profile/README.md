# Motion Profiling and Feedforward

**`motion-profile` · 0.1.0 · native-additive**

Plan a smooth differential-drive route that brakes before bends. The planner connects knots with cubic Hermite curves, estimates curvature and limits speed for each wheel and the turn. Forward and backward passes bound center acceleration and braking. The separate feedforward function also works with wheel targets from any controller.

## Install and try it

Once published, select only **Motion Profiling and Feedforward** in Marketplace or run `pluslib install motion-profile --dry-run` and then `pluslib install motion-profile`. Use a backed-up LemLib 0.5.6 project on PROS 4.2.1 or 4.2.2 with Arm GNU 14.3.1. Clean and rebuild after a selection change. This feature has no add-on dependencies. Including the header starts no task and accesses no device.

The generated `pluslib/api.hpp` also exposes these names through `pluslib::addons::motion_profile`. The direct include below works on its own.

```cpp
#include "pluslib/addons/motion-profile/api.hpp"
namespace feature = lemlib::addons::motion_profile;
feature::Drive firstCommand() {
    auto path = feature::Trajectory::plan({{0,0,0}, {0,24,0}, {12,36,90}}, 12);
    if (path.duration() <= 0 || path.samples().empty()) return {};
    const auto a = path.sample(0.10f), b = path.sample(0.11f);
    const float radius = path.width() / 2;
    float v = a.velocity, u = a.omega * radius;
    float accel = (b.velocity - v) * 100;
    float turn = (b.omega - a.omega) * radius * 100;
    // Replace the two measured zeros with observed left and right speeds in in/s.
    return feature::commands(v+u, v-u, accel+turn, accel-turn, 0, 0);
}
```

## Behavior and limits

- Include the starting pose. X increases right, Y forward and headings are clockwise degrees from +Y. Use measured track width in inches. Reverse applies to the entire route, with headings pointing along the robot's nose. Split pivots and direction changes into separate motions.
- Times are seconds, linear distances inches, linear speeds in/s, acceleration and braking in/s² and omega clockwise radians/s. Start and end speeds are zero. Limits are sampled along the path. A sudden curvature change can still demand a large wheel acceleration. `wheelLimit()` reports the configured wheel speed.
- Pass 2–256 finite knots. A rejected path has no samples and zero duration. Rejection includes nonpositive limits, segments under 0.01 inch, detected cusps and exceeding the 4096-sample budget. Plan before starting a timed routine. Each sample uses six floats plus container overhead. Keep profiles immutable during concurrent reads. `sample` clamps finite times to the endpoints and returns zeros for an empty route or nonfinite time.
- `commands` adds kS times the sign of desired speed (zero inside 0.01 in/s), kV times speed, kA times acceleration, and kP times speed error. Inputs are in/s and in/s², with gains producing PROS command units. Apply the two outputs only when valid. Both are scaled together under the cap. Invalid inputs, nonpositive kV, negative gains, kS ≥127 or cap outside (0,127] return an invalid zero pair.
- The default kV assumes a simulated 52 in/s drivetrain. Measure steady speeds, friction and acceleration for your gearing, load, surface and battery. Reduce limits if wheels slip or the controller saturates. The path generator does not check obstacles.

## Public API

```cpp
namespace lemlib::addons::motion_profile {
struct Knot {
        float x, y, theta;
};

// All distances in inches, time in seconds. Path headings are clockwise degrees from +Y.
struct ProfileLimits {
        float speed = 32, acceleration = 42, braking = 48, lateralAcceleration = 34;
        float wheelSpeed = 48;
        bool reverse = false;
};

struct TrajectorySample {
        float time, x, y, heading, velocity, omega; // signed in/s, clockwise rad/s
};

class Trajectory {
    public:
        // Includes the starting pose. Invalid, degenerate or oversized routes return an empty profile.
        static Trajectory plan(const std::vector<Knot>& knots, float trackWidth, ProfileLimits limits = {});
        TrajectorySample sample(float seconds) const;

        float duration() const;

        const std::vector<TrajectorySample>& samples() const;

        float width() const;

        float wheelLimit() const;
};

// Output in PROS command units (127 full scale), wheel speed in in/s and acceleration in in/s².
struct WheelGains {
        float kS = 0, kV = 127.f / 52.f, kA = 0, kP = 0.15f;
};

struct Drive {
        float left = 0, right = 0;
        bool valid = false;
};

// Convert desired wheel speeds and accelerations to PROS commands, preserving their ratio.
Drive commands(float leftSpeed, float rightSpeed, float leftAccel, float rightAccel, float measuredLeft,
               float measuredRight, WheelGains left = {}, WheelGains right = {}, float cap = 100);

} // namespace lemlib::addons::motion_profile
```

## Remove and test

Stop calling the feature, remove its includes and run `pluslib remove motion-profile` or use the app's removal preview. Clean and rebuild. The installer owns the matching native archive and headers. Keep project code outside those managed paths.

Host checks verify early braking, sample bounds, reverse motion, invalid paths, gain terms and proportional saturation. The [combined example](../../examples/README.md) uses a 12-inch simulated track width. Run `python3 tests/autonomy/host.py` from the Depot checkout. See [test instructions](../../tests/autonomy/README.md) for isolated installs, mixed profiles and ARM consumer links on both kernels. These tests do not establish performance on a physical robot.

Bird’s Aren’t Real (RECF 3796B) · SilentZ870, with Codex assistance. Adapted from [PlusLib autonomy work](https://github.com/SilentZ870/PlusLib/commit/2241e65df2cec10e51accb815095c60e16fb7054). See [MIT license](../../LICENSE), [upstream credits](../../NOTICE.md) and [fmt license](../../LICENSE.fmt).
