# Stall Detection and Recovery

**`stall-recovery` · 0.1.0 · native-additive**

Put a guard between a drive controller and the motor outputs. It watches encoder travel and turn while effort stays high. A blocked move can stop immediately or pause and retry once. It never adds a reversing command.

## Install and try it

Once published, select only **Stall Detection and Recovery** in Marketplace or run `pluslib install stall-recovery --dry-run` and then `pluslib install stall-recovery`. Use a backed-up LemLib 0.5.6 project on PROS 4.2.1 or 4.2.2 with Arm GNU 14.3.1. Clean and rebuild after a selection change. This feature has no add-on dependencies. Including the header starts no task and accesses no device.

The generated `pluslib/api.hpp` also exposes these names through `pluslib::addons::stall_recovery`. The direct include below works on its own.

```cpp
#include "pluslib/addons/stall-recovery/api.hpp"
namespace feature = lemlib::addons::stall_recovery;
feature::Decision exampleGuard() {
    feature::Guard g;
    if (!g.start(1000, 3000, {.windowMs=250, .retryPauseMs=150})) return {};
    g.update(1000, 0, 0, 70, 70);
    auto paused = g.update(1250, 0, 0, 70, 70);
    g.cancel();
    return paused; // Pause, zero commands
}
```

## Behavior and limits

- Start once per movement with an absolute millisecond timestamp, original timeout in ms (1–2147483647) and policy. One task must own each guard. Continue calling even during pauses. The default policy stops on the first stall. A nonzero retryPauseMs enables one retry. Restarting the guard clears the retry counter.
- Pass cumulative signed travel in inches, unwrapped turn in degrees and requested left/right commands within ±127. Use raw encoders and inertial motion. Absolute pose corrections can otherwise look like movement. Use the returned left and right outputs on every step. No other controller may write to those motors concurrently.
- A stall requires either side to remain at or above minCommand for at least windowMs with both displacement and rotation below their thresholds. Window range is 50–60000 ms, pause 0–5000 ms, command (0,127], travel (0,100) and turn (0,360]. Invalid setup or inputs return Invalid with zero power.
- Drive passes the original commands. Pause holds zero. Retry returns zero for one cycle so a timed controller can resample at trajectoryMs, which excludes the stalled and paused interval. Resume on the next Drive. TimedOut uses the original wall clock and Stalled ends a second blockage. Cancellation is latched until a fresh start. Stop outputs on disable or any terminal state. Cancel does not write motors.
- Wheel spin can hide a blockage. Deliberate pushing or slow acceleration can cause false detections. Set a safe timeout and conservative retry policy, especially near mechanisms. A paused controller may require integral reset. The guard cannot intercept a stock movement already running privately in LemLib.

## Public API

```cpp
namespace lemlib::addons::stall_recovery {

struct Policy {
        std::uint32_t windowMs = 250;
        float minCommand = 38, minTravel = 0.35f, minTurnDeg = 3;
        std::uint32_t retryPauseMs = 0;
};
enum class Action { Idle, Drive, Pause, Retry, Stalled, TimedOut, Canceled, Invalid };

struct Decision {
        Action action;
        float left = 0, right = 0;
        std::uint32_t trajectoryMs = 0;
        unsigned retries = 0;
};

class Guard {
    public:
        bool start(std::uint32_t now, std::uint32_t timeout, Policy policy = {});
        Decision update(std::uint32_t now, float travel, float turnDeg, float left, float right);
        void cancel();
};

} // namespace lemlib::addons::stall_recovery
```

## Remove and test

Stop calling the feature, remove its includes and run `pluslib remove stall-recovery` or use the app's removal preview. Clean and rebuild. The installer owns the matching native archive and headers. Keep project code outside those managed paths.

Host checks cover stop-only, persistent and cleared interference, actual turns, disable, cancellation, expiry during pause and invalid samples. The [integrated test](../../examples/README.md) reached the corner after a 610 ms simulated blockage. Run `python3 tests/autonomy/host.py` from the Depot checkout. See [test instructions](../../tests/autonomy/README.md) for isolated installs, mixed profiles and ARM consumer links on both kernels. These tests do not establish performance on a physical robot.

Bird’s Aren’t Real (RECF 3796B) · SilentZ870, with Codex assistance. Adapted from [PlusLib autonomy work](https://github.com/SilentZ870/PlusLib/commit/2241e65df2cec10e51accb815095c60e16fb7054). See [MIT license](../../LICENSE), [upstream credits](../../NOTICE.md) and [fmt license](../../LICENSE.fmt).
