"""One passive Win64 preflight. No reservation, lock, polling, log or launch."""

import argparse
import ctypes as ct
import json
import math
import os
from pathlib import Path
import re
import subprocess
import sys
import time

import psutil

if __package__:
    from .Pressure import LocalPressure, Window, byte_count
else:
    from Pressure import LocalPressure, Window, byte_count


# Win64 d3dkmthk.h. Query only, with no device creation or budget reservation.
class _Adapter(ct.Structure):
    _fields_ = [("low", ct.c_uint32), ("high", ct.c_uint32), ("handle", ct.c_uint32)]


class _Memory(ct.Structure):
    _fields_ = [("process", ct.c_void_p), ("adapter", ct.c_uint32),
                ("group", ct.c_uint32), ("budget", ct.c_uint64),
                ("used", ct.c_uint64), ("reserved", ct.c_uint64),
                ("available", ct.c_uint64), ("node", ct.c_uint32)]


def gpu_process(process, key):
    match = re.fullmatch(r"luid_0x([\da-f]{8})_0x([\da-f]{8})_phys_(\d+)", key, re.I)
    if not match or ct.sizeof(ct.c_void_p) != 8:
        return None
    high, low, node = match.groups()
    kernel = ct.WinDLL("kernel32")
    gdi = ct.WinDLL("gdi32")
    kernel.OpenProcess.restype = ct.c_void_p
    kernel.CloseHandle.argtypes = [ct.c_void_p]
    query = gdi.D3DKMTQueryVideoMemoryInfo
    close_adapter = gdi.D3DKMTCloseAdapter
    handle = kernel.OpenProcess(0x0400, False, process.pid)  # PROCESS_QUERY_INFORMATION
    if not handle:
        return None
    try:
        if not process.is_running():  # PID reuse or a process that finished
            return None
        adapter = _Adapter(int(low, 16), int(high, 16))
        if gdi.D3DKMTOpenAdapterFromLuid(ct.byref(adapter)):
            return None
        try:
            result = {}
            for group, label in enumerate(("local", "nonlocal")):
                info = _Memory(handle, adapter.handle, group, node=int(node))
                if query(ct.byref(info)) != 0:
                    result[label] = None
                    continue
                result[label] = {"used": info.used, "budget": info.budget}
                if group == 0:
                    result["instantaneous"] = LocalPressure().sample(
                        time.monotonic(), info.used, info.budget)
            return result
        finally:
            close_adapter(ct.byref(ct.c_uint32(adapter.handle)))
    finally:
        kernel.CloseHandle(handle)


def run(args):
    return subprocess.run(args, capture_output=True, text=True, timeout=15,
                          creationflags=subprocess.CREATE_NO_WINDOW)


def storage(guard, c, d):
    result = run(["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass",
                  "-File", str(guard), "-EstimatedCBytes", str(c), "-EstimatedDBytes", str(d)])
    report = json.loads(result.stdout)
    if (result.returncode != 0 or report["allowed"] is not True or
            report["floorBytesEach"] < (30 << 30) or
            (report["estimatedCBytes"], report["estimatedDBytes"]) != (c, d)):
        report["allowed"] = False
    return {k: report[k] for k in ("utc", "allowed", "floorBytesEach", "cFreeBytes", "dFreeBytes",
                                   "estimatedCBytes", "estimatedDBytes")}


def counters():
    script = """
    $ErrorActionPreference='Stop'
    $mem=Get-CimInstance Win32_PerfRawData_PerfOS_Memory
    $gpu=@(Get-CimInstance Win32_PerfRawData_GPUPerformanceCounters_GPUAdapterMemory |
           Select-Object Name,DedicatedUsage,SharedUsage)
    $secure=@(Get-CimInstance Win32_Process -Filter "Name='Secure System'" |
              Select-Object -ExpandProperty ProcessId)
    @{secure=$secure;ramFree=$mem.AvailableBytes;committed=$mem.CommittedBytes;limit=$mem.CommitLimit;
      adapters=$gpu} | ConvertTo-Json -Compress -Depth 3
    """
    result = run(["powershell.exe", "-NoProfile", "-NonInteractive", "-Command", script])
    result.check_returncode()
    return json.loads(result.stdout)


def nvidia():
    """Optional context only. NVIDIA index has no implied Windows LUID mapping."""
    fields = ["index", "temperature.gpu", "power.draw", "utilization.gpu", "clocks.current.graphics",
              "clocks_event_reasons.hw_thermal_slowdown", "clocks_event_reasons.sw_thermal_slowdown"]
    exe = Path(os.environ["SystemRoot"]) / "System32/nvidia-smi.exe"
    try:
        result = run([str(exe), "--query-gpu=" + ",".join(fields), "--format=csv,noheader,nounits"])
        result.check_returncode()
    except (OSError, subprocess.SubprocessError):
        return None
    rows = []
    for row in result.stdout.splitlines():
        parts = [x.strip() for x in row.split(",")]
        if len(parts) != len(fields):
            return None
        readings = [float(x) if re.fullmatch(r"\d+(\.\d+)?", x) and math.isfinite(float(x))
                    else None for x in parts[:5]]
        readings.extend({"Active": True, "Not Active": False}.get(x) for x in parts[5:])
        rows.append(dict(zip(("index", "gpuC", "watts", "gpuPercent", "graphicsMHz",
                              "hwThermal", "swThermal"), readings)))
    return rows or None


def kind(name, args=()):
    name = name.lower()
    if name in {"unrealeditor.exe", "unrealeditor-cmd.exe"}:
        return "editor"
    if re.fullmatch(r"(unwrittenlands|unrealgame)(-win64-\w+)?\.exe", name):
        return "game"
    if name in {"shadercompileworker.exe", "unrealbuildtool.exe", "automationtool.exe",
                "cl.exe", "link.exe", "msbuild.exe", "clang-cl.exe"}:
        return "build"
    if name == "dotnet.exe" and any(
            arg.lower().endswith(("unrealbuildtool.dll", "automationtool.dll")) for arg in args):
        return "build"
    if name in {"python.exe", "pythonw.exe", "py.exe"}:
        for arg in args[1:]:
            script = arg.replace("\\", "/").split("/")[-1].lower()
            if script in {"package.py", "unreallease.py"}:
                return script[:-3]
    return None


def inventory(secure):
    counts = dict(game=0, editor=0, build=0, package=0, unreallease=0)
    renderers = []
    for process in psutil.process_iter(["name"]):
        name = process.info["name"]
        if not name and process.pid in secure:  # psutil may omit Secure System's name
            continue
        if not name:
            raise ValueError("unknown process")
        try:
            args = process.cmdline() if name.lower() in {
                "dotnet.exe", "python.exe", "pythonw.exe", "py.exe"} else ()
            category = kind(name, args)
            if category:
                counts[category] += 1
            if category in {"editor", "game"}:
                renderers.append((category, process))
        except psutil.NoSuchProcess:
            continue
    return counts, renderers


def snapshot(lease, c, d, peak):
    host = lease.host
    disk, memory = storage(host.GUARD, c, d), counters()
    counts, renderers = inventory(memory.pop("secure"))
    memory["ramTotal"] = psutil.virtual_memory().total
    for adapter in memory["adapters"]:
        key = adapter.pop("Name")  # use the LUID only to join this sample
        adapter["renderers"] = []
        for role, process in renderers:
            try:
                usage = gpu_process(process, key)
            except (psutil.Error, AttributeError, OSError):
                usage = None
            adapter["renderers"].append({"role": role, "segments": usage})
    context = nvidia()
    pending, active = host.PENDING.exists(), host.ACTIVE.exists()
    slots = sum(1 for _ in host.SLOTS.iterdir())  # entries only, never authorize rotation
    busy = lease.busy() or pending or active or slots > 4
    available = memory["limit"] - memory["committed"]
    window = Window(disk["allowed"], busy, len(renderers), counts["build"],
                    counts["unreallease"] + counts["package"], available, peak)
    return {"storage": disk, "memoryBytes": memory, "extraCommitBytes": peak,
            "nvidia": context, "processCounts": counts, "coreBusy": busy,
            "slotEntries": slots, "pending": pending, "active": active, **window.advise()}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--c-bytes", required=True, type=int)
    parser.add_argument("--d-bytes", required=True, type=int)
    parser.add_argument("--commit-bytes", required=True, type=int)
    args = parser.parse_args()
    if sys.platform != "win32" or ct.sizeof(ct.c_void_p) != 8:
        parser.error("requires Win64 Python")
    if not all(byte_count(v) and v < (1 << 63) for v in vars(args).values()):
        parser.error("supply nonnegative byte bounds including outstanding demand")
    sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
    try:
        import UnrealLease
        result = snapshot(UnrealLease, args.c_bytes, args.d_bytes, args.commit_bytes)
    except (OSError, psutil.Error, ValueError, KeyError, TypeError, subprocess.SubprocessError):
        result = {"advisory": "defer", "reasons": ["incomplete Windows or Core inventory"]}
    print(json.dumps(result, indent=2, allow_nan=False))
    return 75 if result["advisory"] == "defer" else 0


if __name__ == "__main__":
    raise SystemExit(main())
