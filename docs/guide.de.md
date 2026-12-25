<a name="top"></a>
# ExtendedShops: das ganze Handbuch

<p><a href="README.de.md">← Zurück zur kurzen README</a> · <a href="guide.md">English</a> · <b>Deutsch</b></p>

ExtendedShops bringt die Styles und Kleidung der NPCs von GTA VI in die Shops des Spiels und lässt dich
[als eine von über 200 Story-Figuren spielen](#play-as). Hier steht alles darüber an einem Ort: Installation, Funktionen, Einstellungen, andere Mods, Hilfe bei Problemen und wie
der Mod innen funktioniert. Die [README](README.de.md) ist die Kurzfassung. Im
[Wiki](https://github.com/iMex6K/ExtendedShops/wiki/Startseite) steht derselbe Text, eine Seite pro Kapitel.

<details open>
<summary><b>Inhalt</b></summary>

- [Installation](#installation): [Voraussetzungen](#voraussetzungen) · [Installieren](#installieren) · [Aktualisieren](#aktualisieren) · [Deinstallieren](#deinstallieren)
- [Deine Wahl](#deine-wahl): die vier Voreinstellungen
- [Funktionen](#funktionen): [In den Shops](#in-den-shops) · [NPC-Styles](#npc-styles) · [Passend für deinen Körper](#passend-für-deinen-körper) · [NPC-Kleidung](#npc-kleidung) · [Play as](#play-as) · [Zufalls-Look](#zufalls-look) · [Mod-Styles wieder entfernen](#mod-styles-wieder-entfernen)
- [Wo du NPC-Kleidung findest](#npc-kleidung-staender)
- [Bilder](#screenshots)
- [Einstellungen](#einstellungen): [Das Menü des Mods](#das-menü-des-mods) · [Schalter](#schalter) · [Texte](#texte) · [Logo und Symbol](#logo-und-symbol) · [Dateien](#dateien) · [Logs](#logs)
- [Styles sortieren helfen](#sortieren-helfen): [Sortieren](#styles-in-die-richtigen-tabs-sortieren) · [Kopien finden](#gleich-aussehende-styles-finden) · [Einschicken](#deine-sortierung-einschicken)
- [Den Mod übersetzen](#mod-uebersetzen): [Übersetzung anlegen](#eine-übersetzung-anlegen) · [Worauf achten](#worauf-du-achten-musst) · [Einschicken](#deine-übersetzung-einschicken)
- [Andere Mods](#andere-mods): [Protagonist Swap](#protagonist-swap) · [Modmee](#modmee) · [Kerosene](#kerosene) · [Wardrobe Studio](#wardrobe-studio)
- [Hilfe bei Problemen](#hilfe): [Der Mod startet nicht](#der-mod-startet-nicht) · [Shops und Styles](#shops-und-styles) · [Deine Figur](#deine-figur) · [Spielstand zurückholen](#einen-spielstand-zurückholen)
- [Bekannte Probleme](#bekannte-probleme)
- [Fehler gefunden?](#fehler-gefunden)
- [Für Modder](#für-modder): [Wie es funktioniert](#wie-es-funktioniert) · [Alle Styles im Überblick](#alle-styles-im-überblick) · [Selbst bauen](#selbst-bauen)
- [Mod-API](#mod-api)
- [Credits, Lizenz und Urheberrecht](#credits-und-lizenz)

</details>

<a name="installation"></a>

<img src="images/readme/section-installation.de.jpg?v=5" alt="Installation" width="100%">

<p align="center">
  <a href="https://github.com/iMex6K/ExtendedShops/releases/latest"><img src="images/readme/download.de.png" alt="Herunterladen" width="358"></a>
</p>

> [!IMPORTANT]
> **Download:** [**neuestes Release**](https://github.com/iMex6K/ExtendedShops/releases/latest). Nimm `ExtendedShops-Setup-<version>.exe` (empfohlen, installiert
> alles für dich). Die `ExtendedShops-<version>.zip` ist für die Installation von Hand;
> das Setup liegt auch darin.

> [!WARNING]
> **Sichere zuerst deine Speicherstände.** Das Setup kopiert deine Spielstände, bevor es den Mod installiert, siehe
> [Installieren](#installieren). Wenn du die Zip von Hand installierst, kopiere deine Spielstände vorher in einen
> anderen Ordner.

### Voraussetzungen

| | |
|---|---|
| **Spiel** | GTA VI, Xbox-Series-Build **1.0.2.1**. Auf anderen Builds funktioniert der Mod nicht: Er vergleicht vor jeder Änderung den Code des Spiels und lässt ihn unverändert, wenn er nicht übereinstimmt. Nur für den Einzelspieler |
| **Runner** | Ein larp-basierter Runner: LarpCity (getestet mit v1.4-rc.1) oder [Vodka](https://github.com/Viztay/vodka-Copia) (getestet mit 0.7.6). Das Setup findet auch andere larp-Forks und zeigt sie als ungetestet |
| **[VISE](https://github.com/letilav0/VISE)** | **0.9.7** oder neuer. Mit einem älteren VISE wird der Mod noch geladen, fordert dich aber bei jedem Spielstart auf, VISE zu aktualisieren. Das Setup-Programm installiert oder aktualisiert VISE für dich |
| **Andere Mod-Loader** | Der Mod ist nur mit VISE getestet. Andere Loader wie ViceHook (von Kerosene verwendet) sind ungetestet. Die Nutzung zusammen mit ExtendedShops geschieht auf eigene Gefahr und kann Fehler auslösen, zum Beispiel bei der Steuerung mit dem Controller |
| **Optional** | `vise-menu.asi` (gehört zu VISE): dessen <kbd>F4</kbd>-Menü hat einen Eintrag, der das Menü des Mods öffnet |
| **Speicherplatz** | Angepasste Kopien der NPC-Styles werden auf der Festplatte gespeichert. Bei **On demand** (Standard) sind das nur die Styles, die du trägst oder ansiehst. **All in advance** speichert alle Styles und braucht deutlich mehr Platz |

### Installieren

1. `ExtendedShops-Setup-<version>.exe` aus dem [neuesten Release](https://github.com/iMex6K/ExtendedShops/releases/latest) herunterladen und starten.
2. Deinen Runner auswählen. Das Setup durchsucht die üblichen Ordner. Einen anderen Ordner fügst du mit **Add folder**
   hinzu. Bei Vodka wählst du den Ordner mit `vodka.exe`.
3. Die Übersicht prüfen. Sie zeigt die anderen Mods im Ordner, ob sie mit ExtendedShops funktionieren, und alles, was
   die Installation verhindert: Das Spiel läuft noch, Schreibrechte fehlen, der Speicherplatz reicht nicht oder VISE
   ist zu alt.
4. **Install** drücken. Das Setup sichert deine Spielstände, installiert oder aktualisiert auf Wunsch VISE, kopiert die
   Dateien und legt einen Uninstaller an. Zum Schluss prüft es den Ordner.

<details>
<summary><b>Wo die Sicherungen liegen und was du tust, wenn keine Spielstände gefunden werden</b></summary>

- Die Sicherungen liegen in `%LOCALAPPDATA%\ExtendedShops\Save backups`; pro Spielstand-Ordner bleiben die neuesten
  drei. **Save backups** auf der letzten Seite des Setups öffnet den Ordner.
- Findet das Setup keine Spielstände, fragt es beim Klick auf Install nach ihrem Ordner. Tipp ihn ein, füg ihn ein oder
  wähl ihn mit **Browse** (den Ordner `data`, den Nummern-Ordner darin oder `saves` selbst). Du kannst auch ohne Sicherung
  installieren.
- **Set save folder** oder **Change save folder** in der Zeile eines Runners macht dasselbe, jederzeit. Das Setup merkt
  sich den Ordner.

</details>

<details>
<summary><b>Dein Runner steht nicht in der Liste</b></summary>

Für einen einzelnen Ordner nimm **Add folder**. Soll das Setup ihn jedes Mal finden, öffne **Runner settings
(runners.ini)** auf der Seite Runner folders, trag den Runner oder einen Suchordner ein, speichere und drück **Search
again**. [So funktioniert runners.ini](../tools/installer/README.md#finding-runners-runnersini) (englisch)

</details>

<details>
<summary><b>Von Hand installieren</b></summary>

1. Das neueste [Release](https://github.com/iMex6K/ExtendedShops/releases/latest) herunterladen (oder selbst bauen,
   siehe [Selbst bauen](#selbst-bauen)).
2. Den Inhalt des `bin`-Ordners in den `bin`-Ordner des Runners kopieren, dort, wo `vise.ini` liegt (bei Vodka der
   Ordner mit `vodka.exe`, wo auch VISE hinkommt):

   ```
   bin\plugins\ExtendedShops.asi                 der Mod, wird von VISE geladen
   bin\plugins\ExtendedShops\logo.png            Bild für die Kacheln der NPC-Styles
   bin\plugins\ExtendedShops\symbol.png          optionales kleines Symbol über dem Logo
   bin\plugins\ExtendedShops\converter\esconvert.exe       der Konverter, der Styles an deinen Körper anpasst
   bin\plugins\ExtendedShops\converter\convert_models.txt  die Liste der Modelle, die er umwandelt
   bin\plugins\ExtendedShops\converter\ExtendedShops Converter.exe  passt die Styles ohne laufendes Spiel an
   bin\scripts\ExtendedShops_pause_icon.luau     VISE-Skript: das Logo an der Zeile im Pause-Menü
   bin\scripts\ExtendedShops\pause_icon.png      dessen Bild
   ```

3. Spiel starten (siehe unten).

</details>

**Erster Start:** Der Mod fragt, wie du spielen willst (siehe [Deine Wahl](#deine-wahl)), und schreibt seine
Einstellungen in `bin\plugins\ExtendedShops\ExtendedShops.ini`. Dann zu einem Friseur, Haarsalon, Nagelstudio,
Tattoostudio oder Kleidungsgeschäft gehen. NPC-Styles werden geladen, wenn der Shop sie zeigt, deshalb kann es einige
Sekunden dauern, bis ein neuer Tab vollständig ist.

> [!TIP]
> Wenn der Mod im Spiel nicht erscheint, siehe [Hilfe bei Problemen](#hilfe).

> [!NOTE]
> **Virenscanner-Warnungen.** Einzelne Scanner schlagen bei `ExtendedShops-Setup-<version>.exe` und beim Uninstaller
> an. Bei unserer letzten Prüfung waren das Microsoft Defender (ein Machine-Learning-Treffer, der Name endet auf
> `!ml`), SecureAge und Skyhigh. Alle Treffer waren heuristisch: Der Scanner bewertet, wie sich ein Programm verhält,
> und hat keine bekannte Schadsoftware erkannt. Das Setup enthält andere Programme, schreibt sie in deinen
> Runner-Ordner und kann VISE von GitHub laden, und der Uninstaller löscht sich am Ende selbst. Außerdem ist es nicht
> signiert, deshalb kann Windows SmartScreen vor dem Start nachfragen.
>
> Du kannst es selbst prüfen: Der [Quellcode](../tools/installer) liegt hier, [GitHub
> Actions](../.github/workflows/release.yml) baut daraus die Release-Dateien, die Release-Seite zeigt zu jeder Datei
> ihre SHA-256, und die Release-Notes verlinken die VirusTotal-Ergebnisse. Wenn du das Setup nicht starten möchtest,
> installiere den Mod von Hand aus der Zip. Sie enthält dieselben Dateien.

### Aktualisieren

<p align="center">
  <img src="screenshots/update-popup.jpg?v=2" alt="Das Update-Fenster des Mods beim Spielstart" width="100%"><br>
  <sub>Das Update-Fenster des Mods beim Spielstart</sub>
</p>

**Im Spiel:** Wenn ein neueres Release verfügbar ist, zeigt der Mod beim Spielstart dieses Fenster.

| Knopf | Was er macht |
|---|---|
| **Start update** | Lädt das Setup von GitHub, prüft seine SHA-256, sichert deine Dateien nach `plugins\ExtendedShops\update\backup-<Version>\` und installiert |
| **Later** | Fragt beim nächsten Start wieder |
| **Open changelog** | Zeigt im Vollbild, was neu ist. <kbd>X</kbd> / <kbd>□</kbd> oder <kbd>Tab</kbd> öffnet die Release-Seite |

- Manche Updates werden bei laufendem Spiel installiert. Wenn das Release einen Neustart braucht oder VISEs
  Plugin-Watch aus ist, wird das Update installiert, nachdem du das Spiel geschlossen hast. Währenddessen ist oben am
  Bildschirm ein kleines Fenster zu sehen. Starte das Spiel erst wieder, wenn es verschwunden ist. Startest du das
  Spiel früher, wird das Update beim nächsten Schließen installiert.
- Schlägt die Installation fehl, werden die vorherigen Dateien wiederhergestellt.
- Dieselben Knöpfe gibt es auf der Menüseite **Settings** unter Updates. Die [Schalter](#schalter) heißen
  `check_updates`, `update_check_minutes` und `auto_update`. Ein Update wird nur installiert, wenn du es bestätigst.

**Mit dem Setup:** Starte es noch einmal. Es behält deine Einstellungen, bietet zuerst an, sich selbst zu
aktualisieren, und fragt nach, bevor es eine ältere Version über eine neuere legt.

**Von Hand:** Spiel schließen und den `bin`-Ordner des Releases über die alten Dateien kopieren.

> [!IMPORTANT]
> Neue Styles und neue Menüpunkte brauchen immer einen Neustart, weil sich die Item-Tabellen des Spiels nur einmal pro
> Sitzung erweitern lassen.

<details>
<summary><b>Den Mod bei laufendem Spiel austauschen, und Versionsnummern</b></summary>

Mit `enable_plugin_watch = true` in der `vise.ini` kannst du `ExtendedShops.asi` bei laufendem Spiel ersetzen, und
VISE lädt die neue Version. Dein Shop-Besuch läuft weiter: Gerade gekauftes Make-up behält sein Häkchen und **Remove
Makeup**, nicht gekaufte Vorschauen werden entfernt, und die Styles der anderen Figur behalten Namen und Badges. Ein
offenes Shop-Menü wird nicht aktualisiert. Verlasse den Shop und betritt ihn wieder.

Versionsnummern folgen [Semantic Versioning](https://semver.org), `MAJOR.MINOR.PATCH`: Die letzte Zahl steigt bei
Fehlerbehebungen, die mittlere bei neuen Funktionen, die erste bei Änderungen, die nicht mit früheren Versionen
kompatibel sind. Ein Testbuild trägt die Nummer des kommenden Releases und eine Build-Nummer, etwa `1.1.0-dev.51`, und
gilt als älter als dieses Release. Update-Prüfung und Setup bieten nur Releases an, nie Testbuilds.

</details>

### Deinstallieren

1. **Zuerst empfohlen:** im Spiel das Menü des Mods öffnen, auf **Styles** gehen und für Jason und für Lucia **Remove
   all styles of the mod** benutzen. Das zieht auch NPC-Kleidung aus und ersetzt sie durch Kleidung des Spiels, die du
   besitzt. Kann ein Teil nicht ersetzt werden, erscheint eine Meldung. Danach das Spiel speichern. NPC-Styles und
   NPC-Kleidung, die noch in einem Spielstand stehen, kann das Spiel ohne den Mod nicht zeigen.
2. Spiel schließen und **Uninstall ExtendedShops** starten (in Windows unter *Installierte Apps* oder
   `bin\plugins\ExtendedShops\Uninstall ExtendedShops.exe`). Es sichert zuerst deine Spielstände. Deine Einstellungen
   und angepassten Styles bleiben erhalten, wenn du nichts anderes wählst. Nach einer Installation von Hand:
   `bin\plugins\ExtendedShops.asi`, den Ordner `bin\plugins\ExtendedShops\`,
   `bin\scripts\ExtendedShops_pause_icon.luau` und den Ordner `bin\scripts\ExtendedShops\` löschen.

<a name="deine-wahl"></a>

<img src="images/readme/section-choice.de.jpg?v=6" alt="Deine Wahl" width="100%">

Beim ersten Start fragt der Mod, wie du spielen willst, und bietet vier Voreinstellungen an. Bei einer neuen
Installation ist **Complete** vorgewählt:

| | Immersive | Complete (empfohlen) | Lite |
|---|---|---|---|
| **Gesperrte Styles** (Magazine, Kapitel, Editionen, Packs) | freigeschaltet | freigeschaltet | freigeschaltet |
| **NPC-Styles** | in den Shops | in den Shops | in den Shops |
| **Styles der anderen Figur** | nicht in deinen Shops | in deinen Shops, in einem eigenen Tab | in deinen Shops, in einem eigenen Tab |
| **NPC-Frisuren** | nur die für den gespielten Körper | für beide Körper | für beide Körper |
| **Preise** | ein NPC-Style kostet so viel wie der spieleigene Style, auf dem er aufsetzt, NPC-Kleidung so viel wie die Teile ihrer Art in den Läden | wie Immersive | NPC-Styles und NPC-Kleidung sind kostenlos |
| **Verteilung auf die Shops** | wie im Originalspiel verkauft jeder Shop einen eigenen, festen Teil der Styles; andere Shops verkaufen andere Styles | jeder Shop verkauft alles | jeder Shop verkauft alles |
| **Passend für deinen Körper** | ja, aus deinen Spieldateien, sobald du einen Style trägst oder ansiehst | wie Immersive | nicht angepasst: kein zusätzlicher Speicherplatz, dafür schweben mehr Frisuren, Piercings und Grillz oder sitzen falsch |
| **Play as** | nur Figuren, die du getroffen hast | jede Figur | jede Figur |

**Custom** fragt jede Einstellung einzeln ab. Die Voreinstellung und jede einzelne Einstellung kannst du später
ändern, im Menü des Mods (Pause-Menü → **ExtendedShops**) oder in der `ExtendedShops.ini`. Jeder Schalter steht unter
[Einstellungen](#einstellungen).

<p align="center">
  <img src="screenshots/menu.jpg?v=6" alt="Das Menü des Mods, geöffnet aus dem Pause-Menü des Spiels" width="100%"><br>
  <sub>Das Menü des Mods, geöffnet aus dem Pause-Menü des Spiels: vier Voreinstellungen und eine Seite für jede Einstellung</sub>
</p>

<a name="funktionen"></a>

<img src="images/readme/section-features.de.jpg?v=7" alt="Funktionen" width="100%">

### In den Shops

Der Mod ergänzt die Shop-Menüs des Spiels um eigene Tabs und Kacheln mit seinen Styles und seiner Kleidung.

| Shop | Was neu ist |
|---|---|
| **Friseur / Haarsalon** | Jede Frisur, jeder Bart, jede Farbe und jedes Make-up des Spiels, die NPC-Frisuren nach Länge und Art (Short ... Mohawk) und ein Tab **Variants**, NPC-Haarfarben nach Farbfamilie, NPC-Make-up, NPC-Bärte und -Schnurrbärte mit ihren Farben, ein Tab **Jason** bzw. **Lucia** für die Styles der anderen Figur, **Remove Mod Styles** in der Hauptliste |
| **Tattoostudio** | Jedes Tattoo, Piercing und Grillz, ein NPC-Tab für jede Tattoo-Zone und für Piercings, die Gang-Gesichtstattoos unter Kopf & Hals, NPC-Grillz, die Tattoos der anderen Figur, **Remove Mod Tattoos / Piercings / Grillz** neben Grillz |
| **Nagelstudio** | Jeder Nagel-Style, dazu die Tabs **Fingernails** und **Toenails** mit den NPC-Nägeln |
| **Kleidungsgeschäfte** | Die Kleidung, die nur NPCs tragen, an den Ständern ihrer Art, in allen ihren Farben (siehe [NPC-Kleidung](#npc-kleidung)) |

- **Volle Shop-Listen:** Jede Filiale verkauft alles, was irgendein Shop dieser Art verkauft. Mit
  `all_styles_everywhere=0` verkauft jeder Shop stattdessen einen eigenen, festen Teil der neuen Styles, wie im
  Originalspiel. Das lässt sich auf der Menüseite **Shops** für alle Shops, für eine Art Shop, für eine Kategorie oder
  für einen einzelnen Tab einstellen
- **Gesperrte Styles offen:** Styles, die ein Magazin, ein Story-Kapitel, eine Edition oder ein Pack voraussetzen,
  sind von Anfang an kaufbar
- **Styles beider Figuren:** Lucias Shops verkaufen auch Jasons Styles und Jasons Shops auch Lucias. Tabs, die nur der
  Shop der anderen Figur hat, kommen dazu: Lucia bekommt Bart und Rasur, Jason Make-up. Die Styles der anderen Figur
  stehen in einem eigenen Tab **Jason** oder **Lucia**
- **Kaufen:** Du bestätigst einen Kauf wie bei den Styles des Spiels. Danach zeigt die Kachel den Haken des Spiels,
  und der Style ist im Inventar und im Spielstand. Ein NPC-Style kostet so viel wie der Style des Spiels, auf dem er
  basiert. Die Preise lassen sich ausschalten
- **Speichern:** Gekaufte Styles werden wie die Artikel des Spiels gespeichert. Der Mod zieht sie nach dem Laden eines
  Spielstands und nach einem Figurenwechsel wieder an
- **Kamera:** Die Vorschau von NPC-Styles nutzt dieselbe Kamera und Pose wie die Styles des Spiels von derselben Art.
  Bei NPC-Tattoos kannst du mit <kbd>Bild auf</kbd> / <kbd>Bild ab</kbd> (Steuerkreuz hoch / runter) eine andere
  Kamera wählen. Der Mod speichert deine Wahl. In den Vorschauen von Kopf & Hals bindet <kbd>T</kbd> (<kbd>L3</kbd>)
  die Haare zurück, damit Gesicht, Hals und Ohren sichtbar sind
- **Frisuren-Varianten auf einer Kachel:** Frisuren mit demselben 3D-Modell teilen sich eine Kachel. V (Controller:
  View) wechselt zwischen den Varianten. Ist **Shop tiles** auf eine Reihe gestellt, geht das mit Steuerkreuz hoch /
  runter

### NPC-Styles

- **6.401 NPC-Styles als Shop-Artikel:** Frisuren, Bärte und Schnurrbärte, Haar- und Bartfarben, Make-up, Tattoos,
  Piercings, Nägel und Grillz, die das Spiel nur NPCs anzieht, jeweils neben den Artikeln derselben Art
- **Tabs:** NPC-Styles sind nach Art sortiert:

  | Wo | Tabs mit NPC-Styles |
  |---|---|
  | Friseur, Frisuren | **Short**, **Medium**, **Long**, **Braids**, **Buns**, **Ponytails**, **Dreads**, **Afro**, **Mohawk**, **Variants** |
  | Friseur, Haarfarben | **Blonde**, **Bleach Blonde**, **Platinum**, **Brown**, **Black**, **Red & Fantasy**, **Other Colors** |
  | Friseur, Bärte | Je ein Tab für Bärte und Schnurrbärte und für ihre Farben |
  | Friseur, Make-up | **Lipstick**, **Eyeshadow**, **Eyeliner**, **Blush**, **Brows**, **Lashes**, **Other Makeup**. Von jeder Art kannst du eins gleichzeitig tragen. In Brows und Lashes sind auch die Brauen und Wimpern aller NPCs |
  | Nagelstudio | **Fingernails**, **Toenails**. Beides geht gleichzeitig |
  | Tattoostudio, Tattoos | **NPCs** in jeder Zone |
  | Tattoostudio, Piercings | **Piercing Sets**, **Earrings**, **Nose Piercings**, **Lip Piercings**, **Brow Piercings**, **Other Piercings** |
  | Tattoostudio, Grillz | Ein Tab für die des Spiels und einer für die NPC-Grillz |

- **Grillz in mehr Farben:** jedes Grill-Design des Spiels (Panels, Bejeweled, Window Frame, Canine Panels, Gem
  Bejeweled, für Jason und Lucia) in White, Gunmetal, Orange, Pink, Cyan, Lime, Red und Beige, 80 Grillz, und 32
  zweifarbige (Gold mit farbigen Steinen, Weiß mit goldenen) im NPC-Tab der Grillz im Tattoostudio
- **Tab für Varianten:** NPC-Frisuren, die das 3D-Modell einer Frisur aus dem Shop nutzen, stehen im Tab **Variants**.
  Die anderen Tabs enthalten die Frisuren, die kein Shop des Spiels verkauft
- **Gang-Gesichtstattoos:** die Gesichtstattoos der NPCs im Tattoostudio unter Kopf & Hals
- **Namen, Logo und Badge:** Jeder NPC-Style hat einen Namen, zum Beispiel "Wavy Lob" oder "Tourist Lipstick". Seine
  Kachel zeigt das ExtendedShops-Logo, und wo das Spiel einen Pack-Namen zeigt, steht der Name des Mods. NPC-Piercings
  haben im Spiel kein Metall und wären im Studio schwarz. Der Mod macht sie silbern
- **Laden:** Das Spiel kann einen NPC-Style nur zeigen, solange ein NPC-Outfit geladen ist, das ihn enthält. Der Mod
  lädt dieses Outfit, sobald der Style im Shop gezeigt oder getragen wird. Dafür wird kein NPC erzeugt

<details>
<summary><b>In Zahlen</b></summary>

| | |
|---|---:|
| **NPC-Styles als neue Shop-Artikel** | **6.401** |
| &nbsp;&nbsp;Tattoos (einschließlich der Gang-Gesichtstattoos) | 3.009 |
| &nbsp;&nbsp;Frisuren | 1.290 |
| &nbsp;&nbsp;Bartfarben | 907 |
| &nbsp;&nbsp;Haarfarben | 376 |
| &nbsp;&nbsp;Piercings | 301 |
| &nbsp;&nbsp;Make-up | 219 |
| &nbsp;&nbsp;Nägel | 181 |
| &nbsp;&nbsp;Bärte und Schnurrbärte | 100 |
| &nbsp;&nbsp;Grillz | 18 |
| **Styles des Spiels in Shops, die sie vorher nicht hatten** (Styles der anderen Figur, Styles ohne Shop) | **1.337** |
| **Neu in den Shops, insgesamt** | **rund 7.700** |

Dazu jeder Magazin-, Kapitel-, Editions- und Pack-Style freigeschaltet, und die Brauen und Wimpern aller NPCs (371
Brauen, 37 Wimpern; `npc_brows=0` lässt sie weg). Frisuren mit demselben 3D-Modell teilen sich eine Kachel, deshalb
zeigen die Frisuren-Tabs weniger Kacheln als Styles.

**Vergleich mit den Styles des Spiels:** Wir haben 4.768 NPC-Styles mit den Styles des Spiels verglichen
([Style-Prüfung](styles/style_check.md); später ergänzte Frisuren sind nicht enthalten). **849 sind einzigartig**: Sie
haben ein 3D-Modell oder Texturen, die kein Style des Spiels hat. **383 sind Varianten**: Sie nutzen das Modell eines
Styles, den das Spiel verkauft, in anderer Farbe, anderem Muster oder Material. Die übrigen 3.536, vor allem Tattoos,
Make-up und Farben, ließen sich nicht vergleichen, weil ihr Aussehen nicht aus den Spieldateien hervorgeht. Die
vollständigen Listen stehen in [`docs/styles`](styles).

</details>

### Passend für deinen Körper

<p align="center">
  <img src="images/shots/feat-same-hair.jpg?v=3" alt="Jason und Lucia mit derselben NPC-Frisur" width="100%"><br>
  <sub>Jason und Lucia mit derselben NPC-Frisur, jeweils an den eigenen Körper angepasst</sub>
</p>

Viele NPC-Frisuren, -Bärte, -Piercings und -Grillz sind für den Kopf eines bestimmten NPCs gemacht. An einem anderen
Kopf schweben sie oder sitzen an der falschen Stelle. Der Mod passt sie an Jasons und Lucias Kopf an und nutzt dafür
deine eigenen Spieldateien. Jason, Lucia und NPCs können denselben Style gleichzeitig tragen.

Die Menüseite **Fit NPC styles** hat einen Schalter, **Fit NPC styles**, und eine Auswahl, **When to fit**:

| When to fit | Was passiert |
|---|---|
| **On demand** (Standard, empfohlen) | Ein Style wird angepasst, wenn du ihn trägst oder im Shop ansiehst. Das dauert einige Sekunden. Bis der Style fertig ist, zeigt die Kachel "Being fitted to Jason" (oder Lucia) |
| **All in advance** | Jeder Style wird einmal im Hintergrund angepasst. Während du in einem Shop bist, pausiert das Anpassen. Nach einem Neustart des Spiels wird es fortgesetzt. Nach einem Update, das das Anpassen verbessert, läuft es noch einmal |

- **Gesichter anderer Mods:** Gibt ein anderer Mod Jason oder Lucia ein neues Gesicht, werden die Styles auch daran
  angepasst
- **Kleidung** ist von dieser Einstellung nicht betroffen. Wenn du [als andere Figur spielst](#play-as), wird deine
  Kleidung immer an deren Körper angepasst
- **Fit all again** (bei All in advance) passt alle Styles neu an. **Delete fitted files** löscht beim nächsten
  Spielstart alle angepassten Styles, auch die für andere Gesichter und Körper
- **Wenn ein Style trotzdem nicht passt,** melde ihn im Shop mit <kbd>R3</kbd> + Steuerkreuz runter oder
  <kbd>Strg</kbd> + <kbd>Umschalt</kbd> + <kbd>C</kbd>. Der Mod passt ihn dann auf vier verschiedene Arten neu an und
  nimmt das beste Ergebnis

<details>
<summary><b>Alle Styles vor dem Spielen anpassen</b></summary>

Auf einem langsameren PC dauert es lange, alle Styles anzupassen, und die Bildrate im Spiel sinkt. Du kannst die
Styles auch bei geschlossenem Spiel anpassen: mit **Fit NPC styles** auf der letzten Seite des Setups. Später öffnest
du diese Seite mit `ExtendedShops Converter.exe` oder `esconvert.exe` in `plugins\ExtendedShops\converter\`.

- Die Seite zeigt den Fortschritt und die Restzeit. Du kannst sie jederzeit schließen. Startest du das Spiel, bevor
  alles fertig ist, wird das Anpassen im Spiel fortgesetzt.
- Der Spielordner wird aus `game_folder.txt` gelesen (der Mod schreibt die Datei, während das Spiel läuft), aus
  `[Convert] game_folder=` oder an den üblichen Installationsorten gesucht. Mit **Game folder** wählst du einen
  anderen Ordner.
- Die Styles werden auch an Gesichter anderer Mods angepasst. Diese Gesichter stehen unter dem Runner, nachdem du sie
  einmal im Spiel benutzt hast.

</details>

<details>
<summary><b>Angepasste Styles sind nach einem Absturz aus</b></summary>

Stürzt das Spiel ab, während es einen angepassten Style lädt, werden die angepassten Styles beim nächsten Start
ausgeschaltet, und der Mod zeigt eine Meldung. Dasselbe passiert nach zwei Sitzungen hintereinander, die nicht normal
beendet wurden und für die der Mod keine Ursache gefunden hat. Mit **Use fitted styles again** auf der Seite **Fit NPC
styles** schaltest du sie wieder ein. Der Knopf ist nur zu sehen, solange sie aus sind. Auch die nächste Version des
Mods schaltet sie wieder ein. Nach jedem anderen Absturz bleiben sie an, und die Meldung nennt die Stelle des
Absturzes.

</details>

### NPC-Kleidung

<table>
  <tr>
    <td width="50%"><img src="screenshots/npc-clothing.jpg?v=3" alt="NPC-Kleidung an einem T-Shirt-Ständer"><br><sub>NPC-Kleidung an einem T-Shirt-Ständer</sub></td>
    <td width="50%"><img src="screenshots/npc-clothing-lucia.jpg?v=2" alt="NPC-Kleidung an einem von Lucias Ständern, hier als Jada Watts"><br><sub>NPC-Kleidung an einem von Lucias Ständern, hier als Jada Watts</sub></td>
  </tr>
</table>

- **Auswahl:** Die Kleidungsgeschäfte verkaufen über 27.800 Teile, die im Originalspiel nur NPCs tragen: 13.991 für
  Jason und 13.836 für Lucia. Jede Farbe und jedes Muster ist mitgezählt, identische Kopien nicht. Die Teile hängen an
  den Ständern bei der Kleidung des Ladens von derselben Art. [Wo du NPC-Kleidung findest](#npc-kleidung-staender)
  zeigt jeden Ständer und seine Läden
- **Farben:** Alle Farben eines Teils teilen sich eine Kachel. Ein Farbrad in der Ecke der Kachel bedeutet, dass es
  weitere Farben gibt. Mit <kbd>V</kbd> (Controller: View) wechselst du zwischen ihnen. Die Zeile unter dem Namen
  nennt die aktuelle Farbe
- **Kleiderschrank:** Gekaufte Teile werden mit dem Spielstand gespeichert und sind im Kleiderschrank und in Umkleiden
  verfügbar. Im Kleiderschrank hat jede Gruppe dafür ein eigenes Fach „ExtendedShops“, zum Beispiel unter Tops >
  Shirts
- **Läden:** Standardmäßig verkauft jeder Laden alle Teile für seine Ständer. Wenn du den Läden auf der Menüseite
  **Shops** ein eigenes Sortiment gibst, verkauft jeder Laden nur Teile, die zu seinem Stil passen; Uniformen und
  Arbeitskleidung gibt es dann in den Secondhandläden. Um NPC-Kleidung aus allen Läden zu entfernen, schalte **NPC
  clothing** aus
- **Preise** liegen im Preisbereich der Teile, die die Läden von derselben Art verkaufen, und richten sich nach den
  NPCs, die das Teil tragen. Kleidung reicher NPCs kostet fast so viel wie das teuerste Teil, Arbeitskleidung und
  Kleidung armer NPCs fast so wenig wie das billigste. Farben desselben Teils können verschieden viel kosten. Ohne
  Preise (Voreinstellung Lite) ist NPC-Kleidung kostenlos
- **Ausziehen:** Zieh ein anderes Teil an. **Remove all styles of the mod** im Menü des Mods zieht alle NPC-Teile aus
  und ersetzt sie durch Kleidung des Spiels, die du besitzt. Gekaufte NPC-Teile behältst du
- **Wardrobe Studio:** Solange Wardrobe Studio geladen ist, ist NPC-Kleidung deaktiviert. Bereits gekaufte Teile
  [können aus deinem Spielstand verloren gehen](#andere-mods)
- **Darstellungsfehler:** Nicht jedes Teil wurde im Spiel geprüft. Wenn ein Teil falsch aussieht, [melde es
  bitte](#fehler-gefunden). Sammle dafür mehrere Teile mit Namen in einem Bericht

### Play as

<p align="center">
  <img src="screenshots/play-as.jpg?v=3" alt="Die Seite Play as im Menü des Mods: die Liste der Story-Figuren" width="100%"><br>
  <sub>Die Seite Play as im Menü des Mods: die Liste der Story-Figuren</sub>
</p>

Du kannst als eine von über 200 Story-Figuren spielen. Für Jason stehen männliche Figuren zur Auswahl, für Lucia
weibliche.

- **Figur wählen:** Öffne die Menüseite **Play as** und wähle eine Figur. Um zurückzuwechseln, wähle Jason oder Lucia
  oben in der Liste. **Search** filtert die Liste nach Namen. Am Controller wählst du den Anfangsbuchstaben mit
  links / rechts
- **Was sich ändert:** Gesicht, Haut, Brauen und Wimpern. Ist **Body shape and height** an (Standard), ändert sich
  auch der Körper, und deine Kleidung wird an ihn angepasst
- **Was gleich bleibt:** Kleidung, Haare, gekaufte Styles, Waffen, Geld, Spielstand und Stimme. Deine Styles werden an
  das neue Gesicht angepasst
- **Nur Figuren, die du getroffen hast (Only characters you have met):** Ist diese Einstellung an, enthält die Liste
  nur Figuren, die du in der Story schon getroffen hast. Kommt eine neue Figur dazu, erscheint eine Meldung. In der
  Voreinstellung Immersive ist sie an, in den anderen aus
- Deine Wahl wird pro Spielstand gespeichert, für Jason und Lucia getrennt
- **Andere Mods:** Play as ist deaktiviert, solange Protagonist Swap oder Modmee geladen ist. Die Seite zeigt dann,
  welcher Mod der Grund ist. Neben [Kerosene](#kerosene) funktioniert es, Kerosenes Körper-Regler haben dann aber
  kaum oder keine Wirkung

### Zufalls-Look

<img src="screenshots/random-panel.jpg?v=3" alt="Das Zufalls-Look-Panel" width="100%">

- **Funktion:** Der Zufalls-Look gibt deiner Figur eine zufällige Kombination aus allen Styles des Spiels. Das ist
  kostenlos. Dein eigener Look wird vorher gespeichert und wiederhergestellt, wenn du den Modus verlässt
- **Öffnen:** Drücke <kbd>R3</kbd> + Steuerkreuz hoch oder <kbd>Strg</kbd> + <kbd>R</kbd>, oder nutze das Menü des
  Mods. <kbd>B</kbd> / <kbd>Esc</kbd> beendet den Modus
- **Steuerung:** Wähle eine Zeile mit Steuerkreuz oder Pfeiltasten, ändere ihren Wert mit links / rechts und bestätige
  mit <kbd>A</kbd> / <kbd>Enter</kbd>. <kbd>R3</kbd> + Steuerkreuz runter oder <kbd>H</kbd> blendet das Panel für
  Screenshots aus
- **Fokus-Modus:** Der Mod nutzt <kbd>R3</kbd> (oder die Halte-Taste, die du eingestellt hast) nur zusammen mit einer
  Steuerkreuz-Taste. Der Fokus-Modus (<kbd>L3</kbd> + <kbd>R3</kbd>) funktioniert wie gewohnt

<details>
<summary><b>Alle Zeilen des Panels</b></summary>

| Zeile | Was sie macht |
|---|---|
| **Randomize** | Ein neuer Look. Ist **Loop** gesetzt (alle 3 bis 30 Sekunden), startet und stoppt die Zeile stattdessen die Schleife |
| **Previous look**, **Save this look** | Kehrt zum vorherigen Look zurück oder speichert den aktuellen Look |
| **Randomizes** | Was ein neuer Look ändert: Everything, Hair, Hair color, Beard, Beard color, Makeup, Tattoos, Piercings, Grillz oder Brows |
| **Underwear** | Zeigt den Look in Unterwäsche: ein Set aus dem Studio oder ein eigenes |
| **Camera** | Free (die Kamera des Spiels) oder eine feste Ansicht für Screenshots: Auto, Face, Upper body, Full body, Back, Left side, Right side |
| **Only ES styles** | Nutzt nur die Styles, die ExtendedShops hinzufügt |
| **Style** | **Random** (Standard: jeder neue Look nimmt einen anderen Stil) oder einer von 15 Stilen: Clean, Natural, Balanced, Glam, Bold, Inked, Punk, Wild, Gang, 80s, Hip-hop, Rockabilly, Raver, Biker, Max ink. Aufgeklappt zeigt die Zeile, was der Stil setzt, und jeder Wert lässt sich ändern: Tattoos, Face tattoos, Piercings, Brows (wie oft ein Look andere Brauen statt der eigenen bekommt), Makeup (wie oft ein Look Make-up bekommt) mit einer Chance für jede Make-up-Art des Friseurs (Lipstick, Eyeshadow, Eyeliner, Blush, Brow makeup, Lashes, Other makeup; höchstens eins pro Art, sie kombinieren sich), Grillz, Hair length (Any, Short, Medium, Long; für Männer und Frauen getrennt; bei Any bekommen Männer meist kurze oder mittlere Haare und selten lange), Women's hair (nur solange du einen Mann spielst, standardmäßig aus: On gibt Männern auch die NPC-Frisuren, die für Frauen gemacht sind) und Dreads (Allowed, None, Only dreads) |
| **Categories** | Welche Arten "Everything" ändert: Haare, Bart, Make-up, jede Tattoo-Zone, Piercings, Grillz. <kbd>X</kbd> / <kbd>Entf</kbd> auf einer Kategorie nimmt sie sofort ab |
| **More** | **Better randomness**: Ein Style wird in den nächsten 10 bis 20 Looks nicht noch einmal verwendet. Außerdem kannst du den getragenen Bikini als eigenes Set speichern |

</details>

### Mod-Styles wieder entfernen

<p align="center">
  <img src="screenshots/menu-styles.jpg?v=2" alt="Die Seite Styles im Menü des Mods: Styles abnehmen, sortieren, den Zufalls-Look starten" width="100%"><br>
  <sub>Die Seite Styles im Menü des Mods: Styles abnehmen, sortieren, den Zufalls-Look starten</sub>
</p>

Auf der Menüseite **Styles** nimmst du alle Styles des Mods oder alle Styles einer Art ab, ohne einen Shop zu
besuchen. Auch die Shops haben dafür Menüpunkte. `remove_entry=0` entfernt diese Menüpunkte ab dem nächsten
Spielstart:

| Shop | Menüpunkt | Nimmt ab |
|---|---|---|
| Friseur / Haarsalon | **Remove Mod Styles**, in der Hauptliste | je Kachel eine Art: **Remove Mod Hairstyles**, **Remove Mod Beards**, **Remove Mod Make-up** (Make-up und Brauen) |
| Tattoostudio | **Remove Mod Tattoos**, **Remove Mod Piercings**, **Remove Mod Grillz**, neben Grillz | je eine Art; Tattoos und Piercings haben eine zweite Kachel, die **alle** abnimmt, auch die des Spiels |
| Nagelstudio | **Remove Mod Nails**, ein Tab | Nägel |

<p align="center">
  <img src="screenshots/remove-makeup.jpg?v=2" alt="Remove Mod Make-up beim Friseur" width="100%"><br>
  <sub>Remove Mod Make-up beim Friseur</sub>
</p>

Markiere eine Kachel, um deine Figur in der Vorschau ohne diese Styles zu sehen. Kaufe sie (kostenlos), um die Styles
abzunehmen.

Das **Remove Makeup** des Spiels beim Friseur gilt immer für einen Make-up-Tab. Es wird in einem Tab (Lipstick,
Eyeshadow, ...) angezeigt, solange du ein Make-up dieses Tabs trägst, und nimmt nur dieses Make-up ab.

<details>
<summary><b>Was genau abgenommen wird</b></summary>

NPC-Styles werden abgenommen und aus der Liste des Mods für diese Figur entfernt. Das gilt auch für NPC-Styles, die
der Mod nicht verzeichnet hat, zum Beispiel aus einem älteren Spielstand. Styles der anderen Figur werden abgenommen,
bleiben aber in deinem Inventar. Die Styles des Spiels für deine eigene Figur nimmt nur die zweite Kachel im
Tattoostudio ab (**Remove All Tattoos**, **Remove All Piercings**). Du behältst sie.

</details>

<a name="npc-kleidung-staender"></a>

## Wo du NPC-Kleidung findest

NPC-Kleidung hängt an den Ständern der Kleidungsgeschäfte, zusammen mit den Teilen des Ladens von derselben Art
(Schalter `npc_clothing`). NPC-Poloshirts hängen zum Beispiel am T-Shirt-Ständer und NPC-Helme am Army-Cap-Ständer.
Jasons und Lucias Ständer enthalten nur Teile, die für ihren Körper gemacht sind.

- **Accessoires** (Taschen, Handschuhe, Hüte, Brillen, Schmuck, Uhren, Masken) stehen in der ersten Tabelle jeder
  Figur. Sie nennt für jede Art den Ständer und die Läden, die ihn haben. Arten, für die das Spiel keinen Ständer hat,
  hängen am Ständer einer ähnlichen Art: Handschuhe bei den Armbändern, Kopfhörer bei den Mützen und Hüten.
- **Kleidung und Schuhe** stehen in den Tabellen danach. Sie zeigen jeden Ständer nach Art, mit seinen Läden.
- **Standorte** stehen in der letzten Tabelle. Sie zeigt, in welchen Gegenden jede Kette Läden hat.

Die Zahl ist die Gesamtzahl der NPC-Teile für diesen Ständer. Mit `all_styles_everywhere=1` verkauft jeder dieser
Läden alle davon. Mit `all_styles_everywhere=0` verkauft jeder Laden etwa die Hälfte der Teile, die zu seinem Stil
passen, und die Auswahl ist in jedem Laden anders. 247 und die meisten Souvenir- und Waffenläden verkaufen dann keine
NPC-Kleidung. Die Ladennamen sind die der englischen Spielversion.

<!-- npc-racks:start (written by tools/gen_npc_garments.py, do not edit by hand) -->
#### Accessoires und Besonderes für Jason

| Was | Hängt an diesem Ständer | NPC-Teile | Läden mit diesem Ständer |
|---|---|---:|---|
| Anhänger | Anhänger | 117 | MID (alle 3 Läden) |
| Armreifen | Armreifen | 77 | Coquina Box; Dock Ring Souvenirs; Dollar Domain; Hamlet Thrift; Island Gifts; Knick Knack Paddle Shack; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Sunshine Sally's; The Wonder Whale; Vice Style |
| Army-Caps | Army-Caps | 45 | Chuck's Tackle & Shot; Gellhorn Outfitters; Iron & Oak; Phil's Ammu-Nation; Quickscope; Vice City Firearms |
| Badeanzüge | Badeshorts | 12 | Bargain World; Billie's Key Lento Gift Shop; De'Luge Swimwear; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; MID (alle 3 Läden); Nola (alle 5 Läden); The Wonder Whale; This / That (alle 4 Läden); Thrillbilly Mud Club; Waves |
| Bandanas | Bandanas | 77 | Stock 305; Suburban |
| Baseballcaps | Baseballcaps | 1527 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Bargain World; Beach Please; Billie's Key Lento Gift Shop; Chuck's Tackle & Shot; Coastal Souvenirs; Dirt Merchants; Dr Froogal; Drip Drops; Endzone (alle 4 Läden); Eris; Flip Flop House; Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Iron & Oak; Island Dreams; Key Lento Kahuna; King Gator Adventure Golf; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; MID (alle 3 Läden); Nifty Threads Island Wear; Phil's Ammu-Nation; Podium Sports (alle 6 Läden); Poppers Convenience; Prestige Firearms; Quickscope; Sarena's Bargain Store; Slinger (alle 6 Läden); Stock 305; Telegraphe; The Rusty Anchor; The Wonder Whale; This / That (alle 4 Läden); Thrillbilly Mud Club; Trotman's; Urban Legendz; Vice City Firearms; Vice Vinyl; Washed Ashore Souvenirs; Waves; Xero store (Ambrosia); Yard sale (Key Lento); Yard sale (Port Gellhorn) |
| Cat-Eye-Sonnenbrillen | Cat-Eye-Sonnenbrillen | 17 | This / That (alle 4 Läden) |
| Cowboyhüte | Cowboyhüte | 59 | Yard sale (Port Gellhorn) |
| Eckige Brillen | Eckige Brillen | 96 | This / That (alle 4 Läden) |
| Eckige Sonnenbrillen | Eckige Sonnenbrillen | 252 | 247 (alle 11 Läden); A&L Surf Mart; Aline's Thrift Store; Bargain World; De'Luge Swimwear; Dr Froogal; Flip Flop House; MID (alle 3 Läden); Nifty Threads Island Wear; Nola (alle 5 Läden); Sarena's Bargain Store; Xero store (Belville) |
| Einweg-Armbänder | Einweg-Armbänder | 13 | Aline's Thrift Store |
| Elegante Uhren | Elegante Uhren | 37 | Ferruccio Tucci (alle 5 Läden); Nola (alle 5 Läden) |
| Fedoras | Fedoras | 75 | Billie's Key Lento Gift Shop; Little Cuba Souvenir Store |
| Fischerhüte | Fischerhüte | 138 | A&L Surf Mart; Bargain World; De'Luge Swimwear; Dr Froogal; The Wonder Whale; Urban Legendz |
| Freizeituhren | Freizeituhren | 216 | Aline's Thrift Store; Bargain World; Hamlet Thrift; MID (alle 3 Läden); Nola (alle 5 Läden) |
| Fußkettchen | Kettenarmbänder | 4 | Dr Froogal; This / That (alle 4 Läden) |
| Geflochtene Armbänder | Geflochtene Armbänder | 25 | Hamlet Thrift |
| Halsketten | Halsketten | 129 | De'Luge Swimwear; This / That (alle 4 Läden) |
| Handschuhe | Perlenarmbänder | 142 | Aline's Thrift Store; Coquina Box; Dock Ring Souvenirs; Dollar Domain; Island Gifts; Knick Knack Paddle Shack; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Sunshine Sally's; The Wonder Whale; Vice Style |
| Handtücher und Duschhauben | Badeshorts | 20 | Bargain World; Billie's Key Lento Gift Shop; De'Luge Swimwear; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; MID (alle 3 Läden); Nola (alle 5 Läden); The Wonder Whale; This / That (alle 4 Läden); Thrillbilly Mud Club; Waves |
| Helme, Stirnlampen, Helmkameras, Sportlichter | Army-Caps | 153 | Chuck's Tackle & Shot; Gellhorn Outfitters; Iron & Oak; Phil's Ammu-Nation; Quickscope; Vice City Firearms |
| Holster, Abzeichen, Namensschilder, Aufnäher, Werkzeuggürtel, SWAT- und Schutzausrüstung, Verbände | Arbeitshosen | 218 | Hamlet Thrift; Iron & Oak; Suburban |
| Kettenarmbänder | Kettenarmbänder | 71 | Dr Froogal; This / That (alle 4 Läden) |
| Kopfhörer | Mützen | 41 | Alpha Convenience Store (Gellhorn); Bargain World; Dr Froogal; MID (alle 3 Läden); Suburban |
| Kostüme (Tier, Dämon, Held) und ihre Teile | Kapuzenjacken | 51 | Aline's Thrift Store; Alpha Sports (alle 6 Läden) |
| Krawatten, Fliegen, Halstücher | Anzugjacken | 76 | Ferruccio Tucci (alle 5 Läden); Nola (alle 5 Läden) |
| Mützen | Mützen | 162 | Alpha Convenience Store (Gellhorn); Bargain World; Dr Froogal; MID (alle 3 Läden); Suburban |
| Nippel-Tape | Badehosen und Bikinihosen | 2 | De'Luge Swimwear |
| Perlenarmbänder | Perlenarmbänder | 25 | Aline's Thrift Store; Coquina Box; Dock Ring Souvenirs; Dollar Domain; Island Gifts; Knick Knack Paddle Shack; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Sunshine Sally's; The Wonder Whale; Vice Style |
| Pilotenbrillen | Pilotenbrillen | 164 | Bargain World; De'Luge Swimwear; Nola (alle 5 Läden); Suburban; The Wonder Whale |
| Rechteckige Brillen | Rechteckige Brillen | 199 | Stock 305 |
| Rechteckige Sonnenbrillen | Rechteckige Sonnenbrillen | 53 | Bargain World; Dr Froogal; Ferruccio Tucci (alle 5 Läden); Hamlet Thrift; Prestige Firearms |
| Runde Sonnenbrillen | Runde Sonnenbrillen | 56 | Bargain World; Ferruccio Tucci (alle 5 Läden); MID (alle 3 Läden); The Wonder Whale; Vice City Firearms; Yard sale (Key Lento) |
| Schlauchschals | Schlauchschals | 45 | Chuck's Tackle & Shot |
| Schutz-, Sport- und Taucherbrillen | Runde Sonnenbrillen | 40 | Bargain World; Ferruccio Tucci (alle 5 Läden); MID (alle 3 Läden); The Wonder Whale; Vice City Firearms; Yard sale (Key Lento) |
| Schutz-Sonnenbrillen | Schutz-Sonnenbrillen | 17 | Stock 305 |
| Schutzbrillen | Schutzbrillen | 36 | Thrillbilly Mud Club |
| Siegelringe | Siegelringe | 156 | Bargain World |
| Socken | Sportshorts | 72 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Endzone (alle 4 Läden); Eris; Hamlet Thrift; MID (alle 3 Läden); Stock 305; Suburban |
| Spaßbrillen | Spaßbrillen | 17 | Billie's Key Lento Gift Shop |
| Sport- und taktische Masken | Sport- und taktische Masken | 140 | Bargain World; Suburban |
| Sport-Sonnenbrillen | Sport-Sonnenbrillen | 457 | Bargain World; Chuck's Tackle & Shot; Flip Flop House; Gellhorn Outfitters; Hamlet Thrift; Iron & Oak; Island Dreams; Stock 305; Suburban |
| Stirnbänder | Stirnbänder | 151 | Eris |
| Sturmhauben | Sturmhauben | 74 | Aline's Thrift Store; Quickscope; Stock 305; Suburban |
| Taschen, Rucksäcke, Bauchtaschen, Gürtelschnallen, Hosenträger | Trainingsjacken (Sportläden) | 115 | Endzone (alle 4 Läden) |

#### Kleidung für Jason

**Jacken und Kapuzenpullis**

| Hängt an diesem Ständer | NPC-Teile | Läden mit diesem Ständer |
|---|---:|---|
| Anzugjacken<br><sub>auch Krawatten, Fliegen, Halstücher</sub> | 188 | Ferruccio Tucci (alle 5 Läden); Nola (alle 5 Läden) |
| Arbeitsjacken | 10 | Hamlet Thrift; MID (alle 3 Läden) |
| Baseballjacken | 12 | Aline's Thrift Store; Endzone (alle 4 Läden); Suburban |
| Blazer | 28 | This / That (alle 4 Läden) |
| Blousons | 14 | Dr Froogal |
| Bomberjacken | 143 | Eris; Nifty Threads Island Wear; Stock 305; Suburban; This / That (alle 4 Läden) |
| Coach-Jacken | 22 | Endzone (alle 4 Läden) |
| Harrington-Jacken | 11 | Bargain World; MID (alle 3 Läden) |
| Hemdjacken | 10 | This / That (alle 4 Läden) |
| Jeansjacken | 62 | Aline's Thrift Store; Bargain World; Dr Froogal; Hamlet Thrift; Slinger (alle 6 Läden); Stock 305 |
| Kapuzenjacken<br><sub>auch Kostüme (Tier, Dämon, Held) und ihre Teile</sub> | 106 | Aline's Thrift Store; Alpha Sports (alle 6 Läden) |
| Kapuzenpullis | 131 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Drip Drops; MID (alle 3 Läden); Stock 305; Suburban; The Wonder Whale; Urban Legendz |
| Leder-Racerjacken | 19 | Dr Froogal |
| Trainingsjacken | 37 | Aline's Thrift Store; Eris |
| Trainingsjacken (Sportläden)<br><sub>auch Taschen, Rucksäcke, Bauchtaschen, Gürtelschnallen, Hosenträger</sub> | 115 | Endzone (alle 4 Läden) |
| Westen | 82 | Suburban |

**Hemden, Shirts und Oberteile**

| Hängt an diesem Ständer | NPC-Teile | Läden mit diesem Ständer |
|---|---:|---|
| Basketballtrikots | 81 | Aline's Thrift Store; Endzone (alle 4 Läden); Eris |
| Businesshemden | 252 | Ferruccio Tucci (alle 5 Läden); Nifty Threads Island Wear; Nola (alle 5 Läden); This / That (alle 4 Läden) |
| Diensthemden | 87 | Hamlet Thrift |
| Freizeithemden | 444 | Aline's Thrift Store; Alpha Convenience Store (Gellhorn); Bargain World; De'Luge Swimwear; Dr Froogal; Ferruccio Tucci (alle 5 Läden); Hamlet Thrift; Little Cuba Souvenir Store; MID (alle 3 Läden); Nifty Threads Island Wear; Nola (alle 5 Läden); Phil's Ammu-Nation; Slinger (alle 6 Läden); Suburban; This / That (alle 4 Läden); Yard sale (Port Gellhorn) |
| Henley-Shirts | 27 | This / That (alle 4 Läden) |
| Kubahemden | 282 | Aline's Thrift Store; Bargain World; Nola (alle 5 Läden) |
| Poloshirts | 300 | Ferruccio Tucci (alle 5 Läden); MID (alle 3 Läden); Nifty Threads Island Wear; Nola (alle 5 Läden); Suburban; This / That (alle 4 Läden) |
| Sport-Basisoberteile | 36 | Eris; Nifty Threads Island Wear |
| Sporttrikots | 66 | Aline's Thrift Store; Endzone (alle 4 Läden); Eris; MID (alle 3 Läden) |
| Sweatshirts | 44 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Bargain World; Billie's Key Lento Gift Shop; Drip Drops; Eris; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; Nifty Threads Island Wear; Slinger (alle 6 Läden); Stock 305; The Wonder Whale; Urban Legendz; Vice Vinyl; Waves |
| Sweatshirts mit Reißverschluss | 2 | Alpha Sports (alle 6 Läden); Suburban; This / That (alle 4 Läden) |
| Sweatshirts mit V-Ausschnitt | 19 | This / That (alle 4 Läden) |
| T-Shirts | 1159 | 247 (Bayside, Downtown, Millport, Washington Beach); Ajax Gym; Aline's Thrift Store; Alpha Convenience Store (Gellhorn); Alpha Sports (alle 6 Läden); Bargain World; Beach Please; Billie's Key Lento Gift Shop; Chuck's Tackle & Shot; Coastal Auto Care; Coastal Souvenirs; Coquina Box; De'Luge Swimwear; Delgado & Sons; Dirt Merchants; Dock Ring Souvenirs; Dollar Domain; Dr Froogal; Drip Drops; Dynamix Fitness; Endzone (alle 4 Läden); Eris; Ferruccio Tucci (alle 5 Läden); Frontier Adventure Golf; Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Hollow Earth Stall; Iron & Oak; Island Dreams; Island Gifts; Key Lento Kahuna; Knick Knack Paddle Shack; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; MID (alle 3 Läden); Nifty Threads Island Wear; Nola (alle 5 Läden); Phil's Ammu-Nation; Poppers Convenience; Prestige Firearms; Quickscope; Sarena's Bargain Store; Sea Swell Gifts; Slinger (alle 6 Läden); Souvenir Shop; Starboard Souvenirs; Stock 305; Suburban; Sunshine Sally's; Telegraphe; The Rusty Anchor; The Wonder Whale; This / That (alle 4 Läden); Thrillbilly Mud Club; Trotman's; Urban Legendz; Venus Fitness; Vice City Firearms; Vice Style; Vice Vinyl; Washed Ashore Souvenirs; Waves; Xero store (Ambrosia); Xero store (Belville); XYZ Market; Yard sale (Key Lento); Zenith |
| Taktische Hemden | 22 | Hamlet Thrift; Iron & Oak |
| Tanktops | 265 | 247 (Emerald Springs, Hamlet, Key Lento, Ocean Beach, Port Gellhorn, West Kalaga, West Vice-Dale County); A&L Surf Mart; Alpha Sports (alle 6 Läden); Beach Please; Billie's Key Lento Gift Shop; Chuck's Tackle & Shot; Coastal Auto Care; Coastal Souvenirs; De'Luge Swimwear; Dirt Merchants; Dr Froogal; Eris; Ferruccio Tucci (alle 5 Läden); Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; Nifty Threads Island Wear; Nola (alle 5 Läden); Phil's Ammu-Nation; Prestige Firearms; Quickscope; Rico's Convenience Store; Sarena's Bargain Store; Slinger (alle 6 Läden); Suburban; Telegraphe; The Wonder Whale; This / That (alle 4 Läden); Thrillbilly Mud Club; Vice City Firearms; Washed Ashore Souvenirs; Waves; Xero store (Belville) |

**Hosen, Shorts und Röcke**

| Hängt an diesem Ständer | NPC-Teile | Läden mit diesem Ständer |
|---|---:|---|
| Anzughosen | 206 | Ferruccio Tucci (alle 5 Läden); Nola (alle 5 Läden); This / That (alle 4 Läden) |
| Arbeitshosen<br><sub>auch Holster, Abzeichen, Namensschilder, Aufnäher, Werkzeuggürtel, SWAT- und Schutzausrüstung, Verbände</sub> | 284 | Hamlet Thrift; Iron & Oak; Suburban |
| Arbeitsshorts | 38 | Thrillbilly Mud Club |
| Badeshorts<br><sub>auch Badeanzüge; Handtücher und Duschhauben</sub> | 406 | Bargain World; Billie's Key Lento Gift Shop; De'Luge Swimwear; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; MID (alle 3 Läden); Nola (alle 5 Läden); The Wonder Whale; This / That (alle 4 Läden); Thrillbilly Mud Club; Waves |
| Boardshorts | 56 | Bargain World |
| Cargohosen | 274 | Dr Froogal; MID (alle 3 Läden); Nifty Threads Island Wear; Phil's Ammu-Nation; Suburban |
| Cargoshorts | 156 | Bargain World; Chuck's Tackle & Shot; Gellhorn Outfitters; MID (alle 3 Läden); Nifty Threads Island Wear; Phil's Ammu-Nation; Quickscope; Suburban; The Wonder Whale; Vice City Firearms |
| Chinos | 137 | De'Luge Swimwear; Nola (alle 5 Läden); This / That (alle 4 Läden) |
| Chinoshorts | 85 | De'Luge Swimwear; Nola (alle 5 Läden); This / That (alle 4 Läden) |
| Jeans | 487 | Aline's Thrift Store; Bargain World; Dr Froogal; Hamlet Thrift; MID (alle 3 Läden); Nifty Threads Island Wear; Slinger (alle 6 Läden); Stock 305; This / That (alle 4 Läden) |
| Jeansshorts | 99 | Dr Froogal; Hamlet Thrift; MID (alle 3 Läden); Nifty Threads Island Wear; Slinger (alle 6 Läden) |
| Jogginghosen | 284 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Drip Drops; Endzone (alle 4 Läden); Eris; Suburban; This / That (alle 4 Läden); Urban Legendz |
| Leggings (Unterschicht) | 5 | Eris |
| Sportshorts<br><sub>auch Socken</sub> | 220 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Endzone (alle 4 Läden); Eris; Hamlet Thrift; MID (alle 3 Läden); Stock 305; Suburban |
| Sportshorts (wenige) | 2 | Suburban |
| Taktische Shorts | 7 | Nifty Threads Island Wear |
| Trainingsshorts | 54 | Alpha Sports (alle 6 Läden); Eris |

**Unterwäsche und Bademode**

| Hängt an diesem Ständer | NPC-Teile | Läden mit diesem Ständer |
|---|---:|---|
| Badehosen und Bikinihosen<br><sub>auch Nippel-Tape</sub> | 169 | De'Luge Swimwear |

**Schuhe**

| Hängt an diesem Ständer | NPC-Teile | Läden mit diesem Ständer |
|---|---:|---|
| Arbeitsstiefel | 32 | Callus (alle 5 Läden); Hamlet Thrift; Nifty Threads Island Wear; WHS (alle 5 Läden) |
| Budapester | 314 | Callus (alle 5 Läden); Ferruccio Tucci (alle 5 Läden) |
| Chelsea-Boots | 100 | Ferruccio Tucci (alle 5 Läden) |
| Clogs und Espadrilles | 58 | Flip Flop House; WHS (alle 5 Läden) |
| Flip-Flops | 186 | A&L Surf Mart; Aline's Thrift Store; Billie's Key Lento Gift Shop; Callus (alle 5 Läden); Coquina Box; De'Luge Swimwear; Delgado & Sons; Dock Ring Souvenirs; Dollar Domain; Eris; Flip Flop House; Island Gifts; Key Lento Kahuna; Knick Knack Paddle Shack; Larry's Lagoon; Lost Mines Souvenirs; Nifty Threads Island Wear; Podium Sports (alle 6 Läden); Rico's Convenience Store; Sarena's Bargain Store; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Suburban; Sunshine Sally's; The Wonder Whale; Vice Style; Waves; WHS (alle 5 Läden); XYZ Market |
| Holzfällerstiefel | 59 | Dr Froogal; Stock 305; This / That (alle 4 Läden); WHS (alle 5 Läden) |
| Loafer | 180 | Ferruccio Tucci (alle 5 Läden); Nola (alle 5 Läden); This / That (alle 4 Läden) |
| Mokassins | 18 | Flip Flop House; WHS (alle 5 Läden) |
| Sandalen | 91 | De'Luge Swimwear; Nola (alle 5 Läden); This / That (alle 4 Läden) |
| Sneaker | 563 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Bargain World; Callus (alle 5 Läden); Dr Froogal; Endzone (alle 4 Läden); Eris; Flip Flop House; Hamlet Thrift; MID (alle 3 Läden); Nifty Threads Island Wear; Nola (alle 5 Läden); Podium Sports (alle 6 Läden); Slinger (alle 6 Läden); Stock 305; Suburban; This / That (alle 4 Läden); WHS (alle 5 Läden); Yard sale (Key Lento); Yard sale (Port Gellhorn) |
| Stoffschuhe | 106 | Aline's Thrift Store; Bargain World; Dr Froogal; Flip Flop House; MID (alle 3 Läden); Nifty Threads Island Wear |
| Taktische Stiefel | 137 | Iron & Oak |

#### Accessoires und Besonderes für Lucia

| Was | Hängt an diesem Ständer | NPC-Teile | Läden mit diesem Ständer |
|---|---|---:|---|
| Anhänger | Anhänger | 216 | Bargain World |
| Anzugjacken | Blazer | 23 | Ferruccio Tucci (alle 5 Läden); Nola (alle 5 Läden); This / That (alle 4 Läden) |
| Armreifen | Armreifen | 150 | Bargain World; Coquina Box; Dock Ring Souvenirs; Dollar Domain; Ferruccio Tucci (alle 5 Läden); Hamlet Thrift; Island Gifts; Knick Knack Paddle Shack; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Stock 305; Sunshine Sally's; The Wonder Whale; Vice Style |
| Army-Caps | Army-Caps | 20 | Bargain World; Chuck's Tackle & Shot; Gellhorn Outfitters; Iron & Oak; Phil's Ammu-Nation; Quickscope; Vice City Firearms |
| Badeanzüge | Sport-Badeanzüge | 19 | Alpha Sports (alle 6 Läden); Billie's Key Lento Gift Shop; Eris; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; Suburban; The Wonder Whale; This / That (alle 4 Läden); Waves |
| Bandanas | Bandanas | 44 | Stock 305; Suburban |
| Baseballcaps | Baseballcaps | 669 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Bargain World; Beach Please; Billie's Key Lento Gift Shop; Chuck's Tackle & Shot; Coastal Souvenirs; Dirt Merchants; Dr Froogal; Drip Drops; Endzone (alle 4 Läden); Eris; Flip Flop House; Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Iron & Oak; Island Dreams; Key Lento Kahuna; King Gator Adventure Golf; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; MID (alle 3 Läden); Nifty Threads Island Wear; Phil's Ammu-Nation; Podium Sports (alle 6 Läden); Poppers Convenience; Prestige Firearms; Quickscope; Sarena's Bargain Store; Slinger (alle 6 Läden); Telegraphe; The Wonder Whale; This / That (alle 4 Läden); Thrillbilly Mud Club; Trotman's; Urban Legendz; Vice City Firearms; Vice Vinyl; Washed Ashore Souvenirs; Waves; Xero store (Ambrosia); Yard sale (Port Gellhorn) |
| Cat-Eye-Sonnenbrillen | Cat-Eye-Sonnenbrillen | 238 | Ferruccio Tucci (alle 5 Läden); Flip Flop House; MID (alle 3 Läden) |
| Cowboyhüte | Cowboyhüte | 10 | Yard sale (Port Gellhorn) |
| Creolen | Creolen | 4 | MID (alle 3 Läden); Stock 305; This / That (alle 4 Läden) |
| Eckige Brillen | Rechteckige Brillen | 66 | Stock 305; Suburban; This / That (alle 4 Läden) |
| Eckige Sonnenbrillen | Eckige Sonnenbrillen | 215 | 247 (alle 11 Läden); A&L Surf Mart; Bargain World; Dr Froogal; Ferruccio Tucci (alle 5 Läden); Flip Flop House; Sarena's Bargain Store; Stock 305; Xero store (Belville) |
| Einweg-Armbänder | Einweg-Armbänder | 53 | Aline's Thrift Store |
| Elegante Uhren | Elegante Uhren | 6 | Ferruccio Tucci (alle 5 Läden) |
| Fedoras | Fedoras | 23 | Billie's Key Lento Gift Shop; Little Cuba Souvenir Store |
| Fischerhüte | Fischerhüte | 91 | A&L Surf Mart; Bargain World; De'Luge Swimwear; Dr Froogal; Stock 305; Suburban; The Wonder Whale; Urban Legendz |
| Freizeituhren | Freizeituhren | 144 | Aline's Thrift Store; Hamlet Thrift; MID (alle 3 Läden) |
| Fußkettchen | Kettenarmbänder | 15 | Dr Froogal; Nola (alle 5 Läden); Stock 305 |
| Geflochtene Armbänder | Geflochtene Armbänder | 29 | Hamlet Thrift |
| Haarbänder und Perücken | Fischerhüte | 19 | A&L Surf Mart; Bargain World; De'Luge Swimwear; Dr Froogal; Stock 305; Suburban; The Wonder Whale; Urban Legendz |
| Halsketten | Halsketten | 68 | De'Luge Swimwear; Stock 305 |
| Handschuhe | Perlenarmbänder | 121 | Aline's Thrift Store; Coquina Box; Dock Ring Souvenirs; Dollar Domain; Island Gifts; Knick Knack Paddle Shack; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Sunshine Sally's; The Wonder Whale; Vice Style |
| Handtücher und Duschhauben | Sport-Badeanzüge | 8 | Alpha Sports (alle 6 Läden); Billie's Key Lento Gift Shop; Eris; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; Suburban; The Wonder Whale; This / That (alle 4 Läden); Waves |
| Helme, Stirnlampen, Helmkameras, Sportlichter | Army-Caps | 110 | Bargain World; Chuck's Tackle & Shot; Gellhorn Outfitters; Iron & Oak; Phil's Ammu-Nation; Quickscope; Vice City Firearms |
| Holster, Abzeichen, Namensschilder, Aufnäher, Werkzeuggürtel, SWAT- und Schutzausrüstung, Verbände | Bomberjacken | 95 | Aline's Thrift Store; Endzone (alle 4 Läden); Eris; Stock 305 |
| Kettenarmbänder | Kettenarmbänder | 97 | Dr Froogal; Nola (alle 5 Läden); Stock 305 |
| Kopfhörer | Fischerhüte | 29 | A&L Surf Mart; Bargain World; De'Luge Swimwear; Dr Froogal; Stock 305; Suburban; The Wonder Whale; Urban Legendz |
| Kopftücher | Kopftücher | 55 | Aline's Thrift Store; De'Luge Swimwear |
| Kostüme (Tier, Dämon, Held) und ihre Teile | Bodys und Ganzkörperanzüge | 13 | Eris; Ferruccio Tucci (alle 5 Läden) |
| Krawatten, Fliegen, Halstücher | Blazer | 31 | Ferruccio Tucci (alle 5 Läden); Nola (alle 5 Läden); This / That (alle 4 Läden) |
| Körperketten | Perlen-Halsketten | 4 | MID (alle 3 Läden) |
| Mützen | Mützen | 43 | Suburban |
| Nippel-Tape | Balconette-BHs | 9 | Ferruccio Tucci (alle 5 Läden); MID (alle 3 Läden) |
| Perlenarmbänder | Perlenarmbänder | 46 | Aline's Thrift Store; Coquina Box; Dock Ring Souvenirs; Dollar Domain; Island Gifts; Knick Knack Paddle Shack; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Sunshine Sally's; The Wonder Whale; Vice Style |
| Perlenketten | Perlenketten | 109 | De'Luge Swimwear; The Wonder Whale |
| Pilotenbrillen | Pilotenbrillen | 140 | Bargain World; Nola (alle 5 Läden); The Wonder Whale |
| Rechteckige Brillen | Rechteckige Brillen | 208 | Stock 305; Suburban; This / That (alle 4 Läden) |
| Rechteckige Sonnenbrillen | Rechteckige Sonnenbrillen | 78 | Bargain World; Dr Froogal; Hamlet Thrift; MID (alle 3 Läden); Prestige Firearms |
| Ringe | Ringe | 167 | Bargain World |
| Runde Sonnenbrillen | Runde Sonnenbrillen | 70 | Bargain World; De'Luge Swimwear; Nifty Threads Island Wear; Nola (alle 5 Läden); The Wonder Whale; Vice City Firearms; Yard sale (Key Lento) |
| Schlauchschals | Schlauchschals | 33 | Chuck's Tackle & Shot |
| Schutz-, Sport- und Taucherbrillen | Runde Sonnenbrillen | 19 | Bargain World; De'Luge Swimwear; Nifty Threads Island Wear; Nola (alle 5 Läden); The Wonder Whale; Vice City Firearms; Yard sale (Key Lento) |
| Schutzbrillen | Schutzbrillen | 17 | Thrillbilly Mud Club |
| Socken | Sport-Leggings und Basis-Shorts | 16 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Eris |
| Sonnenhüte | Sonnenhüte | 17 | De'Luge Swimwear |
| Spaßbrillen | Spaßbrillen | 6 | Billie's Key Lento Gift Shop |
| Sport- und taktische Masken | Sport- und taktische Masken | 71 | Bargain World; Suburban |
| Sport-Sonnenbrillen | Sport-Sonnenbrillen | 203 | Aline's Thrift Store; Bargain World; Chuck's Tackle & Shot; De'Luge Swimwear; Flip Flop House; Gellhorn Outfitters; Hamlet Thrift; Iron & Oak; Island Dreams; MID (alle 3 Läden); Nola (alle 5 Läden); Stock 305; Suburban; This / That (alle 4 Läden) |
| Stirnbänder | Stirnbänder | 87 | Eris |
| Sturmhauben | Sturmhauben | 14 | Aline's Thrift Store; Quickscope; Stock 305; Suburban |
| Taschen, Rucksäcke, Bauchtaschen, Gürtelschnallen, Hosenträger | Trainingsjacken | 117 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Endzone (alle 4 Läden); Eris; MID (alle 3 Läden); Suburban |
| Visoren | Visoren | 181 | Bargain World; Dr Froogal; Endzone (alle 4 Läden); Flip Flop House |

#### Kleidung für Lucia

**Jacken und Kapuzenpullis**

| Hängt an diesem Ständer | NPC-Teile | Läden mit diesem Ständer |
|---|---:|---|
| Baseballjacken | 2 | Endzone (alle 4 Läden) |
| Bikerjacken | 20 | Dr Froogal; Nifty Threads Island Wear |
| Blazer<br><sub>auch Anzugjacken; Krawatten, Fliegen, Halstücher</sub> | 122 | Ferruccio Tucci (alle 5 Läden); Nola (alle 5 Läden); This / That (alle 4 Läden) |
| Bomberjacken<br><sub>auch Holster, Abzeichen, Namensschilder, Aufnäher, Werkzeuggürtel, SWAT- und Schutzausrüstung, Verbände</sub> | 220 | Aline's Thrift Store; Endzone (alle 4 Läden); Eris; Stock 305 |
| Jeansjacken | 44 | Aline's Thrift Store; Bargain World; Dr Froogal; Hamlet Thrift; MID (alle 3 Läden); Slinger (alle 6 Läden); Stock 305; This / That (alle 4 Läden) |
| Kapuzenjacken | 95 | Alpha Sports (alle 6 Läden); MID (alle 3 Läden); Nifty Threads Island Wear; Suburban; Vice Vinyl |
| Kapuzenpullis | 63 | Aline's Thrift Store; Drip Drops; Eris; The Wonder Whale; Urban Legendz |
| Leder-Racerjacken | 32 | Dr Froogal |
| Pelzjacken | 7 | Stock 305 |
| Strickjacken | 30 | MID (alle 3 Läden); This / That (alle 4 Läden) |
| Trainingsjacken<br><sub>auch Taschen, Rucksäcke, Bauchtaschen, Gürtelschnallen, Hosenträger</sub> | 175 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Endzone (alle 4 Läden); Eris; MID (alle 3 Läden); Suburban |

**Hemden, Shirts und Oberteile**

| Hängt an diesem Ständer | NPC-Teile | Läden mit diesem Ständer |
|---|---:|---|
| Basketballtrikots | 52 | Aline's Thrift Store; Endzone (alle 4 Läden); Eris |
| Bauchfreie T-Shirts | 195 | Ajax Gym; Aline's Thrift Store; Alpha Sports (alle 6 Läden); Bargain World; Chuck's Tackle & Shot; Dr Froogal; Drip Drops; Endzone (alle 4 Läden); Hamlet Thrift; Island Dreams; MID (alle 3 Läden); Nifty Threads Island Wear; Slinger (alle 6 Läden); Stock 305; The Rusty Anchor; The Wonder Whale; Urban Legendz |
| Businesshemden | 163 | Ferruccio Tucci (alle 5 Läden) |
| Bustiers | 33 | Stock 305; This / That (alle 4 Läden) |
| Freizeithemden | 329 | Bargain World; De'Luge Swimwear; Dr Froogal; Hamlet Thrift; Little Cuba Souvenir Store; MID (alle 3 Läden); Nifty Threads Island Wear; Phil's Ammu-Nation; Slinger (alle 6 Läden); This / That (alle 4 Läden); Yard sale (Port Gellhorn) |
| Korsetts | 19 | MID (alle 3 Läden); Slinger (alle 6 Läden); This / That (alle 4 Läden) |
| Kurze Hemden | 93 | Alpha Convenience Store (Gellhorn); Bargain World; Hamlet Thrift; Nola (alle 5 Läden); This / That (alle 4 Läden) |
| Kurze Tanktops | 357 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Bargain World; Dr Froogal; MID (alle 3 Läden); Nifty Threads Island Wear; Nola (alle 5 Läden); Suburban; The Wonder Whale; This / That (alle 4 Läden); Thrillbilly Mud Club |
| Raglan-Shirts | 4 | MID (alle 3 Läden) |
| Sport-Basisoberteile | 70 | Alpha Sports (alle 6 Läden); Eris |
| Sporttrikots | 86 | Aline's Thrift Store; Endzone (alle 4 Läden); Eris |
| Sweatshirts | 31 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Bargain World; Billie's Key Lento Gift Shop; Eris; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; Nifty Threads Island Wear; The Wonder Whale; Waves |
| T-Shirts | 689 | 247 (Bayside, Downtown, Millport, Washington Beach); Ajax Gym; Aline's Thrift Store; Alpha Convenience Store (Gellhorn); Bargain World; Beach Please; Billie's Key Lento Gift Shop; Coastal Auto Care; Coastal Souvenirs; Coquina Box; De'Luge Swimwear; Delgado & Sons; Dirt Merchants; Dock Ring Souvenirs; Dollar Domain; Dr Froogal; Ferruccio Tucci (alle 5 Läden); Frontier Adventure Golf; Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Hollow Earth Stall; Iron & Oak; Island Gifts; Key Lento Kahuna; Knick Knack Paddle Shack; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; MID (alle 3 Läden); Nifty Threads Island Wear; Nola (alle 5 Läden); Phil's Ammu-Nation; Poppers Convenience; Prestige Firearms; Quickscope; Sarena's Bargain Store; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Suburban; Sunshine Sally's; Telegraphe; The Wonder Whale; This / That (alle 4 Läden); Trotman's; Urban Legendz; Venus Fitness; Vice City Firearms; Vice Style; Vice Vinyl; Washed Ashore Souvenirs; Waves; Xero store (Ambrosia); Xero store (Belville); XYZ Market; Yard sale (Key Lento); Zenith |
| Taktische Hemden | 3 | Iron & Oak |
| Tanktops | 436 | 247 (Emerald Springs, Hamlet, Key Lento, Ocean Beach, Port Gellhorn, West Kalaga, West Vice-Dale County); A&L Surf Mart; Beach Please; Billie's Key Lento Gift Shop; Chuck's Tackle & Shot; Coastal Auto Care; Coastal Souvenirs; Dirt Merchants; Dr Froogal; Dynamix Fitness; Gellhorn Outfitters; Gifts A GoGo; Hamlet Thrift; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Leroy's; Little Cuba Souvenir Store; Lost Mines Souvenirs; MID (alle 3 Läden); Nola (alle 5 Läden); Phil's Ammu-Nation; Prestige Firearms; Quickscope; Rico's Convenience Store; Sarena's Bargain Store; Slinger (alle 6 Läden); Stock 305; Telegraphe; The Wonder Whale; This / That (alle 4 Läden); Venus Fitness; Vice City Firearms; Washed Ashore Souvenirs; Waves; Xero store (Belville); Zenith |
| Trägerlose Tops | 100 | Aline's Thrift Store; De'Luge Swimwear; Stock 305; This / That (alle 4 Läden) |

**Hosen, Shorts und Röcke**

| Hängt an diesem Ständer | NPC-Teile | Läden mit diesem Ständer |
|---|---:|---|
| Anzughosen | 139 | Ferruccio Tucci (alle 5 Läden); This / That (alle 4 Läden) |
| Bleistiftröcke | 270 | De'Luge Swimwear; Ferruccio Tucci (alle 5 Läden); MID (alle 3 Läden); Nola (alle 5 Läden); Stock 305; Suburban; This / That (alle 4 Läden) |
| Cargohosen | 356 | Alpha Sports (alle 6 Läden); De'Luge Swimwear; Dr Froogal; Iron & Oak; MID (alle 3 Läden); Nifty Threads Island Wear; Nola (alle 5 Läden); Phil's Ammu-Nation; Stock 305; Suburban; This / That (alle 4 Läden) |
| Cargoshorts | 53 | Chuck's Tackle & Shot; Gellhorn Outfitters; Phil's Ammu-Nation; Quickscope; Thrillbilly Mud Club; Vice City Firearms |
| Chinoshorts | 49 | Ferruccio Tucci (alle 5 Läden); Nola (alle 5 Läden); This / That (alle 4 Läden) |
| Freizeitshorts | 16 | MID (alle 3 Läden); The Wonder Whale; This / That (alle 4 Läden) |
| Hotpants | 45 | Bargain World |
| Jeans | 378 | Aline's Thrift Store; Bargain World; Dr Froogal; Hamlet Thrift; MID (alle 3 Läden); Nifty Threads Island Wear; Slinger (alle 6 Läden); Stock 305; This / That (alle 4 Läden) |
| Jeansshorts | 195 | Bargain World; De'Luge Swimwear; Dr Froogal; Hamlet Thrift; MID (alle 3 Läden); Nifty Threads Island Wear; Slinger (alle 6 Läden); Suburban; This / That (alle 4 Läden) |
| Jogginghosen | 122 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Drip Drops; Endzone (alle 4 Läden); Eris; Hamlet Thrift; Suburban; Urban Legendz |
| Leggings | 214 | Alpha Sports (alle 6 Läden); Dr Froogal; Eris; Ferruccio Tucci (alle 5 Läden); MID (alle 3 Läden) |
| Schlauchröcke | 124 | De'Luge Swimwear; Nola (alle 5 Läden); Stock 305; This / That (alle 4 Läden) |
| Sport-Leggings und Basis-Shorts<br><sub>auch Socken</sub> | 129 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Eris |
| Sportshorts | 37 | Aline's Thrift Store; Bargain World; Eris; Suburban |
| Trainingsshorts | 57 | Endzone (alle 4 Läden) |

**Kleider und Einteiler**

| Hängt an diesem Ständer | NPC-Teile | Läden mit diesem Ständer |
|---|---:|---|
| Bodys und Ganzkörperanzüge<br><sub>auch Kostüme (Tier, Dämon, Held) und ihre Teile</sub> | 71 | Eris; Ferruccio Tucci (alle 5 Läden) |
| Cocktail- und Maxikleider | 175 | De'Luge Swimwear; This / That (alle 4 Läden) |
| Jumpsuits | 42 | Ferruccio Tucci (alle 5 Läden) |
| Minikleider | 145 | Aline's Thrift Store; Bargain World; Ferruccio Tucci (alle 5 Läden); MID (alle 3 Läden); Nola (alle 5 Läden); Stock 305; Suburban; This / That (alle 4 Läden) |
| Overalls (kurz) | 40 | Alpha Sports (alle 6 Läden); Suburban |
| Sommerkleider | 113 | De'Luge Swimwear; MID (alle 3 Läden); This / That (alle 4 Läden) |
| T-Shirt-Kleider | 23 | The Wonder Whale |

**Unterwäsche und Bademode**

| Hängt an diesem Ständer | NPC-Teile | Läden mit diesem Ständer |
|---|---:|---|
| Badeanzüge mit tiefem Ausschnitt | 65 | De'Luge Swimwear; Ferruccio Tucci (alle 5 Läden); Nola (alle 5 Läden) |
| Badehosen und Bikinihosen | 359 | De'Luge Swimwear; MID (alle 3 Läden); This / That (alle 4 Läden); Thrillbilly Mud Club |
| Balconette-BHs<br><sub>auch Nippel-Tape</sub> | 99 | Ferruccio Tucci (alle 5 Läden); MID (alle 3 Läden) |
| Bikini-Oberteile | 550 | Alpha Sports (alle 6 Läden); De'Luge Swimwear; MID (alle 3 Läden); Stock 305; Suburban; This / That (alle 4 Läden); Thrillbilly Mud Club |
| Bustier-BHs | 4 | Nola (alle 5 Läden) |
| Dessous-Bodys | 13 | Ferruccio Tucci (alle 5 Läden) |
| Neckholder-Badeanzüge | 95 | De'Luge Swimwear |
| Sport-Badeanzüge<br><sub>auch Badeanzüge; Handtücher und Duschhauben</sub> | 130 | Alpha Sports (alle 6 Läden); Billie's Key Lento Gift Shop; Eris; Island Dreams; Key Lento Kahuna; Larry's Lagoon; Lost Mines Souvenirs; Suburban; The Wonder Whale; This / That (alle 4 Läden); Waves |
| Sport-BHs | 123 | Alpha Sports (alle 6 Läden); Eris |
| Strings | 192 | De'Luge Swimwear |
| Tangas | 76 | De'Luge Swimwear; This / That (alle 4 Läden) |

**Schuhe**

| Hängt an diesem Ständer | NPC-Teile | Läden mit diesem Ständer |
|---|---:|---|
| Arbeitsstiefel | 51 | Dr Froogal; Hamlet Thrift |
| Ballerinas | 39 | Flip Flop House |
| Clogs und Espadrilles | 72 | Flip Flop House; WHS (alle 5 Läden) |
| Cowboystiefel | 42 | Hamlet Thrift |
| Flip-Flops | 202 | A&L Surf Mart; Aline's Thrift Store; Billie's Key Lento Gift Shop; Coquina Box; De'Luge Swimwear; Delgado & Sons; Dock Ring Souvenirs; Dollar Domain; Eris; Flip Flop House; Island Gifts; Key Lento Kahuna; Knick Knack Paddle Shack; Larry's Lagoon; Lost Mines Souvenirs; Nifty Threads Island Wear; Podium Sports (alle 6 Läden); Rico's Convenience Store; Sarena's Bargain Store; Sea Swell Gifts; Souvenir Shop; Starboard Souvenirs; Stock 305; Sunshine Sally's; The Wonder Whale; This / That (alle 4 Läden); Vice Style; Waves; XYZ Market |
| Freizeitstiefel | 21 | Nifty Threads Island Wear; Stock 305 |
| Holzfällerstiefel | 72 | WHS (alle 5 Läden) |
| Kniehohe Stiefel | 39 | Callus (alle 5 Läden); Nola (alle 5 Läden) |
| Pumps | 345 | Callus (alle 5 Läden); Ferruccio Tucci (alle 5 Läden); Nola (alle 5 Läden); Stock 305 |
| Sandalen | 229 | Callus (alle 5 Läden); Flip Flop House; MID (alle 3 Läden); WHS (alle 5 Läden) |
| Sneaker | 547 | Aline's Thrift Store; Alpha Sports (alle 6 Läden); Bargain World; Callus (alle 5 Läden); Dr Froogal; Endzone (alle 4 Läden); Eris; Flip Flop House; Hamlet Thrift; MID (alle 3 Läden); Nifty Threads Island Wear; Podium Sports (alle 6 Läden); Slinger (alle 6 Läden); Stock 305; Suburban; WHS (alle 5 Läden); Yard sale (Key Lento); Yard sale (Port Gellhorn) |
| Stiefeletten | 111 | This / That (alle 4 Läden); WHS (alle 5 Läden) |
| Stoffschuhe | 124 | Flip Flop House; Hamlet Thrift; MID (alle 3 Läden); Nifty Threads Island Wear |

#### Wo die Ketten ihre Läden haben

| Kette | Gegenden |
|---|---|
| 247 | Bayside, Downtown, Emerald Springs, Hamlet, Key Lento, Millport, Ocean Beach, Port Gellhorn, Washington Beach, West Kalaga, West Vice-Dale County |
| Alpha Sports | Downtown, Ocean Beach ×4, Waning Sands |
| Callus | Capri, Decor District, Ocean Beach ×2, Waning Sands |
| Endzone | Downtown, Ocean Beach ×2, Washington Beach |
| Ferruccio Tucci | Capri, Decor District, Ocean Beach ×2, Waning Sands |
| MID | Ocean Beach ×2, Waning Sands |
| Nola | Capri, Decor District, Ocean Beach ×2, Peacock Bay |
| Podium Sports | Downtown, Ocean Beach ×2, Southside, Tequesta, Waning Sands |
| Slinger | Decor District, Downtown, Ocean Beach, Peacock Bay, Southside, Tequesta |
| This / That | Decor District, Ocean Beach ×2, Waning Sands |
| WHS | Downtown ×2, Little Cuba, Ocean Beach, Port Gellhorn |
<!-- npc-racks:end -->

<a name="screenshots"></a>

<img src="images/readme/section-screenshots.de.jpg?v=7" alt="Screenshots" width="100%">

<table>
  <tr>
    <td width="50%"><img src="screenshots/npc-clothing.jpg?v=3" alt="NPC-Kleidung an einem T-Shirt-Ständer"><br><sub>NPC-Kleidung an einem T-Shirt-Ständer</sub></td>
    <td width="50%"><img src="screenshots/play-as.jpg?v=3" alt="Die Seite Play as: über 200 Story-Figuren zur Wahl"><br><sub>Die Seite Play as: über 200 Story-Figuren zur Wahl</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/shop-grid.jpg?v=2" alt="NPC-Frisuren beim Friseur im 3-x-3-Raster"><br><sub>NPC-Frisuren beim Friseur im 3-x-3-Raster</sub></td>
    <td width="50%"><img src="screenshots/menu-shops.jpg?v=3" alt="Die Seite Shops: alles in jedem Shop oder jedem Shop sein eigenes Sortiment"><br><sub>Die Seite Shops: alles in jedem Shop oder jedem Shop sein eigenes Sortiment</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/barber-npc-tab.jpg?v=2" alt="NPC-Frisuren nach Länge beim Friseur, Kacheln mit dem Logo des Mods"><br><sub>NPC-Frisuren nach Länge beim Friseur, Kacheln mit dem Logo des Mods</sub></td>
    <td width="50%"><img src="screenshots/partner-tab.jpg?v=3" alt="Jasons Frisuren bei Lucias Friseurbesuch, in einem eigenen Tab"><br><sub>Jasons Frisuren bei Lucias Friseurbesuch, in einem eigenen Tab</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/hair-variants.jpg?v=2" alt="Eine Kachel, mehrere Varianten: V (Controller: View) wechselt zwischen ihnen"><br><sub>Eine Kachel, mehrere Varianten: V (Controller: View) wechselt zwischen ihnen</sub></td>
    <td width="50%"><img src="screenshots/tattoo-camera.jpg?v=2" alt="NPC-Gesichtstattoos mit dem Kamera-Panel"><br><sub>NPC-Gesichtstattoos mit dem Kamera-Panel</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/remove-tiles.jpg?v=2" alt="Remove Mod Tattoos im Tattoostudio, mit seinen zwei Kacheln"><br><sub>Remove Mod Tattoos im Tattoostudio, mit seinen zwei Kacheln</sub></td>
    <td width="50%"><img src="screenshots/nails.jpg?v=2" alt="NPC-Nägel im Nagelstudio"><br><sub>NPC-Nägel im Nagelstudio</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/piercings.jpg?v=2" alt="NPC-Piercings"><br><sub>NPC-Piercings</sub></td>
    <td width="50%"><img src="screenshots/grillz.jpg?v=2" alt="Grillz im Tattoostudio, mit den Kacheln des Mods"><br><sub>Grillz im Tattoostudio, mit den Kacheln des Mods</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/grillz-two-tone.jpg?v=2" alt="Ein zweifarbiger Grill"><br><sub>Ein zweifarbiger Grill</sub></td>
    <td width="50%"><img src="screenshots/makeup-tabs.jpg?v=2" alt="NPC-Make-up in eigenen Tabs"><br><sub>NPC-Make-up in eigenen Tabs</sub></td>
  </tr>
</table>

<sub>Bilder mit einer Kachelreihe stammen aus einer früheren Version. Mit der Einstellung Shop tiles kannst du statt des 3-x-3-Rasters eine Reihe anzeigen. Einige Namen auf den Bildern haben sich seitdem geändert.</sub>

<a name="einstellungen"></a>

<img src="images/readme/section-settings.de.jpg?v=5" alt="Einstellungen" width="100%">

### Das Menü des Mods

Das Menü lässt sich auf drei Arten öffnen:

- Pause-Menü öffnen und **ExtendedShops** wählen. Das braucht VISE 0.9.7 oder neuer.
- <kbd>Strg</kbd> + <kbd>M</kbd> drücken, oder <kbd>R3</kbd> halten und Steuerkreuz rechts drücken.
- <kbd>F4</kbd> (vise-menu) drücken und **ExtendedShops** wählen.

Die Seiten stehen in der Leiste links, die Einstellungen links und rechts von deiner Figur. Das Feld unten rechts
erklärt die ausgewählte Einstellung und nennt ihren empfohlenen Wert. Der rechte Stick (<kbd>Z</kbd> / <kbd>C</kbd>,
<kbd>Q</kbd> / <kbd>E</kbd>) dreht die Ansicht und zoomt. <kbd>Y</kbd> / <kbd>△</kbd> (<kbd>H</kbd>) blendet das Menü
für einen Screenshot aus.

<table>
  <tr>
    <td width="50%"><img src="screenshots/pause-menu.jpg?v=3" alt="Die ExtendedShops-Zeile im Pause-Menü des Spiels"><br><sub>Die ExtendedShops-Zeile im Pause-Menü des Spiels</sub></td>
    <td width="50%"><img src="screenshots/menu-conversion.jpg?v=6" alt="Die Seite Fit NPC styles"><br><sub>Die Seite Fit NPC styles</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/menu-shops.jpg?v=3" alt="Die Seite Shops: alle Shops, darunter ein Schalter für jede Art"><br><sub>Die Seite Shops: alle Shops, darunter ein Schalter für jede Art</sub></td>
    <td width="50%"><img src="screenshots/menu-shops-clothing.jpg?v=3" alt="Eine einzelne Art Shop, hier Kleidung: Rosa gibt es in jedem Laden"><br><sub>Eine einzelne Art Shop, hier Kleidung: Rosa gibt es in jedem Laden</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/menu-controls.jpg?v=4" alt="Die Seite Controls: Zeile auswählen und die neuen Tasten drücken"><br><sub>Die Seite Controls: Zeile auswählen und die neuen Tasten drücken</sub></td>
    <td width="50%"><img src="screenshots/menu-help.jpg?v=3" alt="Die Seite Help: Problem melden, Status und Logs"><br><sub>Die Seite Help: Problem melden, Status und Logs</sub></td>
  </tr>
</table>

| Seite | Was dort steht |
|---|---|
| **Start** | Die vier Voreinstellungen: Immersive, Complete, Lite, Custom. Rechts: der Zufalls-Look und seine Kombinationen, deine Spielstatistik (Spielzeit gesamt und als Jason und als Lucia, gekaufte Styles, Zufalls-Looks, die Art Shop, in der du am meisten kaufst) |
| **Play as** | Als andere Figur der Story spielen: links die Liste mit Suche, rechts was sich ändert und was bleibt (siehe [Play as](#play-as)) |
| **Shops** | Was die Shops verkaufen. **Everything in every shop** ist ein Schalter für alles, darunter einer für jede Art Shop. LB / RB (oder Tab) öffnet eine einzelne Art (Friseur, Tattoostudio, Nagelstudio, Kleidung): links ihre Kategorien, rechts die Tabs der Kategorie als Kacheln, rosa = jeder Shop verkauft alles davon, grau = jeder Shop hat sein eigenes Sortiment. Auch hier: gesperrte Styles, NPC-Styles, Styles der anderen Figur, Preise, Raster und Nummern der Kacheln, NPC-Kleidung und das Aussehen der Ständer |
| **Settings** | Der Hauptschalter des Mods, wie viele Meldungen er zeigt und wo, Updates (melden, laden, aus), Sprache, Tastensymbole, Töne und Dunkelheit dieses Menüs, **Reset everything on every page** |
| **Controls** | Die Kombinationen, die dieses Menü und den Zufalls-Look öffnen oder einen falschen Style im Shop melden: Zeile auswählen und die neuen Tasten drücken. Schalter für die Tasten in den Shops und, hinter einer Zeile, für die im Panel des Zufalls-Looks |
| **Fit NPC styles** | Links: der Schalter Fit NPC styles und "When to fit" (On demand oder All in advance). Rechts: der Fortschritt, alle neu anpassen (bei All in advance) und die angepassten Dateien löschen |
| **Styles** | Links: alle Styles des Mods oder eine Art abnehmen, ohne Shop. Rechts: NPC-Styles in die richtigen Tabs sortieren, gleich aussehende Styles finden, die Sortierung exportieren (siehe [Styles sortieren helfen](#sortieren-helfen)), den Zufalls-Look starten |
| **Help** | **Report a problem on GitHub** (Logs als Zip, öffnet das Fehlerformular), **Repair invisible character**, die Anleitung, die Website; Version, Probleme dieser Sitzung, die Installationsprüfung, was gerade läuft; die neuesten Log-Zeilen, die Log-Dateien, Logs leeren; Mod-Info, Panel mit getragenen Styles, **Open the mod folder** |

Ein Knopf mit abgeschnittenen Ecken führt sofort eine Aktion aus. Eine Zeile mit Pfeil › öffnet eine weitere Seite
oder Liste. Ein Schalter schaltet eine Einstellung ein oder aus; ist er halb an, ist nur ein Teil der Einstellungen
an, die er steuert. Die unterste Zeile zeigt die Tasten für die Tastatur oder den Controller, den du benutzt:

| | Controller | Tastatur |
|---|---|---|
| Durch Zeilen und Spalten bewegen | Steuerkreuz | <kbd>↑</kbd> <kbd>↓</kbd> <kbd>←</kbd> <kbd>→</kbd> |
| Schalter umlegen, Knopf drücken, Auswahl ändern | <kbd>A</kbd> / <kbd>✕</kbd> | <kbd>Enter</kbd> |
| Während eine Auswahl geändert wird | Steuerkreuz links / rechts, dann <kbd>A</kbd> oder <kbd>B</kbd> | <kbd>←</kbd> <kbd>→</kbd>, dann <kbd>Enter</kbd> oder <kbd>Esc</kbd> |
| Anderer Shop auf der Seite Shops | <kbd>LB</kbd> / <kbd>RB</kbd> | <kbd>Umschalt</kbd> + <kbd>Tab</kbd> / <kbd>Tab</kbd> |
| Offenen Shop auf der Seite Shops zurücksetzen | <kbd>X</kbd> / <kbd>□</kbd> | <kbd>R</kbd> |
| Tastenkombination ändern | <kbd>A</kbd> auf ihrer Zeile, dann der neue Knopf | <kbd>Enter</kbd> auf ihrer Zeile, dann die neuen Tasten; <kbd>Esc</kbd> behält, <kbd>Entf</kbd> schaltet aus |
| Seite wechseln | Steuerkreuz links aus der linken Spalte in die Seitenleiste, dann hoch / runter | <kbd>←</kbd>, dann <kbd>↑</kbd> <kbd>↓</kbd> |
| Zurück | <kbd>B</kbd> / <kbd>○</kbd> | <kbd>Esc</kbd> |

#### Sortieren

Einige NPC-Styles stehen im falschen Tab, und einige sehen aus wie ein anderer Style. Das kannst du auf der Seite
Styles mit **Sort styles into the right tabs** und **Find styles that look the same** korrigieren. **Export my
sorting** speichert deine Änderungen in einer Datei, die du einschicken kannst, damit sie zum Standard für alle
Spieler werden können. Die Anleitung steht unter [Styles sortieren helfen](#sortieren-helfen).

### Schalter

Alle Einstellungen stehen in `bin\plugins\ExtendedShops\ExtendedShops.ini`, Abschnitt `[ExtendedShops]`. `1` bedeutet
an, `0` bedeutet aus. Änderungen an der Datei gelten ab dem nächsten Spielstart.

> [!NOTE]
> "Standard" ist, was der Mod in eine neue ini schreibt. Bei einer neuen Installation wendet die Einrichtung danach
> die Voreinstellung **Complete** an: die Styles der anderen Figur in den Shops, jeder Shop verkauft alles, NPC-Styles
> haben Preise.

<details>
<summary><b>Alle Schalter</b></summary>

| Schlüssel | Standard | Bedeutung |
|---|:---:|---|
| `enabled` | 1 | `0` schaltet den ganzen Mod ab |
| `language` | auto | Sprache von Menü, Meldungen und Shop-Namen des Mods: `auto` = die des Spiels, `en`, `de`, `fr` oder der Name einer Datei in `languages\` (`es` für `es.po`). Auf der Menüseite Settings (Einstellungen) |
| `unlock_locked_styles` | 1 | Magazin-, Kapitel-, Editions- und Pack-Styles sind kaufbar |
| `whole_shop_lists` | 1 | Jede Filiale bietet jeden Style ihrer Art |
| `all_styles_everywhere` | 1 | 1: jeder Laden verkauft alle Styles, die der Mod hinzufügt. 0: wie im Spiel selbst hat jeder Laden sein eigenes Sortiment, einen festen Teil (rund 40 %), bestimmt durch den Ort des Ladens und in jeder Sitzung gleich. Die Styles des Spiels bleiben unverändert |
| `own_range_tabs` | leer | Mit `all_styles_everywhere` `1`: die Tabs, die trotzdem ein eigenes Sortiment je Laden behalten, mit Komma getrennt, zum Beispiel `barber.dreads,studio.torso`. Wird auf der Menüseite Shops eingestellt |
| `cross_character` | 1 | Jasons Styles in Lucias Shops und umgekehrt. Manche Styles sind für einen Körper gemacht und können falsch aussehen |
| `missing_tabs` | 1 | Mit `cross_character`: ein Shop bekommt auch die Tabs, die nur der Shop der anderen Figur hat |
| `partner_tab` | 1 | Mit `missing_tabs`: die Styles der anderen Figur stehen in einem eigenen Tab (**Jason** / **Lucia**) statt zwischen deinen eigenen Styles |
| `npc_styles` | 1 | NPC-Styles als zusätzliche Shop-Artikel |
| `npc_clothing` | 1 | Die Kleidungsgeschäfte verkaufen Kleidung, die nur NPCs tragen, an den Ständern derselben Art und nur für die Figur, deren Körper sie passt. Hat ein Ständer ein eigenes Sortiment (`all_styles_everywhere` `0` oder `own_range_tabs`), verkauft ein Laden nur Teile, die zu seinem Stil passen; Uniformen und Arbeitskleidung gibt es dann in den Secondhandläden. Deaktiviert, solange Wardrobe Studio geladen ist |
| `clothing_sort_by_cut` | 1 | Sortiert die NPC-Kleidung an einem Ständer so, dass alle Farben und Muster eines Teils nebeneinander stehen |
| `clothing_colours_in_tile` | 1 | Alle Farben und Muster eines Teils der NPC-Kleidung teilen sich eine Kachel. V (Controller: View) oder Bild auf / Bild ab wechselt zwischen ihnen |
| `clothing_look_tabs` | 0 | Die Ständer mit der meisten NPC-Kleidung bekommen Tabs: All (die Teile des Ladens, dann alle NPC-Teile), Casual, Sport, Swim, Going Out, Work, Street und Story. Der Tab richtet sich nach den NPCs, die das Teil tragen. Braucht einen Neustart des Spiels |
| `npc_tab` | 1 | NPC-Frisuren (Friseur: Short, Medium, Long, Dreads) und NPC-Nägel (Nagelstudio) bekommen eigene Tabs; `0` packt sie unter *Special* bzw. in die Tabs des Nagelstudios |
| `hair_own_body` | 0 (1 mit Immersive) | `1`: die Friseure führen nur die NPC-Frisuren, die für den gespielten Körper gemacht sind: Männerfrisuren bei Jason, Frauenfrisuren bei Lucia. Gilt ab dem nächsten Friseurbesuch (Shops > Only hair for this body) |
| `hair_variant_tiles` | 1 | NPC-Frisuren mit demselben 3D-Modell sind eine Kachel; V (Controller: View) wechselt zwischen ihren Varianten (in der Ansicht Eine Reihe Steuerkreuz hoch / runter). `0`: jede Frisur eine eigene Kachel. Braucht einen Neustart |
| `hair_variant_native` | 1 | Mit `hair_variant_tiles`: die Varianten-Kacheln nutzen die Varianten-Gruppen des Spiels, wie im Tattoostudio |
| `hair_variants_tab` | 1 | NPC-Frisuren, die das 3D-Modell einer Frisur des Spiels nutzen, kommen in einen Tab **Variants** hinter dem NPC-Tab. Braucht `npc_tab` und einen Neustart |
| `npc_kind_tabs` | 1 | NPC-Haarfarben und -Make-up (Friseur), NPC-Tattoos jeder Körperzone und NPC-Piercings (Tattoostudio) bekommen eigene Tabs; `0` mischt sie in die Tabs des Spiels |
| `npc_list_tabs` | 1 | Mit `npc_kind_tabs`: Facial Hair Color und Grillz bekommen zwei Tabs, die Artikel des Spiels und die NPC-Styles |
| `npc_brows` | 1 | die Brauen und Wimpern aller NPCs in den Friseur-Tabs Brows und Lashes (das Spiel selbst lässt niemanden Brauen wählen); `0` lässt sie weg |
| `npc_body_tattoos` | 1 | Auch die NPC-Tattoos unterhalb des Kopfes; `0`: nur Kopf und Hals |
| `other_studio_zones` | 1 | Ein NPC-Tattoo einer Art, die nur das Studio der anderen Figur verkauft, kommt trotzdem in den passenden Zonen-Tab |
| `piercing_metal` | 1 | NPC-Piercings, die ohne Metall kommen (im Studio schwarz), werden silbern |
| `compare_hair` | 0 | Zum Aussortieren von Doppelten: NPC-Frisuren-Tabs nach 3D-Modell sortiert, Kacheln mit ihrer Gruppe benannt. Braucht einen Neustart |
| `prices` | 1 | Ein NPC-Style kostet so viel wie der Shop-Artikel, auf dem er aufsetzt, NPC-Kleidung so viel wie die Teile ihrer Art in den Läden, vom billigsten bis zum teuersten. 0: beides ist kostenlos. Die Artikel des Spiels behalten ihre Preise |
| `price_range` | 0 | Experimentell. Mit Preisen kostet ein NPC-Style so viel wie ein fest zugeordneter Originalartikel derselben Art, die Preise unterscheiden sich also |
| `npc_outfits` | 1 | Lädt das NPC-Outfit, das einen Style enthält, sobald der Style im Shop gezeigt oder getragen wird. `0`: lädt nur die Outfits mit den Gesichtstattoos |
| `face_tattoos` | 1 | Hält die Outfits von neun NPC-Modellen geladen, in denen die Gang-Gesichtstattoos stecken |
| `list_outfits_body_tattoos` | 0 | Im Test: NPC-Körpertattoos in einer Studio-Liste laden auch ihre NPC-Outfits (rund 400 Modelle) |
| `preload_npc_outfits` | 0 | `1` lädt alle NPC-Outfits (rund 500) direkt nach dem Spielstart statt bei Bedarf. Nicht empfohlen |
| `npc_tiles_always` | 1 | Die Shop-Menüs listen jeden NPC-Style von Anfang an, auch solange sein NPC-Outfit noch nicht geladen ist; das Outfit wird geladen, wenn die Kachel gezeigt wird |
| `book_npc_styles` | 1 | Ein gekaufter NPC-Style kommt wie ein echter ins Inventar |
| `play_as_body` | 1 | Spielt eine Hauptfigur als andere Figur, übernimmt sie auch deren Körperform und Größe, und die Kleidung wird an diesen Körper angepasst; 0: nur Gesicht und Haut |
| `play_as_met_only` | 0 (1 mit Immersive) | Eine Hauptfigur kann nur als Figuren spielen, die du in diesem Spielstand schon getroffen hast; die Liste wächst mit der Geschichte, und eine Meldung nennt jede neue spielbare Figur (**You met a new playable character**). 0: jede Figur |
| `redress_after_load` | 1 | Der Mod merkt sich gekaufte NPC-Styles selbst und zieht sie nach dem Laden wieder an |
| `remove_entry` | 1 | Menüpunkte, die die Styles des Mods von der aktuellen Figur wieder entfernen, einer beim Friseur (Kacheln für Frisuren, Bärte, Make-up mit Brauen) und drei im Tattoostudio (Tattoos, Piercings, Grillz) |
| `remove_all_tiles` | 1 | Mit `remove_entry`: **Remove Mod Tattoos** und **Remove Mod Piercings** bekommen eine zweite Kachel, die jedes Tattoo bzw. Piercing abnimmt, auch die des Spiels (sie bleiben im Inventar) |
| `remove_nails_entry` | 1 | Mit `remove_entry` bekommt auch das Nagelstudio so einen Eintrag (ein Tab mit einer Kachel) |
| `remove_alert` | 0 | Im Test: die Meldung nach dem Entfernen ist der Hinweisbildschirm des Spiels mit Knopf statt einer Meldungskarte |
| `logo` | 1 | Kacheln der NPC-Styles zeigen `logo.png` |
| `mod_symbol` | 0 | Zeigt `symbol.png` über die rechte untere Ecke des Logos |
| `tile_numbers` | 1 | Kacheln der Mod-Styles zeigen oben links ihre Stelle im Tab (auf `logo.png` gezeichnet) |
| `shop_grid` | 3 | Die Kacheln von Friseuren, Tattoostudios, Nagelstudios und Kleidungsläden: `3` ein Raster aus 3 x 3, das nach unten scrollt, `0` eine Reihe wie im Spiel; der Kleiderschrank und alle anderen Läden zeigen immer eine Reihe. Braucht einen Neustart des Spiels (Shops > Shop tiles) |
| `game_tabs_first` | 0 | 1: Die Tabs des Mods stehen hinter allen Tabs des Spiels. 0: Sie beginnen an zweiter Stelle. Braucht einen Neustart des Spiels (Shops > Game's tabs first) |
| `random_beard` | 0 | Der Zufalls-Look gibt Jason auch einen zufälligen Bart mit zufälliger Farbe |
| `start_message` | 1 | Eine Meldung ein paar Sekunden nach dem Laden, dass der Mod geladen ist (nicht beim ersten Start, dann öffnet sich die Einrichtung) |
| `ready_message` | 1 | Mit `preload_npc_outfits=1`: eine zweite Meldung, sobald alle NPC-Styles geladen sind |
| `debug_log` | 0 | 1: Jeder Teil des Mods schreibt sein eigenes Log, für einen Fehlerbericht. 0: nur der Start, Warnungen, Fehler, Updates und die Installationsprüfung (Help > Debug logs) |
| `developer` | 0 | Für die Entwicklung: zusätzliche Log-Zeilen und eine Menü-Aktion, die Daten für die Generatoren in `tools/` schreibt |
| `groups` | alle | Arten von Styles, die der Mod in die Shops bringt: `Hair,FacialHair,Brows,Makeup,Nails,Tattoos,Grills,Piercings` |

</details>

<details>
<summary><b>Weitere Schlüssel</b> (die meisten setzt das Menü des Mods)</summary>

| Schlüssel | Standard | Bedeutung |
|---|:---:|---|
| `menu_key_mod`, `menu_key_vk` | 3, 77 | Die Tastenkombination, die das Menü des Mods überall im Spiel öffnet: die gehaltenen Tasten (0 Strg + Umschalt, 1 Strg + Alt, 2 Umschalt + Alt, 3 Strg, 4 Alt, 5 aus) und die gedrückte Taste (77 = M; ein Buchstabe oder F1 bis F12) |
| `menu_pad` | right | Der Controller-Knopf, der das Menü des Mods öffnet, während `[Random] pad_hold` (R3) gehalten wird: `right`, `left`, `up`, `y`, `x` oder `none` |
| `notifications` | 2 | Wie viele Meldungen der Mod zeigt: 0 keine, 1 nur Probleme, 2 Probleme und Aktionen. Die Meldung, dass angepasste Styles aus sind, erscheint immer in einem Fenster mit OK-Knopf |
| `shop_notices` | 1 | Meldungen erscheinen im eigenen kleinen Fenster des Mods; `0`: in der Hinweisbox des Spiels |
| `notice_corner` | 0 | Ecke dieses Fensters: 0 oben rechts, 1 oben links, 2 unten rechts, 3 unten links |
| `menu_sound_volume` | 20 | Das Menü des Mods spielt die Menü-Töne des Spiels (öffnen, schließen, bewegen, Tabs, auswählen, zurück); `0` schaltet sie aus. Sind die Töne des Spiels nicht verfügbar, spielt der Mod eigene Töne in dieser Lautstärke (0 bis 100) |
| `menu_shade` | 1 | Wie dunkel die Seiten des Mod-Menüs über dem Spiel sind: `0` hell, `1` normal, `2` dunkel (Einstellungen > Menu shade) |
| `check_updates` | 1 | Fragt GitHub, ob es ein neueres Release gibt: beim Spielstart wird es in einem Popup angeboten (Start update, Later, Open changelog), später im Spiel nur mit einer kleinen Nachricht, die auf Settings > Updates zeigt |
| `update_check_minutes` | 30 | Wie oft die Prüfung während des Spielens wiederholt wird (0 = nur beim Spielstart) |
| `auto_update` | 0 | 1: Das Setup eines neueren Release wird beim Spielstart geladen und mit GitHubs SHA-256 geprüft. Installiert wird es erst, wenn du **Install when the game closes** wählst (Mod-Fenster > Settings > Updates) |
| `pause_icon` | 1 | Die ExtendedShops-Zeile im Pause-Menü zeigt das Logo des Mods |
| `tattoo_hair` | 1 | Die Vorschauen von Kopf & Hals können bei Tattoos und Piercings des Mods die Haare zurückbinden |
| `logo_size` | 100 | Größe des Logos auf den Kacheln, in Prozent |
| `npc_outfit_keep_seconds`, `npc_outfits_max` | 90, 60 | Wie lange ein NPC-Outfit geladen bleibt, nachdem seine Styles zuletzt gezeigt wurden, und wie viele höchstens |

Der Abschnitt `[Random]` hält fest, was das Zufalls-Look-Panel setzt (Stil, Schleifenzeit, Lautstärke, Kategorien, die
Controller-Tasten), und `[Convert] game_folder=` nennt den Spielordner für das Anpassen der NPC-Styles. Findet der Mod
den Spielordner nicht, fragt er beim Start des Anpassens danach und speichert ihn hier. `[Convert] fitting=` ist `on`
oder `off` (der Schalter Fit NPC styles; eine ini einer früheren Version wird einmal übernommen: an, wenn eine ihrer
Arten `convert_hair`, ... an war). `[Convert] fit_mode=` ist `as_needed` (On demand: getragene und angesehene Styles
werden dann angepasst) oder `all` (All in advance: jeder Style im Hintergrund, nach einem Update, das das Anpassen
verbessert, noch einmal). `[Convert] close_up_copies=done` setzt der Mod, nachdem er die von Version 1.2.1 angepassten
Styles um Kopien für die Nahansicht ergänzt hat. `[Random] keys_off=` listet die Tasten, die auf der Seite Controls
aus sind (zum Beispiel `panel_hide,tie_hair`); die Controller-Kombination des Zufalls-Looks ist mit `pad_toggle=none`
aus. `[Convert] report_key_mod=` und `report_key_vk=` sind die Kombination, die im Shop einen falschen Style meldet,
gezählt wie `menu_key_mod` und `menu_key_vk` (0 und 67 = Strg + Umschalt + C).

</details>

### Texte

Abschnitt `[Texts]`. Die Namen der Tabs, Menüpunkte und Kacheln des Mods und ein paar Meldungen lassen sich hier
ändern, zum Beispiel um dem Mod einen anderen Namen zu geben. Ein hier geänderter Text gilt in jeder Sprache.

**Sprache:** Die Menüseite **Settings > Language** (**Einstellungen > Sprache**, in der ini `language`) stellt die Sprache
von Menü, Meldungen, Panels und Shop-Tabs des Mods ein: Automatisch (Standard: die Sprache des Spiels), Englisch, Deutsch oder Französisch. Die Namen in den Shops ändern sich
beim nächsten Spielstart; die Namen der NPC-Styles, die Logs und das Setup bleiben englisch. Dieses Handbuch nennt die
englischen Namen der Menüseiten.

**Sprache hinzufügen:** **Settings > Translate the mod yourself** (**Mod selbst übersetzen**) legt eine Datei mit
allen Texten an und öffnet ihren Ordner. Änderungen an der Datei erscheinen sofort im Spiel. Die Anleitung steht unter
[Den Mod übersetzen](#mod-uebersetzen).

<details>
<summary><b>Alle Texte und ihre Standardwerte</b></summary>

| Schlüssel | Standard |
|---|---|
| `mod_name` | `ExtendedShops` (Badge und Herkunftszeile der NPC-Styles, Titel der Startmeldung) |
| `npc_tab` | `NPCs` |
| `variants_tab` | `Variants` (Tab der Frisuren-Varianten) |
| `own_tab` | `Standard` (Tab der Artikel des Spiels in Facial Hair Color und Grillz) |
| `jason_tab`, `lucia_tab` | `Jason`, `Lucia` |
| `remove_entry`, `remove_tile` | `Remove Mod Styles` (Menüpunkt beim Friseur), `Remove Mod Hairstyles` (seine erste Kachel) |
| `remove_beards_tile`, `remove_makeup_tile` | `Remove Mod Beards`, `Remove Mod Make-up` (seine anderen Kacheln) |
| `remove_tattoos`, `remove_piercings`, `remove_grillz` | `Remove Mod Tattoos`, `Remove Mod Piercings`, `Remove Mod Grillz` (Menüpunkte im Tattoostudio) |
| `remove_nails` | `Remove Mod Nails` (Tab im Nagelstudio) |
| `remove_all_tattoos`, `remove_all_piercings` | `Remove All Tattoos`, `Remove All Piercings` (die zweiten Kacheln) |
| `removed_message` | `The mod's styles were taken off this character.` |
| `start_message` | `Version {version} loaded` (`{version}` = Version des Mods) |
| `ready_message` | `All {count} NPC styles are ready` (nur mit `preload_npc_outfits=1`; `{count}` = Zahl der geladenen NPC-Styles) |
| `hair_variant` | `Variant` (Name der Varianten einer Frisuren-Kachel: Variant 1, 2, 3 ...) |
| `remove_beard_tile` | `Clean Shaven` |
| `alert_button` | `OK` (Knopf des Hinweisbildschirms mit `remove_alert=1`) |

</details>

### Logo und Symbol

`logo.png` und `symbol.png` in `bin\plugins\ExtendedShops\` lassen sich durch eigene Bilder ersetzen (PNG,
quadratisch, transparent, höchstens 512 × 512). Eine geänderte Datei gilt ab dem nächsten Spielstart. Updates ersetzen
dein eigenes Bild nicht. Um das Original wiederherzustellen, lösche deine Datei und installiere den Mod noch einmal.
Quelle und Generator des Logos liegen in [`assets/logo`](../assets/logo).

### Dateien

Alle Dateien des Mods liegen in `bin\plugins\ExtendedShops\`. Direkt in diesem Ordner liegen die Einstellungen, das
Haupt-Log und die Dateien des Setups, alle anderen Dateien in Unterordnern. Dateien aus Versionen vor 1.1.0 werden
beim ersten Start dorthin verschoben und nicht gelöscht. **Help > Open the mod folder** im Menü des Mods öffnet den
Ordner.

<details>
<summary><b>Alle Dateien</b></summary>

| Datei | Zweck |
|---|---|
| `ExtendedShops.ini` | Einstellungen |
| `ExtendedShops.log`, `ExtendedShops.previous.log` | Log dieser und der letzten Sitzung: Kopf, Kern des Mods und jede Warnung und jeder Fehler. **Bitte bei Fehlermeldungen anhängen.** |
| Ordner `logs\` | Ein Log pro Teil des Mods (`shop`, `styles`, `random`, `convert`, `fit`, `ui`, `update`, `dev`, `reload`, `install`), `summary.txt` (Zählung und Codes der Sitzung), `install_check.txt` (das Ergebnis der Installationsprüfung, wie auf der Menüseite Help), `archive\` (ältere Logs, nach 14 Tagen gelöscht). Siehe [Logs](#logs) |
| Ordner `data\` | Deine eigenen Daten: `KeptStyles.txt` (gekaufte NPC-Styles pro Figur, zum Wiederanziehen nach dem Laden), `play_as.txt` (als welche Figur jede Hauptfigur spielt), `play_as_names.txt` (die Namen, die das Spiel den Figuren gibt, die du gesehen hast, für „nur getroffene Figuren“), `category_fixes.txt` und `copy_check.txt` (deine Sortierung von der Seite Styles), `TattooCameras.txt` (die Kameras, die du für NPC-Tattoos gewählt hast), `RandomLookBackup.txt` und `UnderwearBackup.txt` (dein eigener Look, solange Zufalls-Look oder Unterwäsche-Modus an sind; damit wird er wiederhergestellt, auch nach einem Absturz), `UnderwearLook.txt` (die Unterwäsche-Sets für den Zufalls-Look), `install_check_seen.txt` (die inkompatiblen Mods, die die Installationsprüfung schon gemeldet hat), `stats.txt` (die Spielstatistik auf der Seite Start des Menüs). Eine `.bak` neben einer Datei ist ihre Kopie vom letzten Start: Die Mod stellt sie wieder her, wenn ein Stromausfall die Datei leer hinterlassen hat. Zum Neuanfangen löschst du die Datei selbst; ihre Kopie verschwindet mit |
| Ordner `converter\` | Der Konverter, der Styles an deinen Körper anpasst: `esconvert.exe`, `ExtendedShops Converter.exe` (passt sie ohne das Spiel an), `convert_models.txt` (die Modelle, die er umwandelt), `game_folder.txt` (der Spielordner, für das Konverter-Fenster), `converted.txt`, `convert_*.txt` (was er angepasst hat, sein Fortschritt und seine Fehler), `convert_tidy.request` (nach einem fertigen Lauf: nicht gelistete angepasste Dateien werden beim nächsten Start gelöscht), `reported_styles.txt` (Styles, die du als falsch gemeldet hast), `body_fit_running.txt`, `body_fit_paused.txt` und `body_fit_unclear_ends.txt` (die Absturz-Sicherung: umgewandelte Styles in Gebrauch, nach einem Absturz abgeschaltet, nicht normal beendete Sitzungen) und der Ordner `converted\` mit den angepassten Dateien und `copies\` mit den Kopien der Styles für den anderen Körper |
| Ordner `languages\` | Deine eigenen Übersetzungen (`es.po`) und `ExtendedShops.pot`, die Vorlage zum Übersetzen. Angelegt von **Settings > Translate the mod yourself** |
| Ordner `cache\` | Was der Mod beim Spielen vom Spiel gelernt hat (`catalog.txt` mit Shop-Listen und Artikeln, `hair_kit_models.txt`, `pictures\` mit den Style-Bildern, ...). Wird neu angelegt, wenn du ihn löschst |
| Ordner `reports\` | Dateien zum Lesen oder Einschicken: `ExtendedShops_report_<Zeit>.zip` und `ExtendedShops_worn_styles.txt` von der Seite Help, `exports\ExtendedShops_sorting_<Zeit>.txt` von der Seite Styles |
| Ordner `update\` | Das Update im Spiel: das geladene Setup, sein Installations-Log und `backup-<Version>\` (eine Kopie deiner Dateien von vor dem Update) |
| Ordner `dev\` | Nur mit `developer=1`: Dumps und Tabellen der Entwickler-Werkzeuge |
| `before-1.1.0\` in einem Ordner | Nur wenn das Update auf 1.1.0 eine Datei doppelt fand (die alte oben und eine neuere in ihrem Ordner): die alte liegt dort. Nichts darin wird benutzt; lösch es, wenn alles läuft |
| `logo.png`, `symbol.png` | Kachelbild und Symbol |
| `installed.txt`, `Uninstall ExtendedShops.exe` | Vom Setup-Programm: die Liste der installierten Dateien und der Uninstaller |

</details>

<a name="logs"></a>

### Logs

<p align="center">
  <img src="screenshots/menu-help.jpg?v=3" alt="Die Seite Help: was der Mod gerade tut, die neuesten Log-Zeilen und die Logdateien" width="100%"><br>
  <sub>Die Seite Help: was der Mod gerade tut, die neuesten Log-Zeilen und die Logdateien</sub>
</p>

`ExtendedShops.log` enthält den Kopf (Version, Runner, Spiel, Figur, Einstellungen), den Kern und jede Warnung und
jeden Fehler aller Teile. Mit **Debug logs** (Seite **Help**, ini `debug_log`) schreibt jeder Teil seine eigene Datei in `logs\`: `shop`, `styles`, `random`, `convert`,
`fit`, `ui`, `update`, `dev`, `reload` (Hot Reloads) und `install` (die Installationsprüfung). `logs\summary.txt`
zählt die Zeilen und Codes jeder Sitzung und nennt, wie die Sitzung endete. Die Datei wird beim Schließen des Spiels
geschrieben, eine Sekunde nach jeder Warnung oder jedem Fehler und bei einem Absturz, mit der Stelle des Absturzes.
Konnte ein Absturz nicht aufgezeichnet werden, wird er beim nächsten Start vermerkt.

Jede Zeile hat dieselben Spalten: `Zeit | Stufe | Bereich | Code | Text | Schlüssel=Wert`. Stufen sind `ERROR`,
`WARN`, `INFO` (Kern, `update` und `install` immer, die anderen Teile mit `debug_log=1`) und `DEBUG`, `TRACE` (nur mit `developer=1`). Jede Warnung und jeder Fehler hat
einen festen Code wie `CONV-E01`; [die Log-Codes](notes/log-codes.md) listen sie mit Bedeutung und wahrscheinlicher
Ursache. Dieselbe Zeile viele Male hintereinander wird einmal geschrieben, gefolgt von `same as above xN`. Alte Logs
werden archiviert: Eine volle Datei (4 MB bei `ExtendedShops.log`, 2 MB bei einem Teil) kommt nach `logs\archive\`,
die Dateien der letzten Sitzung bleiben als `.previous.log` und kommen beim nächsten Start ins Archiv, und archivierte
Dateien werden nach 14 Tagen gelöscht oder sobald das Archiv größer als 64 MB wird (die ältesten zuerst). Nach einem
Update entfernt der erste Start außerdem Logdateien früherer Versionen, die nichts mehr schreibt. Das Menü des Mods
zeigt sie auf der Seite **Help**. Abschnitt `[Log]` der ini: `level` (`info`, `warn`, `error`), `debug_areas` /
`trace_areas` (mit `developer=1`: `all` oder eine Liste wie `styles,convert`), `archive_days`, `archive_mb`.

<a name="sortieren-helfen"></a>

<img src="images/readme/section-sorting.de.jpg?v=5" alt="Styles sortieren helfen" width="100%">

Der Mod sortiert über 6.400 NPC-Styles anhand der Daten des Spiels in die Tabs der Shops. Einige davon stehen im
falschen Tab, zum Beispiel eine mittellange Frisur im Tab Short, und einige sehen genauso aus wie ein anderer Style.
Beides kannst du im Spiel korrigieren. Wenn du deine Sortierung einschickst, kann sie zum Standard für alle Spieler
werden. Beim Sortieren wird nichts gekauft, und dein eigener Look wird wiederhergestellt, wenn du aufhörst.

### Starten

1. Das Menü des Mods öffnen (Pause-Menü → **ExtendedShops**, oder vise-menu).
2. In der Seitenleiste links auf die Seite **Styles** gehen (Steuerkreuz / Pfeiltasten links, dann runter).
3. Ein Werkzeug wählen und <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd> drücken. Das Menü schließt sich, die Kamera
   dreht sich zum Gesicht deiner Figur und das Feld des Werkzeugs geht auf. Deine Figur trägt dann einen Style nach
   dem anderen.

<p align="center">
  <img src="screenshots/menu-styles.jpg?v=2" alt="Die Seite Styles im Menü des Mods, die beiden Werkzeuge rechts" width="100%"><br>
  <sub>Die Seite Styles im Menü des Mods, die beiden Werkzeuge rechts</sub>
</p>

Unten im Feld stehen die Tasten für den Controller oder die Tastatur, die du benutzt. Die Texte im Spiel sind
Englisch; hier stehen sie so, wie du sie siehst.

### Styles in die richtigen Tabs sortieren

Das Feld heißt **Sort styles**. Es zeigt immer einen Tab einer Liste: oben die Liste (zum Beispiel *Hairstyles*),
groß der Tab, der gerade offen ist (zum Beispiel *SHORT*), dann der Style, den deine Figur trägt ("Style 3 of 120"),
und alle Tabs der Liste. Der Cursor steht auf dem Tab, in dem der Style jetzt ist (`filed here`).

1. Den Style ansehen. Mit <kbd>X</kbd> / <kbd>□</kbd> / <kbd>Entf</kbd> dreht sich die Kamera (vorn, links, hinten,
   rechts), zum Beispiel für einen Zopf oder einen Dutt.
2. Ist der Tab richtig, <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd> drücken. Der nächste Style wird angezeigt.
3. Ist der Tab falsch, mit hoch / runter den richtigen wählen und <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd>
   drücken. Die Zeile unter der Liste beschreibt, welche Styles in den gewählten Tab gehören. Der Style wird
   verschoben und der nächste angezeigt.
4. Ist ein Tab fertig, mit <kbd>LB</kbd> <kbd>RB</kbd> / <kbd>L1</kbd> <kbd>R1</kbd> / <kbd>Bild↑</kbd>
   <kbd>Bild↓</kbd> den nächsten öffnen. Nach dem letzten Tab einer Liste öffnet sich die nächste Liste.
5. Mit <kbd>B</kbd> / <kbd>○</kbd> / <kbd>Esc</kbd> aufhören. Beim nächsten Mal öffnet das Werkzeug wieder denselben
   Tab.

<p align="center">
  <img src="screenshots/sort-styles.jpg?v=3" alt="Das Feld Sort styles mit einer Frisur an der Figur" width="100%"><br>
  <sub>Das Feld Sort styles mit einer Frisur an der Figur</sub>
</p>

Weitere Tasten: links / rechts zeigt einen anderen Style, ohne etwas zu verschieben; <kbd>Y</kbd> / <kbd>△</kbd> /
<kbd>Leertaste</kbd> zeigt alle Styles des Tabs nacheinander (noch einmal drücken: Pause). Verschiebst du einen Style
zurück in den Tab mit `mod's own`, wird deine Änderung rückgängig gemacht.

| Liste | Tabs und was hineingehört |
|---|---|
| **Hairstyles** (Frisuren) | **Short**: über den Ohren · **Medium**: bis zum Kinn oder zu den Schultern · **Long**: über die Schultern hinaus · **Braids**: geflochten: Cornrows, Box Braids, französische Zöpfe, Zöpfchen · **Buns**: zu einem Knoten auf dem Kopf gebunden (auch halber Dutt, Top Knot) · **Ponytails**: nach hinten zu einem Zopf gebunden · **Dreads**: Dreadlocks · **Afro**: große runde Naturlocken (auch Afro Puffs) · **Mohawk**: ein Streifen Haar in der Mitte, die Seiten rasiert oder kurz |
| **Hair colours** (Haarfarben) | **Blonde**: golden oder gelb · **Brown**: hell- bis dunkelbraun · **Black**: schwarz · **Platinum**: sehr hell, silberweiß · **Bleach Blonde**: gebleicht, hell gelblich weiß · **Red & Fantasy**: rot, kupfer und unnatürliche Farben (blau, pink, grün ...) · **Other**: grau, gemischt, zweifarbig |
| **Beards** (Bärte) | **Beard**: an Kinn und Wangen (auch Stoppeln, Ziegenbart) · **Moustache**: nur Haar über der Oberlippe |
| **Piercings** | **Set**: mehrere Piercings in einem Style · **Earring**: Ohrläppchen oder oberes Ohr · **Nose**: Nase · **Lips**: in oder um die Lippen · **Brows**: in der Augenbraue · **Other**: nichts davon |
| **Moustache colours**, **Beard colours** (Schnurrbart- und Bartfarben) | **Black**, **Brown**, **Blonde**, **Red** (auch kupfer), **Grey & White** (auch silber), **Green**, **Blue**, **Other** (pink, lila, gemischt). Sie stehen alle zuerst in **Not sorted**: in den Daten des Spiels haben sie keinen Farbnamen |

So entscheidest du:
- Nach dem sortieren, was du an deiner Figur siehst, nicht nach dem Namen des Styles.
- Passt ein Style in zwei Tabs, wähle den Tab, in dem ein Spieler ihn zuerst sucht: lange Braids unter **Braids**, ein
  langer Pferdeschwanz unter **Ponytails**.
- Wenn du unsicher bist, lass den Style in seinem Tab und drücke <kbd>A</kbd>.

Deine Änderungen werden sofort in `data\category_fixes.txt` gespeichert. Die Shops zeigen es **nach einem Neustart des
Spiels**.

### Gleich aussehende Styles finden

Das Feld heißt **Find copies**. Manche NPC-Styles haben dieselben Spieldaten wie ein anderer Style. Die meisten davon
sehen gleich aus, einige nicht. 447 Haar- und Bartfarben, Frisuren, Piercings und Nägel, die nachweislich Kopien sind,
wurden bereits aus dem Mod entfernt. Die übrigen Gruppen lassen sich nur durch Ansehen prüfen. Das Werkzeug zeigt
immer eine Gruppe: **D**-Gruppen (Styles mit denselben Daten), **H**-Gruppen (eine Frisur des Spiels und die
NPC-Frisuren aus demselben 3D-Modell) und **U1** / **U2** (Schnurrbart- und Bartfarben, die kein Shop verkauft).

1. Mit links / rechts durch die Styles der Gruppe schalten. <kbd>Y</kbd> / <kbd>△</kbd> / <kbd>Leertaste</kbd> zeigt
   die Styles der Gruppe in einer Schleife.
2. Sehen alle Styles gleich aus, <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd> drücken (**Yes, the same**). Gibt es
   einen Unterschied, auch nur bei der Farbe oder einem Detail hinten, <kbd>X</kbd> / <kbd>□</kbd> / <kbd>Entf</kbd>
   drücken (**No, they differ**).
3. Hoch / runter geht zur nächsten oder vorigen Gruppe.
4. Mit <kbd>B</kbd> / <kbd>○</kbd> / <kbd>Esc</kbd> aufhören. Beim nächsten Mal macht das Werkzeug mit derselben
   Gruppe weiter.

<p align="center">
  <img src="screenshots/find-copies.jpg?v=3" alt="Das Feld Find copies mit einer Gruppe Frisuren" width="100%"><br>
  <sub>Das Feld Find copies mit einer Gruppe Frisuren</sub>
</p>

In **U1** und **U2** ist jede Zeile eine Farbe: jede Farbe, die anders aussieht als der Rest, mit <kbd>X</kbd> /
<kbd>□</kbd> / <kbd>Entf</kbd> markieren (**Outlier**, noch einmal: zurück), dann <kbd>A</kbd> / <kbd>✕</kbd> /
<kbd>Enter</kbd> (**All others same**). <kbd>LB</kbd> <kbd>RB</kbd> / <kbd>L1</kbd> <kbd>R1</kbd> / <kbd>Bild↑</kbd>
<kbd>Bild↓</kbd> schiebt den gezeigten Style einen Platz nach oben oder unten, damit ähnliche nebeneinander stehen.

Deine Antworten werden in `data\copy_check.txt` gespeichert. Hast du eine Gruppe als gleich markiert, zeigen die Shops
**ab dem nächsten Spielstart** nur noch ihren ersten Style. Styles des Spiels werden nie entfernt. Die Seite Styles
zeigt deinen Fortschritt ("12 of 485 groups checked").

### Deine Sortierung einschicken

1. Auf der Seite Styles **Export my sorting** drücken. Das schreibt beide Listen in eine Datei,
   `plugins\ExtendedShops\reports\exports\ExtendedShops_sorting_<Datum>_<Uhrzeit>.txt`, und öffnet den Ordner mit der Datei
   markiert. In der Datei stehen nur die Schlüssel und Namen der Styles, deine Antworten und die Version des Mods,
   nichts über dich oder deinen PC.
2. [Ein neues Issue auf GitHub öffnen](https://github.com/iMex6K/ExtendedShops/issues/new) (ein kostenloses
   GitHub-Konto ist nötig), als Titel *Sorting export*, die Datei ins Textfeld ziehen und absenden. Sieht ein Style
   kaputt aus, melde ihn stattdessen in einem [Fehlerbericht](#fehler-gefunden).
3. Nach einer Prüfung wird deine Sortierung mit einem Update in den Mod übernommen. Styles, die du selbst verschoben
   hast, bleiben auch nach Updates in dem Tab, den du gewählt hast.

Der Mod verschickt die Datei nicht selbst. Alle Tasten und Einzelheiten beider Werkzeuge stehen in
[copy-check.md](copy-check.md) (englisch).

<a name="mod-uebersetzen"></a>

## Den Mod übersetzen

Menü, Meldungen, Panels, Shop-Tabs und Kacheln des Mods lassen sich in jeder Sprache anzeigen. Englisch, Deutsch und
Französisch sind enthalten. Du kannst eine weitere Sprache hinzufügen oder eine davon verbessern. Programmieren ist nicht
nötig, ein Texteditor oder [Poedit](https://poedit.net) (kostenlos) genügt.

### Eine Übersetzung anlegen

1. Öffne das Menü des Mods und wähle **Settings > Translate the mod yourself** (**Einstellungen > Mod selbst
   übersetzen**). Der Mod legt `ExtendedShops.pot`, die Datei mit allen Texten, in `plugins\ExtendedShops\languages\` ab
   und öffnet den Ordner. Spielst du in einer Sprache, die der Mod schon hat, liegt dort auch ihre `.po`-Datei. Ändere
   dann diese Datei und mache mit Schritt 4 weiter.
2. Öffne `ExtendedShops.pot` in Poedit, wähle **Neue Übersetzung erstellen** und deine Sprache, und speichere die Datei
   im selben Ordner unter dem Kürzel der Sprache, zum Beispiel `es.po`, `pl.po` oder `pt_BR.po`. Im Texteditor kopierst
   du die Datei unter diesem Namen und füllst die Zeilen `msgstr ""` aus.
3. Trage oben in der Datei bei `X-Language-Name` den Namen der Sprache in der Sprache selbst ein, zum Beispiel `Español`.
   Diesen Namen zeigt das Menü. In Poedit steht er in den Eigenschaften der Übersetzung bei den zusätzlichen Kopfzeilen.
4. Wähle deine Sprache unter **Settings > Language** (**Einstellungen > Sprache**). Solange das Menü offen ist, erscheint
   jede gespeicherte Änderung innerhalb von zwei Sekunden im Spiel. Die Namen in den Shops ändern sich beim nächsten
   Spielstart.

Du musst nicht alles übersetzen. Texte ohne Übersetzung bleiben englisch.

### Worauf du achten musst

- **Namen in geschweiften Klammern** wie `{count}` oder `{name}` füllt der Mod aus. Ändere sie nicht. Du kannst sie im Satz
  verschieben. Weichen die Klammern vom englischen Text ab, bleibt der Text englisch.
- **Länge:** Der Text sollte etwa so lang sein wie der englische. Längerer Text wird kleiner, bricht um oder endet mit „…“.
- **Sonderzeichen:** `\n` (Zeilenumbruch), `\"` und `\\` müssen erhalten bleiben.
- **Tasten, Dateien und ini-Schlüssel** wie `LB`, `R3` oder `ExtendedShops.ini` bleiben unverändert.

### Deine Übersetzung einschicken

Deine Übersetzung kann Teil des Mods werden, sodass alle Spieler sie auswählen können.

- **Mit Pull Request:** Lege die Datei in den Ordner `languages/` und öffne einen Pull Request an den Branch `dev`.
- **Ohne Pull Request:** Packe die Datei in ein Zip und hänge sie an einen [Feature
  Request](https://github.com/iMex6K/ExtendedShops/issues/new?template=feature_request.yml) an.

Schicke nur deine eigene Arbeit ein. Es gilt die [Lizenz für
Beiträge](../.github/CONTRIBUTING.md#licence-of-contributions) (englisch).

### Was englisch bleibt

Die Namen der NPC-Styles und der NPC-Kleidung, die Logs, die Einzelheiten der Installationsprüfung, das Setup, der
Uninstaller und das Fenster des Konverters lassen sich nicht übersetzen. Mehr dazu steht unter
[Translating](translating.md) (englisch).

<a name="andere-mods"></a>

<img src="images/readme/section-other-mods.de.jpg?v=5" alt="Andere Mods" width="100%">

Die meisten Mods funktionieren ohne weitere Einstellungen zusammen mit ExtendedShops. Der erste Teil gilt für jeden Mod,
die Seiten darunter für die Mods, über die wir mehr wissen. Mods mit bekannten Konflikten stehen auch in der Übersicht
des Setups und auf der Menüseite **Help**.

### Mods mit eigener Seite

| Mod | Funktioniert zusammen | Was du wissen solltest |
|---|---|---|
| **[Protagonist Swap](#protagonist-swap)** | Ja, mit zwei Einstellungen | Play as ist deaktiviert |
| **[Modmee](#modmee)** | Teilweise | Kann gekaufte Styles entfernen, Play as ist deaktiviert |
| **[Kerosene](#kerosene)** | Auf eigene Gefahr, es nutzt einen anderen Mod-Loader | Body Shape hat kaum oder keine Wirkung, solange du als andere Figur spielst |
| **[Wardrobe Studio](#wardrobe-studio)** | Ja | NPC-Kleidung ist deaktiviert |

### Wie sich ExtendedShops bei jedem anderen Mod verhält

- **Looks anderer Mods:** ExtendedShops überschreibt keinen Look, den ein anderer Mod deiner Figur gibt. Es zieht seine
  Styles nur nach dem Laden eines Spielstands, nach einem Figurenwechsel und beim Kauf an.
  - Enthält der Look des anderen Mods keinen Style einer Art, bleibt dein gekaufter Style dieser Art an.
  - Enthält er einen eigenen Style dieser Art, ersetzt dieser deinen, auch nach dem Laden eines Spielstands.
  - Der ersetzte Style gehört dir weiter. Um ihn wieder zu tragen, ziehe ihn in einem Shop an.
- **Körper-Regler anderer Mods:** Sie funktionieren wie gewohnt, solange Jason und Lucia ihren eigenen Körper haben. Nutzt du
  [Play as](#play-as), behält ExtendedShops den Körper der gewählten Figur bei, und die Regler haben kaum oder keine
  Wirkung. Das ist so vorgesehen.
- **Mods, die dieselben Spielfunktionen ändern**, etwa die Textsuche: ExtendedShops ruft auch deren Änderungen auf.
- **Andere Mod-Loader:** ExtendedShops ist nur mit VISE getestet. Andere Loader nutzt du auf eigene Gefahr.
- **vise-menu** ist optional. Sein <kbd>F4</kbd>-Menü hat einen Eintrag, der das Menü des Mods öffnet.

<a name="protagonist-swap"></a>

<img src="images/readme/section-protagonist-swap.de.jpg?v=6" alt="Protagonist Swap" width="100%">

Du kannst **Protagonist Swap** zusammen mit ExtendedShops nutzen. Dafür sind die folgenden Einstellungen nötig. [Play
as](#play-as), die Figurenauswahl von ExtendedShops, ist deaktiviert, solange Protagonist Swap geladen ist, weil beide
Mods Jason und Lucia einen anderen Look geben. Die dort gewählte Figur bleibt gespeichert und wird ohne Protagonist Swap
wieder verwendet.

### Einrichten

Im F5-Menü von Protagonist Swap, unter der Figur:

1. **Body** auf **Lucia's own** (oder Jason's own) stellen. Mit **Body: theirs** umgeht Protagonist Swap den
   Kleiderschrank, den Friseur und die Shops des Spiels. Du kannst dort dann nichts kaufen oder ansehen.
2. **Wardrobe** auf **On** stellen. Mit **Off** behält Protagonist Swap sein eigenes Outfit an, und die Shops zeigen
   keine Vorschau.
3. Speichere und lade diesen Spielstand unter **Spiel laden**. Nutze nicht „Fortsetzen“, weil das den Autosave lädt.
   Kleiderschrank und Shops funktionieren für die neue Figur erst nach diesem Schritt. Wiederhole ihn, wenn du eine
   andere Figur wählst oder Body änderst. Laut Protagonist Swap ist er ab dessen Version 3.0 nur noch nach einer
   Änderung von Body nötig.

### Was mit deinen Styles passiert

Gekaufte Styles gehören Jason oder Lucia. Die gewählte Figur trägt sie, auch nach dem Speichern und Laden. Die
Entfernen-Kacheln beim Friseur stellen die eigene Frisur, den Bart und das Make-up der Figur wieder her. Hat die Figur
ein anderes Gesicht, [passt ExtendedShops die Styles daran an](#passend-für-deinen-körper).

<p align="center">
  <img src="images/shots/other-mods-raul.jpg" alt="Raul aus Protagonist Swap mit einer NPC-Haarfarbe" width="49%">
  <img src="images/shots/other-mods-vicki.jpg" alt="Vicki aus Protagonist Swap mit einer NPC-Frisur" width="49%"><br>
  <sub>Raul und Vicki aus Protagonist Swap mit Styles aus ExtendedShops</sub>
</p>

### Grenzen

Diese Probleme verursacht Protagonist Swap, nicht ExtendedShops:

- Wählst du im F5-Menü schnell hintereinander Figuren, kann das Spiel abstürzen. Warte nach jeder Wahl etwa eine Sekunde.
- Bei einigen Figuren, zum Beispiel Raul, zeigen die Vorschauen im Tattoostudio keine gekauften Styles und Grillz.

<a name="modmee"></a>

<img src="images/readme/section-modmee.de.jpg?v=5" alt="Modmee" width="100%">

Der **Modmee Character Editor** wird noch nicht vollständig unterstützt. Modmee legt immer wieder seinen eigenen
gespeicherten Look an und kann dabei Styles entfernen, die du in den Shops gekauft hast. Um das zu verhindern, muss
Modmee die gekauften Styles über die [Mod-API](#mod-api) von ExtendedShops lesen. Dafür ist ein Update von Modmee
nötig.

- **Frisuren-Vorschau:** Zeigt der Friseur keine Vorschau der Frisuren, während Lucia eine Modmee-Figur nutzt, trage
  in Modmees `modmee.ini` die Zeile `dress_gate=0` ein. Ohne diese Zeile ersetzt Modmee die Outfits der Vorschau-Figur
  des Shops.
- **Gesichter:** ExtendedShops [passt die Styles](#passend-für-deinen-körper) an die Gesichter von Modmee-Figuren an.
- **[Play as](#play-as)** ist deaktiviert, solange Modmee geladen ist, weil beide Mods Jason und Lucia einen anderen
  Look geben. Die dort gewählte Figur bleibt gespeichert und wird ohne Modmee wieder verwendet.
- **Körper-Regler:** ExtendedShops 1.3.0 schaltet sie ab. In späteren Versionen ist das behoben.
- **Importierte Figuren:** Modmee kann sie nicht laden, solange ExtendedShops installiert ist, weil beide Mods dieselbe
  Spielfunktion brauchen. Entferne ExtendedShops aus dem Ordner des Spiels, solange du sie nutzen willst.

<a name="kerosene"></a>

## Kerosene

**Kerosene** ist ein Mod-Menü für den Mod-Loader ViceHook. VISE 0.9.8 kann es ebenfalls laden: Kopiere `Kerosene.asi`
und den Ordner `Kerosene` in den Ordner `mods` neben VISE. So wurde Kerosene 0.14.5 mit ExtendedShops getestet. Den
eigenen Loader von ViceHook neben VISE nutzt du auf eigene Gefahr.

- **Kleidung und Haare**, die du in Kerosenes Kleiderschrank anziehst, folgen den [Regeln für jeden anderen
  Mod](#andere-mods).
- **Body Shape:** Die Regler funktionieren, solange Jason und Lucia ihren eigenen Körper haben. Nutzt du [Play as](#play-as),
  behält ExtendedShops den Körper der gewählten Figur bei, und die Regler haben kaum oder keine Wirkung. Das ist so
  vorgesehen. Um sie wieder zu nutzen, wähle auf der Menüseite **Play as** Jason oder Lucia, oder schalte dort **Body
  shape and height** aus.
- **Heavy Weight**, eine Erweiterung für Kerosene, ändert denselben Körper. Dafür gilt das Gleiche. Nachdem du Play as
  genutzt hast, wirken seine Fettstufen eventuell nur teilweise. Lade in dem Fall einen Spielstand. Ein Neustart des
  Spiels ist nicht nötig.
- **Body Shape ist gesperrt:** ExtendedShops 1.3.0 schaltet Body Shape und Heavy Weight ab. In späteren Versionen ist
  das behoben. Aktualisiere ExtendedShops und starte das Spiel neu.
- **ExtendedShops startet nicht mehr:** Die Loader von VISE und Kerosene heißen beide `xinput1_4.dll`. Ersetzt der
  Installer von Kerosene die Datei von VISE, startet VISE nicht mehr. Die ersetzte Datei liegt im Ordner
  `Kerosene-backup`.
- **Controller:** Kerosene 0.14.5 behebt laut seinem Changelog Tastendrücke, die doppelt zählten. Aktualisiere
  Kerosene, wenn sich der Controller seltsam verhält.

<a name="wardrobe-studio"></a>

## Wardrobe Studio

Solange **Wardrobe Studio** geladen ist, ist [NPC-Kleidung](#npc-kleidung) deaktiviert. Haare, Bärte, Tattoos und alle
anderen Styles sind nicht betroffen.

Bereits gekaufte NPC-Kleidung kann aus deinem Spielstand verloren gehen, wenn Wardrobe Studio das Teil nicht selbst
enthält. Behalte eine Kopie deines Spielstands von vor der Installation von Wardrobe Studio.

<a name="hilfe"></a>

<img src="images/readme/section-troubleshooting.de.jpg?v=5" alt="Hilfe bei Problemen" width="100%">

### Der Mod startet nicht

1. Öffne `vise.log` im `bin`-Ordner des Runners (bei Vodka neben `vodka.exe`). Dort stehen die Plugins, die VISE geladen
   hat.
2. Gibt es keine `vise.log`, ist VISE in diesem Runner nicht installiert. Starte das Setup noch einmal und wähle die
   Installation von VISE.
3. Steht `ExtendedShops.asi` nicht in der Liste, liegt der Mod im falschen Ordner. Verschiebe ihn in den Ordner
   `plugins` neben der `vise.ini`.
4. Steht er in der Liste, funktioniert aber nicht, prüfe den Build des Spiels. Der Mod läuft nur auf 1.0.2.1.

### Das Setup findet deinen Runner nicht

Drück **Add folder** und wähl den Ordner mit dem Programm des Runners, bei Vodka den mit `vodka.exe`. AmericasLauncher
legt seine Runner in `%LOCALAPPDATA%\AmericasLauncher\sources\` ab; hat er Vodka selbst gebaut, liegt das Programm im
Unterordner `target\release`.

### ExtendedShops fehlt im Pause-Menü

Öffne das Menü mit <kbd>Strg</kbd> + <kbd>M</kbd> oder <kbd>R3</kbd> + Steuerkreuz rechts. Die Zeile im Pause-Menü braucht
VISE 0.9.7 oder neuer.

### Shops und Styles

| Was du siehst | Was du tun kannst |
|---|---|
| Ein Tab ist leer oder kurz | NPC-Styles werden geladen, wenn der Shop sie zeigt. Warte einige Sekunden, schließe dann das Menü und öffne es wieder |
| Keine NPC-Kleidung im Laden | NPC-Kleidung hängt an den Ständern bei den Teilen des Ladens, siehe [Wo du NPC-Kleidung findest](#npc-kleidung-staender). Prüfe, ob **NPC clothing** an ist (Menüseite **Shops**) und dass Wardrobe Studio nicht geladen ist |
| Ein Shop hat nur einen Teil der Styles | In der Voreinstellung Immersive hat jeder Shop sein eigenes Sortiment. Schalte auf der Seite **Shops** **Everything in every shop** ein |
| Ein Style schwebt oder sitzt an der falschen Stelle | Prüfe, ob **Fit NPC styles** an ist; die Voreinstellung Lite schaltet es aus. Passt der Style trotzdem nicht, melde ihn im Shop mit <kbd>Strg</kbd> + <kbd>Umschalt</kbd> + <kbd>C</kbd> oder <kbd>R3</kbd> + Steuerkreuz runter. Der Mod passt ihn dann neu an |

### Deine Figur

| Was du siehst | Was du tun kannst |
|---|---|
| Ein gekaufter Style ist weg | Wahrscheinlich hat ein anderer Mod ihn durch einen eigenen Style ersetzt. Der gekaufte Style gehört dir weiter. Ziehe ihn in einem Shop wieder an |
| Angepasste Styles sind nach einem Absturz aus | Der Mod schaltet sie aus, wenn das Spiel beim Laden eines angepassten Styles abstürzt. Um sie wieder einzuschalten, öffne die Menüseite **Fit NPC styles** und drücke **Use fitted styles again** |
| Jason oder Lucia ist unsichtbar oder hat keinen Kopf | Warte nach dem Laden ein paar Sekunden. Ändert sich nichts, nimm **Repair invisible character** auf der Menüseite **Help** und speichere danach |
| Styles fehlen, seit der Mod weg ist | Ohne den Mod kann das Spiel NPC-Styles nicht zeigen. Installiere den Mod wieder, oder halte beim Entfernen die Reihenfolge unter [Deinstallieren](#deinstallieren) ein |

### Einen Spielstand zurückholen

1. Spiel schließen und `%LOCALAPPDATA%\ExtendedShops\Save backups` öffnen.
2. Den Ordner deines Runners öffnen, darin den Ordner mit dem gewünschten Datum. Die Datei `from.txt` darin nennt den
   ursprünglichen Ort der Spielstände.
3. Die aktuellen Spielstände an diesem Ort kopieren und dann durch die Sicherung ersetzen.

Besteht das Problem weiter, prüfe die [bekannten Probleme](#bekannte-probleme) und [melde es](#fehler-gefunden).

<a name="bekannte-probleme"></a>

<img src="images/readme/section-known-issues.de.jpg?v=5" alt="Bekannte Probleme" width="100%">

- **Einige Styles passen nicht richtig.** Haare können schweben oder in den Kopf ragen, und Grillz können an der
  falschen Stelle sitzen. Bitte [melde](#fehler-gefunden) Styles, die nicht passen.
- **Einige NPC-Kleidung wird falsch dargestellt.** Ein Teil kann eine Stelle des Körpers verdecken oder unsichtbar
  sein, und manche Hemden stechen durch eine Jacke. Nicht alle der 27.800 Teile wurden im Spiel geprüft. In einer
  Umkleide oder am Kleiderschrank kannst du ein Teil ausziehen. Bitte [melde](#fehler-gefunden) solche Teile und sammle
  mehrere davon, mit Namen, in einem Bericht.
- **Eine ausgeblendete Jacke wird beim Kauf eines Hemds ausgezogen.** Blendest du deine Jacke im Laden aus und kaufst
  dann ein Hemd, trägst du die Jacke danach nicht mehr. Das Spiel macht das bei seinen eigenen Hemden genauso. Blende
  die Jacke vor dem Kauf wieder ein oder ziehe sie am Kleiderschrank wieder an.
- **Nach "Remove all styles of the mod" kann NPC-Kleidung anbleiben.** Der Mod ersetzt NPC-Kleidung durch Kleidung des
  Spiels, die du besitzt. Besitzt du kein passendes Teil, bleibt das NPC-Teil an. Ziehe stattdessen ein Teil des
  Spiels an und speichere, bevor du den Mod deinstallierst.
- **Manche Make-ups des Spiels gehen nur zum Teil ab.** Das betrifft Make-ups mit eigenen Brauen oder Wimpern. Die
  Kachel kann sie als nicht angewendet zeigen. Nimm so ein Make-up beim Friseur mit "Remove Mod Make-up" ab.
- **Ohrpiercings gehen ab, solange eine Maske die Ohren bedeckt.** Das Spiel zeigt nie beides. NPC-Piercing-Sets und
  Piercings am Ohrläppchen kommen zurück, wenn du die Maske abnimmst.
- **Einige der neuen NPC-Tattoos zeigen nichts.** Nicht alle der 1.000 neuen Tattoos wurden im Spiel geprüft. Bitte
  [melde](#fehler-gefunden) Kacheln ohne Tattoo.

<a name="fehler-gefunden"></a>

<img src="images/readme/section-bug.de.jpg?v=5" alt="Fehler gefunden?" width="100%">

> [!TIP]
> Schau zuerst unter [Hilfe bei Problemen](#hilfe) und in die [bekannten Probleme](#bekannte-probleme).

### Aus dem Menü des Mods

<p align="center">
  <img src="screenshots/menu-help.jpg?v=3" alt="Die Seite Help mit Report a problem on GitHub" width="100%"><br>
  <sub>Die Seite Help mit Report a problem on GitHub</sub>
</p>

1. Auf der Menüseite **Help** **Debug logs** einschalten und das Problem noch einmal nachstellen.
2. Auf derselben Seite **Report a problem on GitHub** drücken. Der Mod speichert deine Logs in einer Zip-Datei
   und öffnet ihren Ordner. Außerdem öffnet er im Browser das Fehlerformular, in dem Version, Runner und Start schon
   ausgefüllt sind.
3. Die Zip ins Formular ziehen oder mit <kbd>Strg</kbd> + <kbd>V</kbd> einfügen.
4. Schreib, was du gemacht hast, was passiert ist und was du erwartet hast. Ist das Problem im Spiel zu sehen, füge
   einen Screenshot hinzu. Sende das Formular ab.

Du brauchst ein GitHub-Konto. Der Mod verschickt den Bericht nicht selbst.

<details>
<summary><b>Was in der Zip ist</b></summary>

Die Datei heißt `plugins\ExtendedShops\reports\ExtendedShops_report_<Zeit>.zip`. Darin sind:

- `report.txt`: Version, Runner, Einstellungen, getragene Styles und das Ende der `vise.log`
- die Logs dieser und der letzten Sitzung, `summary.txt` und `install_check.txt`; ältere Sitzungen bleiben draußen

Dein Windows-Benutzername in Pfaden und der Computername werden durch `<user>` und `<pc>` ersetzt.

</details>

### Von Hand

[Issue öffnen](https://github.com/iMex6K/ExtendedShops/issues/new?template=bug_report.yml) und dazulegen:

1. `ExtendedShops.log` und den Ordner `logs` aus `bin\plugins\ExtendedShops\`, dazu `bin\vise.log`. Nach einem Absturz
   auch die `.previous.log`-Dateien, weil der nächste Start neue Logs beginnt.
2. Die Version des Mods (erste Zeile im Log) und welche anderen Mods und Skripte du nutzt.
3. Was du gemacht hast, was du erwartet hast, und einen Screenshot, wenn das Problem im Spiel zu sehen ist.

<a name="für-modder"></a>

<img src="images/readme/section-modders.de.jpg?v=5" alt="Für Modder" width="100%">

Dieses Kapitel beschreibt, wie der Mod funktioniert und wie man ihn baut.

### Wie es funktioniert

Die Shops fragen das Spiel über Natives: Welche Artikel hat diese Liste, wird dieser Artikel hier verkauft, ist er
freigeschaltet. ExtendedShops hookt diese Natives, lässt das Spiel zuerst antworten und macht dann bei Style-Artikeln
aus einem "Nein" ein "Ja" oder gibt eine längere Liste zurück.

**NPC-Styles** sind Styles (Kits), die kein Shop verkauft. Der Schlüssel eines Artikels ist in diesem Spiel sein
Kit-Hash, also zeigt ein Artikel mit dem Hash eines NPC-Kits diesen NPC-Style, wenn die Item-Datenbank ihn annimmt.
Dafür beantwortet der Mod jede Item-, Inventar- und Unlock-Native für einen echten Artikel derselben Art (die Vorlage)
und kopiert beim Spielstart deren Einträge in den Item-Tabellen für jeden NPC-Style mit geändertem Schlüssel. Ab dann
bucht, speichert und zieht das Inventar einen NPC-Style an wie einen echten.

**NPC-Outfits:** viele NPC-Styles gibt es im Kit-Speicher des Spiels nur, solange ein NPC, der sie trägt, geladen ist.
Zeigt ein Shop einen NPC-Style oder trägt die Figur einen, lässt der Mod ein Outfit eines passenden NPC-Modells laden
und behält es für die Sitzung. Welches Kit zu welchem Modell und welcher Kategorie gehört, steht in erzeugten Tabellen,
Listen und Tabs brauchen also kein geladenes Kit. Es wird kein NPC erzeugt.

Details, alle Quelldateien und die Notizen für andere Modder mit allen Hashes und Offsets stehen in der
[englischen Fassung](guide.md#how-it-works) und in [`docs/modding-notes.md`](modding-notes.md).

**Für andere Modder:** [`docs/modding-notes.md`](modding-notes.md) beschreibt (auf Englisch), wie wir das Logo
auf die Kacheln gebracht, eigene Tabs gebaut, Namen und Badges ersetzt und NPC-Styles ohne NPCs geladen haben.
[`docs/styles`](styles) listet jeden Style-Artikel des Spiels
([`shop_items.csv`](styles/shop_items.csv)), 1.630 NPC-Styles ([`npc_styles.csv`](styles/npc_styles.csv), eine ältere Liste
ohne die seitdem ergänzten Styles und Namen) und den Vergleich von 4.768 NPC-Styles mit denen des Spiels ([`style_check.csv`](styles/style_check.csv)).

**Mod-API:** Ein anderer Mod (etwa ein Look-Editor) kann ein laufendes ExtendedShops nach Name und Art jedes
NPC-Styles und nach den gekauften Styles einer Figur fragen, über einen kleinen C-Header:
[Mod-API](#mod-api).

### Alle Styles im Überblick

[`docs/styles`](styles) listet die Styles, die der Mod anbietet, erzeugt aus den Dateien des Spiels: die Style-Artikel
des Spiels (mit den Shops, die sie verkaufen, und denen, die der Mod ergänzt), die NPC-Styles (Art, Shop und welche
NPC-Modelle sie tragen), die [Style-Prüfung](styles/style_check.md) von 4.768 NPC-Styles (einzigartig, Variante oder
nicht prüfbar) und die [Frisuren-Gruppen](styles/hair_duplicates.md) nach 3D-Modell und die [Styles mit identischen Kit-Daten](styles/identical_styles.md). GitHub zeigt die
CSV-Dateien als durchsuchbare Tabellen.

### Selbst bauen

Mit MinGW-w64 (Linux, WSL oder MSYS2):

```bash
sudo apt install g++-mingw-w64-x86-64-posix   # Debian/Ubuntu
./build.sh                                     # -> build/ExtendedShops.asi
```

Der Konverter ist ein Rust-Programm (`tools/esconvert`, `cargo build --release --target x86_64-pc-windows-gnu`), und
`tools/installer/build.sh` baut das Setup-Programm und den Uninstaller.

GitHub Actions baut jeden Push und Pull Request und lädt einen fertigen `bin`-Ordner (mit Logo und Symbol) als
Artefakt hoch.

---

<a name="mod-api"></a>

## Mod-API

Andere Mods können ein laufendes ExtendedShops nach seinen Styles fragen. Ein Look-Editor, ein Trainer oder ein
Outfit-Speicher bekommt Name und Art jedes NPC-Styles, den ExtendedShops in die Shops bringt, erkennt, ob ein Kit
einer davon ist, und sieht, welche Styles eine Figur gekauft hat. So kann er "Wavy Lob" anzeigen und
speichern statt eines unbekannten Kits, und einen gekauften Style anlassen, statt sein eigenes Teil darüberzulegen.

- **Liest.** Die API ruft nichts im Spiel auf und hookt nichts. Das Einzige, was sie ändert, ist ein Platz, den der
  Spieler im Menü deines Mods geleert oder ersetzt hat (`release_slot`). Solange kein Mod fragt, kostet sie nichts.
- **Keine harte Abhängigkeit.** Ohne ExtendedShops (oder mit einer Version vor 1.3.0) bekommt dein Mod einfach keine
  Tabelle und läuft weiter wie bisher.
- **Jede Sprache, die C aufrufen kann.** Ein Header, keine Bibliothek zum Linken, kein Export zum Suchen.
- **Stabil.** Version 1.0 funktioniert in jedem späteren ExtendedShops; Neues kommt immer nur hinten dazu.

### Was sie beantwortet

| Frage | Funktion |
| --- | --- |
| Welche Version von ExtendedShops läuft? | `mod_version` |
| Sind die Namen schon da? | `is_ready` |
| Wie viele Styles gibt es, und welche? | `style_count`, `style_at` |
| Ist dieses Kit ein Style von ExtendedShops, und wie heißt er? | `find_style` |
| Welche Styles hat Jason (oder Lucia, oder ein anderes Modell) gekauft? | `bought_styles` |
| Ist gerade ein Style-Shop offen? | `is_shop_open` |
| Welche gekauften Styles lässt ExtendedShops im geladenen Spielstand an? | `active_styles` (1.1) |
| Ist dieser Style gekauft, an, oder hat der Look eines anderen Mods seinen Platz genommen? | `style_state` (1.1) |
| Nehmen zwei Kits denselben Platz am Körper ein? | `same_slot` (1.1) |
| Hat sich davon etwas geändert, seit ich zuletzt gefragt habe? | `change_count` (1.1) |
| Der Spieler hat in meinem Menü den Platz eines gekauften Styles geleert oder ersetzt: an meinen Mod geben | `release_slot` (1.1) |
| Welches Kit ist dieses Teil, das ich an der Figur gelesen habe, wirklich? | `original_kit` (1.2) |
| Welche NPC-Kleidung gibt es, und wie heißt sie? | `garment_count`, `garment_at`, `find_garment` (1.3) |
| Welche NPC-Kleidung besitzt Jason (oder Lucia)? | `bought_garments` (1.3) |
| Trägt die Hauptfigur ihren eigenen Look, oder läuft Random Look oder Play as? | `look_state`, `played_character` (1.3) |

### Die Dateien

| Datei | Was sie ist |
| --- | --- |
| [`sdk/extendedshops_api.h`](../sdk/extendedshops_api.h) | Die API: ein C-Header, für C und C++ (C99 / C++11 oder neuer) |
| [`sdk/example/es_api_example.cpp`](../sdk/example/es_api_example.cpp) | Kurze Beispiele: Name für ein Kit, ist es unseres, gekaufte Styles, alle Styles |

Diese zwei Dateien dürfen unverändert in einen anderen Mod kopiert und mit ihm verteilt werden; das steht in ihrem
eigenen Hinweis oben. Alles andere von ExtendedShops bleibt unter seiner [Lizenz](../LICENSE)
([Nutzungsbedingungen](TERMS.de.md)).

### Schnellstart

```cpp
#include "extendedshops_api.h"

// Ein Name für jedes Kit: der Name von ExtendedShops, wenn es einer seiner Styles ist, sonst dein eigener.
std::string name_of_kit(uint32_t kit, const std::string& fallback)
{
    const ES_Api* api = es_api_get();          // NULL: ExtendedShops ist (noch) nicht da
    if (!api || !api->is_ready())
        return fallback;
    ES_StyleInfo info = {};
    info.size = sizeof info;                   // vor jedem Aufruf setzen, der es füllt
    return api->find_style(kit, &info) ? info.name : fallback;   // "Wavy Lob"
}
```

Mehr braucht ein Mod nicht. Der Rest dieses Kapitels erklärt jeden Teil.

### Wie dein Mod ExtendedShops findet

Beim Laden schreibt ExtendedShops die Adresse seiner Funktionstabelle als Hex-Zahl in die Umgebungsvariable
`EXTENDEDSHOPS_API` des Prozesses. `es_api_get()` aus dem Header liest die Variable, prüft die Kennzahl der Tabelle
(`ES_API_MAGIC`), ihre Hauptversion und ihre Größe und gibt dir die Tabelle oder `NULL`.

- **`NULL`** heißt: ExtendedShops ist nicht installiert, älter als 1.3.0 oder noch nicht geladen. Plugins laden in
  keiner festen Reihenfolge, frag also nicht nur einmal beim eigenen Start, sondern dann, wenn du eine Antwort
  brauchst (beim Öffnen deines Menüs, im ersten Tick, beim Speichern eines Looks). `es_api_get()` jedes Mal
  aufzurufen kostet fast nichts.
- **Den Zeiger behalten ist in Ordnung.** Die Tabelle bleibt gültig, bis das Spiel schließt, auch über einen Hot
  Reload von ExtendedShops (unten).
- **Ohne den Header** (andere Sprache): Variable lesen, die Hex-Zahl als Zeiger nehmen, die ersten vier Bytes gegen
  `0x49504553`, `version_major` gegen 1 und `size` gegen die Größe der Tabelle von Version 1.0 prüfen, dann über die
  Funktionszeiger aufrufen. Der Aufbau der Tabelle steht im Header; alle Funktionen nutzen die C-Aufrufkonvention
  der Plattform (unter Windows x64 gibt es nur eine).

### Hot Reload, Threads, Zeitpunkt

- **Hot Reload.** VISE kann ein neues ExtendedShops einsetzen, während das Spiel läuft. Die alte Kopie bleibt im
  Speicher (sie hält sich selbst fest) und gibt ab dann jeden Aufruf an die Tabelle der neuen Kopie weiter. Ein
  gemerkter Tabellenzeiger antwortet also weiter mit aktuellen Daten. Solange keine Kopie geladen ist (zwischen dem
  Ende der alten und dem Start der neuen, oder nach dem Ende der letzten), antwortet jeder Aufruf "nicht bereit":
  `is_ready` 0, Anzahlen 0, `find_style` 0.
- **Änderungszähler.** `change_count` beginnt bei jeder Kopie wieder bei 0, nach einem Hot Reload kann er also
  kleiner sein als vorher: auf "ungleich" vergleichen, nie auf "größer".
- **Threads.** Jede Funktion darf aus jedem Thread aufgerufen werden, auch während der Skript-Thread des Spiels
  läuft. Keine wartet auf das Spiel.
- **Kosten.** `find_style` ist eine binäre Suche über etwa 6.300 Styles; `style_count` und `style_at` sind ein Blick
  in eine Liste; `bought_styles` kopiert eine kurze Liste unter einer Sperre. Jedes Frame fragen geht; einmal je Kit
  fragen und die Antwort behalten ist besser.
- **Wann die Namen da sind.** Die Namen gibt es direkt nach dem Laden von ExtendedShops (vor dem ersten Spielstand).
  `is_ready` sagt es dir; solange es nicht 1 sagt, ist `style_count` 0 und `find_style` findet nichts.

### Funktionen

Alle Funktionen sind Einträge der Tabelle (`api->find_style(...)`).

| Funktion | Antwort |
| --- | --- |
| `uint32_t mod_version(char* text, uint32_t size)` | Die Version von ExtendedShops (`1.3.0`, oder `1.3.0-dev.1481` bei einem Test-Build), auf `size` Bytes gekürzt und immer mit 0 abgeschlossen. Gibt die volle Länge zurück, so merkst du einen zu kleinen Puffer. |
| `int32_t is_ready(void)` | 1, sobald die Namen da sind, 0 davor und nachdem ExtendedShops beendet wurde. |
| `uint32_t style_count(void)` | Wie viele Styles es gibt. |
| `int32_t style_at(uint32_t index, ES_StyleInfo* out)` | Der Style an `index` (0 bis Anzahl - 1, nach Kit sortiert): 1 und `out` gefüllt, 0 wenn es keinen gibt. |
| `int32_t find_style(uint32_t kit, ES_StyleInfo* out)` | 1, wenn `kit` ein Style von ExtendedShops ist (und `out` gefüllt, wenn es nicht `NULL` ist), sonst 0. Mit `NULL` fragst du nur, ob ein Kit unseres ist. |
| `uint32_t bought_styles(uint32_t model, uint32_t* kits, uint32_t capacity)` | Die in den Shops gekauften Styles eines Spielermodells. Schreibt bis zu `capacity` Kits nach `kits` (darf `NULL` sein) und gibt zurück, wie viele es sind: einmal mit `NULL, 0` für die Anzahl aufrufen, dann mit einem so großen Puffer. |
| `int32_t is_shop_open(void)` | 1, solange das Menü eines Shops offen ist (Friseur, Tattoostudio, Nagelstudio, Kleiderständer), ab der ersten gezeigten Kachel. Ein Look-Editor kann warten, bis es zu ist, bevor er die Figur anzieht. |
| `uint32_t active_styles(uint32_t model, uint32_t* kits, uint32_t capacity)` (1.1) | Die gekauften Styles, die ExtendedShops diesem Modell im geladenen Spielstand anzieht: `bought_styles` ohne die, die dieser Spielstand nicht hat, und ohne die, deren Platz der Look eines anderen Mods genommen hat. **Diese Styles in Ruhe lassen.** Gleiche Argumente wie `bought_styles`. |
| `uint32_t style_state(uint32_t model, uint32_t kit)` (1.1) | Flags: `ES_STATE_BOUGHT` (in `bought_styles`), `ES_STATE_ACTIVE` (in `active_styles`), `ES_STATE_OTHER_MODS_SLOT` (gekauft, aber der Look eines anderen Mods hat seinen Platz gefüllt: der Platz gehört dieser Mod). 0: ExtendedShops hat mit diesem Kit an diesem Modell nichts zu tun. |
| `int32_t same_slot(uint32_t a, uint32_t b)` (1.1) | 1, wenn ein Kit das andere am Körper ersetzt: zwei beliebige Frisuren oder zwei Styles derselben Art und Seite (zwei Bärte, zwei Lippen-Make-ups). Geht auch mit den Kits des Spiels. Tattoos und Piercings stapeln sich: immer 0. |
| `uint32_t change_count(void)` (1.1) | Steigt, sobald sich die drei Antworten darüber geändert haben können: ein Kauf, ein Entfernen, ein Platz, der an einen anderen Mod geht oder zurückkommt, ein geladener Spielstand, ein Figurenwechsel. Bei deinen eigenen Ereignissen lesen und die Listen nur neu holen, wenn er sich geändert hat. |
| `uint32_t release_slot(uint32_t model, uint32_t kit)` (1.1) | **Nur wenn der Spieler im Menü deines Mods einen gekauften Style bewusst entfernt oder ersetzt hat.** Die gekauften Styles von `model` auf dem Platz von `kit` (der gekaufte Style selbst oder ein beliebiges Kit dieses Platzes, auch eines des Spiels) gehen an deinen Mod: ExtendedShops nimmt sie beim nächsten Tick ab und überlässt den Platz deinem Mod, auch nach dem Laden, bis der Spieler in einem Shop wieder einen Style dafür wählt. Sie bleiben gekauft. Gibt zurück, wie viele gekaufte Styles das sind (0: keiner da). |
| `uint32_t original_kit(uint32_t kit)` (1.2) | Ein an den Körper der Hauptfigur angepasstes Teil wird unter einem eigenen Hash von ExtendedShops getragen, den es nur gibt, solange es läuft. Gibt das Kit des Spiels, für das dieser Hash steht, und bei jedem anderen Kit `kit` selbst. **Jedes Kit, das du an einer Figur oder aus einem Look liest, hier durchgeben**, bevor du `find_style` oder `same_slot` fragst, es vergleichst oder speicherst. |
| `uint32_t garment_count(void)`, `int32_t garment_at(uint32_t index, ES_GarmentInfo* out)`, `int32_t find_garment(uint32_t kit, ES_GarmentInfo* out)` (1.3) | Die NPC-Kleidung, so wie `style_count`, `style_at` und `find_style` für die Styles. In den Style-Funktionen kommt Kleidung nicht vor. Sie antworten auch, wenn der Spieler NPC-Kleidung ausgeschaltet hat, denn ein gekauftes Teil bleibt ein Item. |
| `uint32_t bought_garments(uint32_t model, uint32_t* kits, uint32_t capacity)` (1.3) | Die NPC-Kleidung, die die Hauptfigur im geladenen Spielstand besitzt, getragen oder nicht. Argumente wie bei `bought_styles`. `ES_NOT_KNOWN`, bis sie gelesen ist: Der erste Aufruf stößt das an, es dauert einige Sekunden Spielzeit; neu fragen, wenn sich `change_count` geändert hat. Nach dem Laden und nach dem Schließen eines Shops wird neu gelesen. |
| `uint32_t look_state(uint32_t model)` (1.3) | `ES_LOOK_RANDOM`: Random Look läuft, was die Figur trägt, ist also nicht ihr eigener Look; nicht speichern. `ES_LOOK_PLAY_AS`: Die Hauptfigur wird als jemand anderes gespielt. 0: ihr eigener Look. |
| `uint64_t played_character(uint32_t model, char* name, uint32_t size)` (1.3) | Als wen die Hauptfigur gespielt wird: der 64-Bit-Modell-Hash der Figur, 0 für sie selbst; der Name kommt nach `name` (darf `NULL` sein). |

Die Funktionen von 1.1 gibt es nur, wenn `api->size >= ES_API_SIZE_1_1`, `original_kit` nur, wenn
`api->size >= ES_API_SIZE_1_2`, die von 1.3 nur, wenn `api->size >= ES_API_SIZE_1_3`; das vor dem Aufruf prüfen.

`style_at` und `find_style` schreiben nur in ein `ES_StyleInfo`, dessen `size` mindestens die ihnen bekannte Größe
hat; setze `info.size = sizeof info` vor jedem Aufruf.

`model` ist der Modell-Hash, wie `ENTITY::GET_ENTITY_MODEL` ihn liefert: Jason `0x1545B75D`, Lucia `0x3F959856`. Eine
Mod, die einer Hauptfigur ein anderes Modell gibt (zum Beispiel "Body: theirs" in einem Charakter-Editor), bekommt
die eigene Liste dieses Modells; sie ist leer, bis mit diesem Modell etwas gekauft wurde. Bei "Play as" von
ExtendedShops selbst behält die Hauptfigur ihr Modell und ihre Liste; als wen sie gespielt wird, sagt `played_character` (1.3).

### Ein Style (`ES_StyleInfo`)

| Feld | Bedeutung |
| --- | --- |
| `size` | Von dir gesetzt: `sizeof(ES_StyleInfo)`. |
| `kit` | Der Kit-Hash. Die Kit- und Inventar-Natives des Spiels nehmen ihn, und er ist der Item-Schlüssel des Styles in den Shops und im Spielstand. |
| `kind` | Eine der Arten unten. |
| `page` | Die Style-Seite innerhalb der Art, unten. |
| `flags` | Was sonst für den Style gilt, unten. |
| `same_as` | Ein anderes Kit, siehe Flags; 0 = keins. |
| `name` | Der Name, den die Shops zeigen, UTF-8, höchstens 95 Bytes: `Wavy Lob`, `Curly Goatee 3`, `White Panels`, `ExtendedShops Logo`. |
| `kind_name` | Die Art als Wort, UTF-8: `NPC Hairstyle`, `NPC Hair Color`, `NPC Beard`, `NPC Moustache`, `NPC Beard Color`, `NPC Brows`, `NPC Lashes`, `NPC Makeup`, `NPC Nails`, `NPC Face Tattoo`, `NPC Tattoo`, `NPC Grillz`, `NPC Piercing`. |

**Arten** (`enum ES_Kind`):

| Wert | Name | Was |
| --- | --- | --- |
| 0 | `ES_KIND_HAIR` | Frisuren (Seite 0) und Haarfarben (Seite 1) |
| 1 | `ES_KIND_FACIAL_HAIR` | Bärte, Schnurrbärte und ihre Farben |
| 2 | `ES_KIND_BROWS` | Brauen, Brauenfarben, Wimpern |
| 3 | `ES_KIND_MAKEUP` | Make-up-Schichten |
| 4 | `ES_KIND_NAILS` | Finger- und Fußnägel |
| 5 | `ES_KIND_TATTOO` | Tattoos, Gesicht und Körper |
| 6 | `ES_KIND_GRILLZ` | Grillz |
| 7 | `ES_KIND_PIERCING` | Piercings |

**Seiten**: 0 Frisuren, 1 Haarfarben, 3 Bärte, 4 Bartfarben, 5 Schnurrbärte, 6 Schnurrbartfarben, 7 Brauen,
8 Brauenfarben, 9 Wimpern, 10 Brauen-Extras, 11-17 Make-up-Schichten (11 Gesicht, 12 Augen, 13 Lippen, 14 Wangen,
15 Brauen, 16 Wimpern, 17 weitere), 18 Nägel, 19 Nagel-Extras, 20 Gesichtstattoos, 21-23 Kopftattoos nach Stelle, 24 Tattoos
unterhalb des Kopfes, 45 Grillz; Piercings haben Seite 0.

**Flags**:

| Flag | Bedeutung |
| --- | --- |
| `ES_STYLE_IN_SHOPS` | Die Shops führen ihn. |
| `ES_STYLE_COPY` | Er sieht aus wie `same_as`, das die Shops stattdessen führen. Eine gekaufte oder behaltene Kopie zählt als dieser Style. |
| `ES_STYLE_VARIANT` | Eine Frisur mit Varianten auf einer Shop-Kachel; `same_as` ist das Kit der Kachel (bei einer Kopie bleibt `same_as` das Original). |
| `ES_STYLE_MOD_MADE` | Ein Kit, das ExtendedShops selbst baut (die Grill-Farben). Es gibt ihn nur, solange ExtendedShops läuft: Ein Mod, der ihn speichert, sollte ihn per Kit speichern und damit rechnen, dass er ohne ExtendedShops fehlt. |

**Namen** sagen, was ein Style ist und oft, wer ihn trägt; Styles mit demselben Namen bekommen eine Nummer. Frisuren
mit demselben 3D-Modell teilen sich einen Namen; eine Variante bekommt `· Variant N` dazu. Die Namen sind in jeder
Menüsprache englisch (nur das Wort "Variant" folgt der Sprache des Spielers und der Ini) und können sich mit einer neuen
Version ändern: speichere das Kit, nie den Namen.

### Ein Teil NPC-Kleidung (`ES_GarmentInfo`, 1.3)

| Feld | Bedeutung |
| --- | --- |
| `size` | Von dir gesetzt: `sizeof(ES_GarmentInfo)`. |
| `kit` | Der Kit-Hash, auch der Item-Schlüssel in den Shops und im Spielstand. |
| `body` | Für wessen Körper es gemacht ist: `ES_BODY_FEMALE` (Lucia) oder `ES_BODY_MALE` (Jason). |
| `flags` | `ES_GARMENT_IN_SHOPS`: Ein Kleiderständer kann es führen. Ohne das Flag zeigt ein anderes Teil seinen Look, oder das Spiel kann es nicht zeichnen. |
| `game_item` | Das Kleidungsstück des Spiels, wie das es verkauft und einsortiert wird (ein Hemd bei einem Hemd). |
| `name` | Der Name, den die Shops zeigen, UTF-8: `Office Loafers`. |

### Beispiele

**Alle Styles in eine Datei**, für eine eigene Nachschlagetabelle:

```cpp
const ES_Api* api = es_api_get();
if (api && api->is_ready()) {
    for (uint32_t i = 0, n = api->style_count(); i < n; ++i) {
        ES_StyleInfo info = {};
        info.size = sizeof info;
        if (api->style_at(i, &info))
            fprintf(out, "%08X\t%s\t%s\n", info.kit, info.kind_name, info.name);
    }
}
```

**Die Styles, die Jason gekauft hat:**

```cpp
std::vector<uint32_t> kits(api->bought_styles(0x1545B75Du, nullptr, 0));
kits.resize(api->bought_styles(0x1545B75Du, kits.data(), (uint32_t)kits.size()));
```

**Die gekauften Styles anlassen**, wenn dein Mod einen Look anlegt (API 1.1):

```cpp
static uint32_t seen = ~0u;
static std::vector<uint32_t> active;
if (api->change_count() != seen) {   // die Liste nur neu holen, wenn sie sich geändert hat
    seen = api->change_count();
    active.resize(api->active_styles(model, nullptr, 0));
    active.resize(api->active_styles(model, active.data(), (uint32_t)active.size()));
}
for (uint32_t kit : pieces_of_my_look) {
    bool taken = false;
    for (uint32_t bought : active)
        taken = taken || api->same_slot(kit, bought);
    if (taken && !player_chose_this_slot_in_my_menu(kit))
        continue; // der Spieler hat für diesen Platz einen Style in ExtendedShops gekauft: anlassen
    apply(kit);
}
// und nie ein Kit aus `active` aus deinem Look nehmen
```

**Eine Version, die du brauchst** (eine Funktion, die nach 1.0 kam): `api->version_minor` vergleichen und prüfen,
dass `api->size` über diese Funktion hinausreicht, bevor du sie aufrufst.

### Mit ExtendedShops zusammenarbeiten

Wie ExtendedShops mit Styles umgeht, und was ein Mod, der die Figur anzieht (ein Look-Editor, ein Figurentausch,
ein Outfit-Speicher), tun sollte, damit beide Mods nebeneinander funktionieren.

**Wie ExtendedShops mit seinen Styles umgeht**

- Ein Style gehört dem Spieler nur, wenn er **in einem Shop gekauft** wurde. ExtendedShops bucht ihn wie das Spiel
  seine eigenen Items ins Inventar der Figur, so behält ihn der Spielstand, und merkt ihn sich je Spielermodell.
- ExtendedShops zieht die gekauften Styles nur bei eigenen Ereignissen an: geladener Spielstand, Figurenwechsel,
  Kauf, das eigene Anziehen und eine Prüfung kurz danach. Nichts prüft nach einem Timer, ob sie noch an sind.
- Lässt der Look eines anderen Mods einen gekauften Style weg und den Platz **leer**, legt ExtendedShops den Style
  zurück (in diesen Look, bevor das Spiel ihn anlegt, oder gleich danach).
- Legt der Look eines anderen Mods **ein eigenes Teil auf den Platz** eines gekauften Styles, gehört dieser Platz ab
  dann dem anderen Mod, auch nach Laden und Neustart. Der Style bleibt gekauft, `style_state` meldet
  `ES_STATE_OTHER_MODS_SLOT`, und er fällt aus `active_styles`. Der Platz kommt zu ExtendedShops zurück, wenn der
  Spieler in einem Shop einen Style dafür kauft oder anlegt.
- Ein Kit von ExtendedShops, das **ein anderer Mod selbst anlegt** (nicht gekauft), gehört für ExtendedShops nicht dem
  Spieler: es steht nie in `bought_styles`, und ExtendedShops legt es nach dem Laden nicht wieder an. Es nimmt es auch
  nicht ab, aber NPC-Kits laden nach dem Spielstart spät, und NPC-Tattoos legt das Spiel nach dem Laden nicht selbst
  wieder an. So ein Teil kommt meist erst zurück, wenn dein Mod seinen Look wieder anlegt. NPC-Make-up und -Nägel, die
  ungetragen und nicht gekauft im Inventar liegen, werden nach dem Spielstart einmal verbraucht.

**Was dein Mod tun sollte**

1. `es_api_get()` fragen, wenn du es brauchst. Gibt es `NULL` zurück, ist ExtendedShops nicht geladen, und dein Mod
   arbeitet ohne ihn.
2. Vor **jedem** Look, den du anlegst, die gekauften Styles kennen: `active_styles(model)`. Neu lesen, wenn sich
   `change_count()` geändert hat; Pollen ist nicht nötig.
3. **Nie ein Kit aus `active_styles` abnehmen** und es nie aus einem Look weglassen, den du baust.
4. **Nie ein eigenes Teil auf einen Platz legen, der einen davon hält** (`same_slot(dein_teil, gekauft) == 1`). Den
   gekauften Style dort lassen.
5. **Nur wenn der Spieler im Menü deines Mods etwas für genau diesen Platz wählt**, darf dein Teil den gekauften Style
   ersetzen, und nur dann darf der Platz leer werden. Genau dann `release_slot(model, kit)` aufrufen, beim Ersetzen
   und beim Entfernen: ExtendedShops nimmt den gekauften Style ab und überlässt den Platz deinem Mod (ohne den Aufruf
   sähe es ein Ersetzen erst, wenn dein Look angelegt wird, und einen geleerten Platz gar nicht: es legt den Style
   wieder an). Ein Teil, das dein Mod nur gemerkt, gewürfelt oder von einer anderen Figur übernommen hat, ist keine
   solche Wahl.
6. Das Kit des Spiels speichern, nie den Hash, den du an der Figur liest: erst durch `original_kit` geben (1.2).
   Nicht gekaufte Styles aus den Looks lassen, die dein Mod speichert, oder sie nach Kit speichern und damit rechnen,
   dass sie ohne ExtendedShops fehlen (`ES_STYLE_MOD_MADE`).
7. Keine Kits von ExtendedShops selbst ins Inventar buchen. Kaufen ist Sache der Shops.
8. Mit dem eigenen Anziehen warten, solange `is_shop_open()` 1 sagt: der Shop zeigt seine Vorschauen an der Figur.
9. Den Look nicht speichern, solange `look_state` `ES_LOOK_RANDOM` sagt (1.3): Er verschwindet, wenn Random Look endet.
10. NPC-Kleidung (`find_garment`) behandeln wie Kleidung des Spiels: anlassen, solange der Spieler nichts anderes wählt.

### Versionen der API

- Die Tabelle beginnt mit `magic`, `version_major`, `version_minor` und `size`. Eine neue Funktion oder ein neues
  Feld kommt immer nur ans Ende, mit höherer Nebenversion. Nichts aus 1.0 wird je geändert oder entfernt.
- Eine andere Hauptversion wäre eine andere Tabelle; `es_api_get()` gibt `NULL` für eine Hauptversion, die es nicht
  kennt, so greift ein alter Mod nie auf einen Aufbau zu, für den er nicht gebaut ist.

| API | ExtendedShops | Was kam |
| --- | --- | --- |
| 1.0 | 1.3.0 | `mod_version`, `is_ready`, `style_count`, `style_at`, `find_style`, `bought_styles`, `is_shop_open` |
| 1.1 | 1.3.0 | `active_styles`, `style_state`, `same_slot`, `change_count`, `release_slot` |
| 1.2 | 1.3.0 | `original_kit` |
| 1.3 | 1.3.0 | `garment_count`, `garment_at`, `find_garment`, `bought_garments`, `look_state`, `played_character` |

### Fragen

- **Mein Mod lädt vor ExtendedShops, die Tabelle ist `NULL`.** Später noch einmal fragen, siehe "Wie dein Mod
  ExtendedShops findet".
- **`find_style` sagt 0 für ein Kit, das ein NPC trägt.** Dann verkauft das Spiel es in einem eigenen Shop (ein
  Spiel-Item, kein NPC-Style), oder es ist Kleidung: `find_garment` fragen (1.3). Oder ExtendedShops hat das Kit an den Körper angepasst: erst
  `original_kit` fragen.
- **Kann mein Mod über die API Styles kaufen oder anziehen?** Nein. Die API kann nur den Platz eines gekauften Styles
  an deinen Mod geben (`release_slot`). Zum Anziehen die Natives des Spiels mit dem Kit nutzen; ExtendedShops sieht
  das wie jeden anderen Look-Wechsel.
- **Kann ein Luau-Skript von VISE sie nutzen?** Nicht direkt: Es braucht ein natives Plugin, das die Tabelle liest.
- **Komme ich an die Shop-Bilder eines Styles?** Nicht über die API; die Shops zeichnen sie zur Laufzeit aus dem
  Spiel.
- **Etwas fehlt.** Mach ein Issue auf GitHub auf, mit dem, was dein Mod braucht; neue Funktionen kommen ans Ende der
  Tabelle, bestehende bleiben unverändert.

---


<a name="credits-und-lizenz"></a>

<img src="images/readme/section-credits.de.jpg?v=5" alt="Credits und Lizenz" width="100%">

Gemacht von iMex6K, gebaut mit Hilfe von Claude. Danke an die Autoren von VISE, MinHook und gta6-runtime-hashes. Siehe [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

Quellcode einsehbar, aber nicht Open Source. Lizenziert unter der [PolyForm Strict License 1.0.0](../LICENSE): kostenlos nutzbar, der Quellcode ist zum Lesen da, darf
aber ohne schriftliche Erlaubnis des Autors nicht geändert, wiederverwendet oder anderswo hochgeladen werden. Was das
im Klartext heißt: [Nutzungsbedingungen](TERMS.de.md). Versionen bis einschließlich 1.1.2 erschienen unter der GNU
General Public License v3.0, die für diese Kopien weiter gilt.

<a name="urheberrecht-und-hinweise"></a>

- **Keine Spieldateien enthalten.** Der Download enthält keine Modelle, Texturen oder andere Dateien aus GTA VI. Jeder
  Style, jeder Name und jedes Bild in den Shops kommt zur Laufzeit aus deiner eigenen Kopie des Spiels.
- Die Screenshots zeigen Inhalte aus GTA VI, © Rockstar Games / Take-Two Interactive. GTA und Grand Theft Auto sind
  Marken von Take-Two Interactive. Dieses Projekt ist nicht mit ihnen verbunden und wird nicht von ihnen unterstützt.
- Für den Singleplayer gemacht.
- Das Logo ist eigene Grafik des Projekts, gesetzt in der Schrift Anton (SIL Open Font License).

<p align="right"><a href="#top">Nach oben ↑</a></p>
