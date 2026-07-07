# Radiance Cascades OpenGL — Performante globale Beleuchtung durch Radiance Cascades

Ein eigenständiger 2D-Prototyp zur Berechnung globaler Beleuchtung in Echtzeit mittels **Radiance Cascades**, entwickelt in C++ und OpenGL im Rahmen einer Bachelorarbeit im Studiengang „Medien Design Informatik" an der [Hochschule Hannover — University of Applied Sciences and Arts](https://www.hs-hannover.de).

![Testszene HighLightCount: hohe Lichtquellendichte um zwei Verdecker](docs/images/high-light-count.png)

## Über die Arbeit

Radiance Cascades sind ein neuartiges Verfahren zur effizienten Berechnung globaler Beleuchtung, das 2023/2024 von Alexander Sannikov vorgestellt wurde und unter anderem in *Path of Exile 2* zum Einsatz kommt. Statt Licht stochastisch abzutasten und das Ergebnis anschließend zu entrauschen (Denoising), zerlegt das Verfahren das Strahldichte-Feld einer Szene hierarchisch in Raum- und Winkelintervalle. Das Ergebnis ist ein Ansatz mit stabilem, szenenunabhängigem Rechenaufwand bei hoher visueller Qualität — ganz ohne Denoising und ohne temporale Artefakte.

Diese Bachelorarbeit arbeitet die theoretischen Grundlagen der Methode auf (Rendering Equation, Halbschattenhypothese, Strahldichteintervalle, Kaskaden-Architektur und deren Konvergenzeigenschaften) und validiert sie anhand einer eigenen 2D-Implementierung in C++/OpenGL. Dokumentiert werden unter anderem:

- die Serialisierung der Kaskadenhierarchie in einem Texturatlas,
- Raymarching auf Basis von Signed Distance Fields,
- der hierarchische Merge-Pass,
- typische Artefakte (Light Leakage, Aliasing, Ringing) und ein exemplarischer Lösungsansatz,
- eine quantitative Performance-Evaluation über verschiedene Auflösungen und Testszenen.

📄 **Die vollständige Bachelorarbeit findet sich unter [`/docs/Bachelor-Arbeit-Robert-Peter.pdf`](docs/Bachelor-Arbeit-Robert-Peter.pdf).**

## Code

Der vollständige Quellcode des Prototyps liegt unter [`/code`](code). Die Implementierung umfasst neben der eigentlichen Radiance-Cascades-Logik (`RadianceCascades2D`) eine vollständige, kleine Deferred-Rendering-Pipeline mit Szenengraph, Editor-UI (Outliner, Details-Panel) und einem integrierten CPU/GPU-Profiler.
 Die Ansicht in der mitte kann mit Mausrad (Zoom) und Shift + mittlere Maustaste (Verschiebung) angepasst werden.

![Editor-Oberfläche mit Viewport, Outliner, Details-Panel und Logger](docs/images/editor-ui.png)

Alle verwendeten Drittbibliotheken liegen bereits vollständig im Repository unter [`/code/lib`](code/lib), sodass keine externen Downloads für den Build nötig sind. Das zugehörige `CMakeLists.txt` liegt direkt unter [`/code`](code).

## Verwendete Technologien

| Technologie | Verwendung |
|---|---|
| **C++** | Implementierungssprache |
| **OpenGL** | Grafik-API (Compute Shader für Tracing/Merge, Deferred Rendering) |
| **GLFW** | Fenster- und Kontextverwaltung, Eingabe |
| **GLEW** | OpenGL-Extension-Loading |
| **GLM** | Mathematik (Vektoren, Matrizen) |
| **Dear ImGui** | Editor-Benutzeroberfläche |
| **Legit Profiler** | Darstellung der CPU/GPU-Profiling-Daten (von Alexander Sannikov, MIT-Lizenz) |
| **MinGW** | Compiler/Toolchain (Windows) |
| **JetBrains Mono** | Schriftart der Editor-Oberfläche (SIL Open Font License) |
| **Blender Icon Set** | Icons im Outliner (z. B. Sichtbarkeits-/Objekt-Icons), bezogen von [ui.blender.org/icons](https://ui.blender.org/icons) — GNU General Public License (GPL) |

## Download

Eine fertig kompilierte `.exe` sowie alle benötigten Assets stehen unter **[Releases](../../releases)** zum Download bereit — dort findest du auch das Beispielprojekt aus den Abbildungen dieser Arbeit.


## Bauen aus dem Quellcode

```bash
git clone https://github.com/RP-content/radiance-cascades-opengl.git
cd radiance-cascades-opengl/code
mkdir build
cd build
cmake ..
cmake --build . --config Release
```

Alle benötigten Bibliotheken (GLFW, GLEW, GLM, Dear ImGui, Legit Profiler) sind bereits unter `code/lib` im Repository enthalten — ein separates Herunterladen oder Einrichten von Abhängigkeiten entfällt.

Das Projekt ist unter Windows getestet.

## Lizenz

Der Code dieses Repositories steht unter der [MIT-Lizenz](LICENSE). Der Text der Bachelorarbeit selbst steht, soweit darin nicht anders gekennzeichnet, unter [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.de).

## Autor

Robert Peter — [info@rp-content.de](mailto:info@rp-content.de)

Erstprüfer: Prof. Dr. Ingo Ginkel — [ingo.ginkel@hs-hannover.de](mailto:ingo.ginkel@hs-hannover.de)<br>
Zweitprüfer: Prof. Dr. Dennis Allerkamp — [dennis.allerkamp@hs-hannover.de](mailto:dennis.allerkamp@hs-hannover.de)

Abteilung Informatik, Fakultät IV, [Hochschule Hannover — University of Applied Sciences and Arts](https://www.hs-hannover.de)
