"""Exercise the package stamp and UI source for two independently pinned builds."""
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/"Tools"))
import Package


def check(compiler=None):
    first = dict(id=140, sha="ab0123cd" * 5)
    other = dict(id=141, sha="12fe4567" * 5)
    for bad in (dict(first, id=True), dict(first, id=0), dict(first, sha="a"*39),
                dict(first, sha="b"*39+'"')):
        try:
            Package.build_header(bad)
        except ValueError:
            continue
        raise AssertionError("invalid request accepted")
    for job in (first, other):
        title = f"Build {job['id']}"
        rev = job["sha"][:8]
        header = Package.build_header(job)
        assert f'Title = TEXT("{title}")' in header
        assert f'Revision = TEXT("{rev}")' in header
        log = f"[0]LogTemp: Display: GENESIS_BUILD {title} revision={rev}\r\n"
        assert Package.matches_build(log, job)
        for mismatch in ("", log+log, log.replace(title, "Editor preview"),
                         log.replace(rev, "bad"), log.replace(title, title+"0")):
            assert not Package.matches_build(mismatch, job)
    assert not Package.matches_build(log, first)
    print("PASS two distinct builds, missing, stale, duplicated and malformed identities")
    if not compiler:
        return
    with tempfile.TemporaryDirectory() as d:
        root = Path(d)
        source = root/"Source/UnwrittenLands"
        source.mkdir(parents=True)
        intermediate = root/"Intermediate"
        intermediate.mkdir()
        (source/"RunningBuild.h").write_bytes((ROOT/"Source/UnwrittenLands/RunningBuild.h").read_bytes())
        for job, title, rev in ((None,"Editor preview","Unnumbered"),
                                (first,"Build 140","ab0123cd"), (other,"Build 141","12fe4567")):
            if job:
                (intermediate/"GenesisBuild.h").write_text(Package.build_header(job))
            (source/"Probe.cpp").write_text(f"""
#define TEXT(x) L##x
#define WITH_EDITOR {int(job is None)}
#include "RunningBuild.h"
constexpr bool Equal(const wchar_t* a, const wchar_t* b)
{{
    while (*a && *a==*b) {{ ++a; ++b; }}
    return *a==*b;
}}
static_assert(Equal(Genesis::RunningBuild::Title,L"{title}"));
static_assert(Equal(Genesis::RunningBuild::Revision,L"{rev}"));
""")
            subprocess.run([compiler,"/nologo","/Zs","/WX","/std:c++20","Probe.cpp"],cwd=source,check=True)
            print("PASS", title, rev)


if __name__ == "__main__":
    check(*sys.argv[1:])
