# AutoGrab

**Feature ID:** `auto-grab` · **Initial version:** `0.1.0` · **Contributor:** [SilentZ870](https://github.com/SilentZ870)

Evaluates valid distance-sensor readings, debounces detection and re-arms with hysteresis.

## Install and use

In the Marketplace app select the backed-up robot project and install `auto-grab`, or use `pluslib install auto-grab` with the Marketplace CLI. The feature is optional. Include `"pluslib_extensions/api.hpp"`.

Include `"pluslib_extensions/api.hpp"` or the helper’s own header; use the documented AutoGrab config and update callback.

## API and implementation

[Full AutoGrab guide and API reference](https://official-3796b.github.io/PlusLib-Marketplace/auto-grab.html) includes prototypes, parameter units/defaults, annotated examples, algorithm details and troubleshooting.

## Compatibility and limits

Supports stock LemLib 0.5.6 with PROS V5 kernels 4.2.1 and 4.2.2. It reports a detection event only. The caller owns actuator commands and must validate mechanism safety.

Use the normal project build workflow after installation. Tests must state whether they involve compilation, simulation, or physical hardware.

## Contribute

Follow the [SDK release and documentation guide](../../FEATURE_RELEASES.md) and [AI contributor guide](../../AI_CONTRIBUTOR.md). Keep this page current when publishing a new version, preserve API compatibility where possible, and open a reviewable PR.
