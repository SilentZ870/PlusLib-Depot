# Publish an independent Marketplace feature

Preserve the exact checked-in Depot source bytes. On Windows, the clone option `core.autocrlf=false` prevents line-ending conversions from changing package hashes.

This is the release and artifact reference for **Bird’s Aren’t Real (RECF Team
3796B)**. Start with the [SDK walkthrough](SDK_WALKTHROUGH.md) for a worked
implementation, and read the [contributor guide](contributor.md) before opening
a contribution. End users should use the
[Marketplace installation and CLI guides](https://official-3796b.github.io/PlusLib-Marketplace/),
not the maintainer packaging commands below.

## 1. Two separate release channels

| | Marketplace engine | PlusLib Depot feature |
| --- | --- | --- |
| Repository | [PlusLib-Marketplace](https://github.com/Official-3796B/PlusLib-Marketplace) | [PlusLib-Depot](https://github.com/Official-3796B/PlusLib-Depot) |
| What is published | Desktop executables, CLI wheel, stock LemLib build inputs and trusted metadata | Individual optional C++ feature source ZIPs and their documentation |
| Authoritative index | Marketplace's protected `update-manifest.json` and verified app release | Depot's protected-main [`feature-manifest.json`](feature-manifest.json) |
| When an update takes effect | User approves an app download/restart, or installs a newer CLI wheel | User selects a project and explicitly installs or updates that feature |
| Effect on existing robot projects | None merely from updating the engine | Only the selected feature versions and their managed files change |

The engine contains **no optional feature source or feature binaries**, including
the initial five features. It downloads the exact selected source packages from
Depot over verified HTTPS, validates them, and caches them in the user's private
application-data directory. A first install requires access to the source;
subsequent operations can use previously verified exact versions. The robot
does not need the network. Updating a feature does not require publishing a
Marketplace binary, and publishing a compatible new feature does not require
an app update.

### The original five packages

Depot v0.1.0 contains the starting source artifacts below. These reproduce the
feature implementations previously shipped with Marketplace v0.4.0, not five
new algorithm changes. The baseline **identities and hashes**, not the source
bytes, are pinned in Marketplace v0.5.0's metadata.

| Feature ID | Baseline version | Kind | User include / API | Source recipe |
| --- | --- | --- | --- | --- |
| `custom-motions` | 1.0.0 | `native` | `pluslib/api.hpp` | [Custom Motions](extensions/custom-motions/README.md) |
| `gain-scheduling` | 1.0.0 | `native` | `pluslib/api.hpp` | [Gain Scheduling](extensions/gain-scheduling/README.md) |
| `wall-localization` | 1.0.0 | `native` | `pluslib/wall_localization.hpp` (also exposed through the umbrella) | [Wall Localization](extensions/wall-localization/README.md) |
| `auto-grab` | 0.1.0 | `helper` | `pluslib_extensions/auto_grab.hpp` | [Auto Grab](extensions/auto-grab/README.md) |
| `lift-calibration` | 0.1.0 | `helper` | `pluslib_extensions/lift_calibration.hpp` | [Lift Calibration](extensions/lift-calibration/README.md) |

The original `native` packages have fixed, reviewed overlay file inventories and
may modify particular existing LemLib compilation units. This is an internal
composition contract, not a public mechanism for arbitrary source patches.
The original two helpers retain their published header/license/notice inventories.
For new extensions, choose one of the isolated SDK kinds below.

## 2. Feature layout and developer contract

Use Python 3.9+ and a checkout of the
[Marketplace SDK](https://github.com/Official-3796B/PlusLib-Marketplace/tree/v0.5.0)
that supports Depot schema 2. Clone/fork Depot beside it; work on a feature
branch. The examples assume you run commands from the SDK root and your Depot
checkout is at `../PlusLib-Depot`. Use a fresh staging output directory for each
proposed artifact. These operations do **not** require PROS CLI.

Each feature's source-of-truth location is:

```text
extensions/<id>/
  feature.json               # declarative feature definition
  README.md                  # documented public API, setup, examples, limits and tests
  files/                     # exact future source ZIP members, no enclosing prefix
    ...                      # permitted layout for that feature's kind
```

- **Feature ID:** 1–40 characters, lower-case ASCII, starting with a letter,
  then letters/digits and single hyphens between nonempty components
  (pattern `[a-z][a-z0-9]*(?:-[a-z0-9]+)*`). Do not use stock/engine IDs
  (`stock`, `gain-scheduling-after-motion`, `api`, `lemlib`, `pluslib`,
  `pluslib-extensions`) or reserved filesystem names.
- **Version:** increasing, stable numeric `MAJOR.MINOR.PATCH` (0–999999 per
  component, no leading zeros except 0, no prerelease or build suffix).
  A new ID may start at 0.0.1 or higher; an existing ID must increase beyond
  its latest version. Follow semantic-versioning intent: patch for compatible
  fixes, minor for compatible additions, major for deliberately breaking API
  changes. The SDK enforces increasing numbers, not semantic API compatibility.
- **Definition:** `feature.json` contains `id`, `kind`, `name` (1–80
  printable characters), `description` (1–400), the SDK-derived `header`,
  `lemlib_versions` = `["0.5.6"]` and `kernel_versions` =
  `["4.2.1", "4.2.2"]`. Do not introduce extra keys, change the derived entry
  header, or change the feature's kind across versions. The descriptor is
  validated against the current engine contract.
- **Documentation:** a nonempty UTF-8 README, no more than 64 KiB, beside the
  definition, is mandatory for every indexed feature, including existing
  ones. Document functions, arguments, units, return values, error/timeout
  behavior, setup and realistic examples. Preserve license notices and
  identify authors/upstream contributions. This README is outside the source
  ZIP; Marketplace links to the official Depot guide.
- **Source ZIP:** 1–64 regular, nonempty files, at most 1 MiB each and 4 MiB
  total ZIP size. No symlinks, executables, arbitrary asset URLs, shell hooks,
  install commands, traversal, directory collisions, ambiguous case or
  reserved Windows names. Use portable ASCII member names (for new IDs,
  at most 200 characters per full path). The validator rejects unknown paths.
  The ZIP isn't extracted as a project tree: the engine handles verified
  source files only under its specific installation rules.

### Choose the kind

| Kind | Permitted members under `files/` | Runtime model |
| --- | --- | --- |
| `helper` | Required `include/pluslib_extensions/<id>/api.hpp`, with optional .h/.hpp beneath that directory or its root LICENSE/NOTICE.md | Header-only. Marketplace installs verified headers; the project's normal C++ build compiles them. No ARM compiler needed to manage headers. |
| `native-additive` | Required `overlay/<id>/include/pluslib/addons/<id>/api.hpp`, other .h/.hpp in that public directory, optional .cpp/.h/.hpp under `overlay/<id>/src/lemlib/addons/<id>/` | Locally compiled into the selected shared LemLib archive using Arm GNU Toolchain 14.3.Rel1 (GCC 14.3.1), with matching headers. |
| `native` | Only the existing three approved built-in overlay inventories | Reserved for those packages; not offered by SDK `init`. |

A helper should own mechanism-specific logic; a native-additive package can
encapsulate general robotics algorithms that require compiled source. New IDs
must be independent and opt-in. Keep source and symbols scoped to the feature;
do not overwrite stock LemLib headers, override another feature, assume another
optional feature is installed or expose unrestricted destination paths. The
engine does not implement arbitrary feature-to-feature dependencies.

For a helper, use e.g. `namespace pluslib_extensions::feature_lift_window`.
For an additive native feature, implement
`namespace lemlib::addons::feature_example_motion` and include its isolated
header in its own .cpp. Clients including `pluslib/api.hpp` may call
`pluslib::addons::feature_example_motion::someFunction(...)`. **Never** reopen
`namespace pluslib` in an implementation: the umbrella aliases the real
`lemlib` namespace. The native engine generates the umbrella and
`PLUSLIB_HAS_<UPPERCASE_ID_WITH_UNDERSCORES>` macros from selected features;
it does not add unrelated features to the build.

## 3. Manifest and release reference

The machine-readable index is a JSON object with exactly two root keys:
`schema` (integer 2) and `features` (object). Feature IDs map to objects
whose keys are stable version strings. A record is keyed by the version,
not a separate version field inside its metadata. The client accepts at most
128 IDs, up to 128 versions per ID, and a 2 MiB manifest.

| Record field | Type and meaning |
| --- | --- |
| `size` | Positive integer: exact number of bytes of the canonical source ZIP, up to 4 MiB. |
| `sha256` | Lowercase SHA-256 hex digest of that entire ZIP. |
| `members` | Object mapping every approved archive path to its exact SHA-256 digest. Members must exactly match the ZIP inventory. |
| `metadata` | Exact declarative object with `kind`, `name`, `description`, `header`, `lemlib_versions`, `kernel_versions`; no `id` here, because the ID is already the parent index key. |
| `motion_compat` | For Gain Scheduling only: the exact Custom Motions version used to develop/test its combined layer. All other records use JSON `null`. |
| `tested_gains` | For Custom Motions only: mapping from explicitly tested gain versions to their precise gain ZIP SHA-256 digests. Otherwise empty object `{}`. |

For example, the following is the actual starting record in
`features["auto-grab"]["0.1.0"]`; it shows how the original helper's three
files and user-facing header are pinned. It is a reference, not a template to
edit in place:

```json
{
  "members": {
    "include/pluslib_extensions/auto-grab/LICENSE": "d7ef7871f68d00e93b9ab6502e7b8ac25cf15758cc901944d27764dc036233cc",
    "include/pluslib_extensions/auto-grab/NOTICE.md": "48e80de76913d82a8715e639070ee641b2d5727773718cac97e08f7960918144",
    "include/pluslib_extensions/auto_grab.hpp": "459d4e2fb7deebfc115d12693df4ba30e71152fe0155998bcf9d1d524a67e4b6"
  },
  "metadata": {
    "description": "Optional distance-based grab trigger with consecutive samples and rearm hysteresis. It issues a request only; your code controls the mechanism.",
    "header": "pluslib_extensions/auto_grab.hpp",
    "kernel_versions": ["4.2.1", "4.2.2"],
    "kind": "helper",
    "lemlib_versions": ["0.5.6"],
    "name": "Auto Grab"
  },
  "motion_compat": null,
  "sha256": "d4e8ed382c59d9fb852b8e54e6512e78184fe94bd83164bda9d4b0a8fe12e771",
  "size": 3835,
  "tested_gains": {}
}
```

Do not hand-compute or hand-edit hashes. Generate this data with the SDK from
the exact reviewed source bytes. The canonical ZIP has lexically sorted paths,
the fixed timestamp 1980-01-01 00:00:00, regular-file metadata, and no
compression. Both the archive digest and each individual member digest are
checked; changing whitespace, line endings or archive metadata can change
the package identity.

### Where clients obtain the bytes

The release asset name is always `<id>-<version>.zip`. The five original
baseline ZIPs are assets of the immutable
[Depot v0.1.0 release](https://github.com/Official-3796B/PlusLib-Depot/releases/tag/v0.1.0).
Every later version, including a brand-new feature's first version, is
published under exactly `feature-<id>-v<version>` in Depot. For example:

```text
Existing baseline: v0.1.0/custom-motions-1.0.0.zip
New Wall Localization version: feature-wall-localization-v1.0.1/wall-localization-1.0.1.zip
New helper first version: feature-lift-window-v0.1.0/lift-window-0.1.0.zip
```

These are tag/asset suffixes of
`https://github.com/Official-3796B/PlusLib-Depot/releases/download/`. URLs are
derived by the client, never supplied by package authors. Keep all older
manifest rows and original release assets. Installed projects can refer to
historical source hashes even when a newer version exists. Clients remember
the verified catalog and refuse removed or altered records; publishing the
same version with different bytes is therefore not a correction strategy.

Protected-main HTTPS authorizes a package: the ZIP itself is not a trust
anchor. Integrity validation is **not** a code safety verdict. A reviewed
C++ package can still be buggy. The team must review code, dependencies,
license, robot behavior and failure modes; no arbitrary contributor-provided
scripts run in the packaging validator.

## 4. SDK command reference

Run these from the Marketplace SDK root. Inspect the current SDK's help for
the exact installed implementation, for example
`python scripts/feature_release.py add --help`. None of these commands tags,
uploads, pushes, modifies a live project or requires PROS CLI.

| Subcommand | Required arguments | Optional arguments / meaning |
| --- | --- | --- |
| `baseline` | `--depot PATH --out PATH` | Rebuild all five baseline ZIPs and their manifest using the **original** Depot v0.1.0 checkout. Refuses any changed baseline bytes. |
| `init` | `--id ID --kind helper\|native-additive --name NAME --description TEXT --out PATH` | Create new `feature.json`, `README.md` draft and a small C++ scaffold under `files/` in an empty directory. |
| `add` | `--id ID --version VERSION --source PATH --out PATH` | Specify `--index PATH` pointing to the current Depot index; for Gain Scheduling, `--motion-compat MOTION_VERSION`; for Custom Motions, repeatable `--with-tested-gain GAIN_VERSION` after compatibility testing. |
| `check` | Supply `--index PATH` for the index to validate | `--prior PATH` checks append-only history; `--verify-tree PATH` reconstructs latest version packages from the entire candidate Depot tree; repeat `--asset PATH` to verify specific ZIPs. |

Always supply the actual Depot index path when staging or checking changes;
do not assume an SDK checkout's default manifest is the live Depot index.

`add --source` accepts the full feature recipe directory
(`feature.json`, `README.md`, `files/`). For an already known feature, it
also supports a directory containing only its exact source member paths,
reusing the last descriptor. Prefer the recipe form: the reviewer can
validate the definition alongside the source. New IDs require explicit
`feature.json`. `add` writes a single feature ZIP and a candidate complete
`feature-manifest.json` in the output directory; it never changes the input
manifest. Output files cannot be replaced with different bytes, so use a
new directory for each candidate revision.

`check` validates the supplied index and immutable baseline pins.
`--prior` additionally checks every historical record remains unchanged;
`--verify-tree` checks each indexed feature has its definition, required README
and a source tree that reproduces its latest artifact byte-for-byte, and
rejects unexplained feature directories. In conjunction with `--prior`, it
permits exactly one new version per changed ID in a candidate tree. It does
not compile or exercise arbitrary contributed C++.

### Reproduce the baseline artifacts

From the SDK root, with the original Depot tag in a **separate** checkout:

```sh
git -c core.autocrlf=false clone --branch v0.1.0 --single-branch https://github.com/Official-3796B/PlusLib-Depot.git ../PlusLib-Depot-baseline
python scripts/feature_release.py baseline \
  --depot ../PlusLib-Depot-baseline --out dist/baseline
python scripts/feature_release.py check \
  --index dist/baseline/feature-manifest.json \
  --asset dist/baseline/custom-motions-1.0.0.zip \
  --asset dist/baseline/gain-scheduling-1.0.0.zip \
  --asset dist/baseline/wall-localization-1.0.0.zip \
  --asset dist/baseline/auto-grab-0.1.0.zip \
  --asset dist/baseline/lift-calibration-0.1.0.zip
```

This is a reproducibility check, not a request to republish any of the five
historical assets. Their exact bytes and records remain unchanged.

## 5. Worked staging lifecycle

### A. Create a new ID (independent helper example)

Choose an unused ID. In a branch of your Depot checkout:

```sh
python scripts/feature_release.py init \
  --id lift-window --kind helper --name "Lift Window" \
  --description "Checks whether a lift reading is inside its calibrated range." \
  --out ../PlusLib-Depot/extensions/lift-window
```

Replace the generated demonstration C++ with the real implementation under
`files/include/pluslib_extensions/lift-window/`. Preserve the entry header
`api.hpp`, and update `README.md` with the actual API and evidence of testing.
Use `feature.json` for the name and description that should appear in Marketplace.
An additive native feature uses the same command with `--kind native-additive`
and the corresponding overlay paths; it additionally needs real ARM build/link
tests.

Save a copy of the current **official-main** index before editing the
candidate index:

```sh
mkdir -p dist/lift-window
cp ../PlusLib-Depot/feature-manifest.json dist/prior-index.json
python scripts/feature_release.py add \
  --index dist/prior-index.json \
  --id lift-window --version 0.1.0 \
  --source ../PlusLib-Depot/extensions/lift-window \
  --out dist/lift-window
python scripts/feature_release.py check \
  --index dist/lift-window/feature-manifest.json \
  --prior dist/prior-index.json \
  --asset dist/lift-window/lift-window-0.1.0.zip \
  --verify-tree ../PlusLib-Depot
cp dist/lift-window/feature-manifest.json ../PlusLib-Depot/feature-manifest.json
```

The tree check requires the whole candidate tree, not just the new directory.
Only copy the verified candidate manifest into Depot after the check succeeds.
Commit the recipe, README, tests and candidate index to your Depot feature
branch and open a pull request. The output ZIP stays a reviewed immutable
release artifact, not an unrelated feature file that changes the Marketplace
engine.

### B. Change an existing feature without touching the others

For this example, assume Wall Localization 1.0.0 remains the latest version
on official-main; select a higher version if the channel has advanced.
Start a clean branch from current official-main and edit only
`extensions/wall-localization/`. Keep the baseline overlay path inventory
exact; new package kinds allow layouts within their own namespaces to evolve,
but the existing three shared-core overlays do not.

```sh
mkdir -p dist
cp ../PlusLib-Depot/feature-manifest.json dist/wall-prior.json
python scripts/feature_release.py add \
  --index dist/wall-prior.json \
  --id wall-localization --version 1.0.1 \
  --source ../PlusLib-Depot/extensions/wall-localization \
  --out dist/wall-1.0.1
python scripts/feature_release.py check \
  --index dist/wall-1.0.1/feature-manifest.json \
  --prior dist/wall-prior.json \
  --asset dist/wall-1.0.1/wall-localization-1.0.1.zip \
  --verify-tree ../PlusLib-Depot
cp dist/wall-1.0.1/feature-manifest.json ../PlusLib-Depot/feature-manifest.json
```

This adds just the new Wall Localization record. It does not change the
versions of Custom Motions, Gain Scheduling, Auto Grab or Lift Calibration.
A subsequent chosen native update may rebuild the shared archive but the
rebuild keeps the other selected source versions pinned.

## 6. Shared-core motion and gain compatibility

Custom Motions and Gain Scheduling overlap in
`include/lemlib/chassis/chassis.hpp` and
`src/lemlib/chassis/chassis.cpp`. The gain package deliberately contains two
complete overlay layouts:

- `overlay/gain-scheduling/`: used when Gain Scheduling is installed without
  Custom Motions. It is written against stock LemLib.
- `overlay/gain-scheduling-after-motion/`: combined variant, applied after the
  selected Custom Motions overlay when both are installed.

The compiler uses the appropriate variant for the selected features. The
gain record's `motion_compat` names the motion version used for the combined
variant. Both original packages are 1.0.0, so the original gain artifact is
compatible with motion 1.0.0. Other combinations must be deliberately tested.

A **gain-only update** must include both reviewed variants. If the new gain
works with the current motion 1.0.0, stage it with:

```sh
python scripts/feature_release.py add \
  --index dist/prior-index.json --id gain-scheduling --version 1.0.1 \
  --source ../PlusLib-Depot/extensions/gain-scheduling \
  --motion-compat 1.0.0 --out dist/gain-1.0.1
```

A **motion-only update** that does **not** change files overwritten by
the combined gain layer can retain existing gain versions, after compiling
and testing that exact pair. For example, if you validated motion 1.0.1
with gain 1.0.0, stage:

```sh
python scripts/feature_release.py add \
  --index dist/prior-index.json --id custom-motions --version 1.0.1 \
  --source ../PlusLib-Depot/extensions/custom-motions \
  --with-tested-gain 1.0.0 --out dist/motion-1.0.1
```

Repeat `--with-tested-gain VERSION` only for additional verified exact gain
versions. The SDK resolves each named gain record to its ZIP digest, checks
that shared motion source bytes still match the original motion version
that gain was composed against, and rejects stale or invented compatibility
pins. A valid pin is a necessary integrity condition, not a substitute for
actual compile/link and behavior tests.

If shared files changed, produce and test a new gain combined variant built
against the new motion. Stage the motion version first into one output
directory; pass its candidate manifest as `--index` for the new gain version,
with `--motion-compat` set to the new motion version and a different output
directory. Use the last candidate manifest with **both** records and verify
both ZIPs against it. Publish both verified assets before advancing the
protected index. Do not claim compatibility with an old artifact if a
shared file would erase new behavior.

When both features are installed, the user must select compatible updates
explicitly. The client refuses an incompatible pair rather than silently
updating/removing another feature. If only one is installed, the other will
not be installed automatically. Wall Localization and the two original game
helpers have no such shared-layer pairing.

## 7. Tests and review before a release

### A. Metadata, package and reproducibility

The SDK's checks establish exact source inventory and version history,
not behavioral correctness. For every candidate:

1. Run the complete-tree check and verify the generated ZIP against the
   candidate index; retain the console output/digest and original prior index.
2. Check every file is appropriate to the feature kind, authored or licensed
   and necessary for the implementation. Preserve existing credits.
3. Review ABI/API changes, units, numeric bounds, default behavior, cancellation
   and failure handling. Test the feature with optional siblings absent.
4. Independently regenerate the exact source artifact after reviewing. A
   byte-level difference means a new candidate must be reviewed.

### B. Native compile/link (no PROS CLI)

Use throwaway stock LemLib 0.5.6 projects with V5 kernels 4.2.1 and 4.2.2,
Arm GNU Toolchain 14.3.Rel1 (GCC 14.3.1; executable `arm-none-eabi-g++`),
and for a normal project build, GNU Make. Do not upload firmware or run an
unreviewed project's scripts. From a trusted SDK checkout the
[`scripts/test_project.py`](https://github.com/Official-3796B/PlusLib-Marketplace/blob/v0.5.0/scripts/test_project.py)
script creates fixtures directly from the SHA-pinned official kernel and
LemLib archives (uses curl if ZIPs are missing), without invoking PROS CLI:

```sh
python scripts/test_project.py 4.2.1 dist/robot-421 --downloads dist/vendor-zips
python scripts/test_project.py 4.2.2 dist/robot-422 --downloads dist/vendor-zips
```

Set `PLUSLIB_TEST_DEPOT` to the separate original Depot v0.1.0 source
checkout above (or its verified ZIP assets). The trusted SDK provides
regression fixtures that verify the historical native combinations and the
independent-source update engine:

```sh
PLUSLIB_TEST_DEPOT=../PlusLib-Depot-baseline \
  python scripts/verify_ondemand_arm.py --kernel-zips dist/vendor-zips \
    --compiler /absolute/path/to/arm-none-eabi-g++
PLUSLIB_TEST_DEPOT=../PlusLib-Depot-baseline \
  python tests/check_native_feature_update_arm.py --stock dist/robot-421 \
    --compiler /absolute/path/to/arm-none-eabi-g++
PLUSLIB_TEST_DEPOT=../PlusLib-Depot-baseline \
  python tests/check_native_feature_update_arm.py --stock dist/robot-422 \
    --compiler /absolute/path/to/arm-none-eabi-g++
```

On Windows set the environment variable in your shell and use the actual
toolchain executable path; the shell assignment syntax above is POSIX.
The first script tests the eight original three-feature configurations
including stock, on each kernel, by compiling and linking real ARM
firmware. Its repeatable `--mask` option selects combinations (bit 1 =
Custom Motions, bit 2 = Gain Scheduling, bit 4 = Wall Localization).
The second script exercises a synthetic independent wall update and a
synthetic new additive native ID with compiled symbols, unselected version
pins and stock restoration. Neither is a test of your **specific** changed
algorithm.

For a proposed feature, adapt the trusted SDK's
[`tests/check_native_feature_update_arm.py`](https://github.com/Official-3796B/PlusLib-Marketplace/blob/v0.5.0/tests/check_native_feature_update_arm.py)
fixture to its exact staged record and ZIP. It demonstrates a **test-only**
private source cache seeded with local bytes through the verifier
(`feature_registry.ensure` under a mocked download), rather than a public
client accepting arbitrary local packages. In a separate disposable test
process, load your candidate with `feature_registry.parse_index`, seed the
exact reviewed packages in an isolated store, and install via the same
`native.transaction(..., install_version=...)` or
`native.update_versions(...)` engine used by Marketplace. Ensure unchanged
selected native versions are also available; deliberately test supported
composition pairs. Compile a consumer of the actual public API, link with
the real V5 ARM kernel, and include a symbol or code path from your changed
implementation. Use the equivalent header-only transaction tests for helper
packages. Never patch TLS, trust endpoints or private source-store settings
in a distributed client to install drafts.

For each kernel and relevant selection, include:

- A stock → selected feature install; the feature API compiles, links and
  behaves as intended. Keep unrelated source files/registry settings intact.
- Old version → new version; public calls work with the new behavior and
  unselected feature version/hash pins remain exact.
- Remove one feature with other selected features present, then remove all;
  compare the original managed stock headers/archive byte-for-byte.
- Interrupted transaction recovery, a deliberately locally edited managed
  file (must be refused), a tampered package (must be refused), incompatible
  motion/gain selection (must be refused), and an offline cache hit/miss.
- Tests of the feature's real algorithm, not just linkage; include boundary
  cases and measured runtime behavior on appropriate safe fixtures.

Compilation verifies compatibility, not correct behavior on a robot. Clearly
label host tests, simulation and actual physical measurements. Do not claim
physical robot testing from these automated fixtures, or that publication
implies permission to use a feature in any specific competition.

### C. Depot CI and contributor authorization

Open a Depot pull request with sources, definition, README, new manifest
record, tests/commands, intended public API and license/attribution. The
owner-pinned validation workflow
(`.github/workflows/validate-depot.yml`) reads the candidate as **data**,
using a separate commit-pinned Marketplace SDK checkout:

```sh
python trusted-sdk/scripts/feature_release.py check \
  --index candidate/feature-manifest.json \
  --prior base/feature-manifest.json --verify-tree candidate
```

Use read-only `contents` permissions, `pull_request`, and no publishing
credentials. Do not execute scripts from a pull request with elevated
permissions. Other contributors need the owner's approval; do not publish
a new asset, change a branch rule, edit historical records or approve your
own work by switching identities. See [contributor.md](contributor.md).

## 8. Owner release sequence (publish after approval)

This is an owner/authorized release-maintainer operation, not a contributor
step. Use the Official-3796B account and preserve the repository's protected
main policy. A source ZIP must be publicly available and independently
verified **before** the production manifest references it.

1. **Review and rebase.** Confirm the accepted source/API, documentation,
   compatibility and test evidence. Fetch the actual official-main index;
   if it changed since preparation, regenerate against it so other
   contributions and old pins are not lost. Review the resulting full
   append-only diff. Keep the candidate source and index together.
2. **Stage exact bytes.** From the reviewed source revision with an independently
   verified trusted SDK, use `add` and `check --prior --verify-tree --asset`.
   Store the exact ZIP and candidate index until publication completes.
   For multiple deliberately compatible feature releases, use a combined
   candidate index and verify every asset.
3. **Publish the feature asset first.** Create the feature release under
   the exact tag and asset name; target the reviewed immutable commit that
   is accessible in the owner repository. Do not tag an unrelated main
   revision. Use release notes that describe the user-facing changes.
   Example for the reviewed Wall Localization artifact:

   ```sh
   gh release create feature-wall-localization-v1.0.1 \
     dist/wall-1.0.1/wall-localization-1.0.1.zip \
     --repo Official-3796B/PlusLib-Depot --target <reviewed-commit-sha> \
     --title "Wall Localization 1.0.1" --notes-file <release-notes-file> \
     --latest=false
   ```

   Replace the two angle-bracket placeholders with the actual commit and
   release-notes file before running the command. Do not replace an old
   asset or tag, use `--clobber`, or mark this feature-only release as the
   latest app. The original Depot v0.1.0 baseline release is left intact.
4. **Read back the published bytes.** Verify what users can actually
   download, not only the local ZIP:

   ```sh
   mkdir -p dist/verified-wall-1.0.1
   gh release download feature-wall-localization-v1.0.1 \
     --repo Official-3796B/PlusLib-Depot \
     --pattern wall-localization-1.0.1.zip --dir dist/verified-wall-1.0.1
   python scripts/feature_release.py check \
     --index dist/wall-1.0.1/feature-manifest.json \
     --prior dist/wall-prior.json \
     --asset dist/verified-wall-1.0.1/wall-localization-1.0.1.zip
   ```

   If size, ZIP digest or member verification fails, stop. Do not authorize
   a damaged or unreviewed artifact in the production index. If the reviewed
   intended release bytes already became public under a version incorrectly,
   repair with a fresh increasing version instead of reusing that version.
5. **Authorize via protected main.** Only after all the assets are published
   and verified, merge/push the reviewed source, docs and append-only candidate
   index using the normal owner-authorized process. Keep CI verification
   enabled. Verify the live protected-main index and downloads agree.
   Merely uploading a feature release does not offer it to clients. Merely
   merging a manifest before an asset exists would offer a broken update.
6. **Smoke-test discovery and application.** In the released Marketplace,
   refresh the Depot with **Check for updates**. For a new ID it should
   appear without updating the desktop engine; install it only after
   selecting a disposable project. For a changed version, select a project
   with an earlier version, ensure the available update and affected
   feature are shown, approve that feature, and verify its installed
   version changes while others stay pinned. Clean/rebuild and test removal.
   Leave the unrelated Marketplace application release and
   `update-manifest.json` unchanged.

## 9. User-facing feature updates and recovery

A new feature is optional and not installed by Check for updates.
Discovery refreshes the verified catalog. With a selected compatible
project, an installed feature can be updated to a newer compatible version.
The same workflow is available in the CLI (run these from the robot project
or supply `--project PATH`):

```sh
pluslib check-updates
pluslib list
pluslib info wall-localization
pluslib update wall-localization --dry-run
pluslib update wall-localization
pluslib status
```

To update mutually compatible motion and gain releases together, explicitly
name both installed features, for example
`pluslib update custom-motions gain-scheduling --dry-run` before the actual
update. This is not a command to install an unselected add-on. A new ID is
installed instead with `pluslib install ID --dry-run`, then
`pluslib install ID` after reviewing the preview. In the desktop app, use
the **installed feature** section of Check for updates, tick only the
desired features, and approve the feature preview. App updates use their
own separate confirmation and restart.

Selected native features rebuild one matching LemLib archive locally.
Unselected installed features keep their exact source versions and hashes.
Updates target the latest authorized versions from the online index, not an arbitrary version selector. All selected native changes are composed in one atomic profile transaction. Header-only helpers update their own managed files without compiling native
code, and each helper has its own journal. A later failure can leave earlier explicitly selected units applied; inspect `pluslib status --project PATH` and `pluslib recover --project PATH` when prompted. The engine validates project files before replacing them; it refuses
unexpected local edits rather than silently overwriting them. Uncached
verified source packages may be downloaded during these operations; no
project files are meant to change in a dry-run. Rebuild your robot project
with its normal build tool afterward. Marketplace does not run PROS CLI or
upload firmware.

Project receipts and recovery journals preserve selected version/hash pins
and managed before/after file identity. An interrupted installation can be
recovered with the matching Marketplace transaction format; in the CLI use
`pluslib recover --project PATH` or the app's recovery action. Do not delete
receipts/journals or edit hashes to force a transaction. If a prior exact
source version is needed on another computer, the official historical
artifact must remain available. Removing the last native feature restores
the engine's pinned stock LemLib headers and archive.

Rollback of a **failed installation** is not an arbitrary public
version-downgrade feature. For an already published but defective feature,
retain the old source and publish a corrected, higher version after review;
never erase or modify the historical manifest row or substitute archive
bytes. The project's trusted backup and transaction recovery are distinct
from the publisher's append-only release policy.

For changes outside the supported format (new plugin kinds, new shared-core
paths, another kernel or LemLib version, different install semantics), a
separately reviewed Marketplace engine release is necessary. Most isolated
new features and version bumps within the current SDK do not require it.
