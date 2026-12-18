"""Print only the reviewed FRootBed definition for CheckRootBed.cpp.

Requires local Core history. No checkout or working tree mutation.
"""
import hashlib
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[3]
MEADOW = "54f2f0971f11340b951a86d611d28245e5d23d5b"


def source():
    def git(*args):
        return subprocess.check_output(["git","--no-replace-objects","cat-file",*args,MEADOW],
                                       cwd=ROOT,timeout=10)
    size = int(git("-s"))
    if not 0 < size <= 131072:
        raise ValueError("Meadow size")
    data = git("blob")
    if len(data)!=size or hashlib.sha1(b"blob %d\0"%size + data).hexdigest()!=MEADOW:
        raise ValueError("Meadow contents")
    start = data.index(b"\nstruct FRootBed\n{")+1
    end = data.index(b"\n};\n",start)+4
    return data[start:end]


if __name__ == "__main__":
    sys.stdout.buffer.write(source())
