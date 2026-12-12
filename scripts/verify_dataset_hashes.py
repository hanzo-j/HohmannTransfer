"""Verify the seven research datasets against the original archive.
Run from the root of the simulation Git repository.
Checks both working files and staged Git blobs; does not modify any files.
"""
import hashlib
from pathlib import Path
import subprocess
import sys

EXPECTED = {'data/convergence/earth_mars.csv': 'acde0af8693555c5a0da8ef764518c00fcf40a56f8794cf57b667eefad865286', 'data/planetary/all_transfers.csv': '5f7c786eb9cab165368f7260f4f3ac0a5eba2d9ac67e3914ddf76b6aa88030dd', 'data/sensitivity/burn_angle.csv': '54ca9e474ba7d01d2fb828c1fcc52fe8dac278ac6eccdc4ae3efbf7ce8cdfb4d', 'data/sensitivity/burn_magnitude.csv': '9ceb7ee9368f8f1ac13fec76a92c265581550e1410820e4fdb4de90ca91bafe0', 'data/sensitivity/coupled_burn.csv': 'aac620c59d307b1c0aac6af94056fceaa909153936af06f19daeedcff2330171', 'data/sensitivity/phase_offset.csv': '1c5c0bac54938001c6fee9a34f625e8d83dcaebe33d51ab96021970152fbfcca', 'data/validation/baseline.csv': 'ff59700bbe0d53d0df94bd8c68dd3f0ee121ded743cd277b6af03da63e0a1978'}

def sha256(data):
    return hashlib.sha256(data).hexdigest()

passed = 0
for name, expected in EXPECTED.items():
    path = Path(name)
    working = sha256(path.read_bytes()) if path.is_file() else None
    result = subprocess.run(["git", "show", ":" + name], capture_output=True)
    staged = sha256(result.stdout) if result.returncode == 0 else None
    ok = working == staged == expected
    passed += ok
    print(f"{'PASS' if ok else 'FAIL'}  {name}")
    if not ok:
        print(f"  Expected: {expected}")
        print(f"  Working:  {working}")
        print(f"  Staged:   {staged}")
print(f"\nVerified: {passed}/{len(EXPECTED)} datasets")
sys.exit(0 if passed == len(EXPECTED) else 1)
