# Smart University Exam Scheduler

A C++17 application that generates university exam timetables with **no student clashes**.

Two exams conflict when at least one student takes both. The program turns the registrations into a
conflict graph, then colors it with greedy graph-coloring algorithms. Each color is a time slot, so a
valid coloring is a clash-free timetable, and fewer colors mean a shorter exam period.

The project contains two programs that share the same C++ classes and data files:

- **SmartUniversity**: a console application
- **SmartUniversityGUI**: a Windows desktop interface (Dear ImGui, Win32, DirectX 11)

## Features

- Add, edit, delete and search students, courses and exams, and manage registrations
- Build the conflict graph automatically from shared registrations
- Generate a timetable with a choice of coloring strategies
- Compare strategies on the same data, against a lower bound on the number of slots
- Step through the coloring one exam at a time (Coloring Lab)
- Set the exam days, daily periods and the maximum number of exams per slot
- Move an exam by hand, with clashing slots blocked
- Re-check the timetable when registrations change, and report new clashes
- Plan a separate timetable for a small group and compare it with the official schedule
- Export a conflict report and a colored graph as HTML
- Save everything as JSON, with validation and recovery from broken files

## Coloring strategies

| Strategy | Order in which exams are colored |
| --- | --- |
| Exam ID order | As stored; the baseline |
| Largest degree first (Welsh-Powell) | Most conflicts first |
| DSatur | The exam whose neighbours already use the most different slots |
| Most students first | Largest enrollment first |
| Smallest last | Reverse order of repeatedly removing the least-conflicted exam |
| Smallest degree first | Fewest conflicts first; included to show the cost of a bad order |
| Random orders | Best result from many shuffled orders, with a fixed seed |

## Getting started

### Requirements

- Windows
- Visual Studio with the **Desktop development with C++** workload

No packages need to be installed. Dear ImGui and the fonts are included.

### Build and run

1. Clone the repository and open `SmartUniversity.sln`.
2. Select **Debug | x64**.
3. Choose **Build > Rebuild Solution**.
4. Right-click **SmartUniversityGUI** (or **SmartUniversity** for the console version) and choose
   **Set as Startup Project**.
5. Press **Ctrl+F5**.

If Visual Studio reports a missing Windows SDK, right-click the project and choose **Retarget Projects**.

Both programs accept `--data <folder>` to use a different data folder.

### Console version without Visual Studio

The console program uses only standard C++17, so it also builds with g++:

```bash
cd SmartUniversity
g++ -std=c++17 -O2 *.cpp -o exam-scheduler
./exam-scheduler
```

## Project structure

| Path | Purpose |
| --- | --- |
| `SmartUniversity.sln` | Visual Studio solution with both projects |
| `SmartUniversity/` | Console program and the shared model |
| `SmartUniversity/ConflictGraph.*` | Builds the graph of clashing exams |
| `SmartUniversity/ColoringStrategies.*` | The coloring algorithms |
| `SmartUniversity/Scheduler.*`, `Timetable.*` | Turn a coloring into dated time slots and check it |
| `SmartUniversity/GroupPlanner.*` | Plans a timetable for a small group |
| `SmartUniversity/University.*`, `Repository.h` | Students, courses, registrations and exams |
| `SmartUniversity/DataStore.*`, `Json.*` | Loading and saving; the JSON parser is written from scratch |
| `SmartUniversity/data/` | Sample data used by both programs |
| `SmartUniversityGUI/src/` | GUI pages, graph view, theme and widgets |
| `SmartUniversityGUI/third_party/` | Dear ImGui and third-party licenses |

## Design

- The GUI contains no copy of the scheduling logic. It compiles the same model classes as the console program.
- Coloring algorithms share an abstract `ColoringStrategy` base class and are created by a `StrategyFactory`.
- GUI screens derive from an abstract `Page` class.

## Sample data

The students and registrations in `SmartUniversity/data/` are sample data for demonstration.

## Third-party code

Dear ImGui (MIT), Inter (SIL OFL 1.1), DejaVu Sans Mono (Bitstream Vera license) and Font Awesome Free
(CC BY 4.0 / SIL OFL 1.1). Full texts are in `SmartUniversityGUI/third_party/THIRD_PARTY_LICENSES.txt`.
