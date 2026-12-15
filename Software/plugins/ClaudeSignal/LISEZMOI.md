# Claude signal — plugin Prismatik

Un signal Claude Code sur quelques LEDs seulement :

| Événement Claude Code | Sur les LEDs choisies |
|---|---|
| `Stop` (Claude a fini) | 3 pulsations, puis une lueur qui respire jusqu'à ton prochain message (10 min au maximum) |
| `Notification` (il attend une réponse ou une permission) | pulsation continue |
| `UserPromptSubmit` (tu envoies un message) | le signal s'efface |

Le signal s'efface aussi dès que tu reviens sur la fenêtre où tourne Claude Code.

Il passe par l'**overlay** de l'API Prismatik : pas de verrou. Le mode en cours (capture d'écran, lampe d'ambiance, ambiance…) continue sur les autres LEDs, et le signal se voit même quand les LEDs sont éteintes.

Il faut seulement Python 3 (sans rien à installer avec pip) et une version de Prismatik qui connaît l'overlay (`setoverlay`).

## Installation

1. Active le serveur API de Prismatik (⚙ › App & device › Remote control). Si tu mets une clé, recopie-la dans `config.json` → `"apikey"`.
2. Copie le dossier `ClaudeSignal` dans `C:\Users\<toi>\Prismatik\Plugins\`.
3. Dans Prismatik, onglet **Plugins** : *Reload plugins*, puis active **ClaudeSignal**.
4. Branche Claude Code : `python install_hooks.py` (ou copie le bloc de `claude-code-hooks.json` dans `~/.claude/settings.json`).

> Si le plugin ne démarre pas, Prismatik ne trouve probablement pas `pythonw`. Dans `ClaudeSignal.ini`, mets le chemin complet, par exemple :
> `ExecuteOnWindows=C:\Python312\pythonw.exe C:\Users\<toi>\Prismatik\Plugins\ClaudeSignal\claude_signal.py`

## Réglages (`config.json` → `claude`)

- `leds` : les LEDs du signal, numérotées à partir de 1 (`"1-6"`, `"40-45,88-92"`…). Pour les repérer : `python signalctl.py test 1-6` les allume en blanc 6 s.
- `done_color`, `attention_color` : les couleurs.
- `done_hold`, `done_timeout_s`, `attention_timeout_s` : combien de temps le signal reste.
- `strength` : intensité du signal (0 à 1).
- `follow_brightness` : `true` = suit la luminosité générale de Prismatik, `false` = toujours à pleine luminosité.
- `clear_on_focus`, `focus_apps` : effacer le signal en revenant sur Claude Code (ou sur ces applis).
- `off_mode_flash_s` : durée du flash quand le plugin ne tourne pas (signalctl le fait seul).

Le fichier est relu tout seul dès qu'il change.

## En cas de problème

Le fichier `claude_signal.log`, dans le dossier du plugin, indique ce qui se passe.

- **« Prismatik injoignable »** : le serveur API n'est pas activé, ou le port ou la clé ne correspondent pas.
- **« ne connaît pas l'overlay »** : cette version de Prismatik est trop ancienne.
