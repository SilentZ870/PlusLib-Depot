# Custom motions

**Feature ID:** `custom-motions` · **Initial version:** `1.0.0` · **Contributor:** [Offbrand_Window](https://github.com/Offbrand-Window)

Adds coordinate and pose paths, waypoint parameters, natural headings, heading lock and signed-distance drives.

## Install and use

In the Marketplace app select the backed-up robot project and install `custom-motions`, or use `pluslib install custom-motions` with the Marketplace CLI. The feature is optional. Include `"pluslib/api.hpp"`.

`chassis.moveToPath({{0, 12}, {8, 24}}, 3500, {.maxSpeed = 80}, false);`

## API and implementation

[Full Custom motions guide and API reference](https://official-3796b.github.io/PlusLib-Marketplace/custom-motions.html) includes prototypes, parameter units/defaults, annotated examples, algorithm details and troubleshooting.

## Compatibility and limits

Supports stock LemLib 0.5.6 with PROS V5 kernels 4.2.1 and 4.2.2. Coordinates are inches; heading degrees clockwise from +Y; timeouts are milliseconds. Tank drive cannot strafe. Inspect the actual API guide for pose path and parameter defaults.

Use the normal project build workflow after installation. Tests must state whether they involve compilation, simulation, or physical hardware.

## Contribute

Follow the [SDK release and documentation guide](../../FEATURE_RELEASES.md) and [AI contributor guide](../../AI_CONTRIBUTOR.md). Keep this page current when publishing a new version, preserve API compatibility where possible, and open a reviewable PR.
