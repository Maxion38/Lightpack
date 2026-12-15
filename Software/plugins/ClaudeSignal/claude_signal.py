"""Claude signal — plugin Prismatik.

Tourne en tâche de fond (lancé par Prismatik via ClaudeSignal.ini) :
  * écoute des commandes sur UDP 127.0.0.1:<control_port> (signalctl.py, hooks Claude Code) ;
  * affiche un signal sur quelques LEDs quand Claude Code a fini ou attend une réponse.

Le signal passe par l'overlay de l'API Prismatik : pas de verrou, le mode en cours
(capture d'écran, lampe d'ambiance, ambiance…) continue sur les autres LEDs, et le
signal se voit aussi quand les LEDs sont éteintes.
"""
import json
import math
import os
import signal
import socket
import sys
import time

from signallib import (CONFIG_PATH, GENERIC_EXES, Prismatik, PrismatikError, foreground, hex_to_rgb255,
                       load_config, log, parse_leds)


class Notif:
    def __init__(self, kind, color, start, until, hold):
        self.kind, self.color, self.start, self.until, self.hold = kind, color, start, until, hold
        self.pids, self.exes = set(), set()
        self.was_focused = None  # None = pas encore vérifié

    def watches(self):
        return bool(self.pids or self.exes)

    def alpha(self, now):
        el = now - self.start
        if self.kind == "test":
            return 1.0
        if self.kind == "attention":
            return 0.35 + 0.65 * (0.5 - 0.5 * math.cos(2 * math.pi * el / 1.4))
        # "done" : 3 pulsations franches, puis lueur douce qui respire
        if el < 2.4:
            return 0.5 - 0.5 * math.cos(2 * math.pi * el / 0.8)
        if not self.hold:
            return max(0.0, 1 - (el - 2.4) / 0.6)
        return 0.6 + 0.25 * (0.5 - 0.5 * math.cos(2 * math.pi * (el - 2.4) / 4.0))


class Daemon:
    def __init__(self):
        self.running = True
        self.reload()
        self.notif = None
        self.notif_leds = None
        self.api = None
        self.n = 0
        self.last_sent = None      # (leds, couleur, alpha) envoyés en dernier
        self.overlay_on = False
        self.next_connect = 0.0
        self.test_spec = ""
        self.last_focus_check = 0.0
        self.last_watch = 0.0

        self.udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.udp.bind(("127.0.0.1", self.cfg["control_port"]))
        self.udp.setblocking(False)
        log("Claude signal démarré — contrôle UDP sur", self.cfg["control_port"])

    # ------------------------------------------------------------ état ----
    def config_mtime(self):
        try:
            return os.path.getmtime(CONFIG_PATH)
        except OSError:
            return None

    def reload(self):
        self.mtime = self.config_mtime()
        self.cfg = load_config()
        self.notif_leds = None
        self.last_sent = None
        if getattr(self, "api", None):
            self.drop_api()  # reprend la luminosité choisie à la prochaine connexion

    def status(self):
        return {"connected": self.api is not None, "leds": self.n,
                "signal": self.notif.kind if self.notif else None}

    def signal_leds(self):
        if self.notif_leds is None and self.n:
            testing = self.notif is not None and self.notif.kind == "test"
            self.notif_leds = parse_leds(self.test_spec if testing else self.cfg["claude"]["leds"], self.n)
        return self.notif_leds or []

    # ------------------------------------------------------- commandes ----
    def handle(self, msg, addr):
        msg = msg.strip()
        cmd, _, arg = msg.partition(":")
        cmd = cmd.lower()
        c = self.cfg["claude"]
        now = time.time()
        reply = "ok"
        if cmd == "ping":
            reply = "pong " + json.dumps(self.status(), ensure_ascii=False)
        elif cmd == "status":
            reply = json.dumps(self.status(), ensure_ascii=False)
        elif cmd == "reload":
            self.reload()
        elif cmd == "claude":
            kind, *extras = arg.split("|")
            kind = kind.strip().lower() or "done"
            self.notif_leds = None
            if kind == "clear":
                self.notif = None
            elif kind == "attention":
                self.notif = Notif("attention", hex_to_rgb255(c["attention_color"]), now,
                                   now + c["attention_timeout_s"], True)
            else:
                hold = bool(c["done_hold"])
                self.notif = Notif("done", hex_to_rgb255(c["done_color"]), now,
                                   now + (c["done_timeout_s"] if hold else 3.0), hold)
            if self.notif and c.get("clear_on_focus", True):
                for ex in extras:
                    k, _, v = ex.partition("=")
                    vals = [x for x in v.split(",") if x]
                    if k == "pids":
                        self.notif.pids = {int(x) for x in vals if x.isdigit()}
                    elif k == "exes":
                        self.notif.exes = {x.lower() for x in vals}
                self.notif.exes |= {x.lower() for x in c.get("focus_apps", [])}
                log("signal '%s' — s'éteindra en revenant sur : %s" % (kind, ", ".join(sorted(self.notif.exes)) or "?"))
        elif cmd == "test":
            self.notif = Notif("test", (255, 255, 255), now, now + 6, True)
            self.notif_leds = None
            self.test_spec = arg or c["leds"]
        elif cmd == "quit":
            self.running = False
        else:
            reply = "commande inconnue"
        try:
            self.udp.sendto(reply.encode("utf-8"), addr)
        except OSError:
            pass

    def poll_udp(self):
        while True:
            try:
                data, addr = self.udp.recvfrom(4096)
            except (BlockingIOError, ConnectionResetError, OSError):
                return
            try:
                self.handle(data.decode("utf-8", "replace"), addr)
            except Exception as e:  # une mauvaise commande ne doit jamais tuer le daemon
                log("erreur commande", repr(data), e)

    # -------------------------------------------------------- Prismatik ----
    def ensure_api(self):
        if self.api is not None:
            return True
        if time.time() < self.next_connect:
            return False
        cfg = self.cfg
        try:
            api = Prismatik(cfg["prismatik_host"], cfg["prismatik_port"], cfg["apikey"])
            api.connect()
            self.n = api.count_leds()
            api.set_overlay_brightness(bool(cfg["claude"].get("follow_brightness", True)))
            self.api = api
            self.last_sent = None
            self.notif_leds = None
            log("connecté à Prismatik,", self.n, "LEDs")
            return True
        except (OSError, PrismatikError) as e:
            log("Prismatik injoignable (%s) — nouvel essai dans 5 s. Le serveur API est-il activé ?" % e)
            self.next_connect = time.time() + 5
            return False

    def drop_api(self):
        if self.api:
            self.api.close()
        self.api = None
        self.last_sent = None
        self.overlay_on = False
        self.next_connect = time.time() + 2

    # ------------------------------------------------------------ rendu ----
    def check_focus(self, now):
        """Éteint le signal quand tu reviens sur la fenêtre où tourne Claude Code."""
        nt = self.notif
        if not nt or not nt.watches() or now - self.last_focus_check < 0.25:
            return
        self.last_focus_check = now
        try:
            pid, exe = foreground()
        except Exception:
            return
        if not pid or not exe or exe in GENERIC_EXES:
            return  # barre des tâches, Alt+Tab, bureau… : on attend la vraie fenêtre suivante
        focused = pid in nt.pids or exe in nt.exes
        if nt.was_focused is None:
            nt.was_focused = focused
            if focused:
                # tu regardes déjà Claude Code : juste les pulsations, puis ça s'éteint
                nt.hold = False
                nt.until = min(nt.until, nt.start + 3.0)
            return
        if focused and not nt.was_focused:
            log("%s au premier plan : signal éteint" % exe)
            self.notif = None
            return
        nt.was_focused = focused

    def watch_config(self, now):
        """Relit config.json dès qu'il change (pas besoin de redémarrer)."""
        if now - self.last_watch < 2:
            return
        self.last_watch = now
        m = self.config_mtime()
        if m and m != self.mtime:
            try:
                self.reload()
                log("config rechargée")
            except Exception as e:
                self.mtime = m
                log("config illisible, ancienne version gardée :", e)

    def step(self):
        now = time.time()
        self.watch_config(now)
        self.check_focus(now)
        if self.notif and now > self.notif.until:
            self.notif = None

        if not self.notif:
            if self.overlay_on and self.api:
                try:
                    self.api.clear_overlay()
                except (OSError, PrismatikError):
                    self.drop_api()
                self.overlay_on = False
                self.last_sent = None
            return

        if not self.ensure_api():
            return
        try:
            a = self.notif.alpha(now) * float(self.cfg["claude"].get("strength", 1.0))
            alpha = int(max(0.0, min(1.0, a)) * 255 + 0.5)
            leds = self.signal_leds()
            frame = (tuple(leds), self.notif.color, alpha)
            if frame != self.last_sent:
                if leds:
                    r = self.api.set_overlay(leds, self.notif.color, alpha)
                    if r != "ok":
                        log("overlay refusé :", r)
                self.overlay_on = True
                self.last_sent = frame
        except (OSError, PrismatikError) as e:
            log("connexion perdue :", e)
            self.drop_api()

    def run(self):
        period = 1.0 / max(1, self.cfg["fps"])
        while self.running:
            t = time.time()
            self.poll_udp()
            self.step()
            time.sleep(max(0.002, period - (time.time() - t)))
        self.drop_api()
        log("Claude signal arrêté")


def main():
    try:
        d = Daemon()
    except OSError as e:
        log("Impossible d'ouvrir le port de contrôle (déjà lancé ?) :", e)
        sys.exit(1)

    def stop(*_):
        d.running = False

    signal.signal(signal.SIGINT, stop)
    if hasattr(signal, "SIGTERM"):
        signal.signal(signal.SIGTERM, stop)
    d.run()


if __name__ == "__main__":
    main()
