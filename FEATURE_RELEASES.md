# Publish an individual Marketplace feature

A feature release updates robot-project source, not the desktop app. The app and
CLI read [the official PlusLib Depot's index](https://github.com/Official-3796B/PlusLib-Depot/blob/main/feature-manifest.json). Only app
updates use GitHub's **Latest** release or `update-manifest.json`.

## Starting versions

| Feature | Starting version |
| --- | --- |
| Custom Motions, Gain Scheduling, Wall Localization | 1.0.0 each |
| Auto Grab, Lift Calibration | 0.1.0 each |

These represent the feature implementations shipped in Marketplace v0.4.0,
not five algorithm changes. The v0.5.0 app knows the immutable feature identities offline, but downloads each selected feature’s source from [Depot v0.1.0](https://github.com/Official-3796B/PlusLib-Depot/releases/tag/v0.1.0) for installation (and caches verified bytes for later offline use).
To reproduce them from the original official Depot tag: `python scripts/feature_release.py baseline --depot ../PlusLib-Depot --out dist/features`.
The generated manifest matches the initial channel byte-for-byte; the ZIPs use
sorted paths, a fixed timestamp and no compression.

## Add a new extension (SDK)

Use the scripts in the [Marketplace SDK](https://github.com/Official-3796B/PlusLib-Marketplace) at the client release tag.
The following commands are for **contributors**, not robot teams installing an add-on.
They need Python 3.9+ for the packaging SDK, but not PROS CLI. Clone the official
Depot beside the SDK and start your contribution on a branch there. Do not use a
private fork or an alternate download endpoint as the install channel.

```sh
# In your local Marketplace SDK checkout:
python scripts/feature_release.py init --id lift-window --kind helper \
  --name "Lift Window" --description "Checks whether a lift reading is inside its calibrated range." \
  --out ../PlusLib-Depot/extensions/lift-window
```

The scaffold contains a declarative `feature.json`, a `README.md` API and usage guide, and a small compiling C++ example under `files/`. Replace the example implementation, keeping the entry header,
and add a test of your own behavior. Choose the appropriate kind:

| Kind | What goes in `files/` | How a project uses it |
| --- | --- | --- |
| `helper` | Required `include/pluslib_extensions/<id>/api.hpp`; optional sibling/nested headers and root `LICENSE`/`NOTICE.md` in that same package directory. | Include `"pluslib_extensions/<id>/api.hpp"`. Header-only; no device compiler needed to install. |
| `native-additive` | Required `overlay/<id>/include/pluslib/addons/<id>/api.hpp`; optional public headers alongside it and C++/.h/.hpp files under `overlay/<id>/src/lemlib/addons/<id>/`. | Include `"pluslib/addons/<id>/api.hpp"`. Source compiles locally into the selected native profile. |

Use a unique lowercase dashed ASCII ID, up to 40 characters; start with a letter.
Use a C++ namespace derived from your ID (for example `pluslib_extensions::feature_lift_window`
for a helper, or `lemlib::addons::feature_lift_window` for a native-additive feature).
For native C++, define your code in the real `lemlib` namespace, **not** `pluslib`,
which is a namespace alias. A project that includes `pluslib/api.hpp` can call
`pluslib::addons::feature_lift_window::midpoint(...)`; including the entry header directly
also supports `lemlib::addons::feature_lift_window::midpoint(...)`.
The declarative format supports vanilla LemLib 0.5.6 with PROS 4.2.1 and 4.2.2.
No application plugin modules, shell hooks, network dependencies, arbitrary file
mapping, feature-to-feature dependencies or overwrites of another package's files.
Limit one version to 64 files, 1 MiB per file and a 4 MiB ZIP. Source-only does not
mean all source is safe: reviewers must inspect what the robot code actually does.

```sh
python scripts/feature_release.py add --index ../PlusLib-Depot/feature-manifest.json \
  --id lift-window --version 0.1.0 --source ../PlusLib-Depot/extensions/lift-window --out dist/lift-window
python scripts/feature_release.py check --index dist/lift-window/feature-manifest.json \
  --prior ../PlusLib-Depot/feature-manifest.json
```

Open a **Depot** PR with the feature definition, sources, user-facing usage example,
license/attribution, tests, and the proposed new version record. Explain what
runs, what changes in the robot project and how you tested it. Each feature must publish a nonempty UTF-8 `extensions/<id>/README.md` (max 64 KiB) documenting its API, setup, examples, assumptions, limits, tests and credit. The app links directly to this official Depot README. Do not publish
assets, alter past records, or mark a feature release as the latest app.
In CI, use a **trusted, commit-pinned SDK checkout** in a separate directory.
Run its script on the proposed Depot checkout as data:
```sh
python trusted-sdk/scripts/feature_release.py check \
  --index candidate/feature-manifest.json --prior base/feature-manifest.json --verify-tree candidate
```
This requires a source directory for every indexed feature, checks that
`extensions/<id>/feature.json` and `files/` reproduce the latest source ZIP
for that ID, requires a nonempty safe README, and refuses removed source directories or removed/changed historical records.
Use `pull_request`, read-only `contents` permissions and no credentials for testing;
never run a pull request's scripts in a privileged publish job.

The owner reviews the source, independently regenerates and verifies the ZIP,
and publishes the exact bytes as described below. Once accepted, clients discover
its new ID via **Check for Updates**. Discovery does not install the new feature;
users must select **Install**. Subsequent feature revisions update only selected,
already-installed packages. Online discovery saves the verified catalog for offline browsing.

## Release a changed feature

1. Create a clean source directory containing only the chosen feature's existing
   archive paths. Start from its original ZIP if useful. For a native feature,
   edit the C++ under `overlay/<feature>/...`. A gain-scheduling ZIP contains
   **both** the standalone and the `gain-scheduling-after-motion` source layouts.
   For a helper, retain its header, license and notice under `include/pluslib_extensions/`.
2. Test the feature with each supported kernel and relevant feature combination.
   For native code, compile and link with the supported ARM toolchain and a real
   PROS/LemLib project. Also check that uninstall restores the original files.
3. Generate a **new increasing version**, working from the current **Depot** protected-main
   manifest (not the Marketplace SDK's baseline fixture). Example (paths are relative to the repository root):
   ```sh
   python scripts/feature_release.py add --index ../PlusLib-Depot/feature-manifest.json --id wall-localization --version 1.0.1 \
     --source work/wall-localization --out dist/wall-1.0.1
   python scripts/feature_release.py check --index dist/wall-1.0.1/feature-manifest.json \
     --prior ../PlusLib-Depot/feature-manifest.json
   ```
   An existing version cannot be replaced. `add` produces the ZIP and a candidate
   manifest; it does **not** write the protected branch, tag a release or touch a robot.
4. Create a feature-only GitHub release `feature-<id>-v<version>`, upload the
   exact generated `<id>-<version>.zip`, and explicitly disable **Set as the
   latest release**. For the example:
   ```sh
   gh release create feature-wall-localization-v1.0.1 dist/wall-1.0.1/wall-localization-1.0.1.zip \
     --repo Official-3796B/PlusLib-Depot --target <reviewed-commit-sha> \
     --title "Wall Localization 1.0.1" --notes-file <release-notes> --latest=false
   ```
   Download the uploaded ZIP to a fresh directory and run
   `python scripts/feature_release.py check --index dist/wall-1.0.1/feature-manifest.json --asset verified/wall-localization-1.0.1.zip`,
   then commit that manifest to protected main via the repository's normal process.
   Until the authorized manifest lands, the new ZIP is *not* offered. Leave the
   desktop version, app update manifest, and existing feature release assets alone.
   A correction always uses a new version.
5. In the released app, select a project with the old feature, check for updates,
   apply the feature update, and re-check installed versions. No app binary or
   uninstalled feature should change.

### Motion and gain share two compiled source files

When publishing Gain Scheduling, pass `--motion-compat <motion-version>` to
pin the exact motion version used to develop/test its combined overlay.
A new motion-only release is **not** automatically considered compatible with
every older gain release. To keep an existing gain version independently while
updating motion, test the pair, then pass `--with-tested-gain <gain-version>` when
building the motion package. The manifest pins that gain ZIP's SHA-256 and
rejects the declaration if the motion files replaced by the combined overlay
differ from the ones it was built against. If those files changed, publish a
matching new gain version with the updated combined overlay. The app should
offer the pair for explicit selection rather than changing an unrelated feature
silently. Wall localization and each game helper have no such coupling.

## Trust boundary and channel format

`schema: 2` maps `features[id][version]` to `size`, `sha256`, `members`
(path → SHA-256), `motion_compat`, `tested_gains` and declarative `metadata` (kind, name, description, entry header, supported LemLib and kernel versions). Keep all published records.
Protected-main HTTPS authorizes the package; the ZIP's own claims are not a
trust anchor. The repository and its maintainers remain trusted publishers:
artifact checks do not review C++ semantics. The downloader does not accept manifest-supplied URLs,
unrecognized files, symlinks, executables, install scripts or unchecked bytes.
It keeps immutable verified feature versions in the user's private application-data
directory for offline project builds. The original shared-core patches have fixed path sets. New helper and native-additive features can be released independently with the SDK above; they require no Marketplace app/CLI rebuild. Additional kinds, changes to Core headers or support for incompatible kernels require a new engine and review.
