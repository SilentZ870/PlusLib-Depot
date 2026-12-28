# Gain scheduling

**Feature ID:** `gain-scheduling` · **Initial version:** `1.0.0` · **Contributor:** [Offbrand_Window](https://github.com/Offbrand-Window)

Adds an optional gain table to fixed chassis and standalone PID controllers.

## Install and use

In the Marketplace app select the backed-up robot project and install `gain-scheduling`, or use `pluslib install gain-scheduling` with the Marketplace CLI. The feature is optional. Include `"pluslib/api.hpp"`.

`pluslib::GainSchedule gains({{12,8,0,4},{24,10,0,5}}, pluslib::GainScheduleMode::MotionSetpoint);`

## API and implementation

[Full Gain scheduling guide and API reference](https://official-3796b.github.io/PlusLib-Marketplace/gain-scheduling.html) includes prototypes, parameter units/defaults, annotated examples, algorithm details and troubleshooting.

## Compatibility and limits

Supports stock LemLib 0.5.6 with PROS V5 kernels 4.2.1 and 4.2.2. Setpoints in inches or degrees for chassis and calibrated units for mechanisms. MotionSetpoint selects once per move; ErrorMagnitude interpolates by remaining absolute error. May be independently installed.

Use the normal project build workflow after installation. Tests must state whether they involve compilation, simulation, or physical hardware.

## Contribute

Follow the [SDK release and documentation guide](../../FEATURE_RELEASES.md) and [AI contributor guide](../../AI_CONTRIBUTOR.md). Keep this page current when publishing a new version, preserve API compatibility where possible, and open a reviewable PR.
