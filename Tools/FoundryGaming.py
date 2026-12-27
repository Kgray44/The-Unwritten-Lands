"""One existing owner gaming gate, with exact Foundry-only release.

The operating system's automatic player-session detection is independent.
No process launch, scheduler mode change, or machine-wide setting is made.
"""
import json
import os
from pathlib import Path
import stat
import sys
import uuid

NAME = "gaming-mode.gate"
OWNER = "FoundryOperator"
REASON = "explicit operator gaming mode"
MARKER = (json.dumps({"version":1,"owner":OWNER,"reason":REASON},
                    sort_keys=True,separators=(",",":"))+"\n").encode("utf-8")
MAX = 4096


def _root(root):
    root=Path(root)
    if not root.is_absolute() or not root.is_dir() or root.resolve()!=root or root.is_symlink():
        raise ValueError("Exact existing local host root required")
    return root


def read_status(root):
    marker=Path(root)/NAME
    try:
        info=marker.lstat()
    except FileNotFoundError:
        return {"requested":False,"readable":True,"foundry_owned":False,
                "owner":None,"reason":"explicit gate absent"}
    except OSError:
        return {"requested":True,"readable":False,"foundry_owned":False,
                "owner":"unknown","reason":"gate inventory uncertain; defer native work"}
    if not stat.S_ISREG(info.st_mode) or marker.is_symlink() or getattr(info,"st_file_attributes",0)&0x400:
        return {"requested":True,"readable":False,"foundry_owned":False,
                "owner":"external/unknown","reason":"nonregular or redirected gate; do not alter"}
    try:
        if info.st_size>MAX:raise ValueError("oversize marker")
        with marker.open("rb")as f:data=f.read(MAX+1)
        if len(data)>MAX:raise ValueError("oversize marker")
    except (OSError,ValueError):
        return {"requested":True,"readable":False,"foundry_owned":False,
                "owner":"external/unknown","reason":"gate unreadable; do not alter"}
    if data==MARKER and info.st_nlink==1:
        return {"requested":True,"readable":True,"foundry_owned":True,
                "owner":OWNER,"reason":REASON}
    owner="external/unknown";reason="gate was not created with the exact Foundry marker"
    try:
        value=json.loads(data)
        if isinstance(value,dict):
            o,r=value.get("owner"),value.get("reason")
            if isinstance(o,str)and 0<len(o)<=80:owner=o
            if isinstance(r,str)and 0<len(r)<=200:reason=r
    except (ValueError,UnicodeError):
        pass
    return {"requested":True,"readable":True,"foundry_owned":False,
            "owner":owner,"reason":reason}


def _remove_exact_windows(marker):
    """Delete by held Windows file identity, never by a stale pathname.

    Deny shared writes/deletes while reading exact bytes; use the same
    DELETE-capable handle for FileDispositionInfo. Another owner cannot
    substitute a different marker between validation and deletion.
    """
    if sys.platform!="win32":
        raise ValueError("Exact marker release requires the Windows host")
    import ctypes
    from ctypes import wintypes as W
    K=ctypes.WinDLL("kernel32",use_last_error=True)
    class Info(ctypes.Structure):
        _fields_=[("attrs",W.DWORD),("created",W.FILETIME),("accessed",W.FILETIME),
                  ("written",W.FILETIME),("volume",W.DWORD),("size_hi",W.DWORD),
                  ("size_lo",W.DWORD),("links",W.DWORD),("index_hi",W.DWORD),
                  ("index_lo",W.DWORD)]
    class Disposition(ctypes.Structure):
        _fields_=[("delete",ctypes.c_ubyte)]
    K.CreateFileW.argtypes=[W.LPCWSTR,W.DWORD,W.DWORD,ctypes.c_void_p,W.DWORD,W.DWORD,W.HANDLE]
    K.CreateFileW.restype=W.HANDLE
    K.GetFileInformationByHandle.argtypes=[W.HANDLE,ctypes.POINTER(Info)]
    K.GetFileInformationByHandle.restype=W.BOOL
    K.ReadFile.argtypes=[W.HANDLE,ctypes.c_void_p,W.DWORD,ctypes.POINTER(W.DWORD),ctypes.c_void_p]
    K.ReadFile.restype=W.BOOL
    K.SetFileInformationByHandle.argtypes=[W.HANDLE,ctypes.c_int,ctypes.c_void_p,W.DWORD]
    K.SetFileInformationByHandle.restype=W.BOOL
    K.CloseHandle.argtypes=[W.HANDLE];K.CloseHandle.restype=W.BOOL
    handle=K.CreateFileW(str(marker),0x80000000|0x10000,1,None,3,0x00200000|0x80,None)
    if handle in (None,ctypes.c_void_p(-1).value):
        raise OSError(ctypes.get_last_error(),"gaming gate changed or is in use; no release")
    try:
        info=Info()
        if not K.GetFileInformationByHandle(handle,ctypes.byref(info)):
            raise OSError(ctypes.get_last_error(),"cannot identify exact gaming gate")
        if info.attrs&(0x400|0x10) or info.links!=1 or info.size_hi or info.size_lo!=len(MARKER):
            raise ValueError("gaming gate is not exact original Foundry file; no release")
        buffer=ctypes.create_string_buffer(len(MARKER));count=W.DWORD()
        if not K.ReadFile(handle,buffer,len(MARKER),ctypes.byref(count),None):
            raise OSError(ctypes.get_last_error(),"cannot read held gaming marker")
        if count.value!=len(MARKER) or buffer.raw!=MARKER:
            raise ValueError("gaming marker belongs to another owner; no release")
        disposition=Disposition(1)
        if not K.SetFileInformationByHandle(handle,4,ctypes.byref(disposition),ctypes.sizeof(disposition)):
            raise OSError(ctypes.get_last_error(),"exact gaming gate release refused")
    finally:
        K.CloseHandle(handle)


def set_gaming(root,enabled):
    root=_root(root);marker=root/NAME;before=read_status(root)
    if enabled:
        if before["requested"]:
            if not before["foundry_owned"]:
                raise ValueError("Existing gaming gate retained: "+str(before["owner"])+" — "+before["reason"])
            return {"changed":False,**before}
        temp=root/(NAME+".foundry-"+uuid.uuid4().hex+".tmp")
        try:
            with temp.open("xb")as f:
                f.write(MARKER);f.flush();os.fsync(f.fileno())
            # Windows rename is atomic and explicitly fails if destination
            # exists. POSIX rename would overwrite, so use link-no-replace.
            if sys.platform=="win32":os.rename(temp,marker)
            else:os.link(temp,marker)
        except FileExistsError as exc:
            raise ValueError("A gaming gate appeared; it was not overwritten")from exc
        finally:
            if temp.exists():temp.unlink()
    else:
        if not before["requested"]:
            return {"changed":False,**before}
        if not before["foundry_owned"]:
            raise ValueError("External gaming gate retained: "+str(before["owner"])+" — "+before["reason"])
        _remove_exact_windows(marker)
    after=read_status(root)
    # A separate owner may assert a new gate after our action. Report what
    # is actually there rather than deleting or claiming global release.
    return {"changed":True,**after}
