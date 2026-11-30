# course-scheduling

**Team members:** Roi Linik, [TEAM MEMBER 2], [TEAM MEMBER 3 (if any)]

Algorithms – Assignment 1: scheduling courses in classrooms (C++).

The program reads a list of courses (id, start, finish, enrollments; times in
minutes from the start of the day) and solves three problems:

| Section       | Problem                                                   | Method                                  |
|---------------|-----------------------------------------------------------|-----------------------------------------|
| `COUNT`       | Maximum number of non-overlapping courses in one room     | Greedy, earliest finish time            |
| `ROOMS`       | Schedule all courses using the minimum number of rooms    | Greedy by start time, simple room scan  |
| `ENROLLMENTS` | Maximum total enrollments in one room                     | Dynamic programming (weighted intervals)|

Both sort orders are implemented with our own merge sort (no library sort).

## Files

| File | Role |
|------|------|
| `Course.h` | The `Course` struct (with include guard). |
| `Algorithms.h` | Declarations of all required functions and helpers. |
| `Algorithms.cpp` | Merge sort (both orders), `selectCourses` (COUNT), `allocateClassrooms` (ROOMS), `selectCoursesDP` (ENROLLMENTS), the optional `selectCoursesDPBinary`, the three `*Exhaustive` checkers and helpers. No `main`. |
| `main.cpp` | Main program: reads input from stdin, runs the algorithms, prints `COUNT`, `ROOMS`, `ENROLLMENTS`. |
| `tests.cpp` | doctest test program (doctest provides `main`). |
| `doctest.h` | doctest single-header testing library, version 2.5.0 (MIT license, notice kept in the file). |
| `testdata/` | Input/expected-output pairs: `sample`, `empty`, `ties`. |

External dependency: only `doctest.h` (included in the repository). No other libraries.

## Build and run

Tested with **g++ 16.2.0 (MSYS2 UCRT64) on Windows 11**.

Main program (built from `main.cpp` + `Algorithms.cpp` only):

```
g++ -Wall -Wextra main.cpp Algorithms.cpp -o courses
./courses < testdata/sample.in
```

On Windows (Command Prompt):

```
g++ -Wall -Wextra main.cpp Algorithms.cpp -o courses.exe
courses.exe < testdata\sample.in
```

Saving the output to a file and comparing with the expected output:

```
./courses < testdata/sample.in > my_sample.txt
diff my_sample.txt testdata/sample.out
```

Test program (built from `tests.cpp` + `Algorithms.cpp` only, **without** `main.cpp`):

```
g++ -Wall -Wextra tests.cpp Algorithms.cpp -o tests
./tests
```

On Windows:

```
g++ -Wall -Wextra tests.cpp Algorithms.cpp -o tests.exe
.\tests.exe
```

Exit code is 0 when all tests pass and 1 otherwise.
Note (MSYS2): if `tests.exe` does not start from a shell, add the compiler's
`bin` folder (e.g. `C:\msys64\ucrt64\bin`) to `PATH`, or build with `-static`.

Result of our run:

```
[doctest] test cases:    25 |    25 passed | 0 failed | 0 skipped
[doctest] assertions: 38328 | 38328 passed | 0 failed |
[doctest] Status: SUCCESS!
```

All three `testdata/*.in` files produce output identical to the matching `.out` file.

## Input / output format

Input: first line `n`, then `n` lines `id start finish enrollments`
(input is assumed valid, not necessarily sorted).

Output:

```
COUNT
<number of courses> <total enrollments>
<id> <start> <finish> <enrollments>      (one line per course, in time order)
ROOMS
<number of rooms>
<room> <id> <start> <finish> <enrollments>   (room 1 in time order, then room 2, ...)
ENROLLMENTS
<number of courses> <total enrollments>
<id> <start> <finish> <enrollments>
```

## Tests (`tests.cpp`)

* The three assignment examples (`sample`, `empty`, `ties`).
* Merge sort in both orders: tie-breaking by start/finish and id, records preserved, odd sizes, random inputs.
* Hand-made edge cases: single course, touching end points, all courses overlapping,
  identical times with different ids, equal start/finish times, unsorted input,
  COUNT vs ENROLLMENTS gap, DP tie rule, reuse of a freed room, opening a new room,
  room choice by earliest last finish and by smallest room number, `long long` totals,
  input not modified.
* Critique of the wrong `p[j]` rule ("p[j] = j-1 if compatible, else -1"):
  test `p(j) critique: the predecessor is not always j-1`.
* Random inputs with **fixed seed `20261130`** (generated with `std::mt19937` without
  `uniform_int_distribution`, so they are reproducible on any compiler):
  * 3000 inputs with n = 0..5, times 0..52, enrollments 1..20: COUNT, ROOMS and ENROLLMENTS
    are compared with `optimalCountExhaustive`, `minClassroomsExhaustive`,
    `optimalEnrollmentsExhaustive`, plus validity checks.
  * 500 inputs with n = 6..80 (seed `20261131`): validity checks only, ROOMS compared with
    the maximum number of simultaneous courses, linear and binary DP versions compared.
* Half of the random inputs use times in multiples of 5 to create many equal and touching end points.

Passing tests on a finite set of inputs is not a proof of correctness; the proofs are in the personal reports.

## Optional extension

`selectCoursesDPBinary` finds the predecessors by binary search. The DP table and the
reconstruction are in one shared helper (`solveWeightedDP`) used by both versions.
