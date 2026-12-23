"""Exercise the Windows fallback fixture without running a temporary updater."""
import ctypes
from ctypes import wintypes as w
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Usage: test_fallback_update.py PATH_TO_FIXTURE_EXE")
    executable = Path(sys.argv[1]).resolve(strict=True)
    # A real, unowned window in the runner process must never receive WM_CLOSE.
    user = ctypes.WinDLL("user32", use_last_error=True)
    create = user.CreateWindowExW
    create.restype = w.HWND
    create.argtypes = [w.DWORD, w.LPCWSTR, w.LPCWSTR, w.DWORD, ctypes.c_int,
                       ctypes.c_int, ctypes.c_int, ctypes.c_int, w.HWND,
                       w.HMENU, w.HINSTANCE, w.LPVOID]
    user.DestroyWindow.argtypes = [w.HWND]
    user.PeekMessageW.argtypes = [ctypes.POINTER(w.MSG), w.HWND, w.UINT, w.UINT, w.UINT]
    # WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW and WS_POPUP | WS_VISIBLE, off screen.
    window = create(0x08000080, "STATIC", "Foreign fixture", 0x90000000,
                    -32000, -32000, 64, 64, None, None, None, None)
    if not window:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        for version in ("0.1.41", "0.2.0", "1.23.456", "99.99.99"):
            with tempfile.TemporaryDirectory(prefix="ssc-fallback-fixture-") as fixture:
                result = subprocess.run([str(executable), fixture, version, str(window)],
                                        capture_output=True, text=True, timeout=30, shell=False)
                if result.returncode or not result.stdout.startswith("PASS fallback"):
                    raise RuntimeError(result.stdout + result.stderr or str(result.returncode))
                if user.PeekMessageW(ctypes.byref(w.MSG()), window, 0x10, 0x10, 1):
                    raise RuntimeError("Foreign window received WM_CLOSE")
                print(version + ": " + result.stdout.strip())
    finally:
        user.DestroyWindow(window)


if __name__ == "__main__":
    main()
