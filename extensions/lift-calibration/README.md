# Lift Calibration

**Feature ID:** `lift-calibration` · **Initial version:** `0.1.0` · **Contributor:** [SilentZ870](https://github.com/SilentZ870)

Maps two measured sensor distance endpoints to a calibrated lift height.

## Install and use

In the Marketplace app select the backed-up robot project and install `lift-calibration`, or use `pluslib install lift-calibration` with the Marketplace CLI. The feature is optional. Include `"pluslib_extensions/api.hpp"`.

Include `"pluslib_extensions/api.hpp"` or `"pluslib_extensions/lift_calibration.hpp"`; initialize with two measured calibration points.

## API and implementation

[Full Lift Calibration guide and API reference](https://official-3796b.github.io/PlusLib-Marketplace/lift-calibration.html) includes prototypes, parameter units/defaults, annotated examples, algorithm details and troubleshooting.

## Compatibility and limits

Supports stock LemLib 0.5.6 with PROS V5 kernels 4.2.1 and 4.2.2. The model is linear within the calibrated interval and does not command a motor. Use verified units and mechanical limits.

Use the normal project build workflow after installation. Tests must state whether they involve compilation, simulation, or physical hardware.

## Contribute

Follow the [SDK release and documentation guide](../../FEATURE_RELEASES.md) and [AI contributor guide](../../AI_CONTRIBUTOR.md). Keep this page current when publishing a new version, preserve API compatibility where possible, and open a reviewable PR.
