# Live telemetry, replay and simulator calibration

Install [drive-telemetry](../../extensions/drive-telemetry/README.md) for the robot-side recorder. These companion files stay on your computer. Keep `telemetry.py` and `replay.html` together. Use plain Python 3.9+ with no extra packages. Run commands from the Depot repository root. No account or cloud service is involved.

## Start capture on V5

Define one static recorder for the run and share it with the code producing frames. If using the [combined example](../../examples/README.md), reuse its recorder and omit the duplicate definition below. Call `startLog()` once in `initialize()`. Only the robot code you explicitly instrument will appear.

```cpp
#include "main.h"
#include "pluslib/addons/drive-telemetry/api.hpp"
static lemlib::addons::drive_telemetry::Recorder recorder;
void startLog() {
    recorder.enable();
    static pros::Task writer([] {
        bool header = true;
        while (true) {
            recorder.write(stdout,32,header);
            header=false;
            std::fflush(stdout);
            pros::delay(100);
        }
    }, TASK_PRIORITY_DEFAULT-1);
}
```

Push a frame with `recorder.record(frame)` at each control update. Use a new nonrepeating motion ID for each run. Include the final pose and zero commands on stop. Estimate travel from independent body or wheel measurements. A wall correction should not create a velocity spike. At 100 Hz the buffer holds 2.56 seconds of data. Watch `recorder.dropped()` for overruns. Disable capture with `recorder.enable(false)` and allow the writer to drain before stopping logging. For SD logging, check the stream opened successfully and let the writer finish before closing it.

## Live and offline playback

Use a fresh log file for each boot. In a robot terminal connected to the V5, capture timestamped CSV output with `pros terminal --no-banner --output run.csv`. In another terminal run the bridge, passing the same file path.

```sh
python3 tools/drive-telemetry/telemetry.py /path/to/run.csv
```

Open [the loopback viewer](http://127.0.0.1:8765/) and click **Live**. It displays complete lines already flushed to disk and polls the last 1 MB about every 300 ms. Leave a dedicated log stream free of other messages. Stop the bridge with Ctrl+C. For a saved file, open `replay.html` directly, choose **Open CSV**, select a motion and scrub or press **Play**. The viewer shows the estimated route, timed reference when provided, tracking error, left/right commands, EKF standard deviations, active slots and retries. These are diagnostic values. Measure field error independently.

## Fit and replay the host model

For a quick check without hardware, run `python3 tests/autonomy/host.py corner.csv` on a computer with a C++23 compiler and sanitizers. This generates a simulated log and checks a known 30 ms first-order response.

Collect several starts, stops, steady speeds and turns on the robot. Use the measured track width in inches. Substitute the paths in these commands and choose fresh output names.

```sh
python3 tools/drive-telemetry/telemetry.py run.csv --width 12 --fit robot.profile
python3 tests/autonomy/host.py fitted-corner.csv --profile robot.profile
```

Inspect the new simulated corner in the viewer. The profile contains response lag in seconds, left and right speed multipliers relative to 52 in/s at full command, and track width. The fit uses at least 30 consecutive usable intervals of 5–60 ms and requires both wheels driven. It estimates one delay between 0 and 250 ms by least squares with separate side gains. Inspect the speed RMS error. Check wheel signs, timestamps and geometry if the delay hits a search boundary or fit error is high. Gaps, wheel slip, deadband, heating, surface and battery changes can bias this approximation. Profiles affect only this host simulation. They do not automatically change any robot gains.
