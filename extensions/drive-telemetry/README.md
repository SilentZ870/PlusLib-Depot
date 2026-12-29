# Drive Telemetry and Replay

**`drive-telemetry` · 0.1.0 · native-additive**

Capture a control loop without printing from the motor task. An explicitly enabled, bounded recorder passes samples to one consumer. The [desktop tools](../../tools/drive-telemetry/README.md) display live or saved CSVs and fit a first-order simulator model.

## Install and try it

Once published, select only **Drive Telemetry and Replay** in Marketplace or run `pluslib install drive-telemetry --dry-run` and then `pluslib install drive-telemetry`. Use a backed-up LemLib 0.5.6 project on PROS 4.2.1 or 4.2.2 with Arm GNU 14.3.1. Clean and rebuild after a selection change. This feature has no add-on dependencies. Including the header starts no task and accesses no device.

The generated `pluslib/api.hpp` also exposes these names through `pluslib::addons::drive_telemetry`. The direct include below works on its own.

```cpp
#include "pluslib/addons/drive-telemetry/api.hpp"
namespace feature = lemlib::addons::drive_telemetry;
static feature::Recorder logBuffer;
void exampleLog() {
    logBuffer.enable();
    logBuffer.record({.ms=100, .motion=1, .y=5, .left=40, .right=40});
    logBuffer.record({.ms=110, .motion=1, .y=5.1f, .result=feature::MotionResult::Finished});
    logBuffer.enable(false);
    logBuffer.write(stdout,64,true);
    feature::Frame remaining;
    while (logBuffer.read(remaining)) { /* optional alternative consumer */ }
    const auto missed = logBuffer.dropped();
    (void)missed;
}
```

## Behavior and limits

- Allocate one recorder statically or on the heap. It holds 256 frames, about 18 KiB, which can exceed a V5 task stack. Use one recording task and one consumer. Call enable once before a run. Disabling stops capture and preserves queued samples and the dropped count. Use an independent recorder for a new session if a reset is needed.
- Record once per control cycle and once after stopping. Supply unsigned millisecond time, a unique motion ID, estimated pose in inches and clockwise degrees from +Y, cumulative signed forward inches, unwrapped clockwise degrees and left/right PROS commands (±127). Derive travel from actual wheel motion before field corrections. Optional refX, refY and refHeading use the same pose units. Leave them NaN if absent.
- sigmaX, sigmaY and sigmaHeading are optional standard deviations (in, in, deg). Negative means unavailable. activeSensors uses four slot bits. result is the numeric MotionResult in declaration order, starting at zero. retries counts actual retry attempts. Reject nonfinite required values, invalid commands, masks or result codes. record returns false when disabled, invalid or full. Full queues drop new samples and increase dropped().
- read pops one frame or returns false when empty. write drains at most limit frames, optionally prints the CSV header and returns the number of successfully printed rows. Null streams yield zero. A failed write can consume a frame. Monitor stream errors and throughput. Flush outside the control loop. Do not run two drain tasks. The code reads no sensors and never opens files itself.
- The viewer reports estimated pose and tracking error. Ground truth requires external measurements. The desktop tools stay outside robot packages. A user can log stock or custom movements by supplying their own readings. Existing motion calls do not expose private motor command history to this add-on.

## Public API

```cpp
namespace lemlib::addons::drive_telemetry {
enum class MotionResult {
    Idle,
    Running,
    Finished,
    Reached,
    TimedOut,
    Stalled,
    Canceled,
    ModeChanged,
    Invalid,
    MissedPose
};

struct Frame {
        std::uint32_t ms = 0, motion = 0;
        float x = 0, y = 0, heading = 0, forward = 0, turn = 0, left = 0, right = 0;
        float refX = NAN, refY = NAN, refHeading = NAN;
        float sigmaX = -1, sigmaY = -1, sigmaHeading = -1;
        MotionResult result = MotionResult::Running;
        unsigned retries = 0;
        std::uint8_t activeSensors = 0;
};

// One producer, one consumer. The producer never waits for file IO.
class Recorder {
    public:
        void enable(bool on = true);
        bool record(const Frame& sample);
        bool read(Frame& frame);

        std::uint32_t dropped() const;

        unsigned write(std::FILE* stream, unsigned limit = 64, bool header = false);
};

} // namespace lemlib::addons::drive_telemetry
```

## Remove and test

Stop calling the feature, remove its includes and run `pluslib remove drive-telemetry` or use the app's removal preview. Clean and rebuild. The installer owns the matching native archive and headers. Keep project code outside those managed paths.

Host tests exercise disabled and invalid frames, queue saturation, FIFO order with 20,000 concurrent transfers, CSV export and fitting. A synthetic 30 ms response lag was recovered at 30 ms with 0.013 in/s RMS speed error. Run `python3 tests/autonomy/host.py` from the Depot checkout. See [test instructions](../../tests/autonomy/README.md) for isolated installs, mixed profiles and ARM consumer links on both kernels. These tests do not establish performance on a physical robot.

Bird’s Aren’t Real (RECF 3796B) · SilentZ870, with Codex assistance. Adapted from [PlusLib autonomy work](https://github.com/SilentZ870/PlusLib/commit/2241e65df2cec10e51accb815095c60e16fb7054). See [MIT license](../../LICENSE), [upstream credits](../../NOTICE.md) and [fmt license](../../LICENSE.fmt).
