<a name="top"></a>
# ExtendedShops: das ganze Handbuch

<p><a href="README.de.md">← Zurück zur kurzen README</a> · <a href="guide.md">English</a> · <b>Deutsch</b></p>

Alles über ExtendedShops an einem Ort: Installieren, jede Funktion, jede Einstellung, andere Mods, bekannte Probleme
und wie der Mod innen funktioniert. Die Kurzfassung steht in der [README](README.de.md). Im [Wiki](https://github.com/iMex6K/ExtendedShops/wiki/Startseite) steht derselbe Text, eine Seite pro Kapitel.

<details open>
<summary><b>Inhalt</b></summary>

- [Installation](#installation): [Voraussetzungen](#voraussetzungen) · [Installieren](#installieren) · [Aktualisieren](#aktualisieren) · [Deinstallieren](#deinstallieren)
- [Deine Wahl](#deine-wahl): die vier Voreinstellungen
- [Screenshots](#screenshots)
- [Funktionen](#funktionen): [In den Shops](#in-den-shops) · [NPC-Styles](#npc-styles) · [Passend für deinen Körper](#passend-für-deinen-körper) · [NPC-Kleidung](#npc-kleidung) · [Play as](#play-as) · [Zufalls-Look](#zufalls-look) · [Mod-Styles wieder entfernen](#mod-styles-wieder-entfernen)
- [Wo du NPC-Kleidung findest](#npc-kleidung-staender)
- [Einstellungen](#einstellungen): [Das Menü des Mods](#das-menü-des-mods) · [Schalter](#schalter) · [Texte](#texte) · [Logo und Symbol](#logo-und-symbol) · [Dateien](#dateien) · [Logs](#logs)
- [Protagonist Swap](#protagonist-swap)
- [Modmee](#modmee)
- [Andere Mods](#andere-mods)
- [Bekannte Probleme](#bekannte-probleme)
- [Styles sortieren helfen](#sortieren-helfen): [Sortieren](#styles-in-die-richtigen-tabs-sortieren) · [Kopien finden](#gleich-aussehende-styles-finden) · [Einschicken](#deine-sortierung-einschicken)
- [Fehler gefunden?](#fehler-gefunden)
- [Für Modder](#für-modder): [Wie es funktioniert](#wie-es-funktioniert) · [Alle Styles im Überblick](#alle-styles-im-überblick) · [Selbst bauen](#selbst-bauen)
- [Credits, Lizenz und Urheberrecht](#credits-und-lizenz)

</details>

<a name="installation"></a>

<img src="images/readme/section-installation.de.jpg" alt="Installation" width="100%">

<p align="center">
  <a href="https://github.com/iMex6K/ExtendedShops/releases/latest"><img src="images/readme/download.de.png" alt="Herunterladen" width="358"></a>
</p>

> [!IMPORTANT]
> **Download:** [**neuestes Release**](https://github.com/iMex6K/ExtendedShops/releases/latest). Nimm `ExtendedShops-Setup-<version>.exe` (empfohlen, installiert
> alles für dich). Die `ExtendedShops-<version>.zip` ist nur für die Installation von Hand.

> [!WARNING]
> **Sichere zuerst deine Speicherstände.** Der Mod sollte ihnen nicht schaden, aber man weiß ja nie. Das Setup macht
> das vor der Installation für dich, siehe [Installieren](#installieren). Mit der Zip-Datei kopier deine Spielstände
> selbst an einen sicheren Ort.

### Voraussetzungen

| | |
|---|---|
| **Spiel** | GTA VI, Xbox-Series-Build **1.0.2.1**. Nur dieser Build: der Mod prüft jede Adresse, die er anfasst, und schaltet die betroffene Funktion ab, wenn der Code nicht passt, auf anderen Builds tut er also nichts Sinnvolles |
| **Runner** | Ein larp-basierter Runner: LarpCity (getestet mit CNF / LarpCity v1.2.6) oder [Vodka](https://github.com/Viztay/vodka-Copia) (getestet mit 0.4.14). Das Setup findet auch andere larp-Forks und zeigt sie als ungetestet |
| **[VISE](https://github.com/letilav0/VISE)** | **0.7.1** oder neuer. Ein älteres VISE lädt den Mod zwar noch, seine Installationsprüfung bittet dann aber bei jedem Start ums Aktualisieren. Das Setup-Programm installiert oder aktualisiert VISE für dich |
| **Optional** | `vise-menu.asi` (gehört zu VISE): dessen <kbd>F4</kbd>-Menü hat ebenfalls einen Eintrag, der das Menü des Mods öffnet |
| **Speicherplatz** | Für das Anpassen der NPC-Styles: Platz für die angepassten Kopien (das Menü zeigt die Größe pro Art vor dem Start) |

### Installieren

> [!TIP]
> **Am einfachsten:** `ExtendedShops-Setup-<version>.exe` aus dem [neuesten Release](https://github.com/iMex6K/ExtendedShops/releases/latest) starten. Es findet deine Runner-Ordner
> selbst (oder du wählst einen aus), zeigt zuerst einen Überblick (jede andere Mod im Ordner und ob sie mit
> ExtendedShops läuft, ein noch laufendes Spiel, fehlende Rechte oder fehlender Platz, eine neuere VISE), sichert deine
> Spielstände, installiert auf Wunsch VISE, kopiert die Dateien, legt einen Uninstaller an und prüft danach den Ordner
> (VISE, die Dateien der Mod, bekannte störende Mods).
> Siehe [tools/installer](../tools/installer/README.md). Die Schritte unten sind dasselbe von Hand.
>
> Die Spielstände landen in `%LOCALAPPDATA%\ExtendedShops\Save backups` (pro Spielstand-Ordner bleiben die neuesten drei;
> **Save backups** auf der letzten Seite öffnet den Ordner). Findet das Setup keine Spielstände, fragt es beim Klick
> auf Install nach ihrem Ordner: eintippen oder einfügen, mit **Browse** auswählen (den Ordner `data`, den
> Nummern-Ordner darin oder `saves` selbst) oder ohne Sicherung installieren. **Set save folder** in der Zeile eines
> Runners geht jederzeit, und **Change save folder** zeigt den gefundenen Ordner und lässt dich einen anderen wählen; das
> Setup merkt sich den Ordner für die nächste Installation. Runner fehlt?
> **Runner settings (runners.ini)** auf der Seite Runner folders öffnet deine eigene Runner-Liste im Editor: Runner
> oder Suchordner eintragen, speichern, dann **Search again**. [So liest sich runners.ini](../tools/installer/README.md#finding-runners-runnersini)

> [!NOTE]
> **Virenscanner-Warnungen beim Setup-Programm.** Einzelne Scanner schlagen bei `ExtendedShops-Setup-<version>.exe`
> und beim Uninstaller an. Bei unserer letzten Prüfung waren das Microsoft Defender (ein Machine-Learning-Treffer,
> der Name endet auf `!ml`), SecureAge und Skyhigh. Alle waren heuristische Treffer: der Scanner bewertet, wie sich
> das Programm verhält, er hat keine bekannte Schadsoftware erkannt. Das Setup tut Dinge, bei denen solche Scanner
> misstrauisch werden: es bringt andere Programme in sich mit, schreibt sie in deinen Runner-Ordner, kann VISE von
> GitHub herunterladen, und der Uninstaller löscht sich am Ende selbst. Außerdem ist es nicht signiert, deshalb
> kann Windows SmartScreen vor dem Start nachfragen.
>
> Du musst uns das nicht einfach glauben. Der Quellcode liegt in diesem Repository
> ([tools/installer](../tools/installer)), die Release-Dateien werden daraus von
> [GitHub Actions](../.github/workflows/release.yml) gebaut, die Release-Seite zeigt zu jeder Datei ihre SHA-256, mit
> der du deinen Download vergleichen kannst, und die Release-Notes verlinken die VirusTotal-Ergebnisse. Wenn du das
> Setup lieber nicht starten willst, nimm die Zip-Datei und installiere von Hand nach den Schritten unten: du bekommst
> dieselben Dateien.

<details>
<summary><b>Von Hand installieren</b></summary>

1. Das neueste [Release](https://github.com/iMex6K/ExtendedShops/releases/latest) herunterladen (oder selbst bauen,
   siehe [Selbst bauen](#selbst-bauen)).
2. Den Inhalt des `bin`-Ordners in den `bin`-Ordner des Emulators kopieren, dort, wo `vise.ini` liegt (bei Vodka der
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

**Erster Start:** die Einrichtung des Mods öffnet sich und fragt, wie du spielen willst (siehe
[Deine Wahl](#deine-wahl)), `bin\plugins\ExtendedShops\ExtendedShops.log` beginnt mit der Versionsnummer, und der Mod
legt im selben Ordner eine kommentierte `ExtendedShops.ini` an. Erscheint weder die Einrichtung noch das Log, hilft
`bin\vise.log`: dort stehen die Plugins, die VISE geladen hat, also auch, ob `ExtendedShops.asi` dabei war.

Dann zu einem Friseur, Haarsalon, Nagelstudio, Tattoostudio oder Kleidungsgeschäft gehen. NPC-Styles werden geladen, sobald der Shop sie
zeigt, ein neuer Tab kann also ein paar Sekunden zum Füllen brauchen; wirkt eine Liste zu kurz, Menü schließen und neu
öffnen.

> [!TIP]
> Etwas klappt nicht? `ExtendedShops.log` sagt, was der Mod getan hat und warum. Was du uns schicken kannst, steht
> unter [Fehler gefunden?](#fehler-gefunden).

### Aktualisieren

<p align="center">
  <img src="screenshots/update-popup.jpg" alt="Das Update-Fenster des Mods beim Spielstart" width="100%"><br>
  <sub>Das Update-Fenster des Mods beim Spielstart</sub>
</p>

Das Setup-Programm starten; es behält deine Einstellungen und fragt nach, bevor es eine ältere Version über eine
neuere installieren würde. Beim Start fragt das Setup GitHub nach einem neueren Setup und bietet an, sich zuerst selbst
zu aktualisieren (**Update** / **Cancel**; der Download wird gegen die SHA-256 und die Größe geprüft, die GitHub
angibt). Von Hand: Spiel schließen und den `bin`-Ordner des Releases über die alten Dateien kopieren.
Mit `enable_plugin_watch = true` in der `vise.ini` geht das auch bei laufendem Spiel; VISE tauscht die Version dann aus.
Die neue Kopie übernimmt den Shop-Besuch der alten: gerade gekauftes Make-up behält
sein Häkchen und **Remove Makeup**, nicht gekaufte Vorschauen gehen trotzdem wieder ab, und die Styles der anderen Figur
behalten Namen und Abzeichen. Ein Shop-Menü, das beim Austausch offen ist, zeichnet sich nicht selbst neu; verlass den
Shop und geh wieder hinein.

**Updates im Spiel:** ist ein neueres Release da, fragt ein Fenster des Mods beim Spielstart:
**Start update**, **Later** (fragt beim nächsten Start wieder) oder **Open changelog** (im Vollbild wie auf GitHub; X / Viereck oder Tab öffnet die Release-Seite). **Start update** lädt das
Setup aus dem GitHub-Release, prüft es gegen die SHA-256, die GitHub dafür angibt, sichert deine Dateien nach
`plugins\ExtendedShops\update\backup-<Version>\` und installiert es: sofort per Hot Reload, oder wenn du das Spiel
schließt, falls das Release einen Neustart braucht oder VISEs Plugin-Watch aus ist. Nach dem Schließen zeigt ein
kleines Schild oben am Bildschirm, wann das Update fertig ist; starte das Spiel wieder, wenn es weg ist (startest du
früher, wartet das Update, bis das Spiel wieder zu ist). Klappt die Installation nicht,
kommen deine alten Dateien zurück. **Settings** hat dieselben Knöpfe unter Updates; die Schalter sind `check_updates`,
`update_check_minutes` und `auto_update` (siehe [Schalter](#schalter)). Ohne deine Wahl wird nichts installiert.

**Versionsnummern** folgen [Semantic Versioning](https://semver.org): ein Release heißt `MAJOR.MINOR.PATCH` (1.1.0);
die mittlere Zahl steigt bei neuen Funktionen, die letzte nur bei Fehlerbehebungen, die erste, wenn etwas Altes nicht
mehr geht. Ein Testbuild zwischen zwei Releases trägt die Nummer des kommenden Releases und eine Build-Nummer, etwa
`1.1.0-dev.51`, und gilt als älter als dieses Release. Update-Prüfung und Setup bieten nur Releases an, nie Testbuilds.

> [!IMPORTANT]
> Die Item-Tabellen des Spiels werden nur einmal pro Sitzung erweitert, neue Styles und neue Menüpunkte aus einem
> Update brauchen also in jedem Fall einen Neustart.

### Deinstallieren

1. **Zuerst empfohlen:** im Spiel das Menü des Mods öffnen, auf **Styles** gehen und für Jason und für Lucia
   **Remove all styles of the mod** benutzen. Das nimmt auch NPC-Kleidung ab und zieht dafür Kleidung des Spiels an, die
   du besitzt; muss ein Teil anbleiben, sagt es der Mod. Dann speichern, damit deine Spielstände keine NPC-Styles und -Kleidung behalten, die das Spiel ohne den Mod
   nicht zeigen kann.
2. Spiel schließen und **Uninstall ExtendedShops** starten (in Windows unter *Installierte Apps* oder
   `bin\plugins\ExtendedShops\Uninstall ExtendedShops.exe`). Es sichert zuerst deine Spielstände. Deine
   Einstellungen und angepassten Styles bleiben, wenn du nichts anderes wählst. Von Hand installiert: `bin\plugins\ExtendedShops.asi`, den Ordner `bin\plugins\ExtendedShops\`,
   `bin\scripts\ExtendedShops_pause_icon.luau` und den Ordner `bin\scripts\ExtendedShops\` löschen.

<a name="deine-wahl"></a>

<img src="images/readme/section-choice.de.jpg" alt="Deine Wahl" width="100%">

Beim ersten Start fragt der Mod, wie du spielen willst, und bietet vier Voreinstellungen an. Bei einer neuen
Installation ist **Complete** vorgewählt:

| | Immersive | Complete (empfohlen) | Lite |
|---|---|---|---|
| **Gesperrte Styles** (Magazine, Kapitel, Editionen, Packs) | freigeschaltet | freigeschaltet | freigeschaltet |
| **NPC-Styles** | in den Shops | in den Shops | in den Shops |
| **Styles der anderen Figur** | nicht in deinen Shops | in deinen Shops, in einem eigenen Tab | in deinen Shops, in einem eigenen Tab |
| **Preise** | ein NPC-Style kostet so viel wie der spieleigene Style, auf dem er aufsetzt | wie Immersive | NPC-Styles sind kostenlos |
| **Verteilung auf die Shops** | wie im Originalspiel verkauft jeder Shop seinen eigenen, festen Teil; es lohnt sich also, andere Shops zu besuchen | jeder Shop verkauft alles | jeder Shop verkauft alles |
| **Passend für deinen Körper** | ja, aus deinen Spieldateien, sobald du einen Style trägst oder ansiehst | wie Immersive | nicht angepasst: kein zusätzlicher Speicherplatz, dafür schweben mehr Frisuren, Piercings und Grillz oder sitzen falsch |
| **Play as** | nur Figuren, die du getroffen hast | jede Figur | jede Figur |

**Custom** führt dich stattdessen durch jede Einstellung. Nichts davon ist endgültig: Voreinstellung oder einzelne
Einstellungen änderst du jederzeit im Menü des Mods (Pause-Menü → **ExtendedShops**) oder in der
`ExtendedShops.ini`. Jeder Schalter steht unter [Einstellungen](#einstellungen).

<p align="center">
  <img src="screenshots/menu.jpg?v=4" alt="Das Menü des Mods, geöffnet aus dem Pause-Menü des Spiels" width="100%"><br>
  <sub>Das Menü des Mods, geöffnet aus dem Pause-Menü des Spiels: vier Voreinstellungen und eine Seite für jede Einstellung</sub>
</p>

<a name="screenshots"></a>

<img src="images/readme/section-screenshots.de.jpg" alt="Screenshots" width="100%">

<table>
  <tr>
    <td width="50%"><img src="screenshots/npc-clothing.jpg" alt="NPC-Kleidung an einem T-Shirt-Ständer, hier Jason als Karim"><br><sub>NPC-Kleidung an einem T-Shirt-Ständer, hier Jason als Karim</sub></td>
    <td width="50%"><img src="screenshots/play-as.jpg" alt="Die Seite Play as: Jason mit Gesicht und Körper einer anderen Figur"><br><sub>Die Seite Play as: Jason mit Gesicht und Körper einer anderen Figur</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/shop-grid.jpg" alt="NPC-Frisuren beim Friseur im 3-x-3-Raster"><br><sub>NPC-Frisuren beim Friseur im 3-x-3-Raster</sub></td>
    <td width="50%"><img src="screenshots/menu-shops.jpg" alt="Die Seite Shops: alles in jedem Shop oder jedem Shop sein eigenes Sortiment"><br><sub>Die Seite Shops: alles in jedem Shop oder jedem Shop sein eigenes Sortiment</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/barber-npc-tab.jpg" alt="NPC-Frisuren nach Länge beim Friseur, Kacheln mit dem Logo des Mods"><br><sub>NPC-Frisuren nach Länge beim Friseur, Kacheln mit dem Logo des Mods</sub></td>
    <td width="50%"><img src="screenshots/partner-tab.jpg" alt="Jasons Frisuren bei Lucias Friseur, in einem eigenen Tab"><br><sub>Jasons Frisuren bei Lucias Friseur, in einem eigenen Tab</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/hair-variants.jpg" alt="Eine Kachel, mehrere Varianten: V (Controller: View) wechselt zwischen ihnen"><br><sub>Eine Kachel, mehrere Varianten: V (Controller: View) wechselt zwischen ihnen</sub></td>
    <td width="50%"><img src="screenshots/tattoo-camera.jpg" alt="Ein NPC-Halstattoo mit dem Kamera-Panel"><br><sub>Ein NPC-Halstattoo mit dem Kamera-Panel</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/remove-tiles.jpg" alt="Remove Mod Tattoos im Tattoostudio, mit seinen zwei Kacheln"><br><sub>Remove Mod Tattoos im Tattoostudio, mit seinen zwei Kacheln</sub></td>
    <td width="50%"><img src="screenshots/nails.jpg" alt="NPC-Nägel im Nagelstudio"><br><sub>NPC-Nägel im Nagelstudio</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/piercings.jpg" alt="NPC-Piercings"><br><sub>NPC-Piercings</sub></td>
    <td width="50%"><img src="screenshots/grillz.jpg" alt="Grillz im Tattoostudio, mit den Kacheln des Mods"><br><sub>Grillz im Tattoostudio, mit den Kacheln des Mods</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/grillz-two-tone.jpg" alt="Ein zweifarbiger Grill"><br><sub>Ein zweifarbiger Grill</sub></td>
    <td width="50%"><img src="screenshots/makeup-tabs.jpg" alt="NPC-Make-up in eigenen Tabs"><br><sub>NPC-Make-up in eigenen Tabs</sub></td>
  </tr>
</table>

<sub>Die Bilder mit einer Kachelreihe stammen aus der Zeit vor dem 3-x-3-Raster; die Einstellung Shop tiles holt die Reihe
zurück. Einige Namen darauf heißen inzwischen anders.</sub>

<a name="funktionen"></a>

<img src="images/readme/section-features.de.jpg" alt="Funktionen" width="100%">

### In den Shops

In den Shop gehen, hinsetzen und stöbern. Alles, was du kaufst, steckt in den normalen Shop-Menüs, und neue Tabs und
Kacheln sehen aus wie die des Spiels.

| Shop | Was neu ist |
|---|---|
| **Friseur / Haarsalon** | Jede Frisur, jeder Bart, jede Farbe und jedes Make-up des Spiels, die NPC-Frisuren nach Länge und Art (Short ... Mohawk) und ein Tab **Variants**, NPC-Haarfarben nach Farbfamilie, NPC-Make-up, NPC-Bärte und -Schnurrbärte mit ihren Farben, ein Tab **Jason** bzw. **Lucia** für die Styles der anderen Figur, **Remove Mod Styles** in der Hauptliste |
| **Tattoostudio** | Jedes Tattoo, Piercing und Grillz, ein NPC-Tab für jede Tattoo-Zone und für Piercings, die Gang-Gesichtstattoos unter Kopf & Hals, NPC-Grillz, die Tattoos der anderen Figur, **Remove Mod Tattoos / Piercings / Grillz** neben Grillz |
| **Nagelstudio** | Jeder Nagel-Style, dazu die Tabs **Fingernails** und **Toenails** mit den NPC-Nägeln |
| **Kleidungsgeschäfte** | Die Kleidung, die nur NPCs tragen, an den Ständern ihrer Art, in allen ihren Farben (siehe [NPC-Kleidung](#npc-kleidung)) |

- **Volle Shop-Listen:** jede Filiale bietet alles, was irgendein Shop dieser Art verkauft. Oder, wenn du willst,
  Shops mit eigenem Sortiment wie im Originalspiel (`all_styles_everywhere=0`): jeder verkauft seinen eigenen, festen
  Teil der neuen Styles, und eine andere Filiale desselben Shops hat andere. Die Menüseite **Shops** stellt das für alle
  Shops, für eine Art Shop, für eine Kategorie oder für einen einzelnen Tab ein
- **Gesperrte Styles offen:** Styles, die ein Magazin, ein Story-Kapitel, eine Edition oder ein Pack brauchen, sind
  sofort kaufbar
- **Styles beider Figuren:** Jasons Styles in Lucias Shops und umgekehrt, mit den Tabs, die nur der Shop der anderen
  Figur hat (Lucia bekommt Bart und Rasur, Jason Make-up), und einem eigenen Tab **Jason** / **Lucia** pro Reihe,
  damit die Styles der anderen Figur nicht zwischen deinen eigenen landen
- **Gekauft wie die Styles des Spiels:** ein Kauf braucht deinen Bestätigen-Druck, die Kachel bekommt den Haken des
  Spiels, und der Style landet im Inventar und im Spielstand. NPC-Styles kosten so viel wie der spieleigene Style, auf
  dem sie aufsetzen (oder nichts, wenn du willst)
- **Dein Look bleibt:** gekaufte Styles stehen wie die Items des Spiels im Spielstand, und der Mod zieht sie nach dem
  Laden eines Spielstands und nach einem Figurenwechsel wieder an
- **Passende Kamera und Optik:** NPC-Styles bekommen Kamera und Pose der Styles ihrer Art. Bei einem NPC-Tattoo kannst
  du mit <kbd>Bild auf</kbd> / <kbd>Bild ab</kbd> (Steuerkreuz hoch / runter) eine andere Kamera wählen, und der Mod
  merkt sich deine Wahl. In den Vorschauen von Kopf & Hals bindet <kbd>T</kbd> (<kbd>L3</kbd>) die Haare zurück, damit
  Gesicht, Hals und Ohren zu sehen sind
- **Frisuren-Varianten auf einer Kachel:** Frisuren mit demselben 3D-Modell liegen auf einer Kachel; V (Controller:
  View) wechselt zwischen den Varianten (bei Shop-Kacheln: Eine Reihe, Steuerkreuz hoch / runter)

### NPC-Styles

- **5.171 NPC-Styles als Shop-Artikel:** Frisuren, Bärte und Schnurrbärte, Haar- und Bartfarben, Make-up, Tattoos,
  Piercings, Nägel und Grillz, die das Spiel nur NPCs anzieht, jeweils neben den Artikeln derselben Art
- **NPC-Tabs pro Art:** die NPC-Frisuren stehen beim Friseur in **Short**, **Medium**, **Long**, **Braids**,
  **Buns**, **Ponytails**, **Dreads**, **Afro** und **Mohawk**, NPC-Bärte und -Schnurrbärte (und ihre Farben) haben je
  einen Tab, NPC-Haarfarben einen pro Farbfamilie (**Blonde**, **Bleach Blonde**, **Platinum**, **Brown**, **Black**,
  **Red & Fantasy**, **Other Colors**), NPC-Make-up einen Tab pro Art, je eins pro Art gleichzeitig tragbar (**Lipstick**, **Eyeshadow**, **Eyeliner**,
  **Blush**, **Brows**, **Lashes**, **Other Makeup**; Brows und Lashes enthalten auch die Brauen und Wimpern aller NPCs). Das Nagelstudio hat **Fingernails** und **Toenails**, beide gleichzeitig tragbar, das
  Tattoostudio **Piercing Sets**, **Earrings**, **Nose Piercings**, **Lip Piercings**, **Brow Piercings** und **Other Piercings**, jede Tattoo-Zone
  einen Tab **NPCs**. Facial Hair Color und Grillz, im Spiel Listen ohne Tabs, bekommen einen Tab für die Artikel des
  Spiels und einen für die NPC-Styles
- **Grillz in mehr Farben:** jedes Grill-Design des Spiels (Panels, Bejeweled, Window Frame, Canine Panels, Gem
  Bejeweled, für Jason und Lucia) in White, Gunmetal, Orange, Pink, Cyan, Lime, Red und Beige, 80 Grillz, und 32
  zweifarbige (Gold mit farbigen Steinen, Weiß mit goldenen) im NPC-Tab der Grillz im Tattoostudio
- **Tab für Varianten:** NPC-Frisuren, die das 3D-Modell einer Frisur aus dem Shop nutzen, stehen in einem Tab
  **Variants** hinter den Tabs nach Haarart, so zeigen diese die Frisuren, die nur der Mod bringt
- **Gang-Gesichtstattoos:** die Gesichtstattoos der NPCs im Tattoostudio unter Kopf & Hals
- **Namen, Logo und Badge:** NPC-Styles bekommen lesbare Namen ("Wavy Lob", "Tourist Lipstick"), das ExtendedShops-Logo auf der
  Kachel statt eines leeren Bildes und den Mod-Namen dort, wo das Spiel einen Pack-Namen zeigt, so erkennst du sie
  immer. NPC-Piercings, die das Spiel ohne Metall lässt (das Studio zeigt sie schwarz), sind silbern wie die meisten
  Piercings aus dem Studio
- **Geladen, wenn gebraucht:** das Spiel hat einen NPC-Style nur, solange ein NPC-Outfit damit geladen ist. Sobald ein
  Style im Shop gezeigt oder getragen wird, lädt der Mod ein Outfit eines NPC-Modells, das ihn mitbringt (dafür wird
  kein NPC erzeugt)

<details>
<summary><b>In Zahlen</b></summary>

| | |
|---|---:|
| **NPC-Styles als neue Shop-Artikel** | **5.171** |
| &nbsp;&nbsp;Tattoos (einschließlich der Gang-Gesichtstattoos) | 1.759 |
| &nbsp;&nbsp;Frisuren | 1.290 |
| &nbsp;&nbsp;Bartfarben | 907 |
| &nbsp;&nbsp;Haarfarben | 376 |
| &nbsp;&nbsp;Piercings | 301 |
| &nbsp;&nbsp;Make-up | 219 |
| &nbsp;&nbsp;Nägel | 201 |
| &nbsp;&nbsp;Bärte und Schnurrbärte | 100 |
| &nbsp;&nbsp;Grillz | 18 |
| **Styles des Spiels in Shops, die sie vorher nicht hatten** (Styles der anderen Figur, Styles ohne Shop) | **1.337** |
| **Neu in den Shops, insgesamt** | **rund 6.500** |

Dazu jeder Magazin-, Kapitel-, Editions- und Pack-Style freigeschaltet, und die Brauen und Wimpern aller NPCs (371 Brauen,
37 Wimpern; `npc_brows=0` lässt sie weg).
Frisuren mit demselben 3D-Modell liegen im Shop auf einer Kachel, die Frisuren-Tabs zeigen also weniger Kacheln als
Styles.

**Wie neu sind die NPC-Styles?** Wir haben 4.768 davon mit den Styles des Spiels verglichen
([Style-Prüfung](styles/style_check.md); die seitdem ergänzten Frisuren fehlen dort noch): **849 sind
einzigartig**, mit einem 3D-Modell oder Texturen, die kein Style des Spiels hat, und **383 sind Varianten**, die das
Modell eines Styles aus dem Shop in anderer Farbe, Musterung oder anderem Material nutzen. Bei den übrigen 3.536, vor
allem Tattoos, Make-up und Farben, verraten die Spieldateien es nicht, weil ihr Aussehen am Namen des Kits hängt. Die
vollständigen Listen stehen in [`docs/styles`](styles).

</details>

### Passend für deinen Körper

<p align="center">
  <img src="images/shots/feat-same-hair.jpg" alt="Jason und Lucia mit derselben NPC-Frisur" width="100%"><br>
  <sub>Jason und Lucia mit derselben NPC-Frisur, jeweils an den eigenen Körper angepasst</sub>
</p>

- **Jeder Körper seine eigene Kopie:** ein Style, der an den anderen Körper angepasst wurde, wird ein eigenes Modell.
  Jason, Lucia und NPCs können dieselbe Frisur, denselben Bart, dieselben Brauen oder Wimpern zugleich tragen, und
  jeder zeigt die Fassung für seinen Körper. Mit "When to fit: All in advance" passt ein Update mit neuen
  Kopien sie einmal im Hintergrund nach
- **NPC-Styles anpassen (Fit NPC styles):** viele NPC-Frisuren, -Bärte, -Piercings und -Grillz sind nur für einen Kopf
  gemacht und würden an der anderen Figur schweben oder falsch sitzen. Der Mod formt sie aus deinen eigenen
  Spieldateien auf Jasons und Lucias Kopf um. Kleidung gehört nicht dazu: spielst du als andere Figur, wird deine
  Kleidung von selbst an deren Körper angepasst
- **Zwei Einstellungen:** Mod-Menü > Fit NPC styles hat einen Schalter **Fit NPC styles** (an oder aus) und eine
  Auswahl, **When to fit**: On demand oder All in advance. Um alles andere (welche Arten, Gesichter
  anderer Mods, das eigene Modell des Spiels für deinen Körper, den Spielordner) kümmert sich der Mod selbst. **Fit all
  again** (bei All in advance) und **Delete fitted files** (alles Angepasste, auch für andere Gesichter und Körper; die
  Dateien gehen beim nächsten Spielstart) sind die einzigen Knöpfe
- **On demand (empfohlen, Standard):** der Style, den deine Figur trägt, und der Style, den du dir im Shop ansiehst,
  werden dann angepasst, in wenigen Sekunden. Die Kachel im Shop sagt "Being fitted to Jason" (oder Lucia) und zeigt
  den angepassten Style von selbst, sobald er fertig ist
- **All in advance:** jeder Style wird einmal angepasst, im Hintergrund mit niedriger Priorität; nach einem Neustart
  geht es dort weiter, wo es aufgehört hat, und nach einem Update, das das Anpassen verbessert, läuft es noch einmal.
  Solange du in einem Shop bist, wartet das Anpassen, damit der Shop flüssig läuft; danach geht es weiter
- **Gesichter anderer Mods:** gibt ein anderer Mod Jason oder Lucia ein anderes Gesicht, werden die Styles von selbst
  auch an dieses Gesicht angepasst: bei On demand die getragenen und angesehenen, bei All in advance alle
- **Anpassen vor dem Spielen:** auf einem langsameren PC dauert das Anpassen aller Styles lange und kostet das Spiel
  Bilder. Die letzte Seite des Setups hat "Fit NPC styles" mit denselben zwei Einstellungen; bei All in advance kann sie dort
  alle Styles anpassen (freiwillig). Später öffnet `ExtendedShops Converter.exe` in
  `plugins\ExtendedShops\converter\` (oder ein Doppelklick auf `esconvert.exe` dort) dieselbe Seite. Sie zeigt den
  Fortschritt und die Restzeit. Du kannst sie jederzeit schließen, und startest du das Spiel während des Anpassens,
  übernimmt das Spiel an derselben Stelle. Den Spielordner kennt sie vom Mod (er notiert ihn in `game_folder.txt`,
  wenn das Spiel läuft), aus `[Convert] game_folder=` oder den üblichen Installationsorten; "Game folder" auf der Seite
  wählt ihn von Hand. Gesichter, die ein anderer Mod Jason oder Lucia gegeben hat, stehen darunter, sobald das Spiel
  sie einmal gesehen hat, und werden mit angepasst
- **Falschen Style melden:** ein Style, der noch falsch aussieht, lässt sich im Shop melden (<kbd>R3</kbd> +
  Steuerkreuz runter oder <kbd>Strg</kbd> + <kbd>Umschalt</kbd> + <kbd>C</kbd>); er wird dann sorgfältiger neu angepasst
- **Nach einem Absturz:** stürzt das Spiel ab, während es einen angepassten Style lädt, schaltet der nächste Start
  die angepassten Styles für diese Mod-Version ab und sagt das im kleinen Fenster. Wieder einschalten im
  Mod-Fenster unter Fit NPC styles, "Use fitted styles again" (nur dann zu sehen); die nächste Mod-Version schaltet sie
  auch wieder ein. Ein Absturz an anderer Stelle lässt sie an, und das Fenster sagt, wo er passiert ist

### NPC-Kleidung

<table>
  <tr>
    <td width="50%"><img src="screenshots/npc-clothing.jpg" alt="NPC-Kleidung an einem T-Shirt-Ständer, hier Jason als Karim"><br><sub>NPC-Kleidung an einem T-Shirt-Ständer, hier Jason als Karim</sub></td>
    <td width="50%"><img src="screenshots/npc-clothing-lucia.jpg" alt="NPC-Kleidung an einem von Lucias Ständern"><br><sub>NPC-Kleidung an einem von Lucias Ständern</sub></td>
  </tr>
</table>

- **Die Kleidung, die nur NPCs tragen, zu kaufen:** über 1.100 Schnitte für Jason und ebenso viele für Lucia, mit allen
  Farben und Mustern je rund 15.000 Teile. Sie hängen zwischen den eigenen Teilen des Ladens am Ständer ihrer Art;
  [Wo du NPC-Kleidung findest](#npc-kleidung-staender) zeigt jeden Ständer und seine Läden
- **Eine Kachel pro Schnitt:** ein Farbrad in der Ecke der Kachel heißt, dass es mehr Farben gibt, <kbd>V</kbd>
  (Controller: View) geht sie durch, und die Zeile unter dem Namen nennt die Farbe
- **Echte Kleidung:** sie liegt im Kleiderschrank, im Spielstand und in der Umkleide wie die des Spiels
- **Was ein Laden verkauft,** passt zu seinem Stil (Uniformen und Arbeitskleidung in den Secondhandläden); die Menüseite
  **Shops** kann jedes Teil in jeden Laden bringen. Der Schalter NPC clothing nimmt sie aus den Läden
- **Ausziehen:** etwas anderes anziehen. "Remove all styles of the mod" im Menü nimmt alle Teile ab und zieht Kleidung
  des Spiels an, die du besitzt; die NPC-Teile gehören dir weiter
- Solange Wardrobe Studio geladen ist, ist die NPC-Kleidung von selbst aus

### Play as

<p align="center">
  <img src="screenshots/play-as.jpg" alt="Die Seite Play as im Menü des Mods: Jason spielt als Karim" width="100%"><br>
  <sub>Die Seite Play as im Menü des Mods: Jason spielt als Karim</sub>
</p>

Spiel als eine von über 100 Figuren der Story: die Männer für Jason, die Frauen für Lucia.

- **Figur wählen** auf der Menüseite **Play as**. Das Aussehen wechselt gleich dort in einem Moment. Dein eigener Name
  oben in der Liste bringt dich zurück. **Search** filtert die Liste: einen Namen tippen oder am Controller mit links /
  rechts einen Anfangsbuchstaben wählen
- **Was sich ändert:** Gesicht, Haut, Brauen und Wimpern. Mit **Body shape and height** (Standard: an) auch der Körper,
  und deine Kleidung wird daran angepasst
- **Was deins bleibt:** Kleidung, Haare, jeder gekaufte Style, Waffen, Geld, Spielstand und Stimme. Styles werden von
  selbst an das neue Gesicht angepasst
- **Nur Figuren, die du getroffen hast (Only characters you have met):** an in der Voreinstellung Immersive, aus in den
  anderen. Die Liste wächst dann mit der Story, und eine Meldung nennt jede neue Figur
- Die Wahl gilt pro Spielstand, für Jason und Lucia getrennt
- **Neben anderen Mods:** Play as ruht, solange Protagonist Swap oder Modmee geladen ist; die Seite nennt dann den Mod

### Zufalls-Look

<img src="screenshots/random-panel.jpg" alt="Das Zufalls-Look-Panel" width="100%">

- **Ein neuer Look auf Knopfdruck,** aus allen Styles des Spiels, kostenlos. Dein eigener Look wird vorher gesichert
  und kommt zurück, wenn du den Modus verlässt
- **Öffnen** mit <kbd>R3</kbd> + Steuerkreuz hoch, <kbd>Strg</kbd> + <kbd>R</kbd> oder aus dem
  Menü des Mods. <kbd>B</kbd> / <kbd>Esc</kbd> beendet ihn
- **Bewegen** mit Steuerkreuz oder Pfeiltasten, Wert ändern mit links / rechts, bestätigen mit <kbd>A</kbd> /
  <kbd>Enter</kbd>. <kbd>R3</kbd> + Steuerkreuz runter oder <kbd>H</kbd> blendet das Panel für Screenshots aus
- **Die Halte-Taste bleibt beim Spiel:** <kbd>R3</kbd> (oder die Halte-Taste, die du eingestellt hast) gehört dem Mod
  nur zusammen mit einer Steuerkreuz-Taste einer Kombination, der Fokus-Modus (<kbd>L3</kbd> + <kbd>R3</kbd>) geht also
  wie gewohnt (behoben in 1.1.0)

<details>
<summary><b>Alle Zeilen des Panels</b></summary>

| Zeile | Was sie macht |
|---|---|
| **Randomize** | Ein neuer Look. Ist **Loop** gesetzt (alle 3 bis 30 Sekunden), startet und stoppt die Zeile stattdessen die Schleife |
| **Previous look**, **Save this look** | Einen Look zurück, oder den Look behalten, der dir gefällt |
| **Randomizes** | Was ein neuer Look ändert: Everything, Hair, Hair color, Beard, Beard color, Makeup, Tattoos, Piercings, Grillz oder Brows |
| **Underwear** | Zeigt den Look in Unterwäsche: ein Set aus dem Studio oder ein eigenes |
| **Camera** | Free (die Kamera des Spiels) oder eine feste Ansicht für Screenshots: Auto, Face, Upper body, Full body, Back, Left side, Right side |
| **Only ES styles** | Nur die Styles, die ExtendedShops bringt, keine des Spiels |
| **Style** | **Random** (Standard: jeder neue Look nimmt einen anderen Stil) oder einer von 15 Stilen: Clean, Natural, Balanced, Glam, Bold, Inked, Punk, Wild, Gang, 80s, Hip-hop, Rockabilly, Raver, Biker, Max ink. Aufgeklappt zeigt die Zeile, was der Stil setzt, und jeder Wert lässt sich ändern: Tattoos, Face tattoos, Piercings, Brows (wie oft ein Look andere Brauen statt der eigenen bekommt), Makeup (wie oft ein Look Make-up bekommt) mit einer Chance für jede Make-up-Art des Friseurs (Lipstick, Eyeshadow, Eyeliner, Blush, Brow makeup, Lashes, Other makeup; höchstens eins pro Art, sie kombinieren sich), Grillz, Hair length (Any, Short, Medium, Long) und Dreads (Allowed, None, Only dreads) |
| **Categories** | Welche Arten "Everything" ändert: Haare, Bart, Make-up, jede Tattoo-Zone, Piercings, Grillz. <kbd>X</kbd> / <kbd>Entf</kbd> auf einer Kategorie nimmt sie sofort ab |
| **More** | Better randomness (ein gerade getragener Style setzt die nächsten 10 bis 20 Looks aus) und den getragenen Bikini als eigenes Set speichern |

</details>

### Mod-Styles wieder entfernen

<p align="center">
  <img src="screenshots/menu-styles.jpg" alt="Die Seite Styles im Menü des Mods: Styles abnehmen, sortieren, den Zufalls-Look starten" width="100%"><br>
  <sub>Die Seite Styles im Menü des Mods: Styles abnehmen, sortieren, den Zufalls-Look starten</sub>
</p>

Am schnellsten geht es im Menü des Mods: die Seite **Styles** nimmt alle Styles des Mods oder eine Art sofort ab, ohne Shop. Die
Shops haben außerdem eigene Menüpunkte des Mods mit Kacheln zum Abnehmen (`remove_entry=0` schaltet sie ab dem nächsten
Spielstart ab):

| Shop | Menüpunkt | Nimmt ab |
|---|---|---|
| Friseur / Haarsalon | **Remove Mod Styles**, in der Hauptliste | je Kachel eine Art: **Remove Mod Hairstyles**, **Remove Mod Beards**, **Remove Mod Make-up** (Make-up und Brauen) |
| Tattoostudio | **Remove Mod Tattoos**, **Remove Mod Piercings**, **Remove Mod Grillz**, neben Grillz | je eine Art; Tattoos und Piercings haben eine zweite Kachel, die **alle** abnimmt, auch die des Spiels |
| Nagelstudio | **Remove Mod Nails**, ein Tab | Nägel |

<p align="center">
  <img src="screenshots/remove-makeup.jpg" alt="Remove Mod Make-up beim Friseur" width="100%"><br>
  <sub>Remove Mod Make-up beim Friseur</sub>
</p>

Markieren zeigt dich in der Vorschau ohne diese Styles, Kaufen (kostenlos) nimmt sie ab.

Das **Remove Makeup** des Spiels beim Friseur gilt pro Make-up-Tab: Es erscheint in einem Tab (Lipstick, Eyeshadow,
...) nur, solange du ein Make-up dieses Tabs trägst, und nimmt nur dieses ab. Danach zeigt die Kachel dich ohne es, bis
du weitergehst.

<details>
<summary><b>Was genau abgenommen wird</b></summary>

NPC-Styles verschwinden aus der Liste des Mods für diese Figur; die Styles der anderen Figur bleiben in deinem
Inventar, werden aber abgenommen (das Spiel löscht nie einen Style, den es dir verkauft hat). NPC-Styles, die deine
Figur trägt, ohne dass der Mod sie kennt (etwa aus einem älteren Spielstand), gehen auch mit ab. Echte Shop-Artikel
deiner eigenen Figur nimmt nur die zweite Kachel im Tattoostudio ab (**Remove All Tattoos**, **Remove All
Piercings**); sie bleiben dein Besitz.

</details>

<a name="npc-kleidung-staender"></a>

## Wo du NPC-Kleidung findest

Die Kleidung, die NPCs tragen und kein Laden verkauft, hängt an den Ständern der Kleidungsgeschäfte, zwischen den
eigenen Teilen des Ladens derselben Art (Schalter `npc_clothing`): ein NPC-Poloshirt am T-Shirt-Ständer, ein NPC-Helm
am Army-Cap-Ständer. Jede Figur findet nur die Teile, die zu ihrem Körper passen, an ihren eigenen Ständern. Teile
einer Art, die kein Laden verkauft, hängen am nächstähnlichen Ständer, bevorzugt an einem, den mehrere Läden haben; die
erste Tabelle zeigt sie. Die anderen Tabellen zeigen jeden Ständer mit NPC-Kleidung, wie viele Teile dort insgesamt
hängen und die Läden, die diesen Ständer haben. Mit `all_styles_everywhere=1` hat jeder dieser Läden alle Teile eines
Ständers, sonst hat jeder Laden etwa die Hälfte davon, in jedem Laden eine andere.

<!-- npc-racks:start (written by tools/gen_npc_garments.py, do not edit by hand) -->
#### Accessoires ohne eigenen Ständer

| Was | Jason | Lucia |
|---|---|---|
| Taschen, Rucksäcke, Bauchtaschen, Gürtelschnallen, Hosenträger | Trainingsjacken (Sportläden) | Trainingsjacken |
| Holster, Abzeichen, Namensschilder, Aufnäher, Werkzeuggürtel, SWAT- und Schutzausrüstung, Verbände | Arbeitshosen | Bomberjacken |
| Krawatten, Fliegen, Halstücher | Anzugjacken | Blazer |
| Anzugjacken | – | Blazer |
| Handschuhe | Perlenarmbänder | Perlenarmbänder |
| Fußkettchen | Kettenarmbänder | Kettenarmbänder |
| Körperketten | – | Perlen-Halsketten |
| Socken | Sportshorts | Sport-Leggings und Basis-Shorts |
| Kopfhörer | Mützen | Fischerhüte |
| Haarbänder und Perücken | – | Fischerhüte |
| Helme, Stirnlampen, Helmkameras, Sportlichter | Army-Caps | Army-Caps |
| Schutz-, Sport- und Taucherbrillen | Runde Sonnenbrillen | Runde Sonnenbrillen |
| Eckige Brillen | – | Rechteckige Brillen |
| Handtücher und Duschhauben | Badeshorts | Sport-Badeanzüge |
| Kostüme (Tier, Dämon, Held) und ihre Teile | Kapuzenjacken | Bodys und Ganzkörperanzüge |
| Nippel-Tape | Badehosen und Bikinihosen | Balconette-BHs |
| Badeanzüge | Badeshorts | Sport-Badeanzüge |

#### Ständer für Jason

| Ständer | NPC-Teile | Außerdem dort | Läden mit diesem Ständer |
|---|---:|---|---|
| Anhänger | 118 | – | MID - Areias Poentes, MID - Ocean Beach (2) |
| Anzughosen | 212 | – | Alpha Sports - Ocean Beach, Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Anzugjacken | 195 | Krawatten, Fliegen, Halstücher | Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay |
| Arbeitshosen | 293 | Holster, Abzeichen, Namensschilder, Aufnäher, Werkzeuggürtel, SWAT- und Schutzausrüstung, Verbände | Brechó Hamlet, Iron & Oak, Suburban |
| Arbeitsjacken | 11 | – | Brechó Hamlet, MID - Areias Poentes, MID - Ocean Beach (2) |
| Arbeitsshorts | 38 | – | Quiosque de merchandise do Clube de Lama Caipiração |
| Arbeitsstiefel | 32 | – | Brechó Hamlet, Callus - Areias Poentes, Callus - Capri, Callus - Distrito Decor, Callus - Ocean Beach (2), Ferruccio Tucci - Capri, Nifty Threads Island Wear, Podium Sports - Ocean Beach, WHS - Centro (2), WHS - Little Cuba, WHS - Ocean Beach, WHS - Port Gellhorn |
| Armreifen | 79 | – | Brechó Hamlet, Coquina Box, Dollar Domain, Estilo Vice, Lembrancinhas do Olho do Cais, Lembrancinhas Starboard, Lembranças da Ilha, Lembranças Sea Swell, Loja de lembrancinhas, Quiosque de Pranchas Knick Knack, Sunshine Sally's, The Wonder Whale |
| Army-Caps | 216 | Helme, Stirnlampen, Helmkameras, Sportlichter | Ammu-Nation Phil's, Armas de Fogo Vice City, Gellhorn Outfitters, Iron & Oak, Iscas e Armas Chuck's, Quickscope |
| Badehosen und Bikinihosen | 174 | Nippel-Tape | De'Luge Swimwear |
| Badeshorts | 419 | Badeanzüge, Handtücher und Duschhauben | Alpha Sports - Ocean Beach, Aluguel de Barcos Island Dreams, Bargain World, De'Luge Swimwear, Kahuna Key Lento, Larry's Lagoon, Lembrancinhas Lost Mines, Loja de Presentes Billie's Key Lento, MID - Areias Poentes, MID - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Quiosque de merchandise do Clube de Lama Caipiração, Slinger - Peacock Bay, The Wonder Whale, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), Waves, 1 weitere ohne Namen |
| Bandanas | 80 | – | Stock 305, Suburban |
| Baseballcaps | 1723 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Aluguel de Barcos Island Dreams, Ammu-Nation Phil's, Armas de Fogo Prestige, Armas de Fogo Vice City, Bargain World, Beach Please, Brechó Aline's, Brechó de garagem em Key Lento, Brechó de garagem em Port Gellhorn, Brechó Hamlet, Callus - Ocean Beach, Casa do Chinelo, Descontos Sarena's, Dirt Merchants, Dr Froogal, Drip Drops, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, Gellhorn Outfitters, Gifts A GoGo, Iron & Oak, Iscas e Armas Chuck's, Kahuna Key Lento, Lanchonete do minigolfe, Larry's Lagoon, Lembrancinhas Coastal, Lembrancinhas Lost Mines, Lembrancinhas Washed Ashore, Leroy's, Loja de Conveniência Poppers, Loja de Lembrancinhas Little Cuba, Loja de Presentes Billie's Key Lento, Mercado Xero - Ambrosia, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Peacock Bay, Podium Sports - Areias Poentes, Podium Sports - Centro, Podium Sports - Lado Sul, Podium Sports - Ocean Beach (2), Podium Sports - Tequesta, Quickscope, Quiosque de merchandise do Clube de Lama Caipiração, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Stock 305, Supermercado Trotman's, Telegraphe, The Rusty Anchor, The Wonder Whale, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), Urban Legendz, Vice Vinil, Waves, 1 weitere ohne Namen |
| Baseballjacken | 13 | – | Brechó Aline's, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Podium Sports - Ocean Beach, Suburban |
| Basketballtrikots | 83 | – | Brechó Aline's, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, Podium Sports - Ocean Beach |
| Blazer | 28 | – | Alpha Sports - Ocean Beach, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Blousons | 14 | – | Dr Froogal |
| Boardshorts | 61 | – | Bargain World, 1 weitere ohne Namen |
| Bomberjacken | 155 | – | Alpha Sports - Ocean Beach, Eris, Nifty Threads Island Wear, Stock 305, Suburban, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Budapester | 318 | – | Callus - Areias Poentes, Callus - Capri, Callus - Distrito Decor, Callus - Ocean Beach (2), Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Podium Sports - Ocean Beach |
| Businesshemden | 258 | – | Alpha Sports - Ocean Beach, Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Nifty Threads Island Wear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Cargohosen | 288 | – | Ammu-Nation Phil's, Dr Froogal, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Suburban |
| Cargoshorts | 175 | – | Ammu-Nation Phil's, Armas de Fogo Vice City, Bargain World, Gellhorn Outfitters, Iscas e Armas Chuck's, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Quickscope, Suburban, The Wonder Whale, 1 weitere ohne Namen |
| Cat-Eye-Sonnenbrillen | 17 | – | Alpha Sports - Ocean Beach, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Chelsea-Boots | 108 | – | Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2) |
| Chinos | 150 | – | Alpha Sports - Ocean Beach, De'Luge Swimwear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Chinoshorts | 89 | – | Alpha Sports - Ocean Beach, De'Luge Swimwear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Clogs und Espadrilles | 59 | – | Casa do Chinelo, WHS - Centro (2), WHS - Little Cuba, WHS - Ocean Beach, WHS - Port Gellhorn |
| Coach-Jacken | 27 | – | Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Podium Sports - Ocean Beach |
| Cowboyhüte | 68 | – | Brechó de garagem em Port Gellhorn |
| Diensthemden | 91 | – | Brechó Hamlet |
| Eckige Brillen | 103 | – | Alpha Sports - Ocean Beach, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Eckige Sonnenbrillen | 328 | – | 247 - Bayside, 247 - Centro, 247 - Distrito Vice-Dale (oeste), 247 - Emerald Springs, 247 - Hamlet, 247 - Key Lento, 247 - Millport, 247 - Ocean Beach, 247 - Port Gellhorn, 247 - Washington Beach, Bargain World, Brechó Aline's, Casa do Chinelo, De'Luge Swimwear, Descontos Sarena's, Dr Froogal, Loja de Surfe A&L, Mercado Xero - Belville, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Posto de Gasolina 247 - West Kalaga, Slinger - Peacock Bay, 1 weitere ohne Namen |
| Einweg-Armbänder | 18 | – | Brechó Aline's |
| Elegante Uhren | 38 | – | Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay |
| Fedoras | 75 | – | Loja de Lembrancinhas Little Cuba, Loja de Presentes Billie's Key Lento |
| Fischerhüte | 145 | – | Bargain World, De'Luge Swimwear, Dr Froogal, Loja de Surfe A&L, The Wonder Whale, Urban Legendz, 1 weitere ohne Namen |
| Flip-Flops | 192 | – | Brechó Aline's, Callus - Areias Poentes, Callus - Capri, Callus - Distrito Decor, Callus - Ocean Beach (2), Casa do Chinelo, Coquina Box, De'Luge Swimwear, Delgado & Sons, Descontos Sarena's, Dollar Domain, Endzone - Ocean Beach, Eris, Estilo Vice, Ferruccio Tucci - Capri, Kahuna Key Lento, Larry's Lagoon, Lembrancinhas do Olho do Cais, Lembrancinhas Lost Mines, Lembrancinhas Starboard, Lembranças da Ilha, Lembranças Sea Swell, Loja de Conveniência Rico's, Loja de lembrancinhas, Loja de Presentes Billie's Key Lento, Loja de Surfe A&L, Mercado XYZ, Nifty Threads Island Wear, Podium Sports - Areias Poentes, Podium Sports - Centro, Podium Sports - Lado Sul, Podium Sports - Ocean Beach (2), Podium Sports - Tequesta, Quiosque de Pranchas Knick Knack, Slinger - Lado Sul, Suburban, Sunshine Sally's, The Wonder Whale, Waves, WHS - Centro (2), WHS - Little Cuba, WHS - Ocean Beach, WHS - Port Gellhorn |
| Freizeithemden | 466 | – | Alpha Sports - Ocean Beach, Ammu-Nation Phil's, Armas de Fogo Prestige, Bargain World, Brechó Aline's, Brechó de garagem em Port Gellhorn, Brechó Hamlet, Callus - Capri, De'Luge Swimwear, Dr Froogal, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Loja de Conveniência Alpha - Gellhorn, Loja de Lembrancinhas Little Cuba, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Podium Sports - Lado Sul, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Suburban, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), 1 weitere ohne Namen |
| Freizeituhren | 219 | – | Bargain World, Brechó Aline's, Brechó Hamlet, MID - Areias Poentes, MID - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, 1 weitere ohne Namen |
| Geflochtene Armbänder | 25 | – | Brechó Hamlet |
| Halsketten | 136 | – | Alpha Sports - Ocean Beach, De'Luge Swimwear, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Harrington-Jacken | 14 | – | Bargain World, MID - Areias Poentes, MID - Ocean Beach (2), 1 weitere ohne Namen |
| Hemdjacken | 10 | – | Alpha Sports - Ocean Beach, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Henley-Shirts | 29 | – | Alpha Sports - Ocean Beach, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Holzfällerstiefel | 61 | – | Alpha Sports - Ocean Beach, Dr Froogal, Stock 305, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), WHS - Centro (2), WHS - Little Cuba, WHS - Ocean Beach, WHS - Port Gellhorn |
| Jeans | 497 | – | Alpha Sports - Ocean Beach, Armas de Fogo Prestige, Bargain World, Brechó Aline's, Brechó Hamlet, Dr Froogal, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Peacock Bay, Podium Sports - Lado Sul, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Stock 305, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), 1 weitere ohne Namen |
| Jeansjacken | 67 | – | Armas de Fogo Prestige, Bargain World, Brechó Aline's, Brechó Hamlet, Dr Froogal, Nola - Peacock Bay, Podium Sports - Lado Sul, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Stock 305, 1 weitere ohne Namen |
| Jeansshorts | 100 | – | Armas de Fogo Prestige, Brechó Hamlet, Dr Froogal, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Peacock Bay, Podium Sports - Lado Sul, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta |
| Jogginghosen | 293 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Brechó Aline's, Drip Drops, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, Podium Sports - Ocean Beach, Suburban, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), Urban Legendz |
| Kapuzenjacken | 112 | Kostüme (Tier, Dämon, Held) und ihre Teile | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Brechó Aline's, This / That - Ocean Beach |
| Kapuzenpullis | 141 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Brechó Aline's, Drip Drops, MID - Areias Poentes, MID - Ocean Beach (2), Stock 305, Suburban, The Wonder Whale, This / That - Ocean Beach, Urban Legendz |
| Kettenarmbänder | 75 | Fußkettchen | Alpha Sports - Ocean Beach, Dr Froogal, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Kubahemden | 290 | – | Bargain World, Brechó Aline's, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, 1 weitere ohne Namen |
| Leder-Racerjacken | 20 | – | Dr Froogal |
| Leggings (Unterschicht) | 6 | – | Eris |
| Loafer | 183 | – | Alpha Sports - Ocean Beach, Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Mokassins | 19 | – | Casa do Chinelo, WHS - Centro (2), WHS - Little Cuba, WHS - Ocean Beach, WHS - Port Gellhorn |
| Mützen | 219 | Kopfhörer | Bargain World, Dr Froogal, Loja de Conveniência Alpha - Gellhorn, MID - Areias Poentes, MID - Ocean Beach (2), Suburban, 1 weitere ohne Namen |
| Perlenarmbänder | 178 | Handschuhe | Brechó Aline's, Coquina Box, Dollar Domain, Estilo Vice, Lembrancinhas do Olho do Cais, Lembrancinhas Starboard, Lembranças da Ilha, Lembranças Sea Swell, Loja de lembrancinhas, Quiosque de Pranchas Knick Knack, Sunshine Sally's, The Wonder Whale |
| Pilotenbrillen | 195 | – | Bargain World, De'Luge Swimwear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, Suburban, The Wonder Whale, 1 weitere ohne Namen |
| Poloshirts | 307 | – | Alpha Sports - Ocean Beach, Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, Suburban, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Rechteckige Brillen | 241 | – | Stock 305 |
| Rechteckige Sonnenbrillen | 57 | – | Armas de Fogo Prestige, Bargain World, Brechó Hamlet, Callus - Capri, Dr Froogal, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Slinger - Ocean Beach, 1 weitere ohne Namen |
| Runde Sonnenbrillen | 99 | Schutz-, Sport- und Taucherbrillen | Armas de Fogo Vice City, Bargain World, Brechó de garagem em Key Lento, Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), MID - Areias Poentes, MID - Ocean Beach (2), The Wonder Whale, 1 weitere ohne Namen |
| Sandalen | 92 | – | Alpha Sports - Ocean Beach, De'Luge Swimwear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Schlauchschals | 46 | – | Iscas e Armas Chuck's |
| Schutz-Sonnenbrillen | 18 | – | Stock 305 |
| Schutzbrillen | 36 | – | Quiosque de merchandise do Clube de Lama Caipiração |
| Siegelringe | 158 | – | Bargain World, 1 weitere ohne Namen |
| Sneaker | 573 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Armas de Fogo Prestige, Bargain World, Brechó Aline's, Brechó de garagem em Key Lento, Brechó de garagem em Port Gellhorn, Brechó Hamlet, Callus - Areias Poentes, Callus - Capri, Callus - Distrito Decor, Callus - Ocean Beach (2), Casa do Chinelo, Dr Froogal, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, Ferruccio Tucci - Capri, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Podium Sports - Areias Poentes, Podium Sports - Centro, Podium Sports - Lado Sul, Podium Sports - Ocean Beach (2), Podium Sports - Tequesta, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Stock 305, Suburban, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), WHS - Centro (2), WHS - Little Cuba, WHS - Ocean Beach, WHS - Port Gellhorn, 1 weitere ohne Namen |
| Spaßbrillen | 19 | – | Loja de Presentes Billie's Key Lento |
| Sport- und taktische Masken | 160 | – | Bargain World, Suburban, 1 weitere ohne Namen |
| Sport-Basisoberteile | 39 | – | Eris, Nifty Threads Island Wear |
| Sport-Sonnenbrillen | 669 | – | Aluguel de Barcos Island Dreams, Bargain World, Brechó Hamlet, Casa do Chinelo, Gellhorn Outfitters, Iron & Oak, Iscas e Armas Chuck's, Stock 305, Suburban, 1 weitere ohne Namen |
| Sportshorts | 237 | Socken | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Brechó Aline's, Brechó Hamlet, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, MID - Areias Poentes, MID - Ocean Beach (2), Podium Sports - Ocean Beach, Stock 305, Suburban, This / That - Ocean Beach |
| Sportshorts (wenige) | 4 | – | Suburban |
| Sporttrikots | 70 | – | Brechó Aline's, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, MID - Areias Poentes, MID - Ocean Beach (2), Podium Sports - Ocean Beach |
| Stirnbänder | 152 | – | Eris |
| Stoffschuhe | 107 | – | Bargain World, Brechó Aline's, Casa do Chinelo, Dr Froogal, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, 1 weitere ohne Namen |
| Sturmhauben | 80 | – | Brechó Aline's, Quickscope, Stock 305, Suburban |
| Sweatshirts | 55 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Armas de Fogo Prestige, Bargain World, Brechó Aline's, Drip Drops, Eris, Kahuna Key Lento, Larry's Lagoon, Lembrancinhas Lost Mines, Loja de Presentes Billie's Key Lento, Nifty Threads Island Wear, Nola - Peacock Bay, Podium Sports - Lado Sul, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Stock 305, The Wonder Whale, This / That - Ocean Beach, Urban Legendz, Vice Vinil, Waves, 1 weitere ohne Namen |
| Sweatshirts mit Reißverschluss | 3 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Suburban, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Sweatshirts mit V-Ausschnitt | 21 | – | Alpha Sports - Ocean Beach, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| T-Shirts | 1224 | – | 247 - Bayside, 247 - Centro, 247 - Millport, 247 - Washington Beach, Academia Ajax/Teatro Lawton, Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Aluguel de Barcos Island Dreams, Ammu-Nation Phil's, Armas de Fogo Prestige, Armas de Fogo Vice City, Bargain World, Barraca Terra Oca, Beach Please, Brechó Aline's, Brechó de garagem em Key Lento, Brechó Hamlet, Callus - Capri, Coquina Box, Cuidados Automotivos Coastal, De'Luge Swimwear, Delgado & Sons, Descontos Sarena's, Dirt Merchants, Dollar Domain, Dr Froogal, Drip Drops, Dynamix Fitness, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, Estilo Vice, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Gellhorn Outfitters, Gifts A GoGo, Iron & Oak, Iscas e Armas Chuck's, Kahuna Key Lento, Larry's Lagoon, Lembrancinhas Coastal, Lembrancinhas do Olho do Cais, Lembrancinhas Lost Mines, Lembrancinhas Starboard, Lembrancinhas Washed Ashore, Lembranças da Ilha, Lembranças Sea Swell, Leroy's, Loja de Conveniência Alpha - Gellhorn, Loja de Conveniência Poppers, Loja de lembrancinhas, Loja de Lembrancinhas Little Cuba, Loja de Presentes Billie's Key Lento, Mercado Xero - Ambrosia, Mercado Xero - Belville, Mercado XYZ, MID - Areias Poentes, MID - Ocean Beach (2), Minigolfe Frontier, Nifty Threads Island Wear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Podium Sports - Lado Sul, Podium Sports - Ocean Beach, Quickscope, Quiosque de merchandise do Clube de Lama Caipiração, Quiosque de Pranchas Knick Knack, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Stock 305, Suburban, Sunshine Sally's, Supermercado Trotman's, Telegraphe, The Rusty Anchor, The Wonder Whale, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), Urban Legendz, Venus Fitness, Vice Vinil, Waves, Zenith, 1 weitere ohne Namen |
| Taktische Hemden | 22 | – | Brechó Hamlet, Iron & Oak |
| Taktische Shorts | 7 | – | Nifty Threads Island Wear |
| Taktische Stiefel | 140 | – | Iron & Oak |
| Tanktops | 286 | – | 247 - Distrito Vice-Dale (oeste), 247 - Emerald Springs, 247 - Hamlet, 247 - Key Lento, 247 - Ocean Beach, 247 - Port Gellhorn, Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Aluguel de Barcos Island Dreams, Ammu-Nation Phil's, Armas de Fogo Prestige, Armas de Fogo Vice City, Beach Please, Brechó Hamlet, Callus - Capri, Cuidados Automotivos Coastal, De'Luge Swimwear, Descontos Sarena's, Dirt Merchants, Dr Froogal, Eris, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Gellhorn Outfitters, Gifts A GoGo, Iscas e Armas Chuck's, Kahuna Key Lento, Larry's Lagoon, Lembrancinhas Coastal, Lembrancinhas Lost Mines, Lembrancinhas Washed Ashore, Leroy's, Loja de Conveniência Rico's, Loja de Lembrancinhas Little Cuba, Loja de Presentes Billie's Key Lento, Loja de Surfe A&L, Mercado Xero - Belville, Nifty Threads Island Wear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Podium Sports - Lado Sul, Posto de Gasolina 247 - West Kalaga, Quickscope, Quiosque de merchandise do Clube de Lama Caipiração, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Suburban, Telegraphe, The Wonder Whale, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), Waves |
| Trainingsjacken | 39 | – | Brechó Aline's, Eris |
| Trainingsjacken (Sportläden) | 123 | Taschen, Rucksäcke, Bauchtaschen, Gürtelschnallen, Hosenträger | Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Podium Sports - Ocean Beach |
| Trainingsshorts | 55 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Eris, This / That - Ocean Beach |
| Westen | 90 | – | Suburban |

#### Ständer für Lucia

| Ständer | NPC-Teile | Außerdem dort | Läden mit diesem Ständer |
|---|---:|---|---|
| Anhänger | 223 | – | Bargain World, 1 weitere ohne Namen |
| Anzughosen | 151 | – | Alpha Sports - Ocean Beach, Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Arbeitsstiefel | 52 | – | Brechó Hamlet, Dr Froogal |
| Armreifen | 150 | – | Bargain World, Brechó Hamlet, Callus - Capri, Coquina Box, Dollar Domain, Estilo Vice, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Lembrancinhas do Olho do Cais, Lembrancinhas Starboard, Lembranças da Ilha, Lembranças Sea Swell, Loja de lembrancinhas, Quiosque de Pranchas Knick Knack, Stock 305, Sunshine Sally's, The Wonder Whale, 1 weitere ohne Namen |
| Army-Caps | 140 | Helme, Stirnlampen, Helmkameras, Sportlichter | Ammu-Nation Phil's, Armas de Fogo Vice City, Bargain World, Gellhorn Outfitters, Iron & Oak, Iscas e Armas Chuck's, Quickscope, 1 weitere ohne Namen |
| Badeanzüge mit tiefem Ausschnitt | 71 | – | Callus - Capri, De'Luge Swimwear, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay |
| Badehosen und Bikinihosen | 367 | – | Alpha Sports - Ocean Beach, De'Luge Swimwear, MID - Areias Poentes, MID - Ocean Beach (2), Quiosque de merchandise do Clube de Lama Caipiração, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Balconette-BHs | 105 | Nippel-Tape | Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), MID - Areias Poentes, MID - Ocean Beach (2) |
| Ballerinas | 46 | – | Casa do Chinelo |
| Bandanas | 47 | – | Stock 305, Suburban |
| Baseballcaps | 710 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Aluguel de Barcos Island Dreams, Ammu-Nation Phil's, Armas de Fogo Prestige, Armas de Fogo Vice City, Bargain World, Beach Please, Brechó Aline's, Brechó de garagem em Port Gellhorn, Brechó Hamlet, Callus - Ocean Beach, Casa do Chinelo, Descontos Sarena's, Dirt Merchants, Dr Froogal, Drip Drops, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, Gellhorn Outfitters, Gifts A GoGo, Iron & Oak, Iscas e Armas Chuck's, Kahuna Key Lento, Lanchonete do minigolfe, Larry's Lagoon, Lembrancinhas Coastal, Lembrancinhas Lost Mines, Lembrancinhas Washed Ashore, Leroy's, Loja de Conveniência Poppers, Loja de Lembrancinhas Little Cuba, Loja de Presentes Billie's Key Lento, Mercado Xero - Ambrosia, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Peacock Bay, Podium Sports - Areias Poentes, Podium Sports - Centro, Podium Sports - Lado Sul, Podium Sports - Ocean Beach (2), Podium Sports - Tequesta, Quickscope, Quiosque de merchandise do Clube de Lama Caipiração, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Supermercado Trotman's, Telegraphe, The Wonder Whale, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), Urban Legendz, Vice Vinil, Waves, 1 weitere ohne Namen |
| Baseballjacken | 2 | – | Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Podium Sports - Ocean Beach |
| Basketballtrikots | 55 | – | Brechó Aline's, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, Podium Sports - Ocean Beach |
| Bauchfreie T-Shirts | 209 | – | Academia Ajax/Teatro Lawton, Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Aluguel de Barcos Island Dreams, Armas de Fogo Prestige, Bargain World, Brechó Aline's, Brechó Hamlet, Dr Froogal, Drip Drops, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Iscas e Armas Chuck's, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Peacock Bay, Podium Sports - Lado Sul, Podium Sports - Ocean Beach, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Stock 305, The Rusty Anchor, The Wonder Whale, This / That - Ocean Beach, Urban Legendz, 1 weitere ohne Namen |
| Bikerjacken | 23 | – | Dr Froogal, Nifty Threads Island Wear |
| Bikini-Oberteile | 564 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), De'Luge Swimwear, MID - Areias Poentes, MID - Ocean Beach (2), Quiosque de merchandise do Clube de Lama Caipiração, Stock 305, Suburban, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Blazer | 126 | Anzugjacken, Krawatten, Fliegen, Halstücher | Alpha Sports - Ocean Beach, Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Bleistiftröcke | 287 | – | Alpha Sports - Ocean Beach, Callus - Capri, De'Luge Swimwear, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), MID - Areias Poentes, MID - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, Stock 305, Suburban, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Bodys und Ganzkörperanzüge | 83 | Kostüme (Tier, Dämon, Held) und ihre Teile | Callus - Capri, Eris, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2) |
| Bomberjacken | 240 | Holster, Abzeichen, Namensschilder, Aufnäher, Werkzeuggürtel, SWAT- und Schutzausrüstung, Verbände | Brechó Aline's, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, Podium Sports - Ocean Beach, Stock 305 |
| Businesshemden | 172 | – | Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2) |
| Bustier-BHs | 8 | – | Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay |
| Bustiers | 39 | – | Alpha Sports - Ocean Beach, Stock 305, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Cargohosen | 374 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Ammu-Nation Phil's, De'Luge Swimwear, Dr Froogal, Iron & Oak, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, Stock 305, Suburban, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Cargoshorts | 64 | – | Ammu-Nation Phil's, Armas de Fogo Vice City, Gellhorn Outfitters, Iscas e Armas Chuck's, Quickscope, Quiosque de merchandise do Clube de Lama Caipiração |
| Cat-Eye-Sonnenbrillen | 271 | – | Callus - Capri, Casa do Chinelo, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), MID - Areias Poentes, MID - Ocean Beach (2) |
| Chinoshorts | 52 | – | Alpha Sports - Ocean Beach, Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Clogs und Espadrilles | 76 | – | Casa do Chinelo, WHS - Centro (2), WHS - Little Cuba, WHS - Ocean Beach, WHS - Port Gellhorn |
| Cocktail- und Maxikleider | 198 | – | Alpha Sports - Ocean Beach, De'Luge Swimwear, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Cowboyhüte | 13 | – | Brechó de garagem em Port Gellhorn |
| Cowboystiefel | 46 | – | Brechó Hamlet |
| Creolen | 4 | – | Alpha Sports - Ocean Beach, MID - Areias Poentes, MID - Ocean Beach (2), Stock 305, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Dessous-Bodys | 14 | – | Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2) |
| Eckige Sonnenbrillen | 251 | – | 247 - Bayside, 247 - Centro, 247 - Distrito Vice-Dale (oeste), 247 - Emerald Springs, 247 - Hamlet, 247 - Key Lento, 247 - Millport, 247 - Ocean Beach, 247 - Port Gellhorn, 247 - Washington Beach, Bargain World, Callus - Capri, Casa do Chinelo, Descontos Sarena's, Dr Froogal, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Loja de Surfe A&L, Mercado Xero - Belville, Posto de Gasolina 247 - West Kalaga, Stock 305, 1 weitere ohne Namen |
| Einweg-Armbänder | 53 | – | Brechó Aline's |
| Elegante Uhren | 6 | – | Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2) |
| Fedoras | 23 | – | Loja de Lembrancinhas Little Cuba, Loja de Presentes Billie's Key Lento |
| Fischerhüte | 155 | Haarbänder und Perücken, Kopfhörer | Bargain World, De'Luge Swimwear, Dr Froogal, Loja de Surfe A&L, Stock 305, Suburban, The Wonder Whale, Urban Legendz, 1 weitere ohne Namen |
| Flip-Flops | 204 | – | Alpha Sports - Ocean Beach, Brechó Aline's, Callus - Ocean Beach, Casa do Chinelo, Coquina Box, De'Luge Swimwear, Delgado & Sons, Descontos Sarena's, Dollar Domain, Endzone - Ocean Beach, Eris, Estilo Vice, Kahuna Key Lento, Larry's Lagoon, Lembrancinhas do Olho do Cais, Lembrancinhas Lost Mines, Lembrancinhas Starboard, Lembranças da Ilha, Lembranças Sea Swell, Loja de Conveniência Rico's, Loja de lembrancinhas, Loja de Presentes Billie's Key Lento, Loja de Surfe A&L, Mercado XYZ, Nifty Threads Island Wear, Podium Sports - Areias Poentes, Podium Sports - Centro, Podium Sports - Lado Sul, Podium Sports - Ocean Beach (2), Podium Sports - Tequesta, Quiosque de Pranchas Knick Knack, Slinger - Lado Sul, Stock 305, Sunshine Sally's, The Wonder Whale, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), Waves |
| Freizeithemden | 350 | – | Alpha Sports - Ocean Beach, Ammu-Nation Phil's, Armas de Fogo Prestige, Bargain World, Brechó de garagem em Port Gellhorn, Brechó Hamlet, De'Luge Swimwear, Dr Froogal, Loja de Lembrancinhas Little Cuba, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Peacock Bay, Podium Sports - Lado Sul, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), 1 weitere ohne Namen |
| Freizeitshorts | 16 | – | Alpha Sports - Ocean Beach, MID - Areias Poentes, MID - Ocean Beach (2), The Wonder Whale, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Freizeitstiefel | 21 | – | Nifty Threads Island Wear, Stock 305 |
| Freizeituhren | 147 | – | Brechó Aline's, Brechó Hamlet, MID - Areias Poentes, MID - Ocean Beach (2) |
| Geflochtene Armbänder | 29 | – | Brechó Hamlet |
| Halsketten | 70 | – | De'Luge Swimwear, Stock 305 |
| Holzfällerstiefel | 73 | – | WHS - Centro (2), WHS - Little Cuba, WHS - Ocean Beach, WHS - Port Gellhorn |
| Hotpants | 49 | – | Bargain World, 1 weitere ohne Namen |
| Jeans | 392 | – | Alpha Sports - Ocean Beach, Armas de Fogo Prestige, Bargain World, Brechó Aline's, Brechó Hamlet, Dr Froogal, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Peacock Bay, Podium Sports - Lado Sul, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Stock 305, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), 1 weitere ohne Namen |
| Jeansjacken | 49 | – | Alpha Sports - Ocean Beach, Armas de Fogo Prestige, Bargain World, Brechó Aline's, Brechó Hamlet, Dr Froogal, MID - Areias Poentes, MID - Ocean Beach (2), Nola - Peacock Bay, Podium Sports - Lado Sul, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Stock 305, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), 1 weitere ohne Namen |
| Jeansshorts | 202 | – | Alpha Sports - Ocean Beach, Armas de Fogo Prestige, Bargain World, Brechó Hamlet, De'Luge Swimwear, Dr Froogal, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Peacock Bay, Podium Sports - Lado Sul, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Suburban, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), 1 weitere ohne Namen |
| Jogginghosen | 126 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Brechó Aline's, Brechó Hamlet, Drip Drops, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, Podium Sports - Ocean Beach, Suburban, This / That - Ocean Beach, Urban Legendz |
| Jumpsuits | 46 | – | Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2) |
| Kapuzenjacken | 106 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Suburban, This / That - Ocean Beach, Vice Vinil |
| Kapuzenpullis | 70 | – | Brechó Aline's, Drip Drops, Eris, The Wonder Whale, Urban Legendz |
| Kettenarmbänder | 112 | Fußkettchen | Dr Froogal, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, Stock 305 |
| Kniehohe Stiefel | 47 | – | Callus - Areias Poentes, Callus - Capri, Callus - Distrito Decor, Callus - Ocean Beach (2), Ferruccio Tucci - Capri, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Podium Sports - Ocean Beach, Slinger - Peacock Bay |
| Kopftücher | 56 | – | Brechó Aline's, De'Luge Swimwear |
| Korsetts | 21 | – | Alpha Sports - Ocean Beach, Armas de Fogo Prestige, MID - Areias Poentes, MID - Ocean Beach (2), Nola - Peacock Bay, Podium Sports - Lado Sul, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Kurze Hemden | 103 | – | Alpha Sports - Ocean Beach, Bargain World, Brechó Hamlet, Loja de Conveniência Alpha - Gellhorn, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), 1 weitere ohne Namen |
| Kurze Tanktops | 395 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Bargain World, Brechó Aline's, Dr Froogal, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Quiosque de merchandise do Clube de Lama Caipiração, Slinger - Peacock Bay, Suburban, The Wonder Whale, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), 1 weitere ohne Namen |
| Leder-Racerjacken | 34 | – | Dr Froogal |
| Leggings | 222 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Callus - Capri, Dr Froogal, Eris, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), MID - Areias Poentes, MID - Ocean Beach (2), This / That - Ocean Beach |
| Minikleider | 166 | – | Alpha Sports - Ocean Beach, Bargain World, Brechó Aline's, Callus - Capri, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), MID - Areias Poentes, MID - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, Stock 305, Suburban, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), 1 weitere ohne Namen |
| Mützen | 46 | – | Suburban |
| Neckholder-Badeanzüge | 100 | – | De'Luge Swimwear |
| Overalls (kurz) | 43 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Suburban, This / That - Ocean Beach |
| Pelzjacken | 8 | – | Stock 305 |
| Perlen-Halsketten | 4 | Körperketten | MID - Areias Poentes, MID - Ocean Beach (2) |
| Perlenarmbänder | 176 | Handschuhe | Brechó Aline's, Coquina Box, Dollar Domain, Estilo Vice, Lembrancinhas do Olho do Cais, Lembrancinhas Starboard, Lembranças da Ilha, Lembranças Sea Swell, Loja de lembrancinhas, Quiosque de Pranchas Knick Knack, Sunshine Sally's, The Wonder Whale |
| Perlenketten | 116 | – | De'Luge Swimwear, The Wonder Whale |
| Pilotenbrillen | 148 | – | Bargain World, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, The Wonder Whale, 1 weitere ohne Namen |
| Pumps | 355 | – | Callus - Areias Poentes, Callus - Capri, Callus - Distrito Decor, Callus - Ocean Beach (2), Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Podium Sports - Ocean Beach, Slinger - Peacock Bay, Stock 305 |
| Raglan-Shirts | 5 | – | MID - Areias Poentes, MID - Ocean Beach (2) |
| Rechteckige Brillen | 274 | Eckige Brillen | Alpha Sports - Ocean Beach, Stock 305, Suburban, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Rechteckige Sonnenbrillen | 89 | – | Armas de Fogo Prestige, Bargain World, Brechó Hamlet, Dr Froogal, MID - Areias Poentes, MID - Ocean Beach (2), Slinger - Ocean Beach, 1 weitere ohne Namen |
| Ringe | 168 | – | Bargain World, 1 weitere ohne Namen |
| Runde Sonnenbrillen | 91 | Schutz-, Sport- und Taucherbrillen | Armas de Fogo Vice City, Bargain World, Brechó de garagem em Key Lento, De'Luge Swimwear, Nifty Threads Island Wear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, The Wonder Whale, 1 weitere ohne Namen |
| Sandalen | 229 | – | Callus - Areias Poentes, Callus - Capri, Callus - Distrito Decor, Callus - Ocean Beach (2), Casa do Chinelo, Ferruccio Tucci - Capri, MID - Areias Poentes, MID - Ocean Beach (2), Podium Sports - Ocean Beach, WHS - Centro (2), WHS - Little Cuba, WHS - Ocean Beach, WHS - Port Gellhorn |
| Schlauchröcke | 129 | – | Alpha Sports - Ocean Beach, De'Luge Swimwear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, Stock 305, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Schlauchschals | 35 | – | Iscas e Armas Chuck's |
| Schutzbrillen | 17 | – | Quiosque de merchandise do Clube de Lama Caipiração |
| Sneaker | 562 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Armas de Fogo Prestige, Bargain World, Brechó Aline's, Brechó de garagem em Key Lento, Brechó de garagem em Port Gellhorn, Brechó Hamlet, Callus - Areias Poentes, Callus - Capri, Callus - Distrito Decor, Callus - Ocean Beach (2), Casa do Chinelo, Dr Froogal, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, Ferruccio Tucci - Capri, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear, Nola - Peacock Bay, Podium Sports - Areias Poentes, Podium Sports - Centro, Podium Sports - Lado Sul, Podium Sports - Ocean Beach (2), Podium Sports - Tequesta, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Stock 305, Suburban, This / That - Ocean Beach, WHS - Centro (2), WHS - Little Cuba, WHS - Ocean Beach, WHS - Port Gellhorn, 1 weitere ohne Namen |
| Sommerkleider | 123 | – | Alpha Sports - Ocean Beach, De'Luge Swimwear, MID - Areias Poentes, MID - Ocean Beach (2), This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Sonnenhüte | 17 | – | De'Luge Swimwear |
| Spaßbrillen | 6 | – | Loja de Presentes Billie's Key Lento |
| Sport- und taktische Masken | 84 | – | Bargain World, Suburban, 1 weitere ohne Namen |
| Sport-Badeanzüge | 139 | Badeanzüge, Handtücher und Duschhauben | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Aluguel de Barcos Island Dreams, Eris, Kahuna Key Lento, Larry's Lagoon, Lembrancinhas Lost Mines, Loja de Presentes Billie's Key Lento, Suburban, The Wonder Whale, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), Waves |
| Sport-Basisoberteile | 75 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Eris, This / That - Ocean Beach |
| Sport-BHs | 132 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Eris, This / That - Ocean Beach |
| Sport-Leggings und Basis-Shorts | 143 | Socken | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Brechó Aline's, Eris, This / That - Ocean Beach |
| Sport-Sonnenbrillen | 241 | – | Alpha Sports - Ocean Beach, Aluguel de Barcos Island Dreams, Bargain World, Brechó Aline's, Brechó Hamlet, Casa do Chinelo, De'Luge Swimwear, Gellhorn Outfitters, Iron & Oak, Iscas e Armas Chuck's, MID - Areias Poentes, MID - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Slinger - Peacock Bay, Stock 305, Suburban, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), 1 weitere ohne Namen |
| Sportshorts | 37 | – | Bargain World, Brechó Aline's, Eris, Suburban, 1 weitere ohne Namen |
| Sporttrikots | 93 | – | Brechó Aline's, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, Podium Sports - Ocean Beach |
| Stiefeletten | 118 | – | Alpha Sports - Ocean Beach, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), WHS - Centro (2), WHS - Little Cuba, WHS - Ocean Beach, WHS - Port Gellhorn |
| Stirnbänder | 87 | – | Eris |
| Stoffschuhe | 126 | – | Brechó Hamlet, Casa do Chinelo, MID - Areias Poentes, MID - Ocean Beach (2), Nifty Threads Island Wear |
| Strickjacken | 35 | – | Alpha Sports - Ocean Beach, MID - Areias Poentes, MID - Ocean Beach (2), This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Strings | 199 | – | De'Luge Swimwear |
| Sturmhauben | 17 | – | Brechó Aline's, Quickscope, Stock 305, Suburban |
| Sweatshirts | 39 | – | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Bargain World, Brechó Aline's, Eris, Kahuna Key Lento, Larry's Lagoon, Lembrancinhas Lost Mines, Loja de Presentes Billie's Key Lento, Nifty Threads Island Wear, The Wonder Whale, This / That - Ocean Beach, Waves, 1 weitere ohne Namen |
| T-Shirt-Kleider | 26 | – | The Wonder Whale |
| T-Shirts | 756 | – | 247 - Bayside, 247 - Centro, 247 - Millport, 247 - Washington Beach, Academia Ajax/Teatro Lawton, Alpha Sports - Ocean Beach, Ammu-Nation Phil's, Armas de Fogo Prestige, Armas de Fogo Vice City, Bargain World, Barraca Terra Oca, Beach Please, Brechó Aline's, Brechó de garagem em Key Lento, Brechó Hamlet, Callus - Capri, Coquina Box, Cuidados Automotivos Coastal, De'Luge Swimwear, Delgado & Sons, Descontos Sarena's, Dirt Merchants, Dollar Domain, Dr Froogal, Estilo Vice, Ferruccio Tucci - Areias Poentes, Ferruccio Tucci - Capri, Ferruccio Tucci - Distrito Decor, Ferruccio Tucci - Ocean Beach (2), Gellhorn Outfitters, Gifts A GoGo, Iron & Oak, Kahuna Key Lento, Larry's Lagoon, Lembrancinhas Coastal, Lembrancinhas do Olho do Cais, Lembrancinhas Lost Mines, Lembrancinhas Starboard, Lembrancinhas Washed Ashore, Lembranças da Ilha, Lembranças Sea Swell, Leroy's, Loja de Conveniência Alpha - Gellhorn, Loja de Conveniência Poppers, Loja de lembrancinhas, Loja de Lembrancinhas Little Cuba, Loja de Presentes Billie's Key Lento, Mercado Xero - Ambrosia, Mercado Xero - Belville, Mercado XYZ, MID - Areias Poentes, MID - Ocean Beach (2), Minigolfe Frontier, Nifty Threads Island Wear, Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Quickscope, Quiosque de Pranchas Knick Knack, Slinger - Ocean Beach, Slinger - Peacock Bay, Suburban, Sunshine Sally's, Supermercado Trotman's, Telegraphe, The Wonder Whale, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), Urban Legendz, Venus Fitness, Vice Vinil, Waves, Zenith, 1 weitere ohne Namen |
| Taktische Hemden | 4 | – | Iron & Oak |
| Tangas | 77 | – | Alpha Sports - Ocean Beach, De'Luge Swimwear, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Tanktops | 468 | – | 247 - Distrito Vice-Dale (oeste), 247 - Emerald Springs, 247 - Hamlet, 247 - Key Lento, 247 - Ocean Beach, 247 - Port Gellhorn, Alpha Sports - Ocean Beach, Aluguel de Barcos Island Dreams, Ammu-Nation Phil's, Armas de Fogo Prestige, Armas de Fogo Vice City, Beach Please, Brechó Hamlet, Cuidados Automotivos Coastal, Descontos Sarena's, Dirt Merchants, Dr Froogal, Dynamix Fitness, Gellhorn Outfitters, Gifts A GoGo, Iscas e Armas Chuck's, Kahuna Key Lento, Larry's Lagoon, Lembrancinhas Coastal, Lembrancinhas Lost Mines, Lembrancinhas Washed Ashore, Leroy's, Loja de Conveniência Rico's, Loja de Lembrancinhas Little Cuba, Loja de Presentes Billie's Key Lento, Loja de Surfe A&L, Mercado Xero - Belville, MID - Areias Poentes, MID - Ocean Beach (2), Nola - Capri, Nola - Distrito Decor, Nola - Ocean Beach (2), Nola - Peacock Bay, Podium Sports - Lado Sul, Posto de Gasolina 247 - West Kalaga, Quickscope, Slinger - Centro, Slinger - Distrito Decor, Slinger - Lado Sul, Slinger - Ocean Beach, Slinger - Peacock Bay, Slinger - Tequesta, Stock 305, Telegraphe, The Wonder Whale, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2), Venus Fitness, Waves, Zenith |
| Trainingsjacken | 185 | Taschen, Rucksäcke, Bauchtaschen, Gürtelschnallen, Hosenträger | Alpha Sports - Areias Poentes, Alpha Sports - Centro, Alpha Sports - Ocean Beach (4), Brechó Aline's, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Eris, MID - Areias Poentes, MID - Ocean Beach (2), Podium Sports - Ocean Beach, Suburban, This / That - Ocean Beach |
| Trainingsshorts | 57 | – | Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Podium Sports - Ocean Beach |
| Trägerlose Tops | 104 | – | Alpha Sports - Ocean Beach, Brechó Aline's, De'Luge Swimwear, Stock 305, This / That - Areias Poentes, This / That - Distrito Decor, This / That - Ocean Beach (2) |
| Visoren | 189 | – | Bargain World, Casa do Chinelo, Dr Froogal, Endzone - Centro, Endzone - Ocean Beach (2), Endzone - Washington Beach, Podium Sports - Ocean Beach, 1 weitere ohne Namen |
<!-- npc-racks:end -->

<a name="einstellungen"></a>

<img src="images/readme/section-settings.de.jpg" alt="Einstellungen" width="100%">

### Das Menü des Mods

Pause-Menü öffnen und **ExtendedShops** wählen (braucht VISE 0.7.1 oder neuer; das Pause-Menü schließt sich und
das Spiel ist in der Mitte des Menüs zu sehen), irgendwo im Spiel <kbd>Strg</kbd> + <kbd>M</kbd> drücken oder
<kbd>R3</kbd> halten und Steuerkreuz rechts drücken, oder <kbd>F4</kbd> (vise-menu) drücken und dort
**ExtendedShops** wählen. Die Seiten stehen in der Leiste links, die Zeilen links und rechts von deiner Figur, und
das Feld unten rechts erklärt die Zeile unter dem Cursor mit ihrem empfohlenen Wert. Der rechte Stick (<kbd>Z</kbd> /
<kbd>C</kbd>, <kbd>Q</kbd> / <kbd>E</kbd>) dreht die Ansicht und zoomt, <kbd>Y</kbd> / <kbd>△</kbd> (<kbd>H</kbd>) blendet
das Menü für einen Screenshot aus.

<table>
  <tr>
    <td width="50%"><img src="screenshots/pause-menu.jpg" alt="Die ExtendedShops-Zeile im Pause-Menü des Spiels"><br><sub>Die ExtendedShops-Zeile im Pause-Menü des Spiels</sub></td>
    <td width="50%"><img src="screenshots/menu-conversion.jpg?v=4" alt="Die Seite Fit NPC styles"><br><sub>Die Seite Fit NPC styles</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/menu-shops.jpg" alt="Die Seite Shops: alle Shops, darunter ein Schalter für jede Art"><br><sub>Die Seite Shops: alle Shops, darunter ein Schalter für jede Art</sub></td>
    <td width="50%"><img src="screenshots/menu-shops-clothing.jpg" alt="Eine einzelne Art Shop, hier Kleidung: Rosa gibt es in jedem Laden"><br><sub>Eine einzelne Art Shop, hier Kleidung: Rosa gibt es in jedem Laden</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/menu-controls.jpg" alt="Die Seite Controls: Zeile auswählen und die neuen Tasten drücken"><br><sub>Die Seite Controls: Zeile auswählen und die neuen Tasten drücken</sub></td>
    <td width="50%"><img src="screenshots/menu-help.jpg" alt="Die Seite Help: Problem melden, Status und Logs"><br><sub>Die Seite Help: Problem melden, Status und Logs</sub></td>
  </tr>
</table>

| Seite | Was dort steht |
|---|---|
| **Start** | Die vier Voreinstellungen: Immersive, Complete, Lite, Custom. Rechts: der Zufalls-Look und seine Kombinationen, deine Spielstatistik (Spielzeit gesamt und als Jason und als Lucia, gekaufte Styles, Zufalls-Looks, die Art Shop, in der du am meisten kaufst) |
| **Play as** | Als andere Figur der Story spielen: links die Liste mit Suche, rechts was sich ändert und was bleibt (siehe [Play as](#play-as)) |
| **Shops** | Was die Shops verkaufen. **Everything in every shop** ist ein Schalter für alles, darunter einer für jede Art Shop. LB / RB (oder Tab) öffnet eine einzelne Art (Friseur, Tattoostudio, Nagelstudio, Kleidung): links ihre Kategorien, rechts die Tabs der Kategorie als Kacheln, rosa = jeder Shop verkauft alles davon, grau = jeder Shop hat sein eigenes Sortiment. Auch hier: gesperrte Styles, NPC-Styles, Styles der anderen Figur, Preise, Raster und Nummern der Kacheln, NPC-Kleidung und das Aussehen der Ständer |
| **Settings** | Der Hauptschalter des Mods, wie viele Meldungen er zeigt und wo, Updates (melden, laden, aus), Tastensymbole, Töne und Dunkelheit dieses Menüs, **Reset everything on every page** |
| **Controls** | Die Kombinationen, die dieses Menü und den Zufalls-Look öffnen oder einen falschen Style im Shop melden: Zeile auswählen und die neuen Tasten drücken. Schalter für die Tasten in den Shops und, hinter einer Zeile, für die im Panel des Zufalls-Looks |
| **Fit NPC styles** | Links: der Schalter Fit NPC styles und "When to fit" (On demand oder All in advance). Rechts: der Fortschritt, alle neu anpassen (bei All in advance) und die angepassten Dateien löschen |
| **Styles** | Links: alle Styles des Mods oder eine Art abnehmen, ohne Shop. Rechts: NPC-Styles in die richtigen Tabs sortieren, gleich aussehende Styles finden, die Sortierung exportieren (siehe [Styles sortieren helfen](#sortieren-helfen)), den Zufalls-Look starten |
| **Help** | **Report a problem on GitHub** (Logs als Zip, öffnet das Fehlerformular), die Anleitung, die Website; Version, Probleme dieser Sitzung, die Installationsprüfung, was gerade läuft; die neuesten Log-Zeilen, die Log-Dateien, Logs leeren; Mod-Info, Panel mit getragenen Styles, **Open the mod folder** |

Eine Platte mit geschnittenen Ecken tut sofort etwas, ein Pfeil › öffnet etwas, ein Schalter ist an oder aus (halb = ein
Teil dessen, was er umfasst, ist an). Die unterste Zeile zeigt die Tasten für das Gerät, das du benutzt:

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

Manche der tausenden NPC-Styles landen im falschen Tab, und manche sehen aus wie ein anderer Style. Die Seite Styles
korrigiert das im Spiel: **Sort styles into the right tabs**, **Find styles that look the same** und **Export my
sorting**, um deine Sortierung einzuschicken, damit sie der Standard für alle Spieler wird. Schritt für Schritt:
[Styles sortieren helfen](#sortieren-helfen).

### Schalter

Alles andere steht in `bin\plugins\ExtendedShops\ExtendedShops.ini`, Abschnitt `[ExtendedShops]`. `1` = an,
`0` = aus. Änderungen in der ini gelten ab dem nächsten Spielstart.

> [!NOTE]
> "Standard" ist, was der Mod in eine neue ini schreibt. Bei einer neuen Installation wendet die Einrichtung danach
> die Voreinstellung **Complete** an: die Styles der anderen Figur in den Shops, jeder Shop verkauft alles, NPC-Styles
> haben Preise.

<details>
<summary><b>Alle Schalter</b></summary>

| Schlüssel | Standard | Bedeutung |
|---|:---:|---|
| `enabled` | 1 | `0` schaltet den ganzen Mod ab |
| `unlock_locked_styles` | 1 | Magazin-, Kapitel-, Editions- und Pack-Styles sind kaufbar |
| `whole_shop_lists` | 1 | Jede Filiale bietet jeden Style ihrer Art |
| `all_styles_everywhere` | 1 | 1: jeder Laden verkauft alle Styles, die der Mod hinzufügt. 0: wie im Spiel selbst hat jeder Laden sein eigenes Sortiment, einen festen Teil (rund 40 %), bestimmt durch den Ort des Ladens und in jeder Sitzung gleich. Die Styles des Spiels bleiben unverändert |
| `own_range_tabs` | leer | Mit `all_styles_everywhere` `1`: die Tabs, die trotzdem ein eigenes Sortiment je Laden behalten, mit Komma getrennt, zum Beispiel `barber.dreads,studio.torso`. Wird auf der Menüseite Shops eingestellt |
| `cross_character` | 1 | Jasons Styles in Lucias Shops und umgekehrt. Manche Styles sind für einen Körper gemacht und können falsch aussehen |
| `missing_tabs` | 1 | Mit `cross_character`: ein Shop bekommt auch die Tabs, die nur der Shop der anderen Figur hat |
| `partner_tab` | 1 | Mit `missing_tabs`: die Styles der anderen Figur kommen in einen eigenen Tab pro Reihe (**Jason** / **Lucia**) statt dazwischen |
| `npc_styles` | 1 | NPC-Styles als zusätzliche Shop-Artikel |
| `npc_clothing` | 1 | Kleidung, die nur NPCs tragen, an den Kleiderständern ihrer Art in den Kleidungsläden, für die Hauptfigur, deren Körper sie passt (Uniformen und Arbeitskleidung in den Secondhand-Läden). Wo ein Ständer ein eigenes Sortiment hat (`all_styles_everywhere` `0` oder `own_range_tabs`), verkauft ein Laden die Teile, die zu seinem Stil passen. Schaltet sich selbst ab, solange Wardrobe Studio geladen ist |
| `clothing_sort_by_cut` | 1 | An einem Ständer stehen die Farben und Muster eines Schnitts der NPC-Kleidung nebeneinander |
| `clothing_colours_in_tile` | 1 | Ein Schnitt der NPC-Kleidung ist eine Kachel am Ständer; V (Controller: View) schaltet seine Farben und Muster durch (Bild auf / Bild ab vor und zurück) |
| `clothing_look_tabs` | 0 | Die Ständer mit der meisten NPC-Kleidung bekommen Tabs: All (die Teile des Ladens, dann jeder Schnitt), dann Casual, Sport, Swim, Going Out, Work, Street und Story, nach den NPCs, die die Teile tragen. Wirkt nach einem Neustart des Spiels |
| `npc_tab` | 1 | NPC-Frisuren (Friseur: Short, Medium, Long, Dreads) und NPC-Nägel (Nagelstudio) bekommen eigene Tabs; `0` packt sie unter *Special* bzw. in die Tabs des Nagelstudios |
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
| `compare_identical` | 0 | Entwickler-Werkzeug, nur mit `developer=1`: NPC-Styles mit identischen Kit-Daten vorne in ihrem Tab nebeneinander, jede Kachel mit ihrer Gruppe benannt (`· D12`). Braucht einen Neustart |
| `prices` | 1 | Ein NPC-Style kostet so viel wie der Shop-Artikel, auf dem er aufsetzt. 0: NPC-Styles sind kostenlos. Die Styles des Spiels behalten ihre Preise |
| `price_range` | 0 | Experimentell. Mit Preisen kostet ein NPC-Style so viel wie ein fest zugeordneter Originalartikel derselben Art, die Preise unterscheiden sich also |
| `npc_outfits` | 1 | Lädt ein Outfit eines NPC-Modells, sobald einer seiner Styles im Shop gezeigt oder getragen wird, damit der Style da ist. `0`: nur die Outfits der Gesichtstattoos |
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
| `remove_nails_entry` | 1 | Mit `remove_entry` bekommt auch das Nagelstudio so einen Eintrag (ein Reiter mit einer Kachel) |
| `remove_alert` | 0 | Im Test: die Meldung nach dem Entfernen ist der Hinweisbildschirm des Spiels mit Knopf statt einer Meldungskarte |
| `logo` | 1 | Kacheln der NPC-Styles zeigen `logo.png` |
| `mod_symbol` | 0 | Legt `symbol.png` über die rechte untere Ecke des Logos |
| `tile_numbers` | 1 | Kacheln der Mod-Styles zeigen oben links ihre Stelle im Tab (auf `logo.png` gezeichnet) |
| `shop_grid` | 3 | Die Kacheln von Friseuren, Tattoostudios und Kleidungsläden: `3` ein Raster aus 3 x 3, das nach unten scrollt, `0` eine Reihe wie im Spiel; wirkt ab dem nächsten Spielstart (Shops > Shop tiles) |
| `random_beard` | 0 | Der Zufalls-Look gibt Jason auch einen zufälligen Bart mit zufälliger Farbe |
| `start_message` | 1 | Eine Meldung ein paar Sekunden nach dem Laden, dass der Mod geladen ist (nicht beim ersten Start, dann öffnet sich die Einrichtung) |
| `ready_message` | 1 | Mit `preload_npc_outfits=1`: eine zweite Meldung, sobald alle NPC-Styles geladen sind |
| `developer` | 0 | Für die Entwicklung: zusätzliche Log-Zeilen und eine Menü-Aktion, die Daten für die Generatoren in `tools/` schreibt |
| `groups` | alle | Arten von Styles, die geöffnet werden: `Hair,FacialHair,Brows,Makeup,Nails,Tattoos,Grills,Piercings` |

</details>

<details>
<summary><b>Weitere Schlüssel</b> (die meisten setzt das Menü des Mods)</summary>

| Schlüssel | Standard | Bedeutung |
|---|:---:|---|
| `menu_key_mod`, `menu_key_vk` | 3, 77 | Die Tastenkombination, die das Menü des Mods überall im Spiel öffnet: die gehaltenen Tasten (0 Strg + Umschalt, 1 Strg + Alt, 2 Umschalt + Alt, 3 Strg, 4 Alt, 5 aus) und die gedrückte Taste (77 = M; ein Buchstabe oder F1 bis F12) |
| `menu_pad` | right | Der Controller-Knopf, der das Menü des Mods öffnet, während `[Random] pad_hold` (R3) gehalten wird: `right`, `left`, `up`, `y`, `x` oder `none` |
| `notifications` | 2 | Wie viele Meldungen der Mod zeigt: 0 keine, 1 nur Probleme, 2 Probleme und Aktionen. Eine Meldung, dass angepasste Styles aus sind, ist immer ein Fenster, das man mit OK schließt |
| `shop_notices` | 1 | Meldungen erscheinen im eigenen kleinen Fenster des Mods; `0`: in der Hinweisbox des Spiels |
| `notice_corner` | 0 | Ecke dieses Fensters: 0 oben rechts, 1 oben links, 2 unten rechts, 3 unten links |
| `menu_sound_volume` | 20 | Das Menü des Mods spielt die Menü-Töne des Spiels (öffnen, schließen, bewegen, Reiter, auswählen, zurück); `0` schaltet sie aus. Wo die Töne des Spiels nicht erreichbar sind, spielt der Mod eigene kurze Töne in dieser Lautstärke (0 bis 100) |
| `menu_shade` | 1 | Wie dunkel die Seiten des Mod-Menüs über dem Spiel sind: `0` hell, `1` normal, `2` dunkel (Einstellungen > Menu shade) |
| `check_updates` | 1 | Fragt GitHub, ob es ein neueres Release gibt: beim Spielstart wird es in einem Popup angeboten (Start update, Later, Open changelog), später im Spiel nur mit einer kleinen Nachricht, die auf Settings > Updates zeigt |
| `update_check_minutes` | 30 | Wie oft die Prüfung während des Spielens wiederholt wird (0 = nur beim Spielstart) |
| `auto_update` | 0 | 1: Das Setup eines neueren Release wird beim Spielstart geladen und mit GitHubs SHA-256 geprüft. Installiert wird es erst, wenn du **Install when the game closes** wählst (Mod-Fenster > Settings > Updates) |
| `pause_icon` | 1 | Die ExtendedShops-Zeile im Pause-Menü zeigt das Logo des Mods |
| `tattoo_hair` | 1 | Die Vorschauen von Kopf & Hals können bei Tattoos und Piercings des Mods die Haare zurückbinden |
| `logo_size` | 100 | Größe des Logos auf den Kacheln, in Prozent |
| `npc_outfit_keep_seconds`, `npc_outfits_max` | 90, 60 | Wie lange ein NPC-Outfit geladen bleibt, nachdem seine Styles zuletzt gezeigt wurden, und wie viele höchstens |

Der Abschnitt `[Random]` hält fest, was das Zufalls-Look-Panel setzt (Stil, Schleifenzeit, Lautstärke, Kategorien,
die Controller-Tasten), und `[Convert] game_folder=` nennt den Spielordner für das Anpassen der NPC-Styles. Findet der
Mod ihn nicht selbst, fragt das Anpassen beim Start in einem Ordnerfenster danach und merkt ihn sich hier. `[Convert] fitting=` ist `on`
oder `off` (der Schalter Fit NPC styles; eine ini einer früheren Version wird einmal übernommen: an, wenn eine ihrer
Arten `convert_hair`, ... an war). `[Convert] fit_mode=` ist `as_needed` (On demand: getragene und angesehene Styles
werden dann angepasst) oder `all` (All in advance: jeder Style im Hintergrund, nach einem Update, das das Anpassen
verbessert, noch einmal). `[Convert]
close_up_copies=done` ist die eigene Notiz des Mods, dass die von 1.2.1 angepassten Styles ihre Kopien für die
Nahansicht haben.
`[Random] keys_off=` listet die Tasten, die auf der Seite Controls aus sind (zum Beispiel `panel_hide,tie_hair`); die
Controller-Kombination des Zufalls-Looks ist mit `pad_toggle=none` aus. `[Convert] report_key_mod=` und `report_key_vk=`
sind die Kombination, die im Shop einen falschen Style meldet, gezählt wie `menu_key_mod` und `menu_key_vk` (0 und 67 =
Strg + Umschalt + C).

</details>

### Texte

Abschnitt `[Texts]`. Die Namen der Tabs, Menüpunkte und Kacheln des Mods und ein paar Meldungen lassen sich hier
ändern, zum Beispiel zum Übersetzen oder um dem Mod einen anderen Namen zu geben. Das eigene Menü des Mods und das
Zufalls-Look-Panel sind englisch.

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
| `remove_nails` | `Remove Mod Nails` (Reiter im Nagelstudio) |
| `remove_all_tattoos`, `remove_all_piercings` | `Remove All Tattoos`, `Remove All Piercings` (die zweiten Kacheln) |
| `removed_message` | `The mod's styles were taken off this character.` |
| `start_message` | `Version {version} loaded` (`{version}` = Version des Mods) |
| `ready_message` | `All {count} NPC styles are ready` (nur mit `preload_npc_outfits=1`; `{count}` = Zahl der geladenen NPC-Styles) |
| `hair_variant` | `Variant` (Name der Varianten einer Frisuren-Kachel: Variant 1, 2, 3 ...) |
| `remove_beard_tile` | `Clean Shaven` |
| `alert_button` | `OK` (Knopf des Hinweisbildschirms mit `remove_alert=1`) |

</details>

### Logo und Symbol

`logo.png` und `symbol.png` in `bin\plugins\ExtendedShops\` lassen sich durch eigene Bilder ersetzen (PNG, quadratisch,
transparent, höchstens 512 × 512). Eine geänderte Datei gilt ab dem nächsten Spielstart, und Updates lassen dein
eigenes Bild in Ruhe (lösch es, dann bringt die nächste Installation das des Mods zurück). Quelle und Generator des Logos
liegen in [`assets/logo`](../assets/logo).

### Dateien

Alle in `bin\plugins\ExtendedShops\`. Oben liegen nur die Einstellungen, das Haupt-Log und die Dateien des Setups;
der Rest liegt in Ordnern (seit 1.1.0; der erste Start von 1.1.0 verschiebt die Dateien älterer Versionen dorthin,
gelöscht wird nichts). **Help > Open the mod folder** im Fenster des Mods öffnet ihn.

<details>
<summary><b>Alle Dateien</b></summary>

| Datei | Zweck |
|---|---|
| `ExtendedShops.ini` | Einstellungen |
| `ExtendedShops.log`, `ExtendedShops.previous.log` | Log dieser und der letzten Sitzung: Kopf, Kern des Mods und jede Warnung und jeder Fehler. **Bitte bei Fehlermeldungen anhängen.** |
| Ordner `logs\` | Ein Log pro Teil des Mods (`shop`, `styles`, `random`, `convert`, `fit`, `ui`, `update`, `dev`, `reload`, `install`), `summary.txt` (Zählung und Codes der Sitzung), `install_check.txt` (das Ergebnis der Installationsprüfung, wie auf der Menüseite Status), `archive\` (ältere Logs, nach 14 Tagen gelöscht). Siehe [Logs](#logs) |
| Ordner `data\` | Was du gemacht hast: `KeptStyles.txt` (gekaufte NPC-Styles pro Figur, zum Wiederanziehen nach dem Laden), `play_as.txt` (als welche Figur jede Hauptfigur spielt), `play_as_names.txt` (die Namen, die das Spiel den Figuren gibt, die du gesehen hast, für „nur getroffene Figuren“), `category_fixes.txt` und `copy_check.txt` (deine Sortierung von der Seite Styles), `TattooCameras.txt` (die Kameras, die du für NPC-Tattoos gewählt hast), `RandomLookBackup.txt` und `UnderwearBackup.txt` (dein eigener Look, solange Zufalls-Look oder Unterwäsche-Modus an sind, damit er auch nach einem Absturz zurückkommt), `UnderwearLook.txt` (die Unterwäsche-Sets für den Zufalls-Look), `install_check_seen.txt` (die störenden Mods, die dir die Installationsprüfung schon gemeldet hat), `stats.txt` (die Spielstatistik auf der Seite Start des Menüs) |
| Ordner `converter\` | Der Konverter, der Styles an deinen Körper anpasst: `esconvert.exe`, `ExtendedShops Converter.exe` (passt sie ohne das Spiel an), `convert_models.txt` (die Modelle, die er umwandelt), `game_folder.txt` (der Spielordner, für das Konverter-Fenster), `converted.txt`, `convert_*.txt` (was er angepasst hat, sein Fortschritt und seine Fehler), `convert_tidy.request` (nach einem fertigen Lauf: nicht gelistete angepasste Dateien werden beim nächsten Start gelöscht), `reported_styles.txt` (Styles, die du als falsch gemeldet hast), `body_fit_running.txt`, `body_fit_paused.txt` und `body_fit_unclear_ends.txt` (die Absturz-Sicherung: umgewandelte Styles in Gebrauch, nach einem Absturz abgeschaltet, Sitzungen ohne erkanntes Ende) und der Ordner `converted\` mit den angepassten Dateien und `copies\` mit den Kopien der Styles für den anderen Körper |
| Ordner `cache\` | Was der Mod beim Spielen vom Spiel gelernt hat (`catalog.txt` mit Shop-Listen und Artikeln, `hair_kit_models.txt`, `pictures\` mit den Style-Bildern, ...). Wird neu angelegt, wenn du ihn löschst |
| Ordner `reports\` | Für dich zum Lesen oder Senden: `ExtendedShops_report_<Zeit>.zip` und `ExtendedShops_worn_styles.txt` von der Seite Help, `exports\ExtendedShops_sorting_<Zeit>.txt` von der Seite Styles |
| Ordner `update\` | Das Update im Spiel: das geladene Setup, sein Installations-Log und `backup-<Version>\` (deine Dateien vor dem Update) |
| Ordner `dev\` | Nur mit `developer=1`: Dumps und Tabellen der Entwickler-Werkzeuge |
| `before-1.1.0\` in einem Ordner | Nur wenn das Update auf 1.1.0 eine Datei doppelt fand (die alte oben und eine neuere in ihrem Ordner): die alte liegt dort. Nichts darin wird benutzt; lösch es, wenn alles läuft |
| `logo.png`, `symbol.png` | Kachelbild und Symbol |
| `installed.txt`, `Uninstall ExtendedShops.exe` | Vom Setup-Programm: die Liste der installierten Dateien und der Uninstaller |

</details>

<a name="logs"></a>

### Logs

<p align="center">
  <img src="screenshots/menu-help.jpg" alt="Die Seite Help: was der Mod gerade tut, die neuesten Log-Zeilen und die Logdateien" width="100%"><br>
  <sub>Die Seite Help: was der Mod gerade tut, die neuesten Log-Zeilen und die Logdateien</sub>
</p>

`ExtendedShops.log` enthält den Kopf (Version, Runner, Spiel, Figur, Einstellungen), den Kern und jede Warnung und
jeden Fehler aller Teile. Jeder Teil schreibt seine eigene Datei in `logs\`: `shop`, `styles`, `random`, `convert`,
`fit`, `ui`, `update`, `dev`, `reload` (Hot Reloads) und `install` (die Installationsprüfung). `logs\summary.txt` zählt die Zeilen und Codes jeder Sitzung und
sagt, wie sie endete; sie wird beim Schließen des Spiels geschrieben, eine Sekunde nach jeder Warnung oder jedem Fehler
und bei einem Absturz, mit der Stelle, an der er passierte. Einen Absturz, den sie nicht sehen konnte, nennt sie beim
nächsten Start.

Jede Zeile hat dieselben Spalten: `Zeit | Stufe | Bereich | Code | Text | Schlüssel=Wert`. Stufen sind `ERROR`, `WARN`,
`INFO` (immer geschrieben) und `DEBUG`, `TRACE` (nur mit `developer=1`). Jede Warnung und jeder Fehler hat einen festen
Code wie `CONV-E01`; [die Log-Codes](notes/log-codes.md) listen sie mit Bedeutung und wahrscheinlicher Ursache. Dieselbe Zeile
viele Male hintereinander wird einmal geschrieben, gefolgt von `same as above xN`. Die Logs räumen sich selbst auf: eine
volle Datei (4 MB bei `ExtendedShops.log`, 2 MB bei einem Teil) kommt nach `logs\archive\`, die Dateien der letzten
Sitzung bleiben als `.previous.log` und kommen beim nächsten Start ins Archiv, und archivierte Dateien werden nach 14
Tagen gelöscht oder sobald das Archiv größer als 64 MB wird (die ältesten zuerst). Nach einem Update entfernt der erste
Start außerdem Logdateien früherer Versionen, die nichts mehr schreibt. Das Menü des Mods zeigt sie auf der Seite **Help**. Abschnitt `[Log]` der ini:
`level` (`info`, `warn`, `error`), `debug_areas` / `trace_areas` (mit `developer=1`: `all` oder eine Liste wie
`styles,convert`), `archive_days`, `archive_mb`.

<a name="protagonist-swap"></a>

<img src="images/readme/section-protagonist-swap.de.jpg" alt="Protagonist Swap" width="100%">

ExtendedShops kann das auch selbst, mit seiner Seite [Play as](#play-as), die ruht, solange Protagonist Swap geladen ist.

**Protagonist Swap** (eine andere Story-Figur statt Lucia oder Jason spielen): läuft mit diesen Einstellungen in
seinem F5-Menü, unter der Figur:
- **Body: Lucia's own** (oder Jason's own): ihr Körper im Look der Figur. Mit **Body: theirs** benutzt Protagonist Swap den
  Kleiderschrank, den Friseur und die Shops des Spiels gar nicht, dort lässt sich dann nichts kaufen oder ansehen.
- **Wardrobe: On**. Mit Off lässt Protagonist Swap das Outfit aus seinem Menü an und die Vorschauen der Shops
  erscheinen nicht.
- Nach dem Wählen einer Figur oder dem Ändern von Body einmal speichern und diesen Spielstand unter **Spiel laden**
  laden („Fortsetzen“ lädt den Autosave). Erst dann gehen Kleiderschrank und Shops für die neue Figur.
- Immer nur eine Figur wählen und etwa eine Sekunde warten, bis der Wechsel fertig ist: mehrere schnell
  hintereinander können das Spiel in Protagonist Swap abstürzen lassen ([Bekannte Probleme](#bekannte-probleme)).

Gekaufte Styles, die des Mods und die des Spiels, kommen auf die gewählte Figur und bleiben beim Speichern und Laden
an: sie gehören Jason oder Lucia, egal wen du spielst. Die Entfernen-Kacheln beim Friseur geben der gespielten
Figur ihre eigene Frisur, ihren Bart und ihr Make-up zurück. Hat
die Figur ein eigenes Gesicht, passt ExtendedShops die Styles von selbst daran an: die getragenen und angesehenen (On
demand) oder alle (All in advance, Seite **Fit NPC styles** im Menü des Mods).

<p align="center">
  <img src="images/shots/other-mods-raul.jpg" alt="Raul aus Protagonist Swap mit einer NPC-Haarfarbe" width="49%">
  <img src="images/shots/other-mods-vicki.jpg" alt="Vicki aus Protagonist Swap mit einer NPC-Frisur" width="49%"><br>
  <sub>Raul und Vicki aus Protagonist Swap mit Styles aus ExtendedShops</sub>
</p>

**Grenzen von Protagonist Swap** (kommen nicht von ExtendedShops):

- Nicht jede Figur geht überall, zum Beispiel im Tattoo-Studio: bei manchen Figuren von Jason (z. B. Raul)
  zeigen die Vorschauen dort den einfachen Look der Figur ohne gekaufte Styles oder Grillz.
- Schnelles Durchschalten der Figuren im F5-Menü kann das Spiel abstürzen lassen. Warte etwa eine Sekunde pro Wahl.

<a name="modmee"></a>

<img src="images/readme/section-modmee.de.jpg" alt="Modmee" width="100%">

**Modmee Character Editor**: Unterstützung wird erwartet und hängt vom Entwickler von Modmee ab. Modmee legt
immer wieder seinen eigenen gespeicherten Look an, deshalb kann ein Style, den du kaufst, während es dich anzieht,
wieder abgehen. ExtendedShops bietet dafür die [Mod-Schnittstelle](#mod-api); sobald Modmee die gekauften Styles
dort liest, bleiben sie an.

Zeigt der Friseur mit einer Modmee-Figur auf Lucia keine Vorschau der Frisuren, trag in Modmees `modmee.ini` die Zeile
`dress_gate=0` ein: sonst ersetzt Modmee jedes Outfit, das das Spiel der Vorschau-Figur des Shops anzieht. Hat die
Figur ein eigenes Gesicht, passt ExtendedShops die Styles von selbst daran an: die getragenen und angesehenen (On
demand) oder alle (All in advance, Seite **Fit NPC styles** im Menü des Mods).

<a name="andere-mods"></a>

<img src="images/readme/section-other-mods.de.jpg" alt="Andere Mods" width="100%">

- **Charakter-Editoren und Trainer**: laufen nebeneinander. ExtendedShops
  zieht seine Styles nur zu festen Zeitpunkten an (Spielstand laden, Figur wechseln, einen Style kaufen) und prüft nie
  in Abständen, ob sie noch an sind. Ändert danach ein anderer Mod oder das Spiel dein Aussehen, bleibt es so: Die
  NPC-Styles, die dabei abgenommen werden, bleiben einfach weg. Legt ein anderer Mod dir einen Look an (ein Kleider-
  oder Inventar-Menü, zum Beispiel für eine Brille), bleiben deine gekauften Styles überall dort an, wo sein Look den
  Platz frei lässt. Einen Platz, den ein anderer Mod mit etwas Eigenem belegt, übernimmt dieser Mod ab dann, auch nach
  dem Laden des Spielstands: ExtendedShops zieht dort nichts mehr an und kümmert sich weiter um alle anderen Plätze.
  Der Style bleibt deiner; ziehst du ihn im Shop wieder an oder kaufst ihn neu, gehört der Platz wieder ExtendedShops.
- **Protagonist Swap** und **Modmee** haben je ein eigenes Kapitel: [Protagonist Swap](#protagonist-swap),
  [Modmee](#modmee).
- **Andere Look-Mods,** die nur etwas hinzufügen und nie einen deiner NPC-Styles abnehmen, werden nicht erkannt, und
  sie kommen sich auch nicht in die Quere.
- **Andere Mods, die die Textsuche des Spiels hooken** (und andere Hooks anderer Mods), werden verkettet, nicht
  ersetzt.
- **vise-menu** ist optional: mit VISE 0.7.1 öffnet sich das Menü des Mods aus dem Pause-Menü.

<a name="bekannte-probleme"></a>

<img src="images/readme/section-known-issues.de.jpg" alt="Bekannte Probleme" width="100%">

- **Einzelne Styles sehen noch falsch aus.** Der Mod passt die NPC-Styles und die Styles der anderen Figur an Jason und
  Lucia an, und fast alle sitzen inzwischen. Ein paar einzelne noch nicht: Haare können schweben oder durchragen, oder
  ein Grill sitzt an der falschen Stelle.
- **Einzelne Teile der NPC-Kleidung können falsch aussehen.** Es sind Tausende, und nicht jedes wurde angesehen: ein Teil
  kann eine Stelle des Körpers verdecken oder gar nicht zu sehen sein. Zieh es in der Umkleide oder am Kleiderschrank
  wieder aus und [melde es](#fehler-gefunden) mit seinem Namen.
- **"Remove all styles of the mod" kann NPC-Kleidung anlassen.** Der Knopf zieht dafür Kleidung des Spiels an, die du
  besitzt; besitzt du keine passende, bleibt das NPC-Teil an. Zieh dort vor dem Deinstallieren etwas vom Spiel an und
  speichere.
- **Play as, NPC-Kleidung und andere Mods:** Play as ist aus, solange Protagonist Swap oder Modmee geladen ist, und die
  NPC-Kleidung, solange Wardrobe Studio geladen ist. Beides kommt wieder, sobald der andere Mod weg ist.
- **Spielstände von 1.2.1 ohne sichtbare Figur oder die nicht laden.** Das haben einzelne Spieler gemeldet, die Ursache
  ist noch nicht gefunden. Behalte die Sicherung des Setups, und schick einen [Fehlerbericht](#fehler-gefunden) mit den Logs, wenn es
  dir passiert.
- **Protagonist Swap: das Spiel kann abstürzen, wenn du in seinem F5-Menü schnell hintereinander Figuren wählst.**
  Das kommt von Protagonist Swap, nicht von ExtendedShops (das Spiel hält an, während Protagonist Swap die letzte Wahl
  noch lädt). Warte etwa eine Sekunde, bis die Figur gewechselt hat, bevor du die nächste wählst.
- **Protagonist Swap ist leider unvollständig: nicht alle Figuren funktionieren überall, zum Beispiel im
  Tattoostudio.** Bei manchen von Jasons Figuren (z. B. Raul) zeigen die Vorschauen im Studio den Grundlook der Figur,
  ohne gekaufte Styles und Grillz, und ein Kachelwechsel sieht seltsam aus. Protagonist Swap legt dort seinen eigenen
  Look über die Vorschauen des Studios; das hat nichts mit ExtendedShops zu tun.

<a name="sortieren-helfen"></a>

<img src="images/readme/section-sorting.de.jpg" alt="Styles sortieren helfen" width="100%">

Der Mod ordnet tausende NPC-Styles selbst in die Tabs der Shops ein, nach den Daten des Spiels. Manche landen im
falschen Tab (eine mittellange Frisur bei den kurzen, ein Ohrring bei den Nasenpiercings), und manche sehen genauso
aus wie ein anderer Style. Beides korrigierst du im Spiel in ein paar Minuten, und wenn du deine Sortierung
einschickst, wird sie der Standard für alle Spieler. Es wird nichts gekauft, und dein eigener Look kommt zurück,
wenn du aufhörst.

### Starten

1. Das Menü des Mods öffnen (Pause-Menü → **ExtendedShops**, oder vise-menu).
2. In der Seitenleiste links auf die Seite **Styles** gehen (Steuerkreuz / Pfeiltasten links, dann runter).
3. Ein Werkzeug wählen und <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd> drücken. Das Menü schließt sich, die Kamera
   dreht sich zum Gesicht deiner Figur und das Feld des Werkzeugs geht auf. Deine Figur trägt einen Style nach dem
   anderen.

<p align="center">
  <img src="screenshots/menu-styles.jpg" alt="Die Seite Styles im Menü des Mods, die beiden Werkzeuge rechts" width="100%"><br>
  <sub>Die Seite Styles im Menü des Mods, die beiden Werkzeuge rechts</sub>
</p>

Das Feld zeigt unten immer seine Tasten, für den Controller oder die Tastatur, die du benutzt. Die Texte im Spiel
sind Englisch; hier stehen sie so, wie du sie siehst.

### Styles in die richtigen Tabs sortieren

Das Feld heißt **Sort styles**. Es zeigt immer einen Tab einer Liste: oben die Liste (zum Beispiel *Hairstyles*),
groß der Tab, der gerade offen ist (zum Beispiel *SHORT*), dann der Style, den deine Figur trägt ("Style 3 of 120"),
und alle Tabs der Liste. Der Cursor steht auf dem Tab, in dem der Style jetzt ist (`filed here`).

1. Den Style ansehen. Mit <kbd>X</kbd> / <kbd>□</kbd> / <kbd>Entf</kbd> dreht sich die Kamera (vorn, links, hinten,
   rechts), zum Beispiel für einen Zopf oder einen Dutt.
2. Richtiger Tab? <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd> drücken: der nächste Style kommt.
3. Falscher Tab? Mit hoch / runter den richtigen wählen, dann <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd>. Die
   Zeile unter der Liste sagt in einfachen Worten, was in den gewählten Tab gehört. Der Style wird verschoben und der
   nächste kommt.
4. Ist ein Tab fertig, mit <kbd>LB</kbd> <kbd>RB</kbd> / <kbd>L1</kbd> <kbd>R1</kbd> / <kbd>Bild↑</kbd>
   <kbd>Bild↓</kbd> den nächsten öffnen. Nach dem letzten Tab einer Liste kommt die nächste Liste.
5. Mit <kbd>B</kbd> / <kbd>○</kbd> / <kbd>Esc</kbd> aufhören. Beim nächsten Mal geht es im zuletzt offenen Tab weiter.

<p align="center">
  <img src="screenshots/sort-styles.jpg" alt="Das Feld Sort styles mit einer Frisur an der Figur" width="100%"><br>
  <sub>Das Feld Sort styles mit einer Frisur an der Figur</sub>
</p>

Weitere Tasten: links / rechts zeigt einen anderen Style, ohne etwas zu verschieben; <kbd>Y</kbd> / <kbd>△</kbd> /
<kbd>Leertaste</kbd> spielt den Tab von selbst durch (noch einmal: Pause). Wer einen Style zurück in den Tab mit
`mod's own` schiebt, nimmt seine Änderung zurück.

| Liste | Tabs und was hineingehört |
|---|---|
| **Hairstyles** (Frisuren) | **Short**: über den Ohren · **Medium**: bis zum Kinn oder zu den Schultern · **Long**: über die Schultern hinaus · **Braids**: geflochten: Cornrows, Box Braids, französische Zöpfe, Zöpfchen · **Buns**: zu einem Knoten auf dem Kopf gebunden (auch halber Dutt, Top Knot) · **Ponytails**: nach hinten zu einem Zopf gebunden · **Dreads**: Dreadlocks · **Afro**: große runde Naturlocken (auch Afro Puffs) · **Mohawk**: ein Streifen Haar in der Mitte, die Seiten rasiert oder kurz |
| **Hair colours** (Haarfarben) | **Blonde**: golden oder gelb · **Brown**: hell- bis dunkelbraun · **Black**: schwarz · **Platinum**: sehr hell, silberweiß · **Bleach Blonde**: gebleicht, hell gelblich weiß · **Red & Fantasy**: rot, kupfer und unnatürliche Farben (blau, pink, grün ...) · **Other**: grau, gemischt, zweifarbig |
| **Beards** (Bärte) | **Beard**: an Kinn und Wangen (auch Stoppeln, Ziegenbart) · **Moustache**: nur Haar über der Oberlippe |
| **Piercings** | **Set**: mehrere Piercings in einem Style · **Earring**: Ohrläppchen oder oberes Ohr · **Nose**: Nase · **Lips**: in oder um die Lippen · **Brows**: in der Augenbraue · **Other**: nichts davon |
| **Moustache colours**, **Beard colours** (Schnurrbart- und Bartfarben) | **Black**, **Brown**, **Blonde**, **Red** (auch kupfer), **Grey & White** (auch silber), **Green**, **Blue**, **Other** (pink, lila, gemischt). Sie stehen alle zuerst in **Not sorted**: in den Daten des Spiels haben sie keinen Farbnamen |

So entscheidest du:
- Nach dem sortieren, was du an deiner Figur siehst, nicht nach dem Namen des Styles.
- Ein Style, der in zwei Tabs passt, kommt dahin, wo ein Spieler ihn zuerst sucht: lange Braids unter **Braids**,
  ein langer Pferdeschwanz unter **Ponytails**.
- Unsicher? <kbd>A</kbd> im Tab drücken, in dem er schon ist, und weiter. Falsch verschoben schadet mehr als gar nicht.

Was du verschiebst, wird sofort in `data\category_fixes.txt` gespeichert. Die Shops zeigen es **nach einem
Neustart des Spiels**.

### Gleich aussehende Styles finden

Das Feld heißt **Find copies**. Manche NPC-Styles haben dieselben Spieldaten wie ein anderer Style; die meisten sehen
gleich aus, ein paar nicht (der Look kann auch woanders herkommen). Styles, deren Daten denselben Look beweisen (336
Haar- und Bartfarben und Frisuren), sind schon aus dem Mod heraus; hier stehen die Gruppen, die nur deine Augen
entscheiden können. Das Werkzeug zeigt sie Gruppe für Gruppe: **D**-Gruppen (Styles mit denselben Daten),
**H**-Gruppen (eine Frisur des Spiels und die NPC-Frisuren aus demselben 3D-Modell) und **U1** / **U2**
(Schnurrbart- und Bartfarben, die kein Shop verkauft).

1. Mit links / rechts durch die Styles der Gruppe schalten. <kbd>Y</kbd> / <kbd>△</kbd> / <kbd>Leertaste</kbd> spielt
   die Gruppe immer wieder durch.
2. Alle gleich? <kbd>A</kbd> / <kbd>✕</kbd> / <kbd>Enter</kbd> drücken (**Yes, the same**).
   Irgendein Unterschied, auch nur die Farbe oder ein Detail hinten? <kbd>X</kbd> / <kbd>□</kbd> / <kbd>Entf</kbd>
   (**No, they differ**).
3. Hoch / runter geht zur nächsten oder vorigen Gruppe.
4. Mit <kbd>B</kbd> / <kbd>○</kbd> / <kbd>Esc</kbd> aufhören. Beim nächsten Mal geht es dort weiter, wo du aufgehört hast.

<p align="center">
  <img src="screenshots/find-copies.jpg" alt="Das Feld Find copies mit einer Gruppe Frisuren" width="100%"><br>
  <sub>Das Feld Find copies mit einer Gruppe Frisuren</sub>
</p>

In **U1** und **U2** ist jede Zeile eine Farbe: jede Farbe, die anders aussieht als der Rest, mit <kbd>X</kbd> /
<kbd>□</kbd> / <kbd>Entf</kbd> markieren (**Outlier**, noch einmal: zurück), dann <kbd>A</kbd> / <kbd>✕</kbd> /
<kbd>Enter</kbd> (**All others same**). <kbd>LB</kbd> <kbd>RB</kbd> / <kbd>L1</kbd> <kbd>R1</kbd> / <kbd>Bild↑</kbd>
<kbd>Bild↓</kbd> schiebt den gezeigten Style einen Platz nach oben oder unten, damit ähnliche nebeneinander stehen.

Deine Antworten werden in `data\copy_check.txt` gespeichert. Von einer Gruppe, die du gleich genannt hast,
zeigen die Shops **ab dem nächsten Spielstart** nur noch den ersten Style, in allen Tabs (ein Style des Spiels bleibt
immer). Die Seite Styles zeigt, wie weit du bist ("12 of 485 groups checked").

### Deine Sortierung einschicken

1. Auf der Seite Styles **Export my sorting** drücken. Das schreibt beide Listen in eine Datei,
   `plugins\ExtendedShops\reports\exports\ExtendedShops_sorting_<Datum>_<Uhrzeit>.txt`, und öffnet den Ordner mit der Datei
   markiert. In der Datei stehen nur die Schlüssel und Namen der Styles, deine Antworten und die Version des Mods,
   nichts über dich oder deinen PC.
2. [Ein neues Issue auf GitHub öffnen](https://github.com/iMex6K/ExtendedShops/issues/new) (ein kostenloses
   GitHub-Konto ist nötig), als Titel *Sorting export*, die Datei ins Textfeld ziehen und absenden. Schreib gern eine
   Zeile dazu, wenn dir ein Style aufgefallen ist (einer, der kaputt aussieht, gehört in einen
   [Fehlerbericht](#fehler-gefunden)).
3. Mit dem nächsten Update ist deine Sortierung für alle im Mod. Ein Style, den du selbst verschoben hast, behält
   deine Wahl, auch nach Updates.

Der Mod selbst sendet nichts. Alle Tasten und Einzelheiten beider Werkzeuge: [copy-check.md](copy-check.md) (Englisch).

<a name="fehler-gefunden"></a>

<img src="images/readme/section-bug.de.jpg" alt="Fehler gefunden?" width="100%">

> [!TIP]
> Schau vorher in die [Bekannten Probleme](#bekannte-probleme); schwebende Haare oder falsch sitzende Grillz sind
> bekannt und hängen vom Style ab.

<p align="center">
  <img src="screenshots/menu-help.jpg" alt="Die Seite Help mit Report a problem on GitHub" width="100%"><br>
  <sub>Die Seite Help mit Report a problem on GitHub</sub>
</p>

[Issue öffnen](https://github.com/iMex6K/ExtendedShops/issues/new?template=bug_report.yml). Am schnellsten: im Menü des Mods packt **Help** →
**Report a problem on GitHub** `reports\ExtendedShops_report_<Zeit>.zip` in `plugins\ExtendedShops\`: `report.txt` (Version, Runner,
Einstellungen, getragene Styles, das Ende der `vise.log`) und alle Logs dieser und der letzten Sitzung (`ExtendedShops.log`,
`logs\*.log`, `summary.txt`, die `.previous`-Dateien, die Teile dieser Sitzung, die die Rotation nach `logs\archive\`
verschoben hat, `install_check.txt`; ältere archivierte Sitzungen bleiben daheim). Dein Windows-Benutzername in Pfaden und
der Computername werden durch `<user>` und `<pc>` ersetzt. Dann öffnet sich das Fehlerformular im Browser (Version,
Runner und Start schon ausgefüllt), der Ordner mit der markierten Zip, und die Zip liegt in der Zwischenablage. Der Mod
sendet nichts: zieh die Zip ins Formular (oder füg sie mit Strg+V ein), schreib, was passiert ist, und sende ab. Eine
Webadresse kann keine Datei mitnehmen, und GitHub nimmt Anhänge nur aus deinem angemeldeten Browser. Ohne das Menü leg
von Hand dazu:

1. `ExtendedShops.log` und den Ordner `logs` aus `bin\plugins\ExtendedShops\` (nach einem Absturz auch die
   `.previous.log`-Dateien, weil der nächste Start neue Logs beginnt) und `bin\vise.log`.
2. Die Version des Mods (erste Zeile im Log) und welche anderen Mods und Skripte du nutzt.
3. Was du gemacht hast, was du erwartet hast, und einen Screenshot, wenn es um etwas Sichtbares geht.

<a name="für-modder"></a>

<img src="images/readme/section-modders.de.jpg" alt="Für Modder" width="100%">

Wie der Mod innen funktioniert und wie man ihn baut.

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
([`shop_items.csv`](styles/shop_items.csv)), jeden NPC-Style ([`npc_styles.csv`](styles/npc_styles.csv)) und
den Vergleich aller NPC-Styles mit denen des Spiels ([`style_check.csv`](styles/style_check.csv)).

**Mod-API:** Eine andere Mod (etwa ein Look-Editor) kann ein laufendes ExtendedShops nach Name und Art jedes
NPC-Styles und nach den gekauften Styles einer Figur fragen, über einen kleinen C-Header:
[Mod-API](#mod-api).

### Alle Styles im Überblick

[`docs/styles`](styles) listet alles, was der Mod anbietet, erzeugt aus den Dateien des Spiels: die Style-Artikel
des Spiels (mit den Shops, die sie verkaufen, und denen, die der Mod ergänzt), die NPC-Styles (Art, Shop und welche
NPC-Modelle sie tragen), die [Style-Prüfung](styles/style_check.md) aller NPC-Styles (einzigartig, Variante oder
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
  Spieler im Menü deiner Mod geleert oder ersetzt hat (`release_slot`). Solange keine Mod fragt, kostet sie nichts.
- **Keine harte Abhängigkeit.** Ohne ExtendedShops (oder mit einer Version vor 1.2.2) bekommt deine Mod einfach keine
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
| Ist dieser Style gekauft, an, oder hat der Look einer anderen Mod seinen Platz genommen? | `style_state` (1.1) |
| Nehmen zwei Kits denselben Platz am Körper ein? | `same_slot` (1.1) |
| Hat sich davon etwas geändert, seit ich zuletzt gefragt habe? | `change_count` (1.1) |
| Der Spieler hat in meinem Menü den Platz eines gekauften Styles geleert oder ersetzt: an meine Mod geben | `release_slot` (1.1) |

### Die Dateien

| Datei | Was sie ist |
| --- | --- |
| [`sdk/extendedshops_api.h`](../sdk/extendedshops_api.h) | Die API: ein C-Header, für C und C++ (C99 / C++11 oder neuer) |
| [`sdk/example/es_api_example.cpp`](../sdk/example/es_api_example.cpp) | Kurze Beispiele: Name für ein Kit, ist es unseres, gekaufte Styles, alle Styles |

Diese zwei Dateien dürfen unverändert in eine andere Mod kopiert und mit ihr verteilt werden; das steht in ihrem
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

Mehr braucht eine Mod nicht. Der Rest dieses Kapitels erklärt jeden Teil.

### Wie deine Mod ExtendedShops findet

Beim Laden schreibt ExtendedShops die Adresse seiner Funktionstabelle als Hex-Zahl in die Umgebungsvariable
`EXTENDEDSHOPS_API` des Prozesses. `es_api_get()` aus dem Header liest die Variable, prüft die Kennzahl der Tabelle
(`ES_API_MAGIC`), ihre Hauptversion und ihre Größe und gibt dir die Tabelle oder `NULL`.

- **`NULL`** heißt: ExtendedShops ist nicht installiert, älter als 1.2.2 oder noch nicht geladen. Plugins laden in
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
| `uint32_t mod_version(char* text, uint32_t size)` | Die Version von ExtendedShops (`1.2.2`, oder `1.2.2-dev.1481` bei einem Test-Build), auf `size` Bytes gekürzt und immer mit 0 abgeschlossen. Gibt die volle Länge zurück, so merkst du einen zu kleinen Puffer. |
| `int32_t is_ready(void)` | 1, sobald die Namen da sind, 0 davor und nachdem ExtendedShops beendet wurde. |
| `uint32_t style_count(void)` | Wie viele Styles es gibt. |
| `int32_t style_at(uint32_t index, ES_StyleInfo* out)` | Der Style an `index` (0 bis Anzahl - 1, nach Kit sortiert): 1 und `out` gefüllt, 0 wenn es keinen gibt. |
| `int32_t find_style(uint32_t kit, ES_StyleInfo* out)` | 1, wenn `kit` ein Style von ExtendedShops ist (und `out` gefüllt, wenn es nicht `NULL` ist), sonst 0. Mit `NULL` fragst du nur, ob ein Kit unseres ist. |
| `uint32_t bought_styles(uint32_t model, uint32_t* kits, uint32_t capacity)` | Die in den Shops gekauften Styles eines Spielermodells. Schreibt bis zu `capacity` Kits nach `kits` (darf `NULL` sein) und gibt zurück, wie viele es sind: einmal mit `NULL, 0` für die Anzahl aufrufen, dann mit einem so großen Puffer. |
| `int32_t is_shop_open(void)` | 1, solange das Menü eines Style-Shops offen ist (Friseur, Tattoostudio, Nagelstudio). Ein Look-Editor kann warten, bis es zu ist, bevor er die Figur anzieht. |
| `uint32_t active_styles(uint32_t model, uint32_t* kits, uint32_t capacity)` (1.1) | Die gekauften Styles, die ExtendedShops diesem Modell im geladenen Spielstand anzieht: `bought_styles` ohne die, die dieser Spielstand nicht hat, und ohne die, deren Platz der Look einer anderen Mod genommen hat. **Diese Styles in Ruhe lassen.** Gleiche Argumente wie `bought_styles`. |
| `uint32_t style_state(uint32_t model, uint32_t kit)` (1.1) | Flags: `ES_STATE_BOUGHT` (in `bought_styles`), `ES_STATE_ACTIVE` (in `active_styles`), `ES_STATE_OTHER_MODS_SLOT` (gekauft, aber der Look einer anderen Mod hat seinen Platz gefüllt: der Platz gehört dieser Mod). 0: ExtendedShops hat mit diesem Kit an diesem Modell nichts zu tun. |
| `int32_t same_slot(uint32_t a, uint32_t b)` (1.1) | 1, wenn ein Kit das andere am Körper ersetzt: zwei beliebige Frisuren oder zwei Styles derselben Art und Seite (zwei Bärte, zwei Lippen-Make-ups). Geht auch mit den Kits des Spiels. Tattoos und Piercings stapeln sich: immer 0. |
| `uint32_t change_count(void)` (1.1) | Steigt, sobald sich die drei Antworten darüber geändert haben können: ein Kauf, ein Entfernen, ein Platz, der an eine andere Mod geht oder zurückkommt, ein geladener Spielstand, ein Figurenwechsel. Bei deinen eigenen Ereignissen lesen und die Listen nur neu holen, wenn er sich geändert hat. |
| `uint32_t release_slot(uint32_t model, uint32_t kit)` (1.1) | **Nur wenn der Spieler im Menü deiner Mod einen gekauften Style bewusst entfernt oder ersetzt hat.** Die gekauften Styles von `model` auf dem Platz von `kit` (der gekaufte Style selbst oder ein beliebiges Kit dieses Platzes, auch eines des Spiels) gehen an deine Mod: ExtendedShops nimmt sie beim nächsten Tick ab und überlässt den Platz deiner Mod, auch nach dem Laden, bis der Spieler in einem Shop wieder einen Style dafür wählt. Sie bleiben gekauft. Gibt zurück, wie viele gekaufte Styles das sind (0: keiner da). |

Die Funktionen von 1.1 gibt es nur, wenn `api->size >= ES_API_SIZE_1_1`; das vor dem Aufruf prüfen.

`style_at` und `find_style` schreiben nur in ein `ES_StyleInfo`, dessen `size` mindestens die ihnen bekannte Größe
hat; setze `info.size = sizeof info` vor jedem Aufruf.

`model` ist der Modell-Hash, wie `ENTITY::GET_ENTITY_MODEL` ihn liefert: Jason `0x1545B75D`, Lucia `0x3F959856`. Eine
Mod, die einer Hauptfigur ein anderes Modell gibt (zum Beispiel "Body: theirs" in einem Charakter-Editor), bekommt
die eigene Liste dieses Modells; sie ist leer, bis mit diesem Modell etwas gekauft wurde.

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
| `kind_name` | Die Art als Wort, UTF-8: `NPC Hairstyle`, `NPC Hair Color`, `NPC Beard`, `NPC Moustache`, `NPC Beard Color`, `NPC Brows`, `NPC Makeup`, `NPC Nails`, `NPC Face Tattoo`, `NPC Tattoo`, `NPC Grillz`, `NPC Piercing`. |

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
15-17 weitere Schichten), 18 Nägel, 19 Nagel-Extras, 20 Gesichtstattoos, 21-23 Kopftattoos nach Stelle, 24 Tattoos
unterhalb des Kopfes, 45 Grillz; Piercings haben Seite 0.

**Flags**:

| Flag | Bedeutung |
| --- | --- |
| `ES_STYLE_IN_SHOPS` | Die Shops führen ihn. |
| `ES_STYLE_COPY` | Er sieht aus wie `same_as`, das die Shops stattdessen führen. Eine gekaufte oder behaltene Kopie zählt als dieser Style. |
| `ES_STYLE_VARIANT` | Eine Frisur mit Varianten auf einer Shop-Kachel; `same_as` ist das Kit der Kachel (bei einer Kopie bleibt `same_as` das Original). |
| `ES_STYLE_MOD_MADE` | Ein Kit, das ExtendedShops selbst baut (die Grill-Farben). Es gibt ihn nur, solange ExtendedShops läuft: Eine Mod, die ihn speichert, sollte ihn per Kit speichern und damit rechnen, dass er ohne ExtendedShops fehlt. |

**Namen** sind je Art durchnummeriert und behalten ihre Nummer von Version zu Version; ein herausgenommener Style
lässt seine Nummer frei. Frisuren mit demselben 3D-Modell teilen sich eine Nummer; eine Variante bekommt
`· Variant N` dazu. Der Name folgt nicht der Einstellung `mod_name` des Spielers, derselbe Style heißt also bei
jedem Spieler gleich. Die Namen sind englisch, wie in den Shops.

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

**Die gekauften Styles anlassen**, wenn deine Mod einen Look anlegt (API 1.1):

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

Wie ExtendedShops mit Styles umgeht, und was eine Mod, die die Figur anzieht (ein Look-Editor, ein Figurentausch,
ein Outfit-Speicher), tun sollte, damit beide Mods nebeneinander funktionieren.

**Wie ExtendedShops mit seinen Styles umgeht**

- Ein Style gehört dem Spieler nur, wenn er **in einem Shop gekauft** wurde. ExtendedShops bucht ihn wie das Spiel
  seine eigenen Items ins Inventar der Figur, so behält ihn der Spielstand, und merkt ihn sich je Spielermodell.
- ExtendedShops zieht die gekauften Styles nur bei eigenen Ereignissen an: geladener Spielstand, Figurenwechsel,
  Kauf, das eigene Anziehen und eine Prüfung kurz danach. Nichts prüft nach einem Timer, ob sie noch an sind.
- Lässt der Look einer anderen Mod einen gekauften Style weg und den Platz **leer**, legt ExtendedShops den Style
  zurück (in diesen Look, bevor das Spiel ihn anlegt, oder gleich danach).
- Legt der Look einer anderen Mod **ein eigenes Teil auf den Platz** eines gekauften Styles, gehört dieser Platz ab
  dann der anderen Mod, auch nach Laden und Neustart. Der Style bleibt gekauft, `style_state` meldet
  `ES_STATE_OTHER_MODS_SLOT`, und er fällt aus `active_styles`. Der Platz kommt zu ExtendedShops zurück, wenn der
  Spieler in einem Shop einen Style dafür kauft oder anlegt.
- Ein Kit von ExtendedShops, das **eine andere Mod selbst anlegt** (nicht gekauft), gehört für ExtendedShops nicht
  dem Spieler: es steht nie in `bought_styles`, und ExtendedShops legt es nach dem Laden nicht wieder an. Es nimmt
  es auch nicht ab, aber NPC-Kits laden nach dem Spielstart spät, und NPC-Tattoos legt das Spiel nach dem Laden
  nicht selbst wieder an. So ein Teil kommt meist erst zurück, wenn deine Mod ihren Look wieder anlegt. NPC-Make-up
  und -Nägel, die ungetragen und nicht gekauft im Inventar liegen, werden nach dem Spielstart einmal verbraucht.

**Was deine Mod tun sollte**

1. `es_api_get()` fragen, wenn du es brauchst. `NULL`: ExtendedShops ist nicht da, mach alles wie bisher.
2. Vor **jedem** Look, den du anlegst, die gekauften Styles kennen: `active_styles(model)`. Neu lesen, wenn sich
   `change_count()` geändert hat; Pollen ist nicht nötig.
3. **Nie ein Kit aus `active_styles` abnehmen** und es nie aus einem Look weglassen, den du baust.
4. **Nie ein eigenes Teil auf einen Platz legen, der einen davon hält** (`same_slot(dein_teil, gekauft) == 1`). Den
   gekauften Style dort lassen.
5. **Nur wenn der Spieler im Menü deiner Mod etwas für genau diesen Platz wählt**, darf dein Teil den gekauften Style
   ersetzen, und nur dann darf der Platz leer werden. Genau dann `release_slot(model, kit)` aufrufen, beim Ersetzen
   und beim Entfernen: ExtendedShops nimmt den gekauften Style ab und überlässt den Platz deiner Mod (ohne den Aufruf
   sähe es ein Ersetzen erst, wenn dein Look angelegt wird, und einen geleerten Platz gar nicht: es legt den Style
   wieder an). Ein Teil, das deine Mod nur gemerkt, gewürfelt oder von einer anderen Figur übernommen hat, ist keine
   solche Wahl.
6. Nicht gekaufte Styles aus den Looks lassen, die deine Mod speichert, oder sie nach Kit speichern und damit rechnen,
   dass sie ohne ExtendedShops fehlen (`ES_STYLE_MOD_MADE`).
7. Keine Kits von ExtendedShops selbst ins Inventar buchen. Kaufen ist Sache der Shops.
8. Mit dem eigenen Anziehen warten, solange `is_shop_open()` 1 sagt: der Shop zeigt seine Vorschauen an der Figur.

### Versionen der API

- Die Tabelle beginnt mit `magic`, `version_major`, `version_minor` und `size`. Eine neue Funktion oder ein neues
  Feld kommt immer nur ans Ende, mit höherer Nebenversion. Nichts aus 1.0 wird je geändert oder entfernt.
- Eine andere Hauptversion wäre eine andere Tabelle; `es_api_get()` gibt `NULL` für eine Hauptversion, die es nicht
  kennt, so ruft eine alte Mod nie in einen Aufbau, für den sie nicht gebaut ist.

| API | ExtendedShops | Was kam |
| --- | --- | --- |
| 1.0 | 1.2.2 | `mod_version`, `is_ready`, `style_count`, `style_at`, `find_style`, `bought_styles`, `is_shop_open` |
| 1.1 | 1.2.2 | `active_styles`, `style_state`, `same_slot`, `change_count`, `release_slot` |

### Fragen

- **Meine Mod lädt vor ExtendedShops, die Tabelle ist `NULL`.** Später noch einmal fragen, siehe "Wie deine Mod
  ExtendedShops findet".
- **`find_style` sagt 0 für ein Kit, das ein NPC trägt.** Dann verkauft das Spiel es in einem eigenen Shop (ein
  Spiel-Item, kein NPC-Style), oder ExtendedShops bietet es nicht an (Outfits und Kleidung sind keine Styles).
- **Kann meine Mod über die API Styles kaufen oder anziehen?** Nein. Sie kann nur den Platz eines gekauften Styles
  an deine Mod geben (`release_slot`). Zum Anziehen die Natives
  des Spiels mit dem Kit nutzen; ExtendedShops sieht das wie jeden anderen Look-Wechsel.
- **Komme ich an die Shop-Bilder eines Styles?** Nicht über die API; die Shops zeichnen sie zur Laufzeit aus dem
  Spiel.
- **Etwas fehlt.** Mach ein Issue auf GitHub auf, mit dem, was deine Mod braucht; neue Funktionen kommen ans Ende der
  Tabelle, ohne etwas kaputt zu machen.

---


<a name="credits-und-lizenz"></a>

<img src="images/readme/section-credits.de.jpg" alt="Credits und Lizenz" width="100%">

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
