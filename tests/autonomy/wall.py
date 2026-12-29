"""Run the pinned SDK's real odometry tests plus mask/covariance assertions."""
from pathlib import Path
import shutil
import sys
import subprocess
import tempfile

sdk,stock = [Path(p).resolve() for p in sys.argv[1:]]
sys.path.insert(0,str(sdk))
from pluslib_extensions_cli import compiler as c
root = Path(__file__).resolve().parents[2]
with tempfile.TemporaryDirectory() as d:
    tree = Path(d)/"tree"
    for name, data in c._read_inputs(["base/"], c.verify_bundle()).items():
        dest = tree / name[5:]
        dest.parent.mkdir(exist_ok=True, parents=True)
        dest.write_bytes(data)
    shutil.copytree(stock/"include/pros",tree/"include/pros",dirs_exist_ok=True)
    shutil.copytree(root/"extensions/wall-localization/files/overlay/wall-localization",tree,dirs_exist_ok=True)
    fixture = Path(d)/"fixture"
    shutil.copytree(sdk/"tests/wall",fixture)
    test = fixture/"distance_checks.cpp"
    code = test.read_text()
    assert "int main() {" in code
    code = code.replace("int main() {","int main() {\n    assert(!setWallSensorMask(1));")
    test.write_text(code[:code.rindex("}")] + """
    const auto wallBefore = getWallStats();
    assert(wallBefore.activeMask == 1 && wallBefore.sigmaX>0 && wallBefore.sigmaY>0 && wallBefore.sigmaHeading>0);
    assert(setWallSensorMask(0) && !setWallSensorMask(16));
    assert(getWallStats().sigmaY == wallBefore.sigmaY && getWallStats().activeMask==0);
    int readsBefore=sim::reads;
    step();
    assert(sim::reads==readsBefore && getWallStats().accepted==wallBefore.accepted);
    assert(setWallSensorMask(15) && getWallStats().activeMask==1);
    step();
    assert(sim::reads==readsBefore+1);
    disableWallLocalization();
    assert(getWallStats().sigmaY<0);
    cfg.mode=WallMode::Reset;
    assert(enableWallLocalization(cfg) && getWallStats().sigmaHeading<0);
    puts("PASS sensor selection, preserved covariance and EKF uncertainty");
}
""")
    subprocess.run([sys.executable,fixture/"run_wall.py",tree],check=True)
