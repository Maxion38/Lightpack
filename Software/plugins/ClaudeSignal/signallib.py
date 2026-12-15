"""Outils partagés du plugin Claude signal : config, journal, client de l'API Prismatik,
petit protocole UDP et fenêtre au premier plan (Windows).

Aucune dépendance externe : uniquement la bibliothèque standard de Python 3.
"""
import json
import os
import socket
import time

HERE = os.path.dirname(os.path.abspath(__file__))
CONFIG_PATH = os.path.join(HERE, "config.json")
LOG_PATH = os.path.join(HERE, "claude_signal.log")

DEFAULT_CONFIG = {
    "prismatik_host": "127.0.0.1",
    "prismatik_port": 3636,
    "apikey": "",
    "control_port": 3637,
    "fps": 30,
    "claude": {
        "leds": "1-6",
        "done_color": "#D97757",
        "attention_color": "#5B8CFF",
        "done_hold": True,
        "done_timeout_s": 600,
        "attention_timeout_s": 900,
        "off_mode_flash_s": 5,
        "strength": 1.0,
        "follow_brightness": True,
        "clear_on_focus": True,
        "focus_apps": [],
    },
}


# ---------------------------------------------------------------- config ----

def _merge(base, extra):
    out = dict(base)
    for k, v in (extra or {}).items():
        if isinstance(v, dict) and isinstance(out.get(k), dict):
            out[k] = _merge(out[k], v)
        elif not k.startswith("_"):
            out[k] = v
    return out


def load_config():
    try:
        with open(CONFIG_PATH, encoding="utf-8") as f:
            return _merge(DEFAULT_CONFIG, json.load(f))
    except FileNotFoundError:
        return _merge(DEFAULT_CONFIG, {})


def log(*parts):
    line = time.strftime("%Y-%m-%d %H:%M:%S ") + " ".join(str(p) for p in parts)
    print(line, flush=True)
    try:
        if os.path.exists(LOG_PATH) and os.path.getsize(LOG_PATH) > 512_000:
            os.replace(LOG_PATH, LOG_PATH + ".old")
        with open(LOG_PATH, "a", encoding="utf-8") as f:
            f.write(line + "\n")
    except OSError:
        pass


# ---------------------------------------------------------------- couleurs ---

def hex_to_rgb255(h):
    h = h.strip().lstrip("#")
    if len(h) == 3:
        h = "".join(c * 2 for c in h)
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16))


def parse_leds(spec, count):
    """'1-6,10,12-14' -> indices 0-based (les numéros commencent à 1 comme dans Prismatik).
    Accepte aussi 'tout' / 'all', et une liste JSON de nombres."""
    if spec is None:
        return []
    if isinstance(spec, (list, tuple)):
        items = [str(x) for x in spec]
    else:
        s = str(spec).strip().lower()
        if s in ("tout", "toutes", "all", "*"):
            return list(range(count))
        items = [x for x in s.replace(" ", "").split(",") if x]
    out = []
    for it in items:
        if "-" in it:
            a, b = it.split("-", 1)
            a, b = int(a), int(b)
            if a > b:
                a, b = b, a
            out.extend(range(a, b + 1))
        else:
            out.append(int(it))
    return sorted({i - 1 for i in out if 1 <= i <= count})


# ------------------------------------------------------------ API Prismatik --

class PrismatikError(Exception):
    pass


class Prismatik:
    """Client de l'API serveur de Prismatik. N'utilise que l'overlay : pas de verrou,
    le mode en cours (capture d'écran, ambiance…) continue en dessous."""

    def __init__(self, host="127.0.0.1", port=3636, apikey="", timeout=2.0):
        self.host, self.port, self.apikey, self.timeout = host, port, apikey, timeout
        self.sock = None
        self.buf = b""

    def connect(self):
        self.close()
        self.sock = socket.create_connection((self.host, self.port), timeout=self.timeout)
        self.sock.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        self.buf = b""
        self._readline()  # message d'accueil "Lightpack API v..."
        if self.apikey:
            r = self.cmd("apikey:" + self.apikey)
            if r != "ok":
                raise PrismatikError("clé API refusée (%s)" % r)

    def close(self):
        if self.sock:
            try:
                self.sock.close()  # Prismatik efface l'overlay de cette connexion
            except Exception:
                pass
        self.sock = None

    def _readline(self):
        while b"\n" not in self.buf:
            chunk = self.sock.recv(65536)
            if not chunk:
                raise PrismatikError("connexion fermée par Prismatik")
            self.buf += chunk
        line, self.buf = self.buf.split(b"\n", 1)
        return line.decode("utf-8", "replace").strip()

    def cmd(self, text):
        self.sock.sendall((text + "\n").encode("utf-8"))
        return self._readline()

    def count_leds(self):
        r = self.cmd("getcountleds")
        if not r.startswith("countleds:"):
            raise PrismatikError("réponse inattendue à getcountleds : %s" % r)
        return int(r.split(":", 1)[1])

    def set_overlay_brightness(self, follow):
        r = self.cmd("setoverlaybrightness:" + ("follow" if follow else "fixed"))
        if r != "ok":
            raise PrismatikError("cette version de Prismatik ne connaît pas l'overlay (%s)" % r)

    def set_overlay(self, leds, rgb255, alpha):
        """Même couleur et même opacité (0-255) sur toutes les LEDs indiquées (indices 0-based)."""
        r, g, b = rgb255
        payload = "".join("%d-%d,%d,%d,%d;" % (i + 1, r, g, b, alpha) for i in leds)
        return self.cmd("setoverlay:" + payload)

    def clear_overlay(self):
        return self.cmd("clearoverlay")


# ------------------------------------------------------- contrôle par UDP ---

def send_command(text, port=3637, wait_reply=0.0):
    """Envoie une commande au daemon. Si wait_reply > 0, attend une réponse (ou None)."""
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.sendto(text.encode("utf-8"), ("127.0.0.1", port))
        if wait_reply <= 0:
            return None
        s.settimeout(wait_reply)
        try:
            data, _ = s.recvfrom(65536)
            return data.decode("utf-8", "replace")
        except (socket.timeout, ConnectionResetError, OSError):
            return None
    finally:
        s.close()


# ------------------------------------------- fenêtres (Windows uniquement) ---
# Sert à éteindre le signal quand on revient sur la fenêtre où tourne Claude Code.

GENERIC_EXES = {"python.exe", "pythonw.exe", "py.exe", "pyw.exe", "bash.exe", "sh.exe", "cmd.exe",
                "conhost.exe", "explorer.exe", "svchost.exe", "services.exe", "wininit.exe",
                "winlogon.exe", "sihost.exe", "runtimebroker.exe", "node.exe", "claude.exe",
                "git-bash.exe", "mintty.exe", "openconsole.exe", "system", "[system process]"}

if os.name == "nt":
    import ctypes
    from ctypes import wintypes

    _k32 = ctypes.WinDLL("kernel32", use_last_error=True)
    _u32 = ctypes.WinDLL("user32", use_last_error=True)

    class _PE32(ctypes.Structure):
        _fields_ = [("dwSize", wintypes.DWORD), ("cntUsage", wintypes.DWORD),
                    ("th32ProcessID", wintypes.DWORD), ("th32DefaultHeapID", ctypes.c_void_p),
                    ("th32ModuleID", wintypes.DWORD), ("cntThreads", wintypes.DWORD),
                    ("th32ParentProcessID", wintypes.DWORD), ("pcPriClassBase", ctypes.c_long),
                    ("dwFlags", wintypes.DWORD), ("szExeFile", ctypes.c_wchar * 260)]

    _k32.CreateToolhelp32Snapshot.restype = wintypes.HANDLE
    _k32.OpenProcess.restype = wintypes.HANDLE
    _u32.GetForegroundWindow.restype = wintypes.HWND

    def _process_table():
        snap = _k32.CreateToolhelp32Snapshot(0x2, 0)  # TH32CS_SNAPPROCESS
        table = {}
        if not snap or snap == wintypes.HANDLE(-1).value:
            return table
        try:
            e = _PE32()
            e.dwSize = ctypes.sizeof(_PE32)
            ok = _k32.Process32FirstW(snap, ctypes.byref(e))
            while ok:
                table[e.th32ProcessID] = (e.th32ParentProcessID, e.szExeFile.lower())
                ok = _k32.Process32NextW(snap, ctypes.byref(e))
        finally:
            _k32.CloseHandle(snap)
        return table

    def ancestors():
        """(pids, noms d'exe) des processus parents de celui-ci : Claude Code, le shell, le terminal…"""
        table = _process_table()
        pids, exes = [], []
        pid, seen = os.getpid(), set()
        while pid in table and pid not in seen and len(pids) < 40:
            seen.add(pid)
            ppid, exe = table[pid]
            # on ignore explorer.exe & co : la barre des tâches et Alt+Tab lui appartiennent
            if pid != os.getpid() and exe not in GENERIC_EXES:
                pids.append(pid)
                exes.append(exe)
            pid = ppid
        return pids, exes

    def _exe_of(pid):
        h = _k32.OpenProcess(0x1000, False, pid)  # PROCESS_QUERY_LIMITED_INFORMATION
        if not h:
            return ""
        try:
            buf = ctypes.create_unicode_buffer(1024)
            n = wintypes.DWORD(1024)
            if _k32.QueryFullProcessImageNameW(h, 0, buf, ctypes.byref(n)):
                return os.path.basename(buf.value).lower()
            return ""
        finally:
            _k32.CloseHandle(h)

    def foreground():
        """(pid, nom d'exe) de la fenêtre au premier plan, ou (0, '')."""
        hwnd = _u32.GetForegroundWindow()
        if not hwnd:
            return 0, ""
        pid = wintypes.DWORD()
        _u32.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
        return pid.value, _exe_of(pid.value)
else:
    def ancestors():
        return [], []

    def foreground():
        return 0, ""
