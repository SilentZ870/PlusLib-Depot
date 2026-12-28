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

Follow the [SDK release and documentation guide](../../FEATURE_RELEASES.md) and [AI contributor guide](../../AI_CONTRIBUTOR.md). Keep this page current when publishing a new version, preserve API compatibility where possible, and open a reviewable PR.
