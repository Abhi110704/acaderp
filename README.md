# AcadERP

AcadERP is a C++17 command-line academic records and graduation audit system. It models regular, SU, and thesis courses; checks registration rules; records grade history; calculates GPA and average-grade bands; and evaluates graduation requirements.

## Build and run

The supplied Makefile uses the required warning-clean C++17 settings:

```sh
make
./acaderp
```

Run the required regression suite on Linux or macOS with:

```sh
./run_tests.sh
```

On Windows with g++ installed, build and start the interactive program in PowerShell:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -Werror -O2 src\MT26009_MT26017_AcadERP.cpp -o acaderp.exe
.\acaderp.exe
```

Type one command per line. End interactive input with **Ctrl+Z**, then **Enter** in Windows, or **Ctrl+D** on Linux/macOS. The program prints no prompt, so commands and results remain easy to compare. Blank lines and lines beginning with `#` are ignored; every physical line still counts in error line numbers.

## Input and output

Core commands are `PROGRAM`, `COURSE`, `STUDENT`, `REGISTER`, `GRADE`, `CONVERT`, `GPA`, `AVG`, `ELIGIBLE`, `GRAD`, and `TRANSCRIPT`. One process accepts multiple students and multiple commands in sequence. Successful changes print nothing. Query commands print one result line. A rejected command prints `ERROR <physical-line> <CODE>` to standard output, writes a readable reason to standard error, and processing continues with the next line.

Quoted tokens support spaces and empty values are validated. Terms use `YYYY-1`, `YYYY-2`, or `YYYY-3`. Course definitions accept prerequisite (`PRE=`) and anti-requisite (`ANTI=`) lists. `ELIGIBLE` reports the first registration failure E1-E7; `GRAD` reports every unmet graduation rule R1-R7 in order.

### Bonus commands

- `SAVE <file>` writes a versioned command history that reconstructs the current records. Quote paths containing spaces, such as `SAVE "my saved records.dat"`.
- `LOAD <file>` validates the full history in temporary state and replaces the current session only if every saved command succeeds.
- `CHANGE DEAN <roll> <course> <term> <new-grade> "<reason>"` changes a final grade after checking the literal `DEAN` token and a non-empty reason. The transcript records the previous and replacement grades, token, term, and reason. `DEAN` is the assignment's authorization token; it is not a login or identity service.

## Design and implementation

- `Course` is abstract, with pure virtual policy functions implemented by `RegularCourse`, `SuCourse`, and `ThesisCourse`.
- C++17 STL facilities include `vector`, `unordered_map`, `unique_ptr`, streams, algorithms, strings, filesystem operations, and a polymorphic memory resource for student-index allocations.
- Grade objects are validated by a factory and expose immutable grade data. Thesis progress is represented by an explicit state machine.
- GPA uses exact integer weighted arithmetic and half-up rounding to hundredths; the GPA calculation does not use `float` or `double`.
- Registration eligibility, thesis transitions, grade updates, and file loading validate before committing state. `LOAD` constructs a replacement registry and swaps it into place only after the full save validates.
- Typed `ErpException` subclasses expose stable error codes. An inner command-loop handler reports expected input errors and continues; one outer catch-all reports `FATAL` and exits with status 2.
- `CourseMaterial::clone()` demonstrates polymorphic deep copying; its dedicated test checks both retained content and distinct object ownership.

## Tests

The required `tests/` directory contains 34 `.in`/`.out` command regression pairs, a SAVE/LOAD/DEAN-change integration case, and a CourseMaterial deep-copy unit test. Project.pdf requires at least 10 input/output pairs and `run_tests.sh` in the hand-in archive. Keeping the fixtures and runner in GitHub lets reviewers run the same cases against this source. The runner compiles using `-std=c++17 -Wall -Wextra -pedantic -Werror` and compares exact standard output and expected error messages. The cases cover input parsing, recovery after exceptions, eligibility ordering, graduation failures, GPA rounding, thesis transitions, persistence failures, and specified boundary values.

Run the PowerShell suite on Windows with:

```powershell
powershell -ExecutionPolicy Bypass -File .\MT26009_RunTests.ps1
```

The suite gives repeatable evidence for the specified cases; it cannot prove behavior for every conceivable input.

## Assumptions and performance

- Each command is a physical input line. The specification sets no total command or student-count ceiling; the implementation uses `std::getline` and dynamically sized containers, subject to available system resources.
- Course credits are accepted in the range 0-24; zero-credit courses are restricted to SU. `maxload` controls a student's term registration load.
- Student and course registries use hash maps with average O(1) lookup. GPA, eligibility, transcript, and graduation calculations scan relevant attempts and/or the course catalogue.
- The student registry uses a C++17 pool resource to support changing registry sizes and reuse freed hash-node allocations after `LOAD` replaces the registry. The README discusses the scalability target stated in the project specification; actual runtime and memory use depend on the compiler and machine.
- Save files store validated command history, not a binary snapshot. They are versioned with `ACADERP_SAVE 1`.

## Submission files

Keep the Makefile, README, named source file, prefixed test runner, and `tests/` directory with the submission. The source and other authored code files identify both group members in their opening comment. README and Makefile retain their standard names. The manual demonstration sheet and detailed reports are separate presentation aids and are not part of the GitHub source tree.
