"""Compile all five isolated implementations. Optionally export the simulation to a new CSV."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument("trace",type=Path,nargs="?",help="New CSV for simulated drive")
parser.add_argument("--profile",type=Path,help="Wheel response profile from telemetry.py --fit")
args = parser.parse_args()
here = Path(__file__).resolve().parent
root = here.parents[1]
flags = ["-std=c++23","-pthread","-Wall","-Wextra","-Werror","-O1","-g",
         "-fsanitize=address,undefined","-fno-omit-frame-pointer"]
for slug in ["motion-profile","ramsete","mcl","stall-recovery","drive-telemetry"]:
    path = root/"extensions"/slug/"files/overlay"/slug
    flags.extend(["-I"+str(path/"include"),path/"src/lemlib/addons"/slug/(slug+".cpp")])
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp)/"checks"
    csv = args.trace if args.trace else Path(tmp)/"corner.csv"
    if csv.exists():
        raise FileExistsError(csv)
    profile = Path(tmp)/"fit.profile"
    subprocess.run([os.environ.get("CXX","c++"),*flags,here/"checks.cpp","-o",exe],check=True)
    if args.profile:
        subprocess.run([exe,csv,args.profile],check=True,timeout=60)
        sys.exit(0)
    subprocess.run([exe,csv],check=True,timeout=60)
    subprocess.run([sys.executable,root/"tools/drive-telemetry/telemetry.py",csv,"--width","12","--fit",profile],check=True)
    lag,left,right,width = map(float,profile.read_text().split())
    assert abs(lag-.03)<.002 and max(abs(left-1),abs(right-1))<.01 and width==12
    subprocess.run([exe,Path(tmp)/"repeat.csv",profile],check=True,timeout=60)
