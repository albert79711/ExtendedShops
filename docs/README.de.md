<a name="top"></a>

<p align="center">
  <img src="images/readme/banner.jpg?v=2" alt="ExtendedShops für GTA VI: jeder Style, jeder Shop" width="100%">
</p>

<h3 align="center">Jede Frisur, jedes Tattoo, Piercing, Make-up, Nageldesign und jeder Grill von GTA VI,<br>in den Shops des Spiels, angepasst an Jason und Lucia. Kein Trainer-Menü.</h3>

<p align="center">
  <a href="https://github.com/iMex6K/ExtendedShops/releases"><img src="images/readme/download.de.png" alt="Herunterladen" width="358"></a>
  <a href="https://imex6k.github.io/ExtendedShops/"><img src="images/readme/website.de.png" alt="Webseite" width="358"></a>
</p>

<p align="center">
  <a href="https://github.com/iMex6K/ExtendedShops/releases/latest"><img src="https://img.shields.io/github/v/release/iMex6K/ExtendedShops?style=for-the-badge&label=release&color=db2777" alt="Neuestes Release"></a>
  <a href="https://github.com/iMex6K/ExtendedShops/actions/workflows/build.yml"><img src="https://img.shields.io/github/actions/workflow/status/iMex6K/ExtendedShops/build.yml?branch=main&style=for-the-badge&label=build" alt="Build-Status"></a>
  <a href="https://github.com/iMex6K/ExtendedShops/stargazers"><img src="https://img.shields.io/github/stars/iMex6K/ExtendedShops?style=for-the-badge&color=ffd678" alt="Stars"></a>
  <a href="TERMS.de.md"><img src="https://img.shields.io/badge/Lizenz-PolyForm%20Strict%201.0.0-8a5cff?style=for-the-badge" alt="Lizenz: PolyForm Strict 1.0.0, Quellcode einsehbar"></a>
  <br>
  <img src="https://img.shields.io/badge/GTA%20VI-1.0.2.1-1f1f2e?style=for-the-badge" alt="GTA VI 1.0.2.1">
  <img src="https://img.shields.io/badge/tested%20on-LarpCity%20%7C%20Vodka-1f1f2e?style=for-the-badge" alt="Getestet auf LarpCity und Vodka">
  <a href="https://github.com/letilav0/VISE"><img src="https://img.shields.io/badge/VISE-0.7.1-1f1f2e?style=for-the-badge" alt="VISE 0.7.1"></a>
</p>

<p align="center"><b>
  <a href="#installieren">Installieren</a> ·
  <a href="#funktionen">Funktionen</a> ·
  <a href="#screenshots">Bilder</a> ·
  <a href="#bekannte-probleme">Bekannte Probleme</a> ·
  <a href="#geplant">Geplant</a> ·
  <a href="#fehler-gefunden">Fehler melden</a> ·
  <a href="https://imex6k.github.io/ExtendedShops/">Webseite</a> ·
  <a href="https://github.com/iMex6K/ExtendedShops/wiki/Startseite">Wiki</a> ·
  <a href="../README.md">English</a>
</b></p>

<a name="funktionen"></a>

<p align="center">
  <img src="images/readme/features.de.jpg?v=6" alt="Jeder Style in jedem Shop · Jason und Lucia · Über 5.000 NPC-Styles · Passend für deinen Körper · Zufalls-Look · Deine Regeln · Wie im Original · Jederzeit wieder weg" width="100%">
</p>

<p align="center">
  <img src="screenshots/random-panel.jpg" alt="Das Feld des Zufalls-Looks" width="100%"><br>
  <sub>Der Zufalls-Look: ein neuer Look auf Knopfdruck, mit eigenem Feld</sub>
</p>

<a name="installieren"></a>

<img src="images/readme/section-installation.de.jpg" alt="Installation" width="100%">

> [!WARNING]
> **Sichere zuerst deine Speicherstände.** Der Mod sollte ihnen nicht schaden, aber man weiß ja nie. Das Setup macht
> das für dich: Es kopiert deine Spielstände vor der Installation nach `%LOCALAPPDATA%\ExtendedShops\Save backups`.
> Mit der Zip-Datei kopier sie selbst an einen sicheren Ort.

1. **Herunterladen:** `ExtendedShops-Setup-<version>.exe` von der [Releases-Seite](https://github.com/iMex6K/ExtendedShops/releases).
2. **Starten.** Es findet deinen Runner (LarpCity, Vodka oder einen anderen larp-Fork), installiert auf Wunsch [VISE](https://github.com/letilav0/VISE)
   und legt einen Uninstaller an. Vorher sichert es deine Spielstände, danach prüft es den Ordner.
3. **Spiel starten** und eine Voreinstellung wählen. Dann zu einem Friseur, Tattoostudio oder Nagelstudio gehen.

**Voraussetzungen:** GTA VI Build 1.0.2.1 auf einem larp-basierten Runner (getestet: LarpCity v1.2.6 / CNF, Vodka
0.4.14) und VISE 0.7.1 oder neuer. Auf anderen Builds tut der Mod nichts.

> [!NOTE]
> **Virenscanner-Warnung?** Einzelne Scanner melden das Setup mit heuristischen Treffern (keine bekannte
> Schadsoftware), weil es Programme in sich mitbringt, in deinen Runner-Ordner schreibt und nicht signiert ist. Quellcode
> und Build sind öffentlich, die Release-Seite zeigt zu jeder Datei ihre SHA-256, die Release-Notes verlinken die
> VirusTotal-Ergebnisse, und mit der Zip-Datei installierst du dieselben Dateien von Hand. [Details](https://github.com/iMex6K/ExtendedShops/wiki/Installieren#installieren)

<details>
<summary><b>Von Hand installieren, aktualisieren, deinstallieren</b></summary>

- **Von Hand:** den `bin`-Ordner des Releases in den `bin`-Ordner deines Runners kopieren (dort, wo `vise.ini` liegt;
  bei Vodka der Ordner mit `vodka.exe`). [Dateiliste](https://github.com/iMex6K/ExtendedShops/wiki/Installieren#installieren)
- **Aktualisieren:** der Mod sagt dir beim Spielstart, wenn ein neues Release da ist: **Start update** lädt es, prüft
  es und installiert es. Oder das Setup starten: Es bietet seine neueste Version selbst an. Deine Einstellungen
  bleiben. Neue Styles brauchen einen Neustart des Spiels.
- **Deinstallieren:** zuerst im Menü des Mods **Remove styles → Remove all styles of the mod** für Jason und Lucia benutzen und
  speichern. Dann **Uninstall ExtendedShops** starten (Windows *Installierte Apps*). [Mehr](https://github.com/iMex6K/ExtendedShops/wiki/Installieren#deinstallieren)

</details>

<a name="deine-wahl"></a>

<img src="images/readme/section-choice.de.jpg" alt="Deine Wahl" width="100%">

Beim ersten Start wählst du, wie du spielen willst. Ändern geht jederzeit im Pause-Menü → **ExtendedShops**: das Menü
des Mods hat außerdem Seiten für die Steuerung, die Umwandlung, das Entfernen von Styles, das Sortieren von Styles in
die richtigen Tabs, Status, Logs und Updates.

| Voreinstellung | Kurz gesagt |
|---|---|
| **Immersive** | Wie im Originalspiel: jeder Shop hat sein eigenes Sortiment, Styles kosten Geld, nur die Styles deiner Figur |
| **Complete** (empfohlen) | Alles in jedem Shop, die Styles beider Figuren, Styles kosten Geld |
| **Lite** | Alles in jedem Shop, kostenlos, ohne Umwandlung: kein zusätzlicher Speicherplatz, mehr Styles sitzen falsch |
| **Custom** | Führt dich durch jede Einstellung |

Jede Einstellung und jeder ini-Schalter: [Einstellungen im Wiki](https://github.com/iMex6K/ExtendedShops/wiki/Einstellungen).

<a name="screenshots"></a>

<img src="images/readme/section-screenshots.de.jpg" alt="Screenshots" width="100%">

<table>
  <tr>
    <td width="50%"><img src="screenshots/barber-npc-tab.jpg" alt="NPC-Frisuren nach Länge beim Friseur, Kacheln mit dem Logo des Mods, hier NPC Hairstyle 568 an Lucia"><br><sub>NPC-Frisuren nach Länge beim Friseur, Kacheln mit dem Logo des Mods, hier NPC Hairstyle 568 an Lucia</sub></td>
    <td width="50%"><img src="screenshots/partner-tab.jpg" alt="Jasons Frisuren bei Lucias Friseur, in einem eigenen Tab"><br><sub>Jasons Frisuren bei Lucias Friseur, in einem eigenen Tab</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="screenshots/hair-variants.jpg" alt="Eine Kachel, mehrere Varianten: Steuerkreuz hoch / runter wechselt zwischen ihnen"><br><sub>Eine Kachel, mehrere Varianten: Steuerkreuz hoch / runter wechselt zwischen ihnen</sub></td>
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
</table>

<a name="andere-mods"></a>
> [!TIP]
> **Protagonist Swap:** in seinem F5-Menü unter der Figur **Body: Lucia's own** und **Wardrobe: On** einstellen, dann einmal
> speichern und laden. Mit Body: theirs lässt er die Shops des Spiels aus. Zwischen zwei Figuren in seinem Menü etwa
> eine Sekunde warten, schnelles Wählen kann das Spiel in Protagonist Swap abstürzen lassen. **Modmee Character Editor:** Unterstützung
> wird erwartet und hängt vom Entwickler von Modmee ab. [Protagonist Swap](https://github.com/iMex6K/ExtendedShops/wiki/Mit-Protagonist-Swap) · [Modmee](https://github.com/iMex6K/ExtendedShops/wiki/Mit-Modmee) im Wiki

<a name="bekannte-probleme"></a>

<img src="images/readme/section-known-issues.de.jpg" alt="Bekannte Probleme" width="100%">

- **Einzelne Styles sehen noch falsch aus.** Der Konverter passt die NPC-Styles und die Styles der anderen Figur an
  Jason und Lucia an, und fast alle sitzen inzwischen. Ein paar einzelne noch nicht: Haare können schweben oder
  durchragen, oder ein Grill sitzt an der falschen Stelle.
- **Protagonist Swap: das Spiel kann abstürzen, wenn du in seinem F5-Menü schnell hintereinander Figuren wählst.**
  Das kommt von Protagonist Swap, nicht von ExtendedShops (das Spiel hält an, während Protagonist Swap die letzte Wahl
  noch lädt). Warte etwa eine Sekunde, bis die Figur gewechselt hat, bevor du die nächste wählst.
- **Protagonist Swap ist leider unvollständig: nicht alle Figuren funktionieren überall, zum Beispiel im
  Tattoostudio.** Bei manchen von Jasons Figuren (z. B. Raul) zeigen die Vorschauen im Studio den Grundlook der Figur,
  ohne gekaufte Styles und Grillz, und ein Kachelwechsel sieht seltsam aus. Protagonist Swap legt dort seinen eigenen
  Look über die Vorschauen des Studios; das hat nichts mit ExtendedShops zu tun.

<a name="geplant"></a>

<img src="images/readme/section-upcoming.de.jpg" alt="Geplante Funktionen" width="100%">

Geplant, noch nicht im Mod. Ohne Termin, und Pläne können sich ändern.

- **NPC-Kleidung in den Kleidungsgeschäften:** die Kleidung der NPCs zu kaufen in den normalen Kleidungsgeschäften
  des Spiels, entweder alles in jedem Geschäft, wie bei den Styles, oder zufällig auf die Geschäfte verteilt.
- **Andere Spielermodelle:** läuft mit Mods, die Jason oder Lucia gegen ein anderes Modell tauschen.

<a name="fehler-gefunden"></a>

<img src="images/readme/section-bug.de.jpg" alt="Fehler gefunden?" width="100%">

Im Menü des Mods packt **About → Report a problem on GitHub** deine Einstellungen und die Logs in eine Zip in
`plugins\ExtendedShops\reports\` (dein Windows-Benutzername und der Computername werden herausgenommen) und öffnet
das [Fehlerformular](https://github.com/iMex6K/ExtendedShops/issues/new?template=bug_report.yml) im Browser, Version,
Runner und Start schon ausgefüllt. Zieh die Zip ins Formular (sie liegt auch in der Zwischenablage für Strg+V), mit
Screenshot, wenn es um etwas Sichtbares geht. Der Mod sendet nichts; du brauchst ein GitHub-Konto.
[Was sonst hilft](https://github.com/iMex6K/ExtendedShops/wiki/Fehler-melden)

---

<a name="wiki"></a>
### Mehr im Wiki

| | |
|---|---|
| **[Installieren](https://github.com/iMex6K/ExtendedShops/wiki/Installieren)** | Voraussetzungen, von Hand installieren, aktualisieren, deinstallieren |
| **[Voreinstellungen](https://github.com/iMex6K/ExtendedShops/wiki/Voreinstellungen)** | Die vier Voreinstellungen im Vergleich |
| **[Funktionen](https://github.com/iMex6K/ExtendedShops/wiki/Funktionen)** | Shops, NPC-Styles, Umwandlung, Zufalls-Look, Styles entfernen |
| **[Bilder](https://github.com/iMex6K/ExtendedShops/wiki/Bilder)** | So sieht es in den Shops aus |
| **[Einstellungen](https://github.com/iMex6K/ExtendedShops/wiki/Einstellungen)** | Das Menü des Mods (Sort & check, Status, Logs), jeder ini-Schalter, Texte, Dateien, Logs |
| **[Styles sortieren helfen](https://github.com/iMex6K/ExtendedShops/wiki/Styles-sortieren-helfen)** | Styles in die richtigen Tabs sortieren, Kopien finden, Sortierung einschicken |
| **[Protagonist Swap](https://github.com/iMex6K/ExtendedShops/wiki/Mit-Protagonist-Swap)** | Eine andere Story-Figur spielen: Einstellungen, Bilder, Grenzen |
| **[Modmee](https://github.com/iMex6K/ExtendedShops/wiki/Mit-Modmee)** | Modmee Character Editor: Unterstützung, Vorschauen, Gesichter |
| **[Andere Mods](https://github.com/iMex6K/ExtendedShops/wiki/Andere-Mods)** | Charakter-Editoren, Trainer, vise-menu |
| **[Für Modder](https://github.com/iMex6K/ExtendedShops/wiki/Für-Modder)** | Wie es funktioniert, [Modding-Notizen](modding-notes.md) (englisch), [Mod-API](https://github.com/iMex6K/ExtendedShops/wiki/Mod-Schnittstelle), [alle Styles](styles), selbst bauen |

<sub>Gemacht von iMex6K, gebaut mit Hilfe von Claude. Quellcode einsehbar, aber nicht Open Source: [PolyForm Strict 1.0.0](../LICENSE), kostenlos spielen, Quellcode lesen, keine Re-Uploads oder geänderten Kopien; [Nutzungsbedingungen](TERMS.de.md) ([English](TERMS.md)) · [Drittanbieter-Hinweise](THIRD_PARTY_NOTICES.md).
Singleplayer-Mod. Keine Spieldateien enthalten: jeder Style kommt zur Laufzeit aus deiner eigenen Kopie des Spiels.
Nicht mit Rockstar Games oder Take-Two verbunden oder von ihnen unterstützt. GTA und Grand Theft Auto sind Marken von
Take-Two Interactive.</sub>
