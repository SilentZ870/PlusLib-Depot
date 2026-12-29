# PlusLib Depot

Independent, opt-in feature source packages for [PlusLib Marketplace](https://github.com/Official-3796B/PlusLib-Marketplace), by **Bird’s Aren’t Real (RECF Team 3796B)**.

The Marketplace desktop app and CLI read this depot's protected index. The app's own release channel is separate, so a compatible new feature or feature update does not require republishing Marketplace.

- [Start here: contributing a feature or update](contributor.md)
- [Step-by-step SDK walkthrough with example code](SDK_WALKTHROUGH.md)
- [Detailed SDK and release reference](FEATURE_RELEASES.md)
- [Contribute to the Marketplace app or CLI instead](https://github.com/Official-3796B/PlusLib-Marketplace/blob/main/contributor.md)
- [Marketplace documentation](https://official-3796b.github.io/PlusLib-Marketplace/)
- [Feature package releases](https://github.com/Official-3796B/PlusLib-Depot/releases)

Native custom motions and gain scheduling: [Offbrand_Window](https://github.com/Offbrand-Window). Wall localization and game-specific mechanism helpers: [SilentZ870](https://github.com/SilentZ870). Preserve upstream LemLib and third-party notices with the packages.

Every feature is optional. Only approved source packages pinned in `feature-manifest.json` may be fetched by the client. Earlier package versions remain immutable for compatibility and rollback.

## Optional autonomous tools

Each feature below is selected separately. [The integration example](examples/README.md) shows how to connect them without changing stock chassis files.

| Feature | Purpose |
| --- | --- |
| [Motion Profile](extensions/motion-profile/README.md) | Generate timed curves and per-wheel feedforward commands. |
| [RAMSETE](extensions/ramsete/README.md) | Track timed poses from any reference source. |
| [Stall Recovery](extensions/stall-recovery/README.md) | Stop on low progress or allow one timed retry. |
| [MCL](extensions/mcl/README.md) | Estimate stationary XY using selected wall distances and a known heading. |
| [Drive Telemetry](extensions/drive-telemetry/README.md) | Capture a bounded log for [live viewing, replay and model fitting](tools/drive-telemetry/README.md). |
| [Wall Localization](extensions/wall-localization/README.md) | Select beams and read EKF standard deviations in version 1.1.0. |

Contributed by [SilentZ870](https://github.com/SilentZ870) with Codex assistance. [Validation instructions](tests/autonomy/README.md) cover candidate reproduction, host simulation and ARM installs.
