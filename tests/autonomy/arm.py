"""Isolated SDK verification. Use the pinned SDK and unmodified test_project.py fixtures."""
import argparse
import os
from pathlib import Path
import shutil
import sys
import tempfile
from unittest.mock import patch

here = Path(__file__).resolve().parent
repo = here.parents[1]
parser = argparse.ArgumentParser()
parser.add_argument("sdk", type=Path)
parser.add_argument("stock", type=Path)
parser.add_argument("baseline", type=Path, help="Unmodified Depot 1.0.0 wall source checkout")
mode = parser.add_mutually_exclusive_group()
mode.add_argument("--mixed-only", action="store_true")
mode.add_argument("--single-only", action="store_true")
args = parser.parse_args()
sys.path.insert(0, str(args.sdk.resolve()))
from pluslib_extensions_cli import compiler as c, feature_registry as ch, native

index = ch.parse_index((repo / "feature-manifest.json").read_bytes())
wall = "wall-localization"
addons = ["motion-profile", "ramsete", "stall-recovery", "mcl", "drive-telemetry"]


def snapshot(p):
    return {q.relative_to(p): native.hash_file(q) for q in p.rglob("*") if q.is_file()}


def seed(slug, old=False):
    folder = (args.baseline if old else repo) / "extensions" / slug / "files"
    raw = ch.canonical_zip({f.relative_to(folder).as_posix(): f.read_bytes()
                            for f in folder.rglob("*") if f.is_file()})
    version = "1.0.0" if old else ch.latest(index, slug)
    with patch.object(ch.updater, "download", return_value=raw):
        ch.ensure(index, slug, version)
    with patch.object(ch.updater, "download", side_effect=AssertionError("offline")):
        ch.ensure(index, slug, version)
    return version


def link(project, selected):
    inc = project / "include"
    for slug in addons:
        assert (inc / f"pluslib/addons/{slug}/api.hpp").exists() == (slug in selected)
    with tempfile.TemporaryDirectory() as d:
        build = Path(d).resolve()
        for name in ("include", "firmware"):
            shutil.copytree(project/name, build/name)
        flags = ["-DTEST_" + s.upper().replace("-", "_") for s in selected]
        shutil.copyfile(here/"consumer.cpp", build/"sample.cpp")
        if set(addons + [wall]) <= set(selected):
            shutil.copyfile(repo/"examples"/"autonomy.hpp", build/"autonomy.hpp")
            shutil.copyfile(repo/"examples"/"v5.hpp", build/"v5.hpp")
            flags.extend(["-DTEST_EXAMPLE", "-DTEST_V5"])
        (build/"stamp.c").write_text('const int _PROS_COMPILE_TIMESTAMP_INT=0; const char *const _PROS_COMPILE_TIMESTAMP="test", *const _PROS_COMPILE_DIRECTORY="test";\n')
        env = c._env(exe.parent)
        c._run([exe,*c.FLAGS,"-iquote","include",*flags,"-c","sample.cpp","-o","sample.o"],build,env)
        c._run([c._tool(exe,"gcc"),*c.FLAGS[:6],"-c","stamp.c","-o","stamp.o"],build,env)
        libs = sorted(str(q.relative_to(build)) for q in (build/"firmware").glob("*.a"))
        c._run([exe,*c.FLAGS[:6],"-nostdlib","sample.o","stamp.o",
                "-Wl,-Tfirmware/v5.ld,--gc-sections,-u,qa_link,--start-group",*libs,"-lgcc","-lstdc++",
                "-Wl,--end-group,-Tfirmware/v5-common.ld,--no-warn-rwx-segments","-o","test.elf"],build,env)
        elf = (build/"test.elf").read_bytes()
        assert elf[:7]==b"\x7fELF\x01\x01\x01" and elf[18:20]==b"\x28\x00"
        assert " qa_link" in c._run([c._tool(exe,"nm"),"test.elf"],build,env)
        print("Linked", args.stock.name, selected, len(elf), flush=True)


with tempfile.TemporaryDirectory() as tmp, patch.object(ch, "_store_dir", return_value=Path(tmp)/"private"):
    project = Path(tmp).resolve()/"robot"
    os.environ.setdefault("PLUSLIB_CACHE_DIR", str(Path(tmp)/"compiler"))
    shutil.copytree(args.stock, project)
    (project/"src/team.cpp").write_text("// Unrelated robot code\n")
    baseline = snapshot(project)
    assert native.transaction(project) == set()
    exe = c.discover_compiler(None, _exclude=project)
    def install(slug, old=False):
        ver = seed(slug, old)
        native.transaction(project, slug, install_version=ver, compiler_path=exe)
        assert native.installed_versions(project)[slug] == ver

    def remove(slug):
        native.transaction(project, slug, remove=True, compiler_path=exe)

    if not args.mixed_only:
        # Exercise the SDK transport verifier, ownership checks, and journal repair
        # against real candidate data, exclusively in this disposable copy.
        slug = "ramsete"
        version = ch.latest(index, slug)
        with patch.object(ch.updater, "download", side_effect=OSError("offline")):
            try:
                ch.ensure(index, slug, version)
            except OSError:
                pass
            else:
                raise AssertionError("Uncached offline request succeeded")
        with patch.object(ch.updater, "download", return_value=b"bad"):
            try:
                ch.ensure(index, slug, version)
            except ch.Error:
                pass
            else:
                raise AssertionError("Accepted a bad source package")
        assert snapshot(project) == baseline
        seed(slug)
        native.transaction(project, slug, dry=True, install_version=version, compiler_path=exe)
        assert snapshot(project) == baseline
        real_write = native.write_set

        def power_loss(*a, **kw):
            real_write(*a, **kw)
            raise SystemExit("test interruption after write")

        with patch.object(native, "write_set", side_effect=power_loss):
            try:
                install(slug)
            except SystemExit as exc:
                assert str(exc) == "test interruption after write"
            else:
                raise AssertionError("Expected interruption")
        assert (project/native.PENDING).exists()
        native.transaction(project, recover=True)
        assert snapshot(project) == baseline
        print("PASS offline miss, corrupt download, dry run and interruption recovery",flush=True)
        for slug in addons + [wall]:
            install(slug)
            assert set(native.installed_versions(project)) == {slug}
            installed = snapshot(project)
            install(slug)
            assert installed == snapshot(project)
            if slug == "ramsete":
                header = project/"include/pluslib/addons/ramsete/api.hpp"
                original = header.read_bytes()
                header.write_bytes(original+b"// team edit\n")
                edited = snapshot(project)
                try:
                    remove(slug)
                except native.MarketplaceError:
                    pass
                else:
                    raise AssertionError("Uninstall accepted a local edit")
                assert snapshot(project) == edited
                header.write_bytes(original)
                print("PASS edited header preserved",flush=True)
            link(project, [slug])
            remove(slug)
            assert snapshot(project) == baseline
            print("Restored stock", slug, flush=True)
    if args.single_only:
        sys.exit(0)
    mixed = ["custom-motions", "gain-scheduling", wall, *addons]
    for slug in mixed:
        print("Installing", slug, flush=True)
        install(slug, old=(slug == wall))
    before = native.installed_versions(project)
    native.update_versions(project, {wall:seed(wall)}, compiler_path=exe)
    assert native.installed_versions(project) == {**before, wall:"1.1.0"}
    link(project, mixed)
    for slug in reversed(mixed):
        remove(slug)
    assert snapshot(project) == baseline
    print("PASS mixed upgrade and byte-exact stock restore", args.stock, flush=True)
