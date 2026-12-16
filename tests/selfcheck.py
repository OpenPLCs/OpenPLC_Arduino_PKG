"""Every board-package test that needs no board. Run it after every change.

    python tests/selfcheck.py          P3, P19, P4, P15, T2-21, T3-07..T3-12, T3-22, T3-24, T3-25
    python tests/selfcheck.py --full   the same, plus P5 (about 45 minutes)

Needs: arduino-cli (PATH or ARDUINO_CLI, plus ARDUINO_CLI_CONFIG for the IDE's
bundled one), the board package installed in the IDE, cmake and a host C/C++
compiler for the CTest cases (T2-21, T3-xx). A missing tool is reported as SKIP by name, never as PASS.
Paths and variables: tests/_common.py.

Every run writes its result, dated and with this repo's commit, to
Output/selfcheck/<YYYYMMDD-HHMMSS>.json (gitignored; the last RESULTS_KEPT are
kept), in the format OpenPLC_Test's selfcheck writes. The docs' status check
(P7) reads it: a case the status table marks as passing whose latest run here
failed is reported there.

Exit 0 = nothing failed, 1 = something failed.
"""

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
from datetime import datetime
from pathlib import Path

from _common import REPO, TESTS, Section, arduino_cli, core_live

STEPS = [
    ("P3", "the installed board package matches this repo", ["check_core_sync.py"], False),
    ("P19", "nothing in the board package writes flash sector 15", ["check_no_sector15_writes.py"], False),
    ("P4", "variant header assertions (FMC reserved pins, UART routing)", ["variant_check/build.py"], True),
    ("P15", "the application's start address stays 1024-aligned", ["vector_alignment/build.py"], True),
    ("P5", "every example sketch builds", ["examples_build/build.py"], True),
]

results = []


def run_py(step, what, script, needs_cli):
    Section("%s  %s" % (step, what))
    if needs_cli and (arduino_cli() is None or core_live() is None):
        results.append((step, what, "SKIP", "arduino-cli or the installed board package not found"))
        return
    rc = subprocess.call([sys.executable, str(TESTS / script[0])] + script[1:], cwd=str(TESTS))
    results.append((step, what, "PASS" if rc == 0 else "FAIL (exit %d)" % rc, ""))


CTESTS = [
    ("T2-21", "the root in force cannot revoke itself (real owner_root_ro.c, CTest)", "^T2-21$"),
    ("T3-07", "AI / AO in mV and mA apply the calibration, or fall back (CTest)", "^T3-07[.]"),
    ("T3-08", "the reset cause the bootloader publishes reaches the sketch (CTest)", "^T3-08[.]"),
    ("T3-09", "KNX TP1 data link: codec, acknowledge, repeats, collision (CTest)", "^T3-09[.]"),
    ("T3-10", "YMODEM receiver: name and length, retries, cancel (CTest)", "^T3-10[.]"),
    ("T3-12", "OpenPLC_SD file operations on FatFs over a RAM disk (CTest)", "^T3-12[.]"),
    ("T3-22", "after a KNX role change or a torn write nothing is restored from the data area (CTest)", "^T3-22[.]"),
    ("T3-24", "SRAM4 boot log: init, wraparound, split, corrupt reset, sent (CTest)", "^T3-24[.]"),
    ("T3-25", "AO: DAC buffer off at code 0, on otherwise (CTest)", "^T3-25$"),
]


def run_ctest():
    cmake = os.environ.get("CMAKE") or shutil.which("cmake")
    if not cmake:
        for step, what, _ in CTESTS:
            results.append((step, what, "SKIP", "cmake not found (PATH or CMAKE)"))
        return
    ctest = str(Path(cmake).with_name("ctest" + Path(cmake).suffix))
    # A gitignored CMakeUserPresets.json names this machine's compiler.
    preset = "local" if (TESTS / "CMakeUserPresets.json").exists() else "host"
    Section("build the host tests")
    for argv in ([cmake, "--preset", preset], [cmake, "--build", str(TESTS / "build")]):
        rc = subprocess.call(argv, cwd=str(TESTS))
        if rc != 0:
            for step, what, _ in CTESTS:
                results.append((step, what, "FAIL (exit %d)" % rc, Path(argv[0]).stem))
            return
    for step, what, regex in CTESTS:
        Section("%s  %s" % (step, what))
        rc = subprocess.call([ctest, "--test-dir", str(TESTS / "build"), "--output-on-failure", "-R", regex],
                             cwd=str(TESTS))
        results.append((step, what, "PASS" if rc == 0 else "FAIL (exit %d)" % rc, ""))

RESULT_DIR = REPO / "Output" / "selfcheck"
RESULTS_KEPT = 30

_ID = r"T\d-\d\d[a-z]?"
_RANGE = re.compile(r"(%s)(?:\s*(?:-|–|\.\.)\s*(%s))?" % (_ID, _ID))


def cases_of(step_id, name):
    """The case ids one step stands for: its label and the ids its name lists,
    ranges (T3-07..T3-12) expanded."""
    out = []
    for m in _RANGE.finditer(step_id + " " + name):
        lo, hi = m.group(1), m.group(2)
        out.append(lo)
        if not hi:
            continue
        a, b = re.match(r"(T\d-)(\d\d)([a-z]?)", lo).groups(), re.match(r"(T\d-)(\d\d)([a-z]?)", hi).groups()
        if a[0] == b[0] and a[1] == b[1] and a[2] and b[2]:
            out += ["%s%s%s" % (a[0], a[1], chr(c)) for c in range(ord(a[2]), ord(b[2]) + 1)]
        elif a[0] == b[0] and not a[2] and not b[2] and 0 < int(b[1]) - int(a[1]) < 20:
            out += ["%s%02d" % (a[0], n) for n in range(int(a[1]), int(b[1]) + 1)]
        else:
            out.append(hi)
    return sorted(set(out))


def commit_of(path):
    """HEAD of a repo, "+dirty" when its work tree has changes; "" when it is not a git clone."""
    try:
        head = subprocess.run(["git", "-C", str(path), "rev-parse", "--short=12", "HEAD"],
                              stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True).stdout.strip()
        dirty = subprocess.run(["git", "-C", str(path), "status", "--porcelain", "--untracked-files=no"],
                               stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True).stdout.strip()
    except OSError:
        return ""
    return head + ("+dirty" if head and dirty else "")


def write_result(started, full):
    """The dated result file P7 reads; returns its path."""
    RESULT_DIR.mkdir(parents=True, exist_ok=True)
    commit = commit_of(REPO)
    doc = {
        "schema": 1,
        "entry": "OpenPLC_Arduino_PKG tests/selfcheck.py" + (" --full" if full else ""),
        "started_at": started.isoformat(timespec="seconds"),
        "ended_at": datetime.now().astimezone().isoformat(timespec="seconds"),
        "commits": {"CORE_REPO": commit} if commit else {},
        "steps": [{"id": step, "name": what, "state": state.split()[0],
                   "note": " ".join(filter(None, (state.partition(" ")[2].strip("()"), note))),
                   "cases": cases_of(step, what)}
                  for step, what, state, note in results],
    }
    path = RESULT_DIR / ("%s.json" % started.strftime("%Y%m%d-%H%M%S"))
    path.write_text(json.dumps(doc, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    for old in sorted(RESULT_DIR.glob("????????-??????.json"))[:-RESULTS_KEPT]:
        old.unlink()
    return path


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--full", action="store_true", help="also run P5 (about 45 minutes)")
    args = ap.parse_args()

    started = datetime.now().astimezone()
    for step, what, script, needs_cli in STEPS:
        if step == "P5" and not args.full:
            results.append((step, what, "SKIP", "--full only"))
            continue
        run_py(step, what, script, needs_cli)
    run_ctest()

    Section("summary")
    for step, what, state, note in results:
        print("%-6s %-62s %s%s" % (step, what, state, ("  (%s)" % note) if note else ""))
    failed = [r for r in results if r[2].startswith("FAIL")]
    try:
        print("\nresult written to %s" % write_result(started, args.full))
    except OSError as e:
        print("\ncould not write the result file: %s" % e)
    print("\n%s" % ("%d failed" % len(failed) if failed else "nothing failed"))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
