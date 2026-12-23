# AcadERP

AcadERP is a C++17 command-line academic records and graduation audit system. It models regular, satisfactory/unsatisfactory (SU), and thesis courses; records student attempts; calculates GPA and average-grade bands; checks registration eligibility; and audits graduation requirements.

The project uses a modular, object-oriented design with inheritance, runtime polymorphism, encapsulation, typed exceptions, and explicit state management. It also includes regression tests, additional edge-case tests, and a separate bonus test suite.

## About

AcadERP is a C++17 command-line system for academic records and graduation audits. It models regular, satisfactory/unsatisfactory (SU), and thesis courses; records student attempts and grades; calculates GPA and average-grade bands; checks registration eligibility against prerequisites and anti-requisites; and audits graduation requirements rule by rule.

**Key features:**
- Modular object-oriented design with inheritance, polymorphism, and typed exceptions
- Exact GPA arithmetic, including failures and excluding SU/incomplete attempts
- Thesis lifecycle tracking: registered, in progress, at risk, final, and terminated
- Persistent sessions with SAVE/LOAD and an authorized grade-correction workflow
- Regression, edge-case, and bonus test suites

## Build and run

Build the required `acaderp` executable using the supplied Makefile:

```sh
make
```

Run the interactive application:

```sh
./acaderp
```

Type one command per physical line. End input with **Ctrl+D** on Linux/macOS or **Ctrl+Z**, followed by **Enter**, on Windows.

There is no interactive prompt. Blank lines and lines whose first non-whitespace character is `#` are ignored as commands but still count toward error line numbers. Both LF and CRLF input are accepted.

To remove the generated executable:

```sh
make clean
```

### Windows

A PowerShell test runner is also provided:

```powershell
powershell -ExecutionPolicy Bypass -File .\RunTests.ps1
```

To compile and run the interactive application manually:

```powershell
$sourceFiles = Get-ChildItem src -Filter *.cpp | ForEach-Object FullName
g++ -std=c++17 -Wall -Wextra -pedantic -Werror -O2 $sourceFiles -o acaderp.exe
.\acaderp.exe
```

## Domain rules

- `COURSE <code> <REGULAR|SU|THESIS> <credits> <CORE|ELECTIVE|MANDATORY_SU|OPEN> [PRE=...] [ANTI=...]` defines a course. Credits are integers from 1 to 24; zero is allowed only for SU courses. `MANDATORY_SU` is valid only for an SU course. Prerequisite and anti-requisite courses must already exist. A prerequisite defaults to `D` for a letter-grade course and `S` for an SU course; explicit minimums must use that course's grade scale.
- Regular courses accept `A, A-, B, B-, C, C-, D, E, F, I`. Grade points are `10, 9, 8, 7, 6, 5, 4, 2, 0`; `D` and above pass. `I` is temporary, can be replaced once by a final grade in that attempt, and never contributes to GPA or credits. Grade symbols are case-sensitive.
- SU courses accept `S, X, I`. Only `S` earns credits, and SU courses never contribute to GPA. Thesis progress accepts `S` or `X`; a letter grade is assigned only by `CONVERT` while the thesis is `IN_PROGRESS`.
- A thesis starts in the `REGISTERED` state. `S` makes it `IN_PROGRESS`; `X` makes it `AT_RISK`; a later `S` clears the risk; and two consecutive `X` progress grades terminate the attempt. Progress terms must be at or after registration and strictly later than the previous progress term. `FINAL` and `TERMINATED` attempts reject further grades.
- Re-registration is allowed after a failed counting attempt. A thesis terminated by two consecutive `X` progress grades is a closed failed attempt; further grades on it are rejected, but a later `REGISTER` starts a new thesis attempt. A passed course may only be re-registered for the one permitted improvement: one regular-course attempt when the latest counting grade is `C-` or `D`. The counting attempt is the latest final attempt, including a terminated thesis attempt, even if an earlier attempt was better.
- GPA uses counting attempts from regular courses and converted final theses, includes failures, and excludes SU and incomplete attempts. It uses exact integer weighted arithmetic and rounds half-up to exactly two decimal places. `AVG` classifies the rounded GPA. No eligible GPA data raises `E_NO_GPA`.
- `GRAD` reports every failed rule `R1`–`R7` in order. `ELIGIBLE` checks `E1`–`E7` in order; the first failed check decides, and `REGISTER` raises the matching typed exception. Unknown students and courses are reported through their typed entity errors.

## Input and output

Core commands include:

`PROGRAM`, `COURSE`, `STUDENT`, `REGISTER`, `GRADE`, `CONVERT`, `GPA`, `AVG`, `ELIGIBLE`, `GRAD`, and `TRANSCRIPT`.

A single process accepts multiple students and many commands in sequence. The specification sets no total command, input-line, or student-count ceiling; data grows dynamically subject to available system resources.

Successful core state changes print nothing. Queries print one line in the following formats:

```text
GPA <roll> <whole>.<two digits>
AVG <roll> <letter>
ELIGIBLE <roll> <course> YES
ELIGIBLE <roll> <course> NO E<code>
GRAD <roll> YES
GRAD <roll> NO R1,R3,...
```

`TRANSCRIPT` prints attempts in registration order, for example:

```text
TRANSCRIPT S1 | T1@2024-1:A [state=FINAL;history=2024-1:S,CONVERT:A]
```

`PENDING` marks a registration without a final grade. Thesis attempts include their state. Attempts with history include progress/grade events, conversion events, and any DEAN-authorized correction.

A rejected command prints `ERROR <physical-line> <stable-code>` to stdout, writes its readable exception message to stderr, and processing continues. Unexpected fatal failures print `FATAL` to stderr and exit with status 2.

## Bonus commands

The bonus functionality extends the application with persistent session storage and an authorized grade-correction mechanism.

- `SAVE <file>` writes a versioned command history (`ACADERP_SAVE 1`) to a temporary sibling file and then replaces the destination.
- `LOAD <file>` replays and validates the complete history in temporary state. It replaces the current session only if the whole file is valid; a failed load leaves the existing session unchanged.
- `CHANGE DEAN <roll> <course> <term> <new-grade> "<reason>"` requires the exact `DEAN` token and a non-blank reason. The transcript records the old and new grade, term, token, and reason. `DEAN` is a fixed authorization token, not an identity service.

The SAVE/LOAD/DEAN-change integration test checks round trips, restored transcript/GPA/history, quoted paths, corrections, rejected operator actions, malformed or missing files, overwrite behavior, and state preservation after a failed load.

## Design and architecture

The implementation is divided into focused modules:

| Component | Responsibility |
|---|---|
| `Course` | Abstract base class for course behaviour |
| `RegularCourse` | Regular letter-grade course rules |
| `SuCourse` | Satisfactory/unsatisfactory course rules |
| `ThesisCourse` | Thesis-specific course behaviour |
| `ThesisRecord` | Thesis registration and progress state machine |
| `Grade` | Validated, immutable grade representation |
| `Student` | Student records, attempts, and counting-attempt selection |
| `Registrar` | Command-facing application facade and academic operations |
| `CommandParser` | Command tokenization and input validation |
| `Exceptions` | Typed exception hierarchy with stable error codes |
| `CourseMaterial` | Polymorphic course-material ownership and deep copying |
| `main.cpp` | Program entry point calling `acaderp::run_cli()` |

`src/AcadERP.h` declares the command-line entry point `acaderp::run_cli()`. The implementation is distributed across the modular source files in `src/`; `src/main.cpp` provides the global `main()` function.

The design demonstrates:

- **Abstraction:** `Course` defines a common interface for different course types.
- **Inheritance:** `RegularCourse`, `SuCourse`, and `ThesisCourse` implement specialized behaviour.
- **Runtime polymorphism:** Course operations use the common base-class interface.
- **Encapsulation:** Student records, attempts, grades, and thesis transitions manage their own state.
- **Exception handling:** Typed exceptions represent invalid operations and domain errors.
- **Deep copying:** `CourseMaterial::clone()` and `CourseMaterialSet` support independent polymorphic copies.

## Tests

The project contains a primary regression suite, an additional normal test suite, and a separate bonus test suite. These can be executed independently.

### 1. Primary regression suite

From the project root:

```sh
./run_tests.sh
```

This is the main project test entry point. It builds the application and checks the supplied command fixtures, the SAVE/LOAD/DEAN-change integration case, and the CourseMaterial deep-copy test.

If the script does not have executable permission, run:

```sh
bash run_tests.sh
```

### 2. Additional normal test cases

The additional normal test cases are stored in:

```text
acaderp_tests/
├── run_tests.sh
└── tests/
    ├── T01.in
    ├── T01.out
    ├── ...
    ├── T17.in
    └── T17.out
```

Run the additional normal test suite from the project root:

```sh
bash acaderp_tests/run_tests.sh
```

This invokes the test runner in `acaderp_tests/` and executes its associated input/output fixtures.

### 3. Bonus test cases

The bonus test cases are stored separately:

```text
acaderp_bonus_tests/
└── bonus_tests/
    ├── run_bonus_tests.sh
    └── bonus test input/output fixtures (B01–B11)
```

Run the bonus test suite from the project root:

```sh
bash acaderp_bonus_tests/bonus_tests/run_bonus_tests.sh
```

This executes the bonus test runner against its associated fixtures.

### Run all test suites

To execute the primary suite, additional normal suite, and bonus suite consecutively, run these commands from the project root:

```sh
./run_tests.sh
bash acaderp_tests/run_tests.sh
bash acaderp_bonus_tests/bonus_tests/run_bonus_tests.sh
```

Each suite is independent. If a suite reports a failure, inspect its output before treating the overall testing process as successful.

The primary `tests/` directory contains 36 numbered `.in`/`.out` regression pairs, the SAVE/LOAD/DEAN-change integration pair, and the CourseMaterial deep-copy unit test. The additional `acaderp_tests/` directory contains 17 numbered test pairs. The bonus suite contains cases numbered B01–B11, including cases with multiple input parts.

The test runners compare program output against expected results. The project uses a C++17 warning-as-error build with `-Wall -Wextra -pedantic -Werror`.

## Assumptions

The project brief specifies SAVE/LOAD round-trip behaviour and the DEAN-authorized correction workflow, but leaves the serialization and audit-log layout open. The implementation uses these documented choices:

- Save files use a versioned plain-text command journal beginning with `ACADERP_SAVE 1`. Each successful state-changing command is stored as a quoted token record; queries and SAVE/LOAD commands are not journaled.
- LOAD is all-or-nothing. It replays the complete journal in a temporary `Registrar` and replaces the live state only after every record succeeds. A missing, malformed, unsupported, or semantically invalid file leaves the live state unchanged.
- The audit log is stored as per-attempt `grade_history`, displayed in `TRANSCRIPT`, and preserved through SAVE/LOAD by replaying successful `CHANGE` commands. The brief does not name a separate audit-log file.
- `CHANGE` selects the newest attempt matching the supplied student, course, and term. The explicit term can identify an earlier, non-counting attempt; only an attempt with a final grade can be corrected. The counting-attempt rules still determine GPA and credit outcomes.

## Milestones

- **Milestone 1:** Core domain, command parser, exceptions, and GPA.
- **Milestone 2:** Thesis state transitions and average-grade calculation.
- **Milestone 3:** Registration eligibility, repeated attempts, improvements, and graduation rules.
- **Milestone 4:** Transcripts, exception-safe state changes, documentation, and scalability considerations.
- **Bonus:** SAVE/LOAD persistence, DEAN-authorized corrections, and associated regression tests.

## Performance and scalability

The project brief asks for a scalability discussion for workloads above 3,000 students handled within an hour. This is a performance discussion target, not a maximum input count.

The registries use hash maps with average O(1) lookup. GPA, eligibility, transcript, and graduation operations scan the relevant course catalogue and/or student attempts. No benchmark result is claimed: runtime and memory use depend on the compiler, hardware, and workload. There is no arbitrary student, command, or line-count limit in the implementation.

The C++17 standard library provides `vector`, `unordered_map`, `unique_ptr`, streams, algorithms, filesystem operations, and `std::pmr::unsynchronized_pool_resource`. The pool resource backs the student map and can reuse freed allocations when a load replaces a larger registry with a smaller one.

## LLM Usage

OpenAI Codex, an LLM-based coding assistant, supported requirement and code review, edge-case analysis, small source/test updates, and documentation drafting. The project group is responsible for understanding, validating, and explaining the submitted implementation and its results.

## Repository contents

The repository contains the Makefile, README, `src/`, `tests/`, the additional test directories, and the test-runner scripts.

No compiled program binaries, such as `acaderp` or `.exe` files, are included in the repository. Test scripts are included as text files.
