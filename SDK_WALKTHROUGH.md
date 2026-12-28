# PlusLib Depot SDK walkthrough

Preserve exact checked-in Depot bytes. On Windows the clone option `core.autocrlf=false` prevents line-ending conversions from changing package hashes.

Add an independently versioned, optional feature to the Marketplace without changing its desktop app, touching LemLib's shared source files, or requiring PROS CLI to install the feature.

This hands-on guide uses Marketplace SDK **v0.5.0** and the official [PlusLib Depot](https://github.com/Official-3796B/PlusLib-Depot). Read [Feature releases](FEATURE_RELEASES.md) for the complete schema and [Contributor guide](contributor.md) for review and attribution requirements.

We will create a tiny header-only **Reading Window** helper, then show an actual compiled **Sample Average** add-on. These examples exist only in the disposable checkout you make below. Neither is an official Marketplace feature and neither should be added to the live depot simply to complete the tutorial.

## 1. What to install and clone

Contributors need Git, Python 3.9+ and a C++17-capable host compiler for the simple tests. For native V5 features, also use the supported Arm GNU toolchain and a test project for each of PROS 4.2.1 and 4.2.2 with LemLib 0.5.6. See the [Marketplace build instructions](https://github.com/Official-3796B/PlusLib-Marketplace/blob/main/BUILDING.md) for the exact toolchain requirements. Ordinary end users do not need Python to install a published feature through the desktop application.

The commands below use a macOS or Linux shell; on Windows, use Git Bash for the shell examples, `py -3` in place of `python3` if appropriate, and your host C++ compiler. Keep the two repositories beside each other:

```sh
LAB="$(mktemp -d)"
git clone --branch v0.5.0 --depth 1 https://github.com/Official-3796B/PlusLib-Marketplace.git "$LAB/PlusLib-Marketplace"
git -c core.autocrlf=false clone https://github.com/Official-3796B/PlusLib-Depot.git "$LAB/PlusLib-Depot"
cd "$LAB/PlusLib-Marketplace"
git -C "$LAB/PlusLib-Depot" switch -c tutorial/reading-window
cp "$LAB/PlusLib-Depot/feature-manifest.json" "$LAB/prior-index.json"
python3 scripts/feature_release.py check --index "$LAB/prior-index.json" --verify-tree "$LAB/PlusLib-Depot"
```

A detached HEAD in the Marketplace SDK checkout is expected: we are deliberately using the released tools, not modifying the engine. The Depot tutorial branch is local. Do not push it. In a real contribution, fork or branch the Depot, not the SDK, and base your work on the current trusted index.

## 2. Decide which kind of feature you are writing

| Type | Good fit | Public header for a new feature | Project installation |
| --- | --- | --- | --- |
| `helper` | Pure functions, mechanism decision logic, small reusable utilities | `pluslib_extensions/<id>/api.hpp` | Header-only; no ARM compilation during installation. |
| `native-additive` | Reusable standalone C++ implementation compiled into the selected native profile | `pluslib/addons/<id>/api.hpp` | The Marketplace compiles source on demand using the supported ARM toolchain. |

Both are opt-in. Neither runs just because the user installs it. A helper can use its own namespace; native additions use a namespace under the real `lemlib::addons` namespace. `pluslib` is an alias for `lemlib`, not a namespace you can reopen.

The three existing shared-core overlays (Custom Motions, Gain Scheduling and Wall Localization) are special reviewed layouts. Do not create new generic SDK features by overwriting their files or stock LemLib headers.

## 3. Scaffold the helper

From the Marketplace SDK directory, run:

```sh
python3 scripts/feature_release.py init --id reading-window --kind helper \
  --name "Reading Window" --description "Checks whether a numeric reading falls inside an inclusive range." \
  --out "$LAB/PlusLib-Depot/extensions/reading-window"
```

You should see this structure:

```text
PlusLib-Depot/extensions/reading-window/
├── feature.json
├── README.md
└── files/
    └── include/
        └── pluslib_extensions/
            └── reading-window/
                └── api.hpp
```

`feature.json` is the declarative definition of the feature; the SDK generates it rather than asking you to invent a manifest:

```json
{
  "id": "reading-window",
  "kind": "helper",
  "name": "Reading Window",
  "description": "Checks whether a numeric reading falls inside an inclusive range.",
  "header": "pluslib_extensions/reading-window/api.hpp",
  "lemlib_versions": ["0.5.6"],
  "kernel_versions": ["4.2.1", "4.2.2"]
}
```

An ID is a unique lowercase ASCII slug (letters, digits, hyphens, beginning with a letter, up to 40 characters). The display name and description are what people see in the app. The kind, header path and compatibility fields follow the SDK; do not add download URLs, executable commands, arbitrary file destinations or extra dependencies. Versions live in the Depot index, not in this definition.

### Replace the demonstration code

Open `files/include/pluslib_extensions/reading-window/api.hpp` in your editor. Replace the generated midpoint example with:

```cpp
#pragma once

namespace pluslib_extensions::feature_reading_window {

// Inclusive bounds. A reversed range never matches.
// All arguments should be finite and use the same units.
constexpr bool inWindow(double reading, double lower, double upper) {
    return lower <= reading && reading <= upper;
}

}
```

This is intentionally small. It accepts a reading and two bounds, returns a Boolean result, and performs no sensor calls, motor commands or background work. A future caller chooses what to do with the result. It is suitable for general-purpose logic rather than a particular competition game.

In an actual installed project:

```cpp
#include "pluslib_extensions/reading-window/api.hpp"

bool validReading = pluslib_extensions::feature_reading_window::inWindow(42.0, 10.0, 50.0);
```

The individual public header is sufficient. The Marketplace also generates its umbrella from installed features; don't replace the umbrella yourself.

### Write the feature's documentation

Replace the scaffold's `README.md` rather than leaving placeholder documentation. For this example:

````markdown
# Reading Window

Checks whether a numeric reading falls inside an inclusive range.

## API

```cpp
constexpr bool inWindow(double reading, double lower, double upper);
```

Declared in `pluslib_extensions::feature_reading_window`. Bounds are inclusive.
The function returns false for a reversed interval or NaN argument.

## Setup and example

After official publication, install Reading Window in an otherwise standard
LemLib 0.5.6 project using Marketplace (PROS 4.2.1 or 4.2.2).

```cpp
#include "pluslib_extensions/reading-window/api.hpp"

bool inside = pluslib_extensions::feature_reading_window::inWindow(42, 10, 50);
```

All values should be finite and expressed in the same units. The helper performs
one stateless comparison; it does not read a sensor or issue a motor command.

## Tests

Compile-time assertions cover the lower and upper boundaries, an inside value,
an outside value, and a reversed range. No robot hardware is required.

## Credit and license

Original example code under the depot's MIT license. Credit the contributor who
wrote the real feature and preserve any third-party notices when applicable.
````

Each real feature must have a nonempty UTF-8 README no larger than 64 KiB; the Marketplace links to that exact file. Document prototypes, parameter units, examples, assumptions, limits, error behavior, actual tests and authorship. Put test sources outside the packaged `files/` subtree, not in a project installation path.

### Test the C++ behavior locally

In the SDK directory, set up a host-side test file:

```sh
mkdir -p "$LAB/PlusLib-Depot/extensions/reading-window/tests"
cat > "$LAB/PlusLib-Depot/extensions/reading-window/tests/reading_window_test.cpp" <<'CPP'
#include "pluslib_extensions/reading-window/api.hpp"
#include <limits>

using pluslib_extensions::feature_reading_window::inWindow;
static_assert(inWindow(10, 10, 20));
static_assert(inWindow(20, 10, 20));
static_assert(inWindow(15, 10, 20));
static_assert(!inWindow(9, 10, 20));
static_assert(!inWindow(21, 10, 20));
static_assert(!inWindow(15, 20, 10));
static_assert(!inWindow(std::numeric_limits<double>::quiet_NaN(), 10, 20));

int main() { return 0; }
CPP
c++ -std=c++17 -Wall -Wextra -Werror \
  -I "$LAB/PlusLib-Depot/extensions/reading-window/files/include" \
  "$LAB/PlusLib-Depot/extensions/reading-window/tests/reading_window_test.cpp" \
  -o "$LAB/reading-window-test"
"$LAB/reading-window-test"
```

A successful run is silent. If there is a compile error, fix the test or implementation rather than weakening the SDK's validation. The executable was built from your own local example; the Depot SDK never invokes a contributor's shell hooks or runs executable files provided in a feature ZIP.

For real helpers, test the actual algorithm and verify installing/removing it in clean copies of both supported kernel projects. Compile/link the user's include; check uninstall restores the original bytes and does not change unrelated features. Do not imply that a host-side test is a hardware test.

## 4. Stage, verify and review the package

Generate a **new** version. The SDK creates the feature ZIP and a proposed append-only index in an output folder; it makes no changes to the live repository or a robot project:

```sh
python3 scripts/feature_release.py add \
  --index "$LAB/prior-index.json" \
  --id reading-window --version 0.1.0 \
  --source "$LAB/PlusLib-Depot/extensions/reading-window" \
  --out "$LAB/reading-window-0.1.0"

python3 scripts/feature_release.py check \
  --index "$LAB/reading-window-0.1.0/feature-manifest.json" \
  --prior "$LAB/prior-index.json" \
  --asset "$LAB/reading-window-0.1.0/reading-window-0.1.0.zip" \
  --verify-tree "$LAB/PlusLib-Depot"
```

The output contains `reading-window-0.1.0.zip` and a candidate `feature-manifest.json`. The verification checks that the source tree reproduces the exact latest package bytes, that the definition and member hashes match, that the README exists, and that previous published records were not changed or removed. The ZIP contains just the approved source layout under `files/`; the README and tests remain in the repository.

In this isolated checkout, stage the proposed index:

```sh
cp "$LAB/reading-window-0.1.0/feature-manifest.json" "$LAB/PlusLib-Depot/feature-manifest.json"
git -C "$LAB/PlusLib-Depot" status --short
git -C "$LAB/PlusLib-Depot" diff -- feature-manifest.json
```

Review the new entry under `features.reading-window["0.1.0"]`. The SDK has recorded its byte size, SHA-256 of the complete ZIP, SHA-256 for each member, metadata and compatibility fields. Do not manually enter arbitrary hashes. Archive members must be approved source files only (up to 64 files, 1 MiB each, 4 MiB total ZIP). Files in the reserved layout cannot have ambiguous casing, be symlinks, include path traversal or be executable payloads.

The `check` command verifies data integrity and the package layout; it does not prove the C++ is safe, correct or physically tested. Do not run arbitrary code from an unreviewed contributor to "verify" it on an owner's machine.

## 5. A native-additive example

The header-only example needed no ARM archive. A real compiled extension follows a different path, but the same SDK:

```sh
python3 scripts/feature_release.py init --id sample-average --kind native-additive \
  --name "Sample Average" --description "Computes the mean of two finite numeric samples." \
  --out "$LAB/PlusLib-Depot/extensions/sample-average"
```

The new scaffold has this layout:

```text
extensions/sample-average/
├── feature.json
├── README.md
└── files/
    └── overlay/sample-average/
        ├── include/pluslib/addons/sample-average/api.hpp
        └── src/lemlib/addons/sample-average/midpoint.cpp
```

Replace `api.hpp` with:

```cpp
#pragma once

namespace lemlib::addons::feature_sample_average {
double meanTwo(double first, double second);
}
```

Replace `midpoint.cpp` (the generated name is fine; it may be renamed to `average.cpp` if desired) with:

```cpp
#include "pluslib/addons/sample-average/api.hpp"

namespace lemlib::addons::feature_sample_average {

double meanTwo(double first, double second) {
    return 0.5 * first + 0.5 * second;
}

}
```

Use the actual `lemlib::addons` namespace when defining functions. In an installed project the generated optional public umbrella includes the addon, and the following is valid:

```cpp
#include "pluslib/api.hpp"

double result = pluslib::addons::feature_sample_average::meanTwo(12.0, 20.0);
// result == 16.0
```

It computes half of each finite input before adding, reducing overflow risk when both values are large. It has no retained state, no motor or sensor side effects, and no dependency on the other add-ons. Document floating-point rounding limitations and the supported finite-input contract. Replace the native README; for example:

````markdown
# Sample Average

Computes the mean of two finite numeric samples.

## API

```cpp
double meanTwo(double first, double second);
```

It is declared in `lemlib::addons::feature_sample_average`.

## Setup and example

After official publication, install Sample Average using Marketplace in a
LemLib 0.5.6 project with PROS 4.2.1 or 4.2.2, then include the umbrella:

```cpp
#include "pluslib/api.hpp"
double avg = pluslib::addons::feature_sample_average::meanTwo(12, 20); // 16
```

Its isolated public header is `pluslib/addons/sample-average/api.hpp`.
The two inputs must be finite and use the same units. Floating-point rounding
applies. There are no sensor or motor calls, stored state, or background tasks.

## Tests

Host tests cover ordinary values, opposite signs and equal maximum finite
values. Verify native install, compiled linkage and clean restoration on both
supported kernels. Record exactly which checks you performed.

## Credit and license

Original tutorial example under the depot's MIT license; identify the real
contributor and preserve any applicable upstream notices.
````

Compile and link the local code on the host before packaging it:

```sh
SRC="$LAB/PlusLib-Depot/extensions/sample-average/files/overlay/sample-average"
mkdir -p "$LAB/PlusLib-Depot/extensions/sample-average/tests"
cat > "$LAB/PlusLib-Depot/extensions/sample-average/tests/sample_average_test.cpp" <<'CPP'
#include "pluslib/addons/sample-average/api.hpp"
#include <cassert>
#include <limits>
using lemlib::addons::feature_sample_average::meanTwo;

int main() {
    assert(meanTwo(12, 20) == 16);
    assert(meanTwo(-4, 4) == 0);
    const double high = std::numeric_limits<double>::max();
    assert(meanTwo(high, high) == high);
}
CPP
c++ -std=c++17 -Wall -Wextra -Werror -I "$SRC/include" \
  "$SRC/src/lemlib/addons/sample-average/midpoint.cpp" \
  "$LAB/PlusLib-Depot/extensions/sample-average/tests/sample_average_test.cpp" \
  -o "$LAB/sample-average-test"
"$LAB/sample-average-test"
```

Native contributors must also test compiling and linking actual V5 ARM code, native-profile composition, and install/remove restoration on both supported kernels. A header-only check will not find a missing link symbol. The SDK's `scripts/test_project.py` creates stock fixtures from pinned official archives:

```sh
python3 scripts/test_project.py 4.2.1 "$LAB/stock-421" --downloads "$LAB/vendor-downloads"
python3 scripts/test_project.py 4.2.2 "$LAB/stock-422" --downloads "$LAB/vendor-downloads"
```

Review `tests/check_native_feature_update_arm.py` in the trusted SDK for a real ARM compile/link and project-restoration test harness. Its isolated fixture path can be adapted in a **test-only** harness to exercise the consumed source: construct the candidate record from the local verified ZIP, use a temporary feature store and mock only the test's transport to supply those local bytes, then run the normal transaction/compiler and uninstall logic. This is a repository test, not a live installation feature, and must never be used to register unpublished code in a real user's cache. Do not patch the app, change its trust root, or use a private fork as the update service. Test from clean, disposable stock projects; no device or firmware upload is necessary.

For the tutorial only, the local index already contains Reading Window. In an actual new PR, start again from the Depot's protected main. Stage another independent release:

```sh
cp "$LAB/PlusLib-Depot/feature-manifest.json" "$LAB/before-native.json"
python3 scripts/feature_release.py add \
  --index "$LAB/before-native.json" \
  --id sample-average --version 0.1.0 \
  --source "$LAB/PlusLib-Depot/extensions/sample-average" \
  --out "$LAB/sample-average-0.1.0"
python3 scripts/feature_release.py check \
  --index "$LAB/sample-average-0.1.0/feature-manifest.json" \
  --prior "$LAB/before-native.json" \
  --asset "$LAB/sample-average-0.1.0/sample-average-0.1.0.zip" \
  --verify-tree "$LAB/PlusLib-Depot"
cp "$LAB/sample-average-0.1.0/feature-manifest.json" "$LAB/PlusLib-Depot/feature-manifest.json"
```

## 6. Make a version update without replacing a published version

Pretend the two demonstration packages have passed review in this scratch checkout. In a real version update, fetch the current official index first and start a new branch containing that accepted feature.

Append this function **inside the existing namespace** in Reading Window's entry header (retain the existing `inWindow` function and its API):

```cpp
// Strict bounds: neither endpoint is included.
constexpr bool inOpenWindow(double reading, double lower, double upper) {
    return lower < reading && reading < upper;
}
```

Add tests such as:

```cpp
using pluslib_extensions::feature_reading_window::inOpenWindow;
static_assert(inOpenWindow(15, 10, 20));
static_assert(!inOpenWindow(10, 10, 20));
static_assert(!inOpenWindow(20, 10, 20));
```

Update the README's API/usage/tests, rerun the original behavior checks and new assertions. For this pre-1.0 tutorial we choose `0.1.1` for the backward-compatible addition; for a stable API, use a minor bump for new functionality. Keep the previous ZIP and version record:

```sh
cp "$LAB/PlusLib-Depot/feature-manifest.json" "$LAB/before-update.json"
python3 scripts/feature_release.py add \
  --index "$LAB/before-update.json" \
  --id reading-window --version 0.1.1 \
  --source "$LAB/PlusLib-Depot/extensions/reading-window" \
  --out "$LAB/reading-window-0.1.1"
python3 scripts/feature_release.py check \
  --index "$LAB/reading-window-0.1.1/feature-manifest.json" \
  --prior "$LAB/before-update.json" \
  --asset "$LAB/reading-window-0.1.0/reading-window-0.1.0.zip" \
  --asset "$LAB/reading-window-0.1.1/reading-window-0.1.1.zip" \
  --verify-tree "$LAB/PlusLib-Depot"
cp "$LAB/reading-window-0.1.1/feature-manifest.json" "$LAB/PlusLib-Depot/feature-manifest.json"
```

The verified index now retains both versions, and the source tree reproduces the current one. A real user could choose to update their installed Reading Window 0.1.0 to 0.1.1 without updating the app, Sample Average, or any unrelated installed feature.

For changes to the existing motion and gain-scheduling overlays, explicit compatibility checks are additional to this ordinary SDK flow. Consult [Feature releases](FEATURE_RELEASES.md#6-shared-core-motion-and-gain-compatibility).

## 7. Submit a genuine contribution (not the tutorial)

For a real feature, review the changed files in a separate feature branch based on the latest official main. Commit only your actual definition, approved source, relevant tests, README, license/credits, and the new candidate manifest. Change into your actual Depot feature branch checkout before running Git commands (not the Marketplace SDK directory). For a real feature named `your-feature`:

```sh
git status --short
git add extensions/your-feature feature-manifest.json
git diff --cached
git commit -m "Add Your Feature 0.1.0"
```

Push that branch to your own authorized fork or permitted contributor branch, then open a pull request targeting **Official-3796B/PlusLib-Depot:main**. Include the tested version, exact API, source layout, what the feature does and does not do, compatibility, clean install/update/uninstall results, independent reproducibility of the ZIP, any physical testing actually conducted, and limitations. Avoid unrelated engine changes or prebuilt binaries.

The owner-pinned SDK's `check --verify-tree --prior` validates the proposed source tree and history using read-only CI permissions; the candidate code is treated as data for that validation. Reviewers still need to inspect behavior, compile and run appropriate sandboxed tests. An ordinary contributor does not publish assets or merge around review requirements. The tutorial does not create a live catalog entry, issue or PR.

## 8. Owner-only publication sequence

Only the trusted, authorized owner publishes packages to the official Depot. After review, confirm the PR's exact source commit and rerun generation from the current protected index with the trusted SDK. If another release changed official main since the proposal, regenerate the candidate on top of the new main and review again.

Publish the immutable asset **before the candidate index becomes active**. For a real, approved feature the following commands illustrate the order. Replace placeholders with reviewed real values; never run them for the tutorial examples.

1. Ensure the reviewed source commit is available in the official Depot repository (an owner-reviewed staging branch is fine). Reproduce and check the candidate ZIP.
2. Create the feature release using its exact tag and archive name. GitHub CLI is one option; the GitHub release UI works too. Do not mark it as the latest release.

   ```sh
   gh release create feature-your-feature-v0.1.0 ./dist/your-feature-0.1.0.zip \
     --repo Official-3796B/PlusLib-Depot --target "<reviewed-commit-sha>" \
     --title "Your Feature 0.1.0" --notes-file ./release-notes.md --latest=false
   ```

3. Download the publicly reachable uploaded asset to a fresh directory and verify its filename, size, SHA-256 and members against the reviewed candidate index.

   ```sh
   gh release download feature-your-feature-v0.1.0 \
     --repo Official-3796B/PlusLib-Depot \
     --pattern your-feature-0.1.0.zip --dir ./verified-download
   python3 scripts/feature_release.py check \
     --index ./dist/feature-manifest.json \
     --asset ./verified-download/your-feature-0.1.0.zip
   ```

4. After those checks succeed, approve and merge the reviewed candidate source and index through the repository's normal protected-main process. The protected-main manifest is the authorization step. The release itself does not authorize its bytes.
5. Test the released Marketplace in a disposable project: **Check for Updates** refreshes the catalog; a new feature is available but not installed. Select Install and verify its own API. To test an update, use an installed earlier version, select just its update, clean-rebuild, and verify that other installed versions and the app itself did not change.

The Marketplace's app release channel, version, installer assets and `update-manifest.json` are unrelated to feature publishing. Do not republish the app for a compatible independent feature, modify earlier ZIPs, remove historical records, independently claim that CI substitutes for review, or change trust/certificate settings.

## Troubleshooting

| Problem | Solution |
| --- | --- |
| `Use an empty scaffold directory` | Initialize a fresh slug/path. To update an existing feature, edit its existing source tree instead. |
| `Unsupported SDK definition` | Keep the generated kind, header, ID and compatibility fields. Metadata is declarative, not a script or download configuration. |
| `Missing isolated feature API header` / unapproved path | Use the exact helper or native-additive directory layout above. Move tests and README outside `files/`. Do not add scripts, executables or other features' files to the archive. |
| README missing or source does not reproduce proposed artifact | Finish the README; regenerate the ZIP from the exact candidate tree into a fresh output directory. Run the full `check` command again. |
| Cannot change/remove published versions | Start from the current protected-main index and assign a new increasing version, not a replacement hash or tag. |
| Native namespace or unresolved symbol | Define the implementation under `lemlib::addons::feature_<slug>`; use matching declaration and signature, then compile and link both project kernels with the supported Arm compiler. |
| Native profile compatibility refusal | Read the motion/gain compatibility pins. Test an explicitly compatible pair; do not silently update an unrelated feature. |
| Feature not shown in Marketplace | In a scratch tutorial this is expected. For official packages, verify the approved protected index and exact published release assets, then Check for Updates. The app does not treat your local/fork manifest as trusted. |
| Certificate or download/hash error | Check network, system clock, current app version, and the official release. Do not disable TLS validation, paste an arbitrary certificate, or bypass hash checks. |
| Project files edited since install | Stop and keep the user's edits. Use a backup/clean project to test; don't overwrite files or change the ownership ledger to force installation. |

## Example verification

The examples in this walkthrough were exercised using the published v0.5.0 SDK and the official Depot checkout in an isolated work directory. The host assertions, scaffold/packaging commands, append-only index checks and verification of every tutorial ZIP passed. Both real stock fixtures (PROS 4.2.1 and 4.2.2, LemLib 0.5.6) passed helper installation and update, native preview and on-demand ARM compilation, an ELF link check resolving the new API, and native/helper removal restoring the original project files byte-for-byte. No packages were published, no live catalog was modified, and no code was uploaded to hardware. This is verification of these example implementations, not certification of arbitrary extensions.

**Final checklist:** one optional feature, one explicit new version, exact isolated source layout, reproducible archive, accurate documentation and tests, preserved licensing, reviewed PR, independently verified published asset, then protected index. Build and publish responsibly and follow applicable student-centered and competition software policies. Compilation and simulation are not proof of match eligibility or successful hardware operation.
