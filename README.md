# AcadERP

AcadERP is a C++17 command-driven academic records and graduation audit system. It defines polymorphic course policies, keeps student attempts and thesis history, validates registrations, calculates GPA and average-grade bands, and reports graduation-rule failures.

## Build and run

With a C++17 compiler:

```sh
make
./acaderp < MT26009_DemoInput.txt
bash ./MT26009_RunTests.sh
powershell -ExecutionPolicy Bypass -File .\MT26009_RunTests.ps1
```

PowerShell build command for MSYS2 UCRT64 g++:

```powershell
$env:PATH = 'C:\msys64\ucrt64\bin;' + $env:PATH
g++ -std=c++17 -Wall -Wextra -pedantic -Werror -O2 src\MT26009_AcadERP.cpp -o acaderp.exe
cmd /c "acaderp.exe < MT26009_DemoInput.txt"
```

The ready-to-present walkthrough is in [MT26009_DemoGuide.md](MT26009_DemoGuide.md), with matching [input](MT26009_DemoInput.txt) and [expected output](MT26009_DemoExpectedOutput.txt). It includes multiple students in one input stream, invalid input, exception handling, SAVE/LOAD, and an operator grade correction.

## Commands

Core commands are `PROGRAM`, `COURSE`, `STUDENT`, `REGISTER`, `GRADE`, `CONVERT`, `GPA`, `AVG`, `GRAD`, `ELIGIBLE`, and `TRANSCRIPT`. The bonus commands are:

- `SAVE <file>` writes a versioned command history that recreates the current records.
- `LOAD <file>` validates and replays the whole save into temporary state; only a fully valid file replaces the live session.
- `CORRECT <operator-id> <roll> <course> <term> <new-grade>` lets an identified operator correct an existing final grade. It validates the course type and records the operator, term, prior grade, and replacement in transcript history. Operator IDs use letters, digits, `_`, or `-`. The ID is an audit attribution field, not a login or identity check.

Quote a file path containing spaces, for example `SAVE "my saved records.dat"`. SAVE/LOAD errors are reported as `E_SAVE_IO`, `E_LOAD_IO`, or `E_LOAD_FORMAT`; input processing continues on the next line. Other failures use typed error codes such as `E_GRADE_FINAL`, `E_GRADE_TYPE`, and `E_OPERATOR`.

## Design and requirements

- `Course` is abstract: pure virtual methods define course type, accepted grades, GPA inclusion, and credit earning. `RegularCourse`, `SuCourse`, and `ThesisCourse` implement the policies.
- C++17 STL is used throughout: `vector`, `unordered_map`, `unique_ptr`, streams, algorithms, strings, and filesystem operations.
- GPA uses integer weighted arithmetic (`long long`) and half-up rounding to hundredths. No `float` or `double` is used for GPA.
- One process reads many command lines and can handle multiple students and entries sequentially.
- Typed `ErpException` subclasses report stable error codes. The per-line handler prints `ERROR <line> <code>` to stdout, a readable message to stderr, then continues.
- Thesis lifecycle, prerequisites, anti-requisites, load limits, grade rules, eligibility E1-E7, and graduation checks R1-R7 are implemented in `Registrar` and domain objects.
- Mutations validate on copies or complete eligibility checks before committing. LOAD replays into a separate Registrar and swaps only after complete validation.
- `GradeCorrection::operator()` is the overloaded function-call operator used to apply the bonus correction and append its audit event.
- `CourseMaterial::clone()` demonstrates polymorphic deep copy; a dedicated unit check verifies that the copy retains its type/value and owns a different object.

## Tests

The test runners rebuild with `-std=c++17 -Wall -Wextra -pedantic -Werror`, run 31 command regression fixtures, run a SAVE/LOAD/correction integration case (including invalid operator, final-grade rejection, missing/malformed files, save failure, overwrite, and state preservation), and run the CourseMaterial deep-copy check. The PowerShell runner is provided for Windows environments where the shell script is inconvenient. These deterministic tests cover the documented boundaries; they are not a proof that every possible input combination has been tested.

Fixture files use the required `MT26009_...` naming prefix. See [MT26009_Viva_Study_Report.md](MT26009_Viva_Study_Report.md) and [MT26009_Complete_Documentation.pdf](MT26009_Complete_Documentation.pdf) for code explanations, test mapping, assumptions, and viva notes.

## Submission

The updated source and documentation are packaged as `MT26009_OOPD_Project.zip`. Submit the ZIP archive on Google Classroom; do not upload a RAR archive. README and Makefile keep their standard names. Authored code files begin with a comment identifying roll number and name.

## Performance notes

Student and course lookups use `unordered_map` (average O(1)). GPA and graduation scan the course catalogue and student attempts. A previous synthetic smoke run used 3,001 students and 12,004 commands on the development host; this is not a portable performance guarantee. For a formal performance claim, benchmark representative catalogs and attempt histories on the instructor's target environment.

