#!/usr/bin/env python3
"""Exercise actual separate Unreal processes, bound to the loopback interface."""
import argparse
import pathlib
import signal
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[2]
parser = argparse.ArgumentParser()
parser.add_argument("--exe", help="Mac Development executable instead of Unreal Editor -game")
parser.add_argument("--case", choices=["Browse", "Direct", "Capacity"], default="Browse")
parser.add_argument("--port", type=int, default=7793)
parser.add_argument("--logs", type=pathlib.Path, default=ROOT / "Saved" / "QA" / "Network")
args = parser.parse_args()
args.logs.mkdir(exist_ok=True, parents=True)
active = []


def contents(path):
    return path.read_text(errors="replace") if path.exists() else ""


def start(role, index=0):
    name = role + (str(index) if index else "")
    log = (args.logs / (name + ".log")).resolve()
    output = args.logs / (name + ".out")
    cmd = [args.exe] if args.exe else [str(ROOT / "Tools/Run.sh"), "-game"]
    cmd.extend(["-nullrhi", "-NoSound", "-NoSplash", "-NoCrashDialog", "-unattended", "-nop4",
                "-NoLiveCoding", "-NoScreenMessages", "-DTLocalOnly", "-DTTestNoSave", "-noailogging",
                "-MULTIHOME=127.0.0.1", "-NoVSync", "-ExecCmds=t.MaxFPS 45", "-stdout", "-FullStdOutLogOutput",
                "-DTNetCheck=" + role, "-DTTestPort=" + str(args.port), "-abslog=" + str(log)])
    if role in ("Host", "Capacity"):
        cmd.append("-port=" + str(args.port))
    print("Launching", name, flush=True)
    with output.open("w") as stream:
        proc = subprocess.Popen(cmd, cwd=ROOT, stdout=stream, stderr=subprocess.STDOUT)
    active.append((name, proc, output))
    return active[-1]


def until(entry, fragment, timeout):
    name, proc, path = entry
    limit = time.monotonic() + timeout
    while time.monotonic() < limit:
        data = contents(path)
        if fragment in data:
            return
        if proc.poll() is not None or "Critical error" in data or "DT NET timeout" in data:
            raise RuntimeError(f"{name} did not reach {fragment}. See {path}")
        time.sleep(.35)
    raise RuntimeError(f"{name} timed out waiting for {fragment}. See {path}")


def stop():
    for name, proc, path in reversed(active):
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=8)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()


try:
    host = start("Capacity" if args.case == "Capacity" else "Host")
    until(host, "DT NET LISTEN", 145)
    if args.case == "Capacity":
        for i in range(1, 4):
            start("Seat", i)
            until(host, "mask=" + str([5, 7, 15][i - 1]) + " net=2", 92)
        until(host, "DT NET FOUR READY", 24)
        start("Extra")
    else:
        start(args.case)
    ok = True
    for task in reversed(active):
        until(task, "DT NET COMPLETE", 164)
        label, process, path = task
        process.wait(timeout=40)
        lines = [line for line in contents(path).splitlines() if "DT NET COMPLETE" in line]
        print(lines[-1], flush=True)
        ok &= "failures=0" in lines[-1] and process.returncode == 0
    sys.exit(0 if ok else 1)
finally:
    stop()
