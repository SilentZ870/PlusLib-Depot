# Autonomy validation

Run from the Depot root. Use the SDK revision pinned by this Depot's CI, `6499e809267c73a4751894a1a0851cfffb9b94b3` for these tests. Use a clean sibling checkout named `marketplace-sdk`. The Python scripts use only the standard library and the pinned SDK. Review tests before running them. No upload or live V5 connection is needed.

## Host behavior

```sh
python3 tests/autonomy/host.py
```

Use Python 3.9+ and a C++23 compiler with AddressSanitizer and UndefinedBehaviorSanitizer. Set CXX to the compiler executable if needed. The five isolated implementations are compiled directly. The test steps the same command loop as the example with a no-slip, lagged differential-drive model.

The checks cover forward and reverse planning, braking before a bend, invalid paths, feedforward, command limits, angle wrapping, dwell, timeout across clock wrap, stall and retry decisions, canceled and disabled motion, MCL observability, masked and stale samples, bounded logging, concurrent FIFO transfers and a CSV fit. The first synthetic corner finishes at 4370 ms with 0.636 inch XY error. The simulated 610 ms block clears after one retry and finishes at 4670 ms with 0.686 inch error. The fitter recovers a 30 ms lag. The fitted model finishes with about 0.63 inch error. These values are illustrative for this simulated drivetrain. [Capture and fit a real CSV](../../tools/drive-telemetry/README.md) before comparing your own setup.

## Reproduce candidate packages

Use a checkout of the original Depot at the reviewed base revision for the prior manifest and the Wall Localization 1.0.0 fixture. An already published package must never be re-added at the same version. For this proposal, create a new temporary staging directory and build from the original index. In the following shell commands the starting directory is the candidate Depot checkout.

```sh
set -eu
repo="$PWD"
stage="$(mktemp -d)"
mkdir "$stage/prior"
git archive 661e051 | tar -xf - -C "$stage/prior"
cd ../marketplace-sdk
test "$(git rev-parse HEAD)" = 6499e809267c73a4751894a1a0851cfffb9b94b3
idx="$stage/prior/feature-manifest.json"
set --
for id in motion-profile ramsete stall-recovery mcl drive-telemetry wall-localization; do
    v=0.1.0
    if [ "$id" = wall-localization ]; then v=1.1.0; fi
    python3 scripts/feature_release.py add --index "$idx" --id "$id" --version "$v" \
        --source "$repo/extensions/$id" --out "$stage/$id"
    idx="$stage/$id/feature-manifest.json"
    set -- "$@" --asset "$stage/$id/$id-$v.zip"
done
cmp "$idx" "$repo/feature-manifest.json"
python3 scripts/feature_release.py check --index "$idx" --verify-tree "$repo" \
    --prior "$stage/prior/feature-manifest.json" "$@"
```

For future releases follow [the owner release process](../../FEATURE_RELEASES.md) with the current official main index and fresh increasing versions. Never distribute staging archives or install them in a live project.

## Real ARM transactions and links

Continue in the same shell in the pinned SDK checkout. Place the verified Arm GNU 14.3.1 compiler on PATH or set PLUSLIB_ARM_COMPILER to its absolute executable path. These builds can take several minutes. The SDK fixture script verifies the downloaded LemLib and PROS archives by their pinned digests.

```sh
python3 "$repo/tests/autonomy/discovery.py" "$PWD"
export PLUSLIB_TEST_DEPOT="$stage/prior"
export PLUSLIB_CACHE_DIR="$stage/build-cache"
for suite in native_feature_updates feature_registry ondemand_compiler marketplace_cli; do
    python3 -m unittest discover -s tests -p "test_$suite.py"
done
for kernel in 4.2.1 4.2.2; do
    python3 scripts/test_project.py "$kernel" "$stage/stock-$kernel" --downloads "$stage/downloads"
    python3 "$repo/tests/autonomy/arm.py" "$PWD" "$stage/stock-$kernel" "$stage/prior"
done
python3 "$repo/tests/autonomy/wall.py" "$PWD" "$stage/stock-4.2.1"
```

The wall harness layers the approved inventory over the verified SDK base and runs the SDK's odometry fixture with extra checks for mask and uncertainty reporting. It exercises synthetic sensor inputs on the host. On the 50-inch approach, error fell from 3 inches to 0.294 inch.

The ARM harness works in temporary copies, verifies canonically rebuilt packages against the candidate index and uses a private test-only store. Test transport supplies source bytes without changing the SDK or its trust settings. The checks include an offline miss and hit, bad download, a preview, interrupted transaction recovery, an edited managed header, standalone installs and reinstalls, both existing motion overlays, all five new features and a wall-only upgrade from 1.0.0 to 1.1.0. Link tests retain actual symbols via qa_link and inspect the ARM ELF. The harness compares the final project file hashes against the original, including unrelated user code. Optional flags `--single-only` and `--mixed-only` divide the runs.

There have been no physical drivetrain, live V5 serial, real sensor or field tests for this candidate. Check sensor offsets and signs, wheel slip, heading convention, data loss under load, actual settle times and independent endpoint errors before competition. The installer does not perform those tests.
