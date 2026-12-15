"""Branche le plugin Claude signal sur Claude Code, dans ~/.claude/settings.json.

Lancer :  python install_hooks.py
  * ajoute les hooks Stop / Notification / UserPromptSubmit vers signalctl.py ;
  * remplace ceux de l'ancien plugin Ambiances (prismactl.py) s'il y en a ;
  * ne touche à aucun autre hook ni réglage ;
  * garde une sauvegarde : settings.json.bak-claudesignal
"""
import json
import os
import shutil
import sys

here = os.path.dirname(os.path.abspath(__file__))
OLD_SCRIPTS = ("prismactl.py", "signalctl.py")


def main():
    ctl = os.path.join(here, "signalctl.py").replace("\\", "/")
    py = sys.executable.replace("\\", "/")
    if py.lower().endswith("pythonw.exe"):
        py = py[:-11] + "python.exe"
    path = os.path.join(os.path.expanduser("~"), ".claude", "settings.json")
    os.makedirs(os.path.dirname(path), exist_ok=True)

    data = {}
    if os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            txt = f.read().strip()
        data = json.loads(txt) if txt else {}
        shutil.copy2(path, path + ".bak-claudesignal")

    hooks = data.setdefault("hooks", {})
    wanted = {"Stop": "claude-done", "Notification": "claude-attention", "UserPromptSubmit": "claude-clear"}
    for event, arg in wanted.items():
        groups = hooks.setdefault(event, [])
        # retire nos anciens hooks (Ambiances ou Claude signal), garde tout le reste à sa place
        for g in groups:
            g["hooks"] = [h for h in g.get("hooks", []) if not any(s in h.get("command", "") for s in OLD_SCRIPTS)]
        groups[:] = [g for g in groups if g.get("hooks")]
        groups.append({"hooks": [{"type": "command", "command": '"%s" "%s" %s' % (py, ctl, arg)}]})

    with open(path, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=2, ensure_ascii=False)
    print("OK - hooks Claude signal dans %s\nPython : %s\nÉvénements : %s" % (path, py, ", ".join(wanted)))


if __name__ == "__main__":
    main()
