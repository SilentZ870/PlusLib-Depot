"""Check Marketplace discovery with a candidate catalog in a disposable store."""
from pathlib import Path
import sys
import tempfile
from unittest.mock import patch

repo = Path(__file__).resolve().parents[2]
sdk = Path(sys.argv[1]).resolve()
sys.path.insert(0, str(sdk))
from pluslib_extensions_cli import feature_registry as registry, feature_updates

with tempfile.TemporaryDirectory() as tmp, patch.object(registry, "_store_dir", return_value=Path(tmp)/"features"):
    prior = registry.cached_index()
    with patch.object(registry.updater, "download", return_value=(repo/"feature-manifest.json").read_bytes()) as get:
        installed, cards = feature_updates.discover(None)
        assert installed is None and get.call_count == 1
    index = registry.cached_index()
    assert set(cards) - set(prior) == {"ramsete", "motion-profile", "stall-recovery", "mcl", "drive-telemetry"}
    for name in set(cards) - set(prior):
        assert cards[name]["kind"] == "native-additive"
        assert cards[name]["header"] == f"pluslib/addons/{name}/api.hpp"
        assert registry.latest(index, name) == "0.1.0"
        assert (repo/"extensions"/name/"README.md").is_file()
    assert registry.latest(index, "wall-localization") == "1.1.0"
    assert registry.descriptors() == cards
    assert not list(Path(tmp).rglob("*.pin"))
    print("PASS five add-on cards and Wall Localization update, no plugin sources fetched")
