# Wall localization

**Feature ID:** `wall-localization` · **Initial version:** `1.0.0` · **Contributor:** [SilentZ870](https://github.com/SilentZ870)

Enables optional distance-sensor wall resets or EKF estimation with configured sensor offsets and field bounds.

## Install and use

In the Marketplace app select the backed-up robot project and install `wall-localization`, or use `pluslib install wall-localization` with the Marketplace CLI. The feature is optional. Include `"pluslib/api.hpp"`.

Configure your sensor geometry with `pluslib::setConfig(config)`; enable or disable with `pluslib::WallLocalization(true)` or `false`.

## API and implementation

[Full Wall localization guide and API reference](https://official-3796b.github.io/PlusLib-Marketplace/wall-localization.html) includes prototypes, parameter units/defaults, annotated examples, algorithm details and troubleshooting.

## Compatibility and limits

Supports stock LemLib 0.5.6 with PROS V5 kernels 4.2.1 and 4.2.2. Use measured geometry and valid wall readings; wall localization cannot replace physical validation or detect every obstruction.

Use the normal project build workflow after installation. Tests must state whether they involve compilation, simulation, or physical hardware.

## Contribute

Follow the [SDK release and documentation guide](../../FEATURE_RELEASES.md) and [AI contributor guide](../../contributor.md). Keep this page current when publishing a new version, preserve API compatibility where possible, and open a reviewable PR.

## Version 1.1.0 · select beams and inspect EKF uncertainty

Choose this update separately after publication. Use the Marketplace update preview or `pluslib update wall-localization --dry-run` followed by `pluslib update wall-localization`. The 1.0.0 calls and installation paths still work. Rebuild with the matching archive because WallStats has grown. As before, a successful configuration starts disabled and selects every configured port. No Monte Carlo code is included in this package.

```cpp
#include "pluslib/api.hpp"
bool startWallCorrection() {
    pluslib::WallConfig cfg;
    cfg.sensors[0] = {1,0,6,0}; // example front mount, inches from odometry center
    cfg.sensors[1] = {2,6,0,90};
    if (!pluslib::setConfig(cfg)) return false;
    if (!pluslib::setWallSensorMask(0b0011)) return false;
    return pluslib::WallLocalization(true);
}
void checkEstimate() {
    auto s = pluslib::getWallStats();
    if (s.sigmaX >= 0 && s.sigmaY >= 0) {
        // Compare to a field-tested uncertainty threshold for this scoring action.
    }
}
```

- `bool setWallSensorMask(std::uint8_t mask)` selects configured slots using bits 0–3. It returns false before configuration or for masks above 15, leaving the previous selection unchanged. It works while paused. Use 1 for slot zero, 15 for all installed beams and zero to suppress all reads while keeping EKF prediction. The mask does not clear the covariance or counters. A fresh configuration resets the mask. Use `WallLocalization(false)` to disable localization entirely.
- `WallStats getWallStats()` returns a synchronized snapshot. Its new `std::uint8_t activeMask` reports selected installed slots even when paused. Check `enabled` before treating them as active. New float fields `sigmaX`, `sigmaY` and `sigmaHeading` are marginal standard deviations in inches, inches and degrees respectively. They read −1 in Reset mode or when disabled. These are model estimates. Wrong wall geometry and obstacles can produce a confident wrong answer.
- The sensor geometry, field coordinates, range limits and EKF tuning described in the original guide still apply. Replace example ports and mount measurements with your own. Keep beams that might see mechanisms or game objects masked.
- Remove calls before using `pluslib remove wall-localization`. Rebuild with your remaining selection. [Host tests](../../tests/autonomy/README.md) exercise zero reads under mask zero, preserved covariance, invalid masks, resets and availability. A simulated 50-inch approach reduced a 3-inch encoder error to 0.294 inch. No hardware was tested.

Version 1.1.0 by SilentZ870 with Codex assistance for Bird’s Aren’t Real (3796B). See [credits](../../NOTICE.md) and [license](../../LICENSE).
