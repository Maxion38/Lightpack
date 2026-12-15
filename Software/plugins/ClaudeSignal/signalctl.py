"""Télécommande du plugin Claude signal.

Pour Claude Code (hooks) :
  python signalctl.py claude-done             Claude a fini
  python signalctl.py claude-attention        Claude attend une réponse / une permission
  python signalctl.py claude-clear            efface le signal (nouveau prompt envoyé)

Autres :
  python signalctl.py test 1-6                allume ces LEDs en blanc 6 s pour les repérer
  python signalctl.py status
  python signalctl.py reload                  relit config.json

Si le plugin ne tourne pas, claude-done / claude-attention font quand même un flash
directement via l'API de Prismatik (dans un processus détaché, pour ne pas bloquer Claude Code).
"""
import math
import os
import subprocess
import sys
import time

from signallib import Prismatik, ancestors, hex_to_rgb255, load_config, parse_leds, send_command


def drain_stdin():
    # Claude Code envoie du JSON sur stdin aux hooks ; on le lit (sans jamais bloquer plus de 0,3 s).
    import threading

    def _read():
        try:
            if sys.stdin and not sys.stdin.isatty():
                sys.stdin.read()
        except Exception:
            pass

    th = threading.Thread(target=_read, daemon=True)
    th.start()
    th.join(0.3)


def spawn_detached(args):
    kw = {"stdin": subprocess.DEVNULL, "stdout": subprocess.DEVNULL, "stderr": subprocess.DEVNULL,
          "close_fds": True}
    if os.name == "nt":
        kw["creationflags"] = 0x00000008 | 0x08000000  # DETACHED_PROCESS | CREATE_NO_WINDOW
    else:
        kw["start_new_session"] = True
    exe = sys.executable
    if os.name == "nt" and exe.lower().endswith("python.exe"):
        w = exe[:-10] + "pythonw.exe"
        exe = w if os.path.exists(w) else exe
    subprocess.Popen([exe, os.path.abspath(__file__)] + args, **kw)


def direct_flash(kind):
    """Flash autonome quand le plugin ne tourne pas (overlay, sans verrou)."""
    cfg = load_config()
    c = cfg["claude"]
    color = hex_to_rgb255(c["attention_color"] if kind == "attention" else c["done_color"])
    api = Prismatik(cfg["prismatik_host"], cfg["prismatik_port"], cfg["apikey"])
    try:
        api.connect()
        leds = parse_leds(c["leds"], api.count_leds())
        api.set_overlay_brightness(bool(c.get("follow_brightness", True)))
        dur = float(c["off_mode_flash_s"])
        t0 = time.time()
        while time.time() - t0 < dur:
            el = time.time() - t0
            a = 0.5 - 0.5 * math.cos(2 * math.pi * el / (1.4 if kind == "attention" else 0.8))
            a *= float(c.get("strength", 1.0))
            api.set_overlay(leds, color, int(max(0.0, min(1.0, a)) * 255 + 0.5))
            time.sleep(1 / 30)
    except Exception:
        pass
    finally:
        api.close()  # Prismatik efface l'overlay à la déconnexion


def main():
    args = sys.argv[1:]
    if not args:
        print(__doc__)
        return
    cfg = load_config()
    port = cfg["control_port"]
    cmd = args[0].lower()
    rest = " ".join(args[1:])

    if cmd.startswith("claude-"):
        drain_stdin()
        kind = cmd.split("-", 1)[1]
        if send_command("ping", port, wait_reply=0.3):
            msg = "claude:" + kind
            if kind in ("done", "attention"):
                # on note la fenêtre où tourne Claude Code, pour éteindre le signal quand tu y reviens
                try:
                    pids, exes = ancestors()
                    msg += "|pids=%s|exes=%s" % (",".join(map(str, pids)), ",".join(exes))
                except Exception:
                    pass
            send_command(msg, port)
        elif kind in ("done", "attention"):
            spawn_detached(["_flash", kind])
        return
    if cmd == "_flash":
        direct_flash(rest or "done")
        return

    mapping = {"test": "test:" + rest, "status": "status"}
    msg = mapping.get(cmd, cmd)
    reply = send_command(msg, port, wait_reply=1.0)
    if reply is None:
        print("Le plugin Claude signal ne répond pas. Est-il activé dans Prismatik (onglet Plugins) ?")
        sys.exit(1)
    print(reply)


if __name__ == "__main__":
    main()
