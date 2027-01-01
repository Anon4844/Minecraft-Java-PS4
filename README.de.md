<img src="images/logo.png" alt="" width="120">

# Atelier Minecraft PS4

[English](README.md) · [Français](README.fr.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [العربية](README.ar.md) · **Deutsch** · [Español](README.es.md)

Minecraft Java Edition läuft komplett auf einer PS4, als Homebrew. Zum Spielen brauchst du keinen Computer.

Ein Projekt von Jems - L'Archiviste, unter der Lizenz GPL-2.0 oder später.

![Startbildschirm des Launchers](images/launcher-accueil.png)

## Was das ist

Das Spiel und der Launcher laufen auf der Konsole:

- ein in C geschriebener Launcher, den du mit dem Controller bedienst;
- eine virtuelle Java-Maschine mit Just-in-time-Kompilierung (Java 8, 17, 21 und 25);
- **HalfBaked**: eine Übersetzung von OpenGL auf den Grafikchip der PS4;
- der Mesa-Treiber, ab Minecraft 1.21.2 standardmäßig genutzt, und als Ersatz, wenn ein Shader abgelehnt wird.

Das Paket (PKG) enthält keine Minecraft-Dateien. Der Launcher lädt sie bei Mojang herunter.

## Was funktioniert

- Instanzen erstellen, starten und löschen, als Raster oder als Karussell angezeigt.
- Die Minecraft-Version und den Mod-Loader wählen.
- Mods, Shader, Ressourcenpakete und Modpacks auf Modrinth suchen und installieren.
- Einen Mod aktualisieren, ausschalten oder entfernen.
- Die Mods einer Instanz prüfen (fehlende Abhängigkeiten, doppelte Mods, falsche Version) und reparieren, was sich reparieren lässt.
- Die Spieleinstellungen (Bild, Ton, Komfort) ändern, ohne Minecraft zu starten.
- Für jede Instanz die Grafik-Engine, den Speicher und die GoldHEN-Plugins wählen.
- Mit dem Controller spielen, mit Ton.
- Einen abgebrochenen Download dort fortsetzen, wo er aufgehört hat.
- Den belegten Speicherplatz ansehen und aufräumen, ohne Welten oder Mods anzurühren.
- Nach einem Absturz einen Bericht zum Teilen vorbereiten: ein Link und ein QR-Code, oder eine Kopie auf einem USB-Stick. Ohne deine Zustimmung wird nichts gesendet.
- Wenn du möchtest, die technischen Daten einer Spielsitzung teilen, um die Kompatibilitätsstufen zu ergänzen. Dafür ist ein GitHub-Konto nötig, und ohne deine Zustimmung wird nichts gesendet.
- Das GnmScale-Plugin für das Spiel einschalten, wenn du es selbst installiert hast. Die Kompatibilität mit diesem Launcher wurde nicht geprüft.
- Mods laden, die Linux-Bibliotheken enthalten, zum Beispiel Axiom, Flashback und Distant Horizons.

## Geteilter Bildschirm zu zweit

Wie bei der Bedrock Edition:

1. Spieler 1 startet das Spiel und spielt im Vollbild.
2. Ist seine Welt geladen, schaltet Spieler 2 den Controller ein und drückt OPTIONS (Start).
3. Die PS4 bittet ihn, sein Konto zu wählen.
4. Der Bildschirm teilt sich in zwei, und Spieler 2 betritt die Welt, ohne durch die Menüs zu gehen.

Der Ton kommt von Spieler 1. Spieler 2 beginnt mit einer kürzeren Sichtweite. Du brauchst weder einen Server noch ein zweites Minecraft-Konto: Alles bleibt in der Konsole. Spieler 2 kann über sein Menü aussteigen und jederzeit zurückkommen; Spieler 1 bekommt dann wieder den ganzen Bildschirm.

Du brauchst zwei Controller und zwei angemeldete Benutzer auf der PS4. Der Schalter ist in den Einstellungen des Launchers und gilt für alle Instanzen; am Anfang ist er aus. Jede Instanz kann danach ihre eigene Einstellung haben.

| Minecraft | Geteilter Bildschirm |
|---|---|
| 1.7.10, 1.8.9, 1.9.4, 1.10.2, 1.12.2 | Vanilla oder Forge |
| 1.13.x | Vanilla |
| 1.14 bis 1.21.1 | Vanilla, Forge, NeoForge oder Fabric |
| ab 1.21.2, Quilt oder Instanz mit Mesa | Noch nicht |

Auf einer echten Konsole wurde ab 1.13 nur Vanilla zu zweit getestet. Mit Mods wurde nur im Emulator getestet: Die Mods werden zweimal geladen, und bei einem großen Modpack kann der Speicher knapp werden.

## Schreiben ohne Tastatur

Du brauchst keine Tastatur. Die Tastatur der PS4 öffnet sich von selbst, wenn du auf ein Textfeld klickst: Name der Welt, Adresse eines Servers, Suche, Amboss. Sie öffnet sich auch beim Chat und bei Schildern.

| Im Spiel | Aktion |
|---|---|
| Richtungstaste oben | Chat |
| Richtungstaste rechts | Schnellmenü: Befehl, F3, Screenshot, Cheats… |

In einem Menü öffnet ein Klick auf das Touchpad jederzeit die Tastatur, zum Beispiel um in ein Buch zu schreiben. Wenn die Konsole ihre eigene nicht öffnet, ersetzt sie eine vom Spiel gezeichnete Tastatur.

## Updates des Launchers

Der Launcher sucht neue Versionen in den „Releases“ dieses Repositorys. Er schaut bei jedem Öffnen nach. Mit der Einstellung „Automatisch installieren“, standardmäßig an, lädt er das Update herunter und startet dann von selbst neu, wenn niemand den Controller berührt. Ohne diese Einstellung fragt er vorher. Wenn eine Version nicht startet, kommt die alte zurück. Jedes Update ist signiert, und der Launcher prüft die Signatur.

## Screenshots

| Auswahl der Version | Auswahl des Loaders |
|---|---|
| ![Versionen](images/launcher-versions.png) | ![Loader](images/launcher-chargeurs.png) |

| Installierte Mods | Prüfung der Mods |
|---|---|
| ![Installierte Mods](images/launcher-mods.png) | ![Prüfung](images/launcher-verification.png) |

| Absturzbericht | Speicher |
|---|---|
| ![Absturzbericht](images/launcher-rapport.png) | ![Speicher](images/launcher-stockage.png) |

| Minecraft 1.8.9 | Minecraft 1.21.1 mit Fabric |
|---|---|
| ![Spiel 1.8.9](images/jeu-1.8.9.png) | ![Spiel 1.21.1](images/jeu-1.21.1-fabric.png) |

Die Screenshots des Launchers wurden am Computer gemacht, mit Beispielinstanzen.

## Installation

Du brauchst:

- eine PS4 mit GoldHEN;
- eine Netzwerkverbindung an der Konsole.

Die getesteten Konsolen verwenden die Systemsoftware 12.00 und 14.00.

1. Lade das PKG von der Seite „Releases“ dieses Repositorys herunter.
   Es gibt zwei Versionen. Spiel und Launcher sind in beiden identisch:
   - `atelier-ps4.pkg` (etwa 530 MB): alles ist enthalten, auch die Korrekturen, die manche Mods brauchen. Nimm diese im Zweifel oder wenn die Konsole nicht immer online ist.
   - `atelier-ps4-leger.pkg` (etwa 520 MB): kleiner. Die Korrekturen werden einmalig aus diesem Repository geladen, nur wenn ein Mod sie braucht.
2. Kopiere es auf einen USB-Stick oder nach `/data/pkg` auf der Konsole.
3. Installiere es mit dem Package Installer von GoldHEN.
4. Starte „Atelier Minecraft PS4“.

## Erste Benutzung

1. Wähle „Neue Instanz“.
2. Wähle die Minecraft-Version.
3. Wähle einen Mod-Loader oder „Vanilla“.
4. Wähle „Spielen“.

Beim ersten Start einer Version lädt der Launcher das Spiel, die Bibliotheken, die Töne und die Texturen herunter. Das dauert eine Weile. Neuere Versionen von Forge und NeoForge erstellen dabei auch ihre Dateien.

Das Spiel startet im Einzelspielermodus unter dem lokalen Namen „Joueur“. Sparsame Grafikeinstellungen werden nur einmal pro Instanz gesetzt. Du kannst sie danach ändern.

Die Instanzen verwenden das Format von Prism Launcher. Die Daten des Launchers liegen in `/data/mcps4` auf der Konsole.

## Steuerung des Launchers

| Bildschirm | Steuerung |
|---|---|
| Startbildschirm | Kreuz: spielen. Dreieck: nach Namen suchen. Quadrat: Optionen und Mods. L2: neue Instanz. R2: Modpacks. L1 und R1: Seite. OPTIONS: Einstellungen. |
| Listen | Oben und unten: bewegen. Kreuz: wählen. Kreis: zurück. L1 und R1: springen. |
| Modrinth-Katalog | Kreuz: ansehen. Dreieck: suchen. Quadrat: installierte. L1 und R1: Seite. L2 und R2: Reiter (Mods, Shader, Ressourcenpakete, Modpacks, Prüfung). Links und rechts: Kategorie. OPTIONS: sortieren. |
| Seite eines Mods | Kreuz: installieren. Quadrat: entfernen. L1 und R1: Reiter. L2 und R2: scrollen. Dreieck: ein Bild vergrößern. |
| Installierte | Kreuz: aus- oder wieder einschalten. Dreieck: Mod-Seite. Quadrat: aktualisieren. OPTIONS: alles aktualisieren. R1: entfernen. |
| Tastatur des Launchers | Kreuz: schreiben. Quadrat: löschen. Dreieck: suchen. Kreis: schließen. |

## Steuerung im Spiel

Das Spiel erhält den Controller wie eine Tastatur und eine Maus.

| Im Spiel | Aktion |
|---|---|
| Linker Stick | Bewegen |
| Rechter Stick | Umschauen |
| Kreuz | Springen |
| R2 | Schlagen, abbauen |
| L2 | Benutzen, platzieren |
| L1 und R1 | Gegenstand in der Leiste wechseln |
| Dreieck | Inventar |
| Quadrat | Gegenstand in die andere Hand nehmen |
| L3 | Sprinten (an und aus) |
| R3 | Schleichen (an und aus, oder solange gehalten) |
| Richtungstaste oben | Chat |
| Richtungstaste unten | Gegenstand wegwerfen, halten für den ganzen Stapel |
| Richtungstaste links | Anvisierten Block nehmen |
| Richtungstaste rechts | Schnellmenü: Befehl, F3, Screenshot, Cheats… |
| Touchpad (Klick) | Ansicht wechseln, halten für die Spielerliste |
| OPTIONS | Pause |

| In den Menüs | Aktion |
|---|---|
| Linker Stick | Von Knopf zu Knopf; im Inventar den Zeiger bewegen, der auf den Feldern einrastet |
| Richtungstasten | Zum nächsten Knopf oder Feld |
| Kreuz | Linksklick |
| Quadrat | Rechtsklick |
| Dreieck | Einen Gegenstand auf einmal verschieben |
| L1 und R1 | Voriger oder nächster Tab; im Inventar scrollen |
| L2 und R2 | Eine Seite scrollen |
| Rechter Stick | Scrollen |
| L3 | Zeiger frei bewegen |
| Touchpad (Klick) | Tastatur öffnen |
| Kreis oder OPTIONS | Schließen |

Cheats brauchen eine Welt, in der Befehle erlaubt sind.

## Versionen und Loader

Auf der Konsole gespielte Versionen: 1.7.10, 1.8.9, 1.12.2, 1.13.2, 1.14.4, 1.15.2, 1.16.5, 1.17.1, 1.18.2, 1.19.4, 1.20.1, 1.20.4, 1.20.6, 1.21.1, 1.21.4, 1.21.11, 26.1.2, 26.2, 26.3 und 26.4.1.

Der Launcher bietet weitere Release-Versionen an, als nicht getestet markiert.

| Loader | Hinweis |
|---|---|
| Forge | Nicht angeboten für 1.13.x |
| NeoForge | Neuere Versionen |
| Fabric | Legacy Fabric vor 1.14, Fabric ab 1.14 |
| Quilt | Ab 1.14 |
| Vanilla | Das Originalspiel, ohne Mods |

Eine „gespielte“ Version bedeutet nicht, dass alle ihre Loader funktionieren. Details zu den Tests:

| Version | Loader | Ergebnis | ms pro Bild |
|---|---|---|---|
| 1.21.1 | fabric | Gold | 17.2 |
| 1.21.1 | neoforge | Gold | 18.2 |
| 1.21.1 | forge | Gold | 18.1 |
| 1.21.11 | fabric | Gold | 17.1 |
| 1.21.11 | neoforge | Gold | 17.2 |
| 1.20.1 | quilt | Gold | 17.1 |
| 1.20.1 | fabric | Gold | 17.1 |
| 1.20.1 | forge | Gold | 17.0 |
| 1.20.1 | neoforge | Gold | 17.2 |
| 1.20.4 | neoforge | Gold | 17.1 |
| 1.20.6 | fabric | Gold | 17.2 |
| 1.8.9 | forge | Gold | 16.7 |
| 1.12.2 | forge | Gold | 16.7 |
| 1.12.2 | Vanilla | Gold | 16.8 |
| 1.7.10 | forge | Gold | 16.7 |
| 1.7.10 | Vanilla | Gold | 16.8 |
| 1.8.9 | Vanilla | Gold | 16.7 |
| 1.8.9 | fabric | Gold | 16.7 |
| 1.16.5 | Vanilla | Gold | 31.5 |
| 1.16.5 | forge | Gold | 17.3 |
| 1.16.5 | fabric | Gold | 17.3 |
| 1.16.5 | quilt | Gold | 17.4 |
| 1.14.4 | Vanilla | Silber | 20.5 |
| 1.14.4 | forge | Silber | 22.3 |
| 1.15.2 | Vanilla | Silber | 17.3 |
| 1.15.2 | forge | Silber | 23.4 |
| 1.17.1 | Vanilla | Gold | 17.2 |
| 1.18.2 | Vanilla | Gold | 17.0 |
| 1.19.4 | Vanilla | Gold | 17.0 |
| 1.20.1 | Vanilla | Gold | 17.1 |
| 1.20.4 | Vanilla | Gold | 17.1 |
| 1.20.6 | Vanilla | Gold | 17.5 |
| 1.21.1 | Vanilla | Silber | 19 |
| 1.21.4 | Vanilla | Gold | 17.0 |
| 1.21.11 | Vanilla | Gold | 17.3 |
| 26.1.2 | Vanilla | Gold | 17.1 |
| 1.18.2 | forge | Gold | 17.8 |
| 1.19.2 | Vanilla | Gold | 17.1 |
| 26.4.1 | Vanilla | Gold | 16.9 |
| 26.3 | Vanilla | Gold | 16.8 |
| 1.21.8 | Vanilla | Gold | 17.0 |
| 1.21.10 | Vanilla | Gold | 17.2 |
| 1.7.2 | Vanilla | Gold | 17.1 |
| 1.8 | Vanilla | Gold | 16.7 |
| 1.9.4 | Vanilla | Gold | 16.8 |
| 1.10.2 | Vanilla | Gold | 16.8 |
| 1.11.2 | Vanilla | Gold | 16.7 |
| 1.13.2 | Vanilla | Gold | 17.2 |
| 1.16.1 | Vanilla | Gold | 17.2 |
| 1.20.2 | Vanilla | Gold | 17.5 |
| 1.21.3 | Vanilla | Gold | 17.1 |
| 1.21.5 | Vanilla | Gold | 17.5 |
| 1.21.2 | Vanilla | Gold | 17.1 |
| 1.21.6 | Vanilla | Gold | 17.5 |
| 1.21.9 | Vanilla | Gold | 17.3 |
| 1.21 | Vanilla | Gold | 17.4 |
| 1.20.5 | Vanilla | Gold | 17.3 |
| 26.1 | Vanilla | Gold | 16.9 |
| 1.19 | Vanilla | Gold | 17.4 |
| 1.19.3 | Vanilla | Gold | 17.4 |
| 1.18 | Vanilla | Gold | 17.1 |
| 1.16 | Vanilla | Gold | 18.2 |
| 1.16.3 | Vanilla | Gold | 17.5 |
| 1.13 | Vanilla | Gold | 17.3 |
| 1.12 | Vanilla | Gold | 16.8 |
| 1.11 | Vanilla | Gold | 16.7 |
| 1.10 | Vanilla | Gold | 16.8 |
| 1.9 | Vanilla | Gold | 16.8 |
| 1.8.1 | Vanilla | Gold | 16.8 |
| 1.7.4 | Vanilla | Gold | 16.9 |
| 1.7.6 | Vanilla | Gold | 17.7 |

Messungen vom 24. bis 28. Dezember 2026 auf zwei PS4 (Systemsoftware 12.00 und 14.00): ein neues Spiel pro Test, mittlere Zeit pro Bild beim Drehen der Kamera, direkt nach der Ankunft in der Welt. Stufen wie bei ProtonDB. Platin: 40 Bilder pro Sekunde oder mehr, nichts einzustellen, und wirklich von einem Menschen gespielt (automatische Tests enden bei Gold). Gold: 30 oder mehr, oder perfekt nach Anpassen der Einstellungen. Silber: kleine Mängel, 20 oder mehr. Bronze: spielbar, aber störend, 10 oder mehr, oder Abstürze. Kaputt: startet nicht oder unspielbar. „on shadPS4“: nur im Emulator getestet, nicht auf einer echten PS4. Eine Version, die in der Tabelle fehlt, wurde nicht gemessen.

## Testhardware

| Plattform | Software | Festplatte |
|---|---|---|
| [ShadPS4](https://github.com/shadps4-emu/shadPS4) | Emulator, auf dem PC | |
| PS4 Fat (Aeolia A2, 0x10300) | 12.00 mit GoldHEN | Festplatte, 500 GB |
| PS4 Slim (Belize2 A0, 0x40100) | 14.00 mit GoldHEN | Festplatte mit 5400 U/min, 250 GB |

Die PS4 Pro wurde nie getestet.

## Bekannte Grenzen

- Die Anmeldung mit einem Microsoft-Konto ist programmiert, aber noch nicht freigeschaltet: Es fehlt eine von Mojang akzeptierte Anwendungskennung. Das Spiel läuft also nur im Einzelspielermodus, mit einem lokalen Namen.
- Geteilter Bildschirm: höchstens zwei Spieler und nicht bei jeder Version (siehe Tabelle oben).
- Kein CurseForge.
- Shader: Sie brauchen OptiFine, Iris oder Oculus. Iris startet auf der Konsole mit der Mesa-Engine; noch wurde kein Shaderpaket bestätigt. Shader aus Modpacks sind am Anfang aus, weil sie für einen Gaming-PC gemacht sind.
- Einen installierten Shader oder ein Ressourcenpaket wählst du danach in den Spieloptionen aus.
- Minecraft 1.14.4 und 1.15.2: Der leuchtende Umriss der Wesen fehlt.
- Der allererste Start mit Forge kann während der Installation abbrechen. Starte die Instanz dann erneut.
- Sodium und Embeddium brauchen OpenGL 4.5: Sie laufen nur mit der Mesa-Engine. Der Launcher wählt sie bei bekannten Mods selbst; sonst wählst du sie in den Einstellungen der Instanz.
- Modpacks: Fünf wurden mit allen Mods auf der Konsole gespielt (Fabulously Optimized, Remarkably, Dwellers, Vanilla Perfected, Distant Horizons & Iris Shaders). Sie sind mit Silber bewertet. Viele andere laufen noch nicht.
- Bei den größten Modpacks können der Konsole Speicher oder Threads ausgehen: Das Spiel stoppt oder friert beim Betreten der Welt ein.
- Manche Kombinationen aus Version und Loader starten nicht.
- Der erste Start braucht das Netzwerk.

## Fernzugriff

Die veröffentlichte Version enthält keinen SSH-Server und keinen Zugriffsschlüssel.

Es gibt einen SSH-Server in der Debug-Version, die ohne `PUBLIC=1` gebaut wird. Die Einstellung „Version Debug“ erscheint nur dann in den Einstellungen, wenn du diese Version selbst gebaut und selbst nach `/data/mcps4/debug/` gelegt hast (Skript `ps4/debug.sh`). Der Server startet nur, wenn diese Version läuft oder die Datei `/data/mcps4/ssh.actif` existiert, und er akzeptiert nur das lokale Netzwerk und den beim Kompilieren eingebauten öffentlichen Schlüssel. Diese Variante dient der Entwicklung und wird nicht verteilt: wolfSSL und wolfSSH (GPL-3.0) dürfen nicht mit HotSpot (nur GPL-2.0) gelinkt werden.

## Aufbau des Codes

Die Pfade gehen vom Ordner `jvm/` aus.

| Ordner | Inhalt |
|---|---|
| `ps4/licences/` | Lizenzen der Komponenten von Drittanbietern |
| `ps4/lanceur/` | Launcher: Bildschirm, Downloads, Instanzen, Modrinth |
| `ps4/hotspot*/` | Anpassung von HotSpot (Java 8, 17, 21, 25) an die PS4 |
| `ps4/gfx/`, `ps4/gl/` | Zeichnen auf dem Grafikchip und OpenGL mit fester Funktion |
| `ps4/glsl/` | Übersetzer für GLSL-Shader |
| `ps4/mesa/` | Bauen und Linken des Mesa-Treibers |
| `ps4/linux/` | Laden der Linux-Bibliotheken mancher Mods |
| `ps4/lwjgl3/`, `ps4/java_lwjgl*/` | Fenster, Controller, Ton und OpenGL aus Sicht von LWJGL |
| `ps4/son/` | Audiomischer |
| `ps4/ssh/`, `ps4/payload/` | Befehle des Programms und Zugang für die Entwicklung |
| `ps4/java_forge/`, `ps4/java_fabric/` | Erleichterungen für Minecraft 1.8.9 |
| `jamvm/` | Korrekturen für JamVM, die erste getestete Engine |
| `src/`, `launcher_ps4/` | Erster Prototyp eines Interpreters |
| `tests/` | Tests auf PC, Emulator und Konsole |

## Kompilieren, in groben Zügen

Kompiliert wird unter Linux. Es ist nicht von Anfang bis Ende automatisiert.

Fremde Quellen und Werkzeuge sind nicht im Repository. Die Skripte erwarten sie in `tools/`: OpenOrbis-Toolchain, LLVM, JDK Temurin 8, 17, 21 und 25, OpenJDK-Quellen der BSD-Portierung, Mbed TLS 3.6, TweetNaCl, libwebp, stb, LWJGL, Mesa. Die Testvariante braucht zusätzlich wolfSSL, wolfSSH und deinen eigenen öffentlichen SSH-Schlüssel (siehe `ps4/build_ps4.sh`).

1. `ps4/mesa/construire.sh`: Mesa-Treiber.
2. `ps4/fils_java/construire.sh`: die in den Launcher eingebauten Thread-Pools.
3. `ps4/linux/correctifs.sh`: die Korrekturen für Linux-Mods. Lege vorher `libstdc++.so.6`, `libgcc_s.so.1` und `DejaVuSans.ttf` in `build/linux/libs/` ab.
4. `PUBLIC=1 MOTEUR=hotspot ps4/build_ps4.sh`, dann `hotspot17`, `hotspot21` und `hotspot25`.
5. `ps4/jre17.sh`, `ps4/jre21.sh` und `ps4/jre25.sh`: verkleinerte Java-Klassen.
6. `ps4/lanceur/jars.sh`: Java-Dateien des Launchers.
7. `PUBLIC=1 ps4/build_pkg.sh`: das PKG, in `build/public/`.

## Mitwirkende

Dieses Projekt beruht auf der Arbeit vieler Menschen. Drei andere Teams haben Minecraft Java ebenfalls auf die PS4 portiert: Danke an [CyreneLauncher](https://github.com/CyreneLauncher/CyreneLauncher), an [TPSLauncher](https://github.com/joaopradott-spec/TPSLauncher) und an Roberix Launcher (Minu Studios). Die vollständige Liste steht in [CREDITS.de.md](CREDITS.de.md).

## Lizenz

Der Code dieses Projekts wird unter der Lizenz GPL-2.0 oder, nach deiner Wahl, jeder späteren Version verteilt (SPDX: `GPL-2.0-or-later`). Die gebauten Programme enthalten HotSpot: Sie werden unter GPL-2.0 verteilt. Die Komponenten von Drittanbietern behalten ihre eigenen Lizenzen, angegeben in [CREDITS.de.md](CREDITS.de.md). Die Lizenztexte und die Adressen der Quellen stehen in [jvm/ps4/licences](jvm/ps4/licences/AVIS.txt).

## Hinweis

Dieses Projekt ist weder mit Mojang, Microsoft oder Sony verbunden noch von ihnen genehmigt oder unterstützt. Minecraft ist eine Marke von Mojang und Microsoft. PlayStation, PS4 und DualShock sind Marken von Sony.

Das Projekt liefert keine Spieldateien. Die Software wird ohne Gewähr bereitgestellt. Die Nutzung einer modifizierten Konsole geschieht auf deine eigene Verantwortung.

Falls Sie mit dem Einsatz von LLMs nicht einverstanden sind, bitten wir um Verständnis dafür, dass dieses Projekt vollständig von Silicium erstellt wurde. Lediglich meine Ideen und Ratschläge sind menschliche Beiträge in diesem Prozess.
