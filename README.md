<!-- group-20 -->
# AcadERP

AcadERP is a C++17 command-line academic records and graduation audit system. It models regular, satisfactory/unsatisfactory (SU), and thesis courses; records attempts; calculates GPA and average-grade bands; checks registration eligibility; and audits graduation requirements.

## Build and run

Build the required `acaderp` executable with the supplied Makefile:

```sh
make
./acaderp
```

The required regression entry point is `./run_tests.sh`. The hand-in archive includes its prefixed shell-runner helper and the test fixtures it needs. On the GitHub checkout, a PowerShell runner is also available for Windows:

```powershell
powershell -ExecutionPolicy Bypass -File .\MT26009_MT26017_RunTests.ps1
```

To compile and demonstrate the interactive program on Windows:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic -Werror -O2 src\grp_20_AcadERP.cpp -o acaderp.exe
.\acaderp.exe
```

Type one command per physical line. End input with **Ctrl+Z**, then **Enter** in Windows, or **Ctrl+D** on Linux/macOS. There is no prompt. Blank lines and lines whose first non-whitespace character is `#` are ignored as commands but still count toward error line numbers. LF and CRLF input are accepted.

## Domain rules

- `COURSE <code> <REGULAR|SU|THESIS> <credits> <CORE|ELECTIVE|MANDATORY_SU|OPEN> [PRE=...] [ANTI=...]` defines each course. Credits are integers 1–24; zero is allowed only for SU. `MANDATORY_SU` is valid only on an SU course. Prerequisite and anti-requisite courses must already exist. A prerequisite defaults to `D` for a letter-grade course and `S` for SU; explicit minimums must use that course's grade scale.
- Regular courses accept `A, A-, B, B-, C, C-, D, E, F, I`. Grade points are `10, 9, 8, 7, 6, 5, 4, 2, 0`; `D` and above pass. `I` is temporary, can be replaced once by a final grade in that attempt, and never contributes to GPA or credits. Symbols are case-sensitive.
- SU courses accept `S, X, I`; only `S` earns credits, and SU courses never enter GPA. Thesis progress accepts `S` or `X`; a letter grade is assigned only by `CONVERT` while the thesis is `IN_PROGRESS`.
- A thesis starts `REGISTERED`. `S` makes it `IN_PROGRESS`; `X` makes it `AT_RISK`; a later `S` clears risk; two consecutive `X` progress grades terminate the attempt. Progress terms must be at or after registration and strictly later than the previous progress term. `FINAL` and `TERMINATED` attempts reject further grades.
- Re-registration is allowed after a failed counting attempt. A thesis terminated by two consecutive `X` progress grades is a closed failed attempt; further grades on it are rejected, but a later `REGISTER` starts a new thesis attempt. A passed course may only be re-registered for the one permitted improvement: one regular-course attempt when the latest counting grade is `C-` or `D`. The counting attempt is the latest final attempt, including a terminated thesis attempt, even if an earlier attempt was better.
- GPA uses counting attempts from regular courses and converted final theses, includes failures, and excludes SU and incomplete attempts. It uses exact integer weighted arithmetic and rounds half-up to exactly two decimal places. AVG classifies the rounded GPA. No eligible GPA data raises `E_NO_GPA`.
- `GRAD` reports every failed rule `R1`–`R7` in order. `ELIGIBLE` checks `E1`–`E7` in order; the first failed check decides, and `REGISTER` raises the matching typed exception. Unknown students/courses are reported as their typed entity errors.

## Input and output

Core commands are `PROGRAM`, `COURSE`, `STUDENT`, `REGISTER`, `GRADE`, `CONVERT`, `GPA`, `AVG`, `ELIGIBLE`, `GRAD`, and `TRANSCRIPT`. A single process accepts multiple students and many commands in sequence. The specification sets no total command, input-line, or student-count ceiling; data grows dynamically subject to available system resources.

Successful core state changes print nothing. `SAVE` and `LOAD` print `SAVED <file>` and `LOADED <file>` on success. Queries print one line:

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

`PENDING` marks a registration without a final grade. Thesis attempts include their state; attempts with history include progress/grade events, conversion events, and any DEAN-authorized correction. A rejected command prints `ERROR <physical-line> <stable-code>` to stdout, writes its readable exception message to stderr, and processing continues. Unexpected fatal failures print `FATAL` to stderr and exit with status 2.

## Bonus commands

- `SAVE <file>` writes a versioned command history (`ACADERP_SAVE 1`) to a temporary sibling file and then replaces the destination.
- `LOAD <file>` replays and validates the complete history in temporary state. It replaces the current session only if the whole file is valid; a failed load leaves the existing state unchanged.
- `CHANGE DEAN <roll> <course> <term> <new-grade> "<reason>"` requires the exact `DEAN` token and a non-blank reason. The transcript records the old and new grade, term, token, and reason. `DEAN` is the assignment token, not an identity service.

The separate `tests/MT26009_MT26017_BonusRoundTrip.in/.out` integration case checks SAVE/LOAD round trips, restored transcript/GPA/history, quoted paths, corrections, rejected operator actions, malformed or missing files, overwrite, and state preservation after failure.

## Assumptions

The project brief specifies SAVE/LOAD round-trip behavior and the DEAN-authorized correction workflow, but leaves the serialization and audit-log layout open. The implementation uses these documented choices:

- Save files use a versioned plain-text command journal beginning with `ACADERP_SAVE 1`. Each successful state-changing command is stored as a quoted token record; queries and SAVE/LOAD commands are not journaled.
- LOAD is all-or-nothing. It replays the complete journal in a temporary `Registrar` and replaces the live state only after every record succeeds. A missing, malformed, unsupported, or semantically invalid file leaves the live session unchanged. The bonus test includes a valid record followed by a duplicate-student record to verify recovery after partial replay.
- The audit log is stored as per-attempt `grade_history`, displayed in `TRANSCRIPT`, and preserved through SAVE/LOAD by replaying successful `CHANGE` commands. The brief does not name a separate audit-log file.
- `CHANGE` selects the newest attempt matching the supplied student, course, and term. The explicit term can identify an earlier, non-counting attempt; only an attempt with a final grade can be corrected. The counting-attempt rules still determine GPA and credit outcomes.

## Design and milestones

- `Course` is abstract; `RegularCourse`, `SuCourse`, and `ThesisCourse` implement type-specific policies. `Grade` is an immutable value made through a validating factory. `ThesisRecord` owns the thesis state machine.
- `Registrar` is the command-facing facade. `CommandParser` tokenizes and validates command shape. `ErpException` and typed subclasses carry stable codes. `Attempt` stores registration state and grade history; `Student` selects each course's counting attempt.
- `src/grp_20_AcadERP.h` declares the command-line entry point `acaderp::run_cli()`; `src/grp_20_AcadERP.cpp` contains the implementation and global `main()` wrapper.
- `CourseMaterial::clone()` and `CourseMaterialSet` demonstrate polymorphic deep copying. The unit test verifies equal retained text and distinct object ownership.
- Milestone 1 covers the core domain, command parser, exceptions, and GPA. Milestone 2 adds thesis transitions and AVG. Milestone 3 adds E1–E7, repeats/improvements, and R1–R7. Milestone 4 adds transcripts, exception-safe state changes, documentation, and scalability discussion.
- The C++17 standard library provides `vector`, `unordered_map`, `unique_ptr`, streams, algorithms, filesystem operations, and `std::pmr::unsynchronized_pool_resource`. The pool resource backs the student map and can reuse freed allocations when a load replaces a larger registry with a smaller one.

## Tests and performance

The `tests/` directory contains 36 numbered `.in`/`.out` regression pairs, the SAVE/LOAD/DEAN-change integration pair, and a CourseMaterial deep-copy unit test. The suite checks exact stdout and expected stderr under a warning-as-error C++17 build. Project.pdf requires at least 10 input/output pairs and `run_tests.sh` in the hand-in archive. The instructor's later announcement also makes a single, well-organized GitHub repository mandatory for the group.

The project brief asks for a scalability discussion for workloads above 3,000 students handled within an hour. That is a performance discussion target, not a maximum input count. The registries use hash maps with average O(1) lookup; GPA, eligibility, transcript, and graduation scan the relevant course catalogue and/or attempts. No benchmark result is claimed: runtime and memory use depend on the compiler, hardware, and workload. There is no arbitrary student, command, or line-count limit in the implementation.

## LLM Usage

OpenAI Codex, an LLM-based coding assistant, supported requirement and code review, edge-case analysis, small source/test updates, and documentation drafting. The regression suite was run against the current source, and the project group is responsible for understanding and explaining the submitted code and results.

## Submission contents and naming

The classroom upload is a single `group-20.zip`, submitted by one group member. It contains the Makefile, README, `src/`, `tests/`, and required `run_tests.sh` entry point, plus the shell helper it calls. No compiled program binaries, such as `.exe` files, are included in the ZIP or GitHub repository; the required shell test scripts are included as text scripts. The `.cpp` and `.h` files use names such as `grp_20_AcadERP.cpp` and `grp_20_AcadERP.h` and start with a `group-20` comment. README starts with `<!-- group-20 -->`; shell scripts place the group comment after the required shebang. Makefile and `.in`/`.out` test files are exempt from the comment convention, and README/Makefile retain their standard names.

The final archive is a classroom packaging aid; it is not committed to GitHub. The detailed documentation PDF and live manual-testing guide are separate review/demo materials.
