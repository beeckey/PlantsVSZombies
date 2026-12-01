# Sources

## AI tools

- **Claude Code** (Anthropic), model Claude Opus 5.5, https://claude.com/claude-code. Used from November 2026 for:
  - reading the assignment and giving feedback on the folder structure and the classes;
  - creating the empty class files and the folder structure;
  - feedback on the design, and the class diagrams based on it;
  - explaining CMake (libraries, executables, linking, include paths) and reviewing my CMake files;
  - writing the GitHub Actions workflow (`.github/workflows/ci.yml`);
  - updating and translating the comments in the CMake files;
  - explaining the coordinate system, virtual functions, hitboxes, the unit conversions, nlohmann/json and `ConfigLoader`, and reviewing my code;
  - writing the function declarations and empty bodies of `EntityModel` and `Zombie` (I wrote the implementations);
  - fixing `Rect::intersects`;
  - writing the tests (`tests/TestHelpers.h`, `tests/TestRect.cpp`, `tests/TestEntityModel.cpp`) and `tests/CMakeLists.txt`;
  - adding the section comments in `logic/core/Types.h`;
  - copying the zombie stats from appendix A.1 of the assignment into `config/stats.json`;
  - from then on, for every class: the declarations with empty bodies and a walkthrough, after which I wrote the implementations, and a review of my code;
  - writing all tests in `tests/` (including `SpyFactory.h`, `RecordingObserver.h` and `FakeWorldContext.h`);
  - filling in the three level files (`levels/level1-3.json`) and the replays (`replays/test1-3.txt`, made with a small script that plays a level);
  - filling in the course's starter CI workflow (the test step, the replay list, and an own job that makes the `.expected` files on Linux);
  - finding the rule bug of two zombies reaching a lawn mower in the same tick.

## Libraries
- Lohmann, N. JSON for Modern C++ (nlohmann/json), version 3.12.0. GitHub. https://github.com/nlohmann/json. Used to read the configuration files; fetched through CMake (FetchContent).
- SFML (Simple and Fast Multimedia Library), version 3.0.2. https://www.sfml-dev.org/. Used for the graphical game; fetched through CMake (FetchContent).

## URL
- Cmake-buildsystem(7) — CMake 4.0.0 documentation. (2025). Cmake.Org. https://cmake.org/cmake/help/latest/manual/cmake-buildsystem.7.html
- Madhawa Polkotuwa. (2025, January 14). Understanding C++ smart pointers: Unique, shared, and weak. Medium. https://madhawapolkotuwa.medium.com/understanding-c-smart-pointers-unique-shared-and-weak-404800726aed
