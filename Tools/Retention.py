"""Validate a managed package while the caller holds the registry lock."""

import ctypes
from ctypes import wintypes
import hashlib
import json
import os
from pathlib import Path
import stat


def check(condition, reason):
    if not condition:
        raise RuntimeError(reason)


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def regular(path):
    info = path.lstat()
    check(
        not (
            getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT
        ),
        "reparse point",
    )
    check(path.resolve(strict=True) == path.absolute(), "redirected path")
    check(
        stat.S_ISDIR(info.st_mode)
        or (stat.S_ISREG(info.st_mode) and info.st_nlink == 1),
        "unsupported file type or hard link",
    )


def manifest(slot):
    regular(slot)
    entries = {}
    for base, dirs, files in os.walk(slot, onerror=lambda e: (_ for _ in ()).throw(e)):
        for name in dirs + files:
            path = Path(base) / name
            regular(path)
            key = path.relative_to(slot).as_posix()
            check(
                key
                in {
                    "Windows/Engine/Config",
                    "Windows/Engine/Config/StagedBuild_UnwrittenLands.ini",
                }
                or (
                    name.casefold() not in {"saved", "savegames", "config", "userdata"}
                    and path.suffix.casefold() not in {".sav", ".ini", ".save"}
                ),
                "potential user data",
            )
            if path.is_dir():
                entries[key + "/"] = None
            else:
                with path.open("rb") as f:
                    entries[key] = hashlib.file_digest(f, "sha256").hexdigest()
    return entries


def unlocked(path):
    if os.name != "nt":
        return
    api = ctypes.WinDLL("kernel32", use_last_error=True)
    create = api.CreateFileW
    create.argtypes = [
        wintypes.LPCWSTR,
        wintypes.DWORD,
        wintypes.DWORD,
        wintypes.LPVOID,
        wintypes.DWORD,
        wintypes.DWORD,
        wintypes.HANDLE,
    ]
    create.restype = wintypes.HANDLE
    handle = create(str(path), 0x80000000, 0, None, 3, 0, None)
    check(handle != wintypes.HANDLE(-1).value, "file in use")
    api.CloseHandle(wintypes.HANDLE(handle))


def inventory(root):
    slots = root / "Slots"
    for folder in (root, slots, root / "Evidence"):
        regular(folder)
    check(slots.is_dir(), "missing slots")
    latest = read(root / "latest.json")
    known = {}
    stable = {}
    for slot in slots.iterdir():
        regular(slot)
        marker = slot / "receipt.json"
        regular(marker)
        job = read(marker)
        seq = job["id"]
        check(
            type(seq) is int and seq > 0 and str(seq) == slot.name and seq not in known,
            "slot identity",
        )
        is_preview = job.get("lantern_test_preview") is True
        private = job.get("lantern_private") or {}
        is_trial = private.get("aspen_trial") is True
        owner_preview = job.get("owner_v7_roster_preview") is True
        check(not owner_preview or (is_preview and is_trial and private.get("ground_sm5_sampler") is True), "invalid owner roster preview mode")
        check(not (is_preview and is_trial) or owner_preview, "conflicting private package modes")
        marker_kind = "preview" if is_preview else "aspen-trial-qualified" if is_trial else "verified"
        verified = root / "Evidence" / f"{seq:03}-{marker_kind}.json"
        check(verified.is_file(), "unverified or orphaned slot")
        regular(verified)
        check(read(verified) == job, "unverified or orphaned slot")
        if is_preview or is_trial:
            gate = root / "Evidence" / f"{seq:03}-lantern-gate.json"
            regular(gate)
            proof=read(gate)
            check(proof.get("status")=="PASS" and proof.get("id")==seq and proof.get("sha")==job.get("sha"), "invalid private environment preview")
            if owner_preview:
                roster = (proof.get("evidence") or {}).get("aspen_trial") or {}
                check(proof.get("receipt_sha256")==private.get("receipt_sha256") and roster.get("explicit") is True and roster.get("owner_v7_roster_preview") is True and roster.get("promotion_ready") is False,"invalid owner preview roster proof")
            if is_trial and not owner_preview:
                wind = root / "Evidence" / f"{seq:03}-editor-wind-gate.json"
                regular(wind)
                proof=read(wind)
                check(proof.get("status")=="PASS" and proof.get("id")==seq and proof.get("sha")==job.get("sha"), "invalid private Aspen native wind proof")
        else:
            stable[seq]=job
        check((slot / "Windows/UnwrittenLands.exe").is_file(), "missing executable")
        known[seq] = job
    check(
        len(known) <= 4
        and stable.get(latest["id"]) == latest
        and stable and latest["id"] == max(stable),
        "registry or pointer mismatch",
    )
    return known


def protected_oldest(root, known):
    """Read only under registry lock. Never interpret absence as permission to prune."""
    if len(known) != 4:
        return None
    oldest = min(known)
    windows = root / "Slots" / str(oldest) / "Windows"
    regular(windows)
    for name in ("UnwrittenLands", "Engine"):
        base = windows / name
        if base.exists():
            regular(base)
            saved = base / "Saved"
            if saved.exists():
                regular(saved)
                if saved.is_dir():
                    return oldest
    return None


def release(root, seq, busy, *, dry_run=True, failed=False):
    """One verified oldest or a specifically owned failed candidate. Never skip a busy slot."""
    slot = root / "Slots" / str(seq)
    check(type(seq) is int and seq > 0, "invalid sequence")
    for folder in (root, root / "Slots", root / "Evidence", slot):
        regular(folder)
    check(read(root / "latest.json")["id"] != seq, "protected latest")
    evidence = root / "Evidence"
    if failed:
        job = read(root / "active.json")
        check(
            job["id"] == seq
            and read(slot / "receipt.json") == job
            and not (evidence / f"{seq:03}-verified.json").exists(),
            "failed job identity",
        )
    else:
        known = inventory(root)
        check(
            len(known) == 4 and min(known) == seq and len(known) > 1,
            "oldest only at capacity",
        )
    check(not busy() and not list(root.glob(f"lease-{seq}-*")), "game or lease active")
    ledger = evidence / f"{seq:03}-files.json"
    regular(ledger)
    entries = manifest(slot)
    check(read(ledger) == entries, "unknown files or changed content")
    for name, digest in entries.items():
        if digest:
            unlocked(slot / name)
    check(not busy() and not list(root.glob(f"lease-{seq}-*")), "late launch")
    if not dry_run:
        check(slot.resolve() == root.resolve() / "Slots" / str(seq), "unsafe removal")
        # Only remove listed files. A concurrent addition makes rmdir fail closed.
        for name, digest in entries.items():
            if digest:
                (slot / name).unlink()
        for name in sorted(
            (n for n, v in entries.items() if not v), key=len, reverse=True
        ):
            (slot / name).rmdir()
        slot.rmdir()
        check(not slot.exists(), "partial removal")
        (evidence / f"{seq:03}-retired.txt").write_text(
            "failed candidate" if failed else "oldest verified"
        )
    return slot
