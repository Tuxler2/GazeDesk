"""Cross-platform wallpaper daemon lifecycle & autostart manager."""

from __future__ import annotations

import json
import os
import platform
import shutil
import signal
import subprocess
import sys
import time
from pathlib import Path
from typing import Any

from .config import config_path, load_config, runtime_dir, save_config, state_path

REPO_ROOT = Path(__file__).resolve().parent.parent
NATIVE_DIR = REPO_ROOT / "native"


def trigger_file_path() -> Path:
    return runtime_dir() / "trigger.cmd"


def native_binary_path() -> Path:
    name = "veille-wallpaper-engine.exe" if platform.system().lower() == "windows" else "veille-wallpaper-engine"
    return NATIVE_DIR / name


def ensure_native_engine() -> Path | None:
    """Return path to compiled native C engine (auto-compiling on Linux if gcc is present)."""
    bin_path = native_binary_path()
    if bin_path.is_file() and os.access(bin_path, os.X_OK):
        return bin_path

    src = NATIVE_DIR / "veille_engine.c"
    hdr = NATIVE_DIR / "veille_assets.h"
    if not src.is_file() or not hdr.is_file():
        return None

    if platform.system().lower() == "linux" and shutil.which("gcc"):
        try:
            subprocess.run(
                [
                    "gcc", "-O3", "-march=native", "-ffast-math",
                    str(src), "-o", str(bin_path),
                    "-lX11", "-lXext", "-lm", "-lpthread", "-ldl",
                ],
                check=True,
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
            )
            return bin_path
        except Exception:
            return None
    return None


def pid_alive(pid: int) -> bool:
    if pid <= 0:
        return False
    if platform.system().lower() == "windows":
        try:
            out = subprocess.check_output(
                ["tasklist", "/FI", f"PID eq {pid}"],
                stderr=subprocess.DEVNULL,
                text=True,
            )
            return str(pid) in out
        except Exception:
            return False
    try:
        os.kill(pid, 0)
        return True
    except OSError:
        return False


def get_daemon_state() -> dict[str, Any] | None:
    sp = state_path()
    if not sp.is_file():
        return None
    try:
        st = json.loads(sp.read_text(encoding="utf-8"))
        if pid_alive(int(st.get("pid", 0))):
            return st
    except Exception:
        pass
    sp.unlink(missing_ok=True)
    return None


def stop_wallpaper() -> bool:
    st = get_daemon_state()
    if not st:
        state_path().unlink(missing_ok=True)
        return False
    pid = int(st["pid"])
    if platform.system().lower() == "windows":
        subprocess.run(
            ["taskkill", "/PID", str(pid), "/T", "/F"],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
    else:
        try:
            os.kill(pid, signal.SIGTERM)
        except OSError:
            pass
        deadline = time.time() + 3.0
        while time.time() < deadline and pid_alive(pid):
            time.sleep(0.08)
        if pid_alive(pid):
            try:
                os.kill(pid, signal.SIGKILL)
            except OSError:
                pass
    state_path().unlink(missing_ok=True)
    return True


def reload_wallpaper() -> bool:
    st = get_daemon_state()
    if not st:
        return False
    engine = st.get("engine", "")
    pid = int(st["pid"])
    if engine == "native" and platform.system().lower() != "windows":
        try:
            os.kill(pid, signal.SIGUSR1)
            return True
        except OSError:
            return False
    # Fallback daemon checks port API or file mtime
    port = st.get("port")
    if port:
        import urllib.request

        try:
            cfg = load_config()
            req = urllib.request.Request(
                f"http://127.0.0.1:{port}/api/config",
                data=json.dumps(cfg).encode("utf-8"),
                headers={"Content-Type": "application/json"},
                method="POST",
            )
            urllib.request.urlopen(req, timeout=2)
            return True
        except Exception:
            pass
    return True


def send_trigger(action: str) -> bool:
    st = get_daemon_state()
    if not st:
        return False
    if st.get("engine") == "native":
        tf = trigger_file_path()
        tmp = tf.with_suffix(".tmp")
        tmp.write_text(action.strip().lower() + "\n", encoding="utf-8")
        os.replace(tmp, tf)
        return True
    port = st.get("port")
    if port:
        import urllib.request

        try:
            req = urllib.request.Request(
                f"http://127.0.0.1:{port}/api/trigger",
                data=json.dumps({"action": action}).encode("utf-8"),
                headers={"Content-Type": "application/json"},
                method="POST",
            )
            urllib.request.urlopen(req, timeout=2)
            return True
        except Exception:
            pass
    return False


def start_wallpaper(cfg: dict[str, Any] | None = None, debug: bool = False) -> dict[str, Any]:
    """Start the fastest available wallpaper engine (Native C preferred) in the background."""
    active_cfg = save_config(cfg) if cfg is not None else load_config()
    stop_wallpaper()

    sys_name = platform.system().lower()
    use_wayland = sys_name == "linux" and bool(os.environ.get("WAYLAND_DISPLAY")) and not bool(os.environ.get("DISPLAY"))
    backend = str(active_cfg.get("backend", "auto")).lower()

    native_bin = None if (use_wayland or backend in ("webkit", "chromium")) else ensure_native_engine()

    if native_bin is not None:
        geom_arg = "0,0,0,0"
        if sys_name == "linux":
            from .platform.cursor_linux import get_x11_monitor_geometry

            gx, gy, gw, gh = get_x11_monitor_geometry(active_cfg.get("monitor", "primary"))
            geom_arg = f"{gx},{gy},{gw},{gh}"
        elif sys_name == "windows":
            from .platform.cursor_windows import get_windows_monitor_geometry

            gx, gy, gw, gh = get_windows_monitor_geometry(active_cfg.get("monitor", "primary"))
            geom_arg = f"{gx},{gy},{gw},{gh}"

        cmd = [
            str(native_bin),
            "--config", str(config_path()),
            "--trigger-file", str(trigger_file_path()),
            "--geom", geom_arg,
        ]
        kwargs: dict[str, Any] = {
            "stdin": subprocess.DEVNULL,
            "stdout": None if debug else subprocess.DEVNULL,
            "stderr": None if debug else subprocess.DEVNULL,
        }
        if sys_name == "windows":
            kwargs["creationflags"] = 0x00000008 | 0x00000200  # DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP
        else:
            kwargs["start_new_session"] = True

        proc = subprocess.Popen(cmd, **kwargs)
        time.sleep(0.25)
        if proc.poll() is not None:
            raise RuntimeError(f"Native engine exited immediately with code {proc.returncode}")

        st = {
            "pid": proc.pid,
            "engine": "native",
            "platform": f"{sys_name}-native",
            "eye": active_cfg["eye"],
            "config_path": str(config_path()),
        }
        state_path().write_text(json.dumps(st, indent=2), encoding="utf-8")
        return st

    # Fallback: launch Python/browser daemon (Wayland or Windows without compiled .exe)
    cmd = [sys.executable, "-m", "veille_wallpaper", "_run_fallback"]
    if debug:
        cmd.append("--debug")
    kwargs = {
        "stdin": subprocess.DEVNULL,
        "stdout": None if debug else subprocess.DEVNULL,
        "stderr": None if debug else subprocess.DEVNULL,
    }
    if sys_name == "windows":
        kwargs["creationflags"] = 0x00000008 | 0x00000200
    else:
        kwargs["start_new_session"] = True

    proc = subprocess.Popen(cmd, **kwargs)
    deadline = time.time() + 4.0
    while time.time() < deadline:
        st = get_daemon_state()
        if st and int(st.get("pid", 0)) == proc.pid:
            return st
        if proc.poll() is not None:
            raise RuntimeError(f"Fallback wallpaper daemon exited with code {proc.returncode}")
        time.sleep(0.1)

    return {
        "pid": proc.pid,
        "engine": "fallback",
        "platform": sys_name,
        "eye": active_cfg["eye"],
        "config_path": str(config_path()),
    }


def _linux_autostart_file() -> Path:
    cfg_home = os.environ.get("XDG_CONFIG_HOME") or str(Path.home() / ".config")
    return Path(cfg_home) / "autostart" / "veille-wallpaper.desktop"


def _windows_startup_file() -> Path:
    appdata = os.environ.get("APPDATA") or str(Path.home() / "AppData" / "Roaming")
    return Path(appdata) / "Microsoft" / "Windows" / "Start Menu" / "Programs" / "Startup" / "Veille Wallpaper.vbs"


def get_autostart() -> bool:
    if platform.system().lower() == "windows":
        return _windows_startup_file().is_file()
    return _linux_autostart_file().is_file()


def set_autostart(enabled: bool) -> bool:
    if platform.system().lower() == "windows":
        target = _windows_startup_file()
        if not enabled:
            target.unlink(missing_ok=True)
            return False
        target.parent.mkdir(parents=True, exist_ok=True)
        # Silent VBScript wrapper launches pythonw without flashing a console window
        native_exe = native_binary_path()
        if native_exe.is_file():
            cmd = f'"{native_exe}" --config "{config_path()}" --trigger-file "{trigger_file_path()}"'
        else:
            cmd = f'pythonw -m veille_wallpaper start'
        vbs = f'Set sh = CreateObject("WScript.Shell")\nsh.Run "{cmd.replace(chr(34), chr(34)*2)}", 0, False\n'
        target.write_text(vbs, encoding="utf-8")
        return True

    target = _linux_autostart_file()
    if not enabled:
        target.unlink(missing_ok=True)
        return False
    target.parent.mkdir(parents=True, exist_ok=True)
    launcher = Path.home() / ".local" / "bin" / "veille-wallpaper"
    exec_cmd = f"{launcher} start" if launcher.is_file() else f"{sys.executable} -m veille_wallpaper start"
    target.write_text(
        "[Desktop Entry]\n"
        "Type=Application\n"
        "Name=Veille Wallpaper\n"
        "Comment=Interactive cursor-tracking Veille eye live wallpaper\n"
        f"Exec={exec_cmd}\n"
        "Icon=veille-wallpaper\n"
        "X-GNOME-Autostart-enabled=true\n",
        encoding="utf-8",
    )
    return True
