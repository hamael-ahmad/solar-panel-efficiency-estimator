# Solar Panel Efficiency Estimator — The Complete Explanation Guide

> **Who this is for:** every team member, especially anyone who has never written C++ before.
> **What this is:** a living document. After every step, we add what we built, why we built it,
> and how it works.
> **Last updated:** 16 December 2026 — after the all-cities weather dataset update.

**Course:** Fundamentals of Computer Programming  
**Section:** BSAI-3A · **Submitted to:** Sahar Arshad  
**Team:** Hamail Ahmad (585160), Manahil Fatima (593296), Zaib Fatima (612199)

---

## Contents

1. [The project in one minute](#1-the-project-in-one-minute)
2. [The big picture](#2-the-big-picture)
3. [Step 1 — what we did](#3-step-1--what-we-did)
4. [Step 1 code, explained line by line](#4-step-1-code-explained-line-by-line)
5. [Step 2 — build and run scripts](#5-step-2--build-and-run-scripts)
6. [Step 4 — data structures and menu](#6-step-4--data-structures-and-menu)
7. [Step 5 — calculation engine](#7-step-5--calculation-engine)
8. [Step 6 — quick estimate screen](#8-step-6--quick-estimate-screen)
9. [Step 7 — configuration comparison](#9-step-7--configuration-comparison)
10. [Step 8 — monthly, tilt, and orientation analysis](#10-step-8--monthly-tilt-and-orientation-analysis)
11. [Step 9 — reports, weather data, help, and demo](#11-step-9--reports-weather-data-help-and-demo)
12. [C++ words you will hear](#12-c-words-you-will-hear)
13. [The mathematics — how we estimate solar energy](#13-the-mathematics--how-we-estimate-solar-energy)
14. [How we check that the program is correct](#14-how-we-check-that-the-program-is-correct)
15. [Progress log](#15-progress-log)
16. [Questions friends and teachers may ask](#16-questions-friends-and-teachers-may-ask)
17. [The one-minute team explanation](#17-the-one-minute-team-explanation)
18. [What comes next](#18-what-comes-next)

---

## 1. The project in one minute

The **Solar Panel Efficiency Estimator** is a program that answers one question:

> “If I install this solar panel system, how much electricity will it produce?”

The user tells the program:

- how many panels they have,
- the wattage of each panel,
- the tilt angle of the panels,
- the direction the panels face,
- the city or the available sunlight hours,
- the weather conditions.

The program calculates:

- **daily** electricity in kilowatt-hours (kWh),
- **monthly** and **yearly** electricity,
- the **performance ratio** (how close the system is to its ideal output),
- the **best configuration** among several options,
- optionally, **savings**, **payback time**, and **CO₂ avoided**.

There are two planned interfaces:

1. **C++ console application** — a menu in the terminal. This is the course requirement and the
   calculation engine.
2. **Web application** — the same formulas in a visual browser interface, built after the console
   version is complete.

**Current status:** the console application is **feature-complete, fully tested, and packaged
(v1.0)** for the 25% checkpoint. All nine menu options work, the automated engine test passes
3 of 3, the test report contains 19 passing checks, and six terminal screenshots are included.
`weather_monthly.csv` now contains the full **8 cities × 12 months = 96-row** dataset with
temperature, sunshine, and cloud cover, and menu 7 imports a chosen city or exports all eight.
The next milestone is the web application. The quick formula reference is in
[`docs/FORMULAS.md`](FORMULAS.md).

---

## 2. The big picture

Every calculator has the same three parts:

```text
   INPUT                    PROCESS                     OUTPUT
+-----------+          +----------------+          +------------------+
| panels    |          | solar formulas |          | daily kWh        |
| tilt      |  ----->  | loops          |  ----->  | monthly kWh      |
| direction |          | comparisons    |          | yearly kWh       |
| sunlight  |          | sorting        |          | best setup       |
| weather   |          +----------------+          | savings / CO2    |
+-----------+                                       +------------------+
```

- **Input** is what the user types.
- **Process** is the C++ code that does the mathematics.
- **Output** is the result printed on the screen or shown on the web page.

The console app and the web app are two different “doors” to the **same mathematical model**.
The formulas must give the same answer in both. Later, we will test that with identical example
values.

### Why console first?

1. It matches the course syllabus: functions, loops, arrays, structs, and file handling.
2. It is easier to debug because there is no browser or network involved.
3. It works offline, which is important for the viva.
4. Once the math is correct, the web app only has to display it.

### The most important idea

We are **not inventing new physics**. We start with a simple energy equation and multiply it by
several correction factors:

```text
real energy = ideal energy × tilt correction × direction correction × system efficiency
```

Every correction factor is a number between 0 and 1:

- `1.00` means no loss,
- `0.85` means 15% lost,
- `0.00` means no output.

This “ideal energy × correction factors” idea is the backbone of the whole project.

---

## 3. Step 1 — what we did

**Date:** Saturday, 12 December 2026  
**Goal:** create the project foundation, not the calculator yet.

| Action | Result |
|---|---|
| Created the project folder | `FoCP-Solar-Panel-Efficiency-Estimator` |
| Created folders for documentation, screenshots, and the future web app | `docs/`, `docs/screenshots/`, `web/` |
| Wrote the first C++ file | `solar_estimator.cpp` |
| Added a `.gitignore` | keeps the compiled program out of Git |
| Wrote `README.md` | project description and plan |
| Compiled the program | zero warnings with `-Wall -Wextra -pedantic` |
| Ran the program | banner and menu appeared correctly |
| Made the first Git commit | `7b9d39f Step 1: create project skeleton` |

### The folder structure

```text
FoCP-Solar-Panel-Efficiency-Estimator/
├── .git/                    Git history (created automatically)
├── .gitignore               files Git should not track
├── README.md                short project overview
├── solar_estimator.cpp      the C++ console program
├── docs/
│   ├── EXPLANATION.md       this teaching guide
│   └── screenshots/         screenshots for the report
└── web/                     browser version, added later
```

Why this structure?

- **One C++ file for now.** The course project is easier to submit, open in Code::Blocks, and
  explain when the console app is a single `.cpp` file. We can split it later only if it becomes
  too large.
- **`docs/`** keeps explanations, formulas, test evidence, and screenshots separate from code.
- **`web/`** is empty for now. It will hold `index.html`, `styles.css`, and `app.js` in Phase 4.
- **`.gitignore`** prevents the compiled binary and temporary reports from being committed.

### What Step 1 deliberately does not do

- No solar calculations yet.
- No arrays or structs yet.
- No file reading or writing yet.
- No build scripts yet — those were added in Step 2.

Step 1 only proves that the project is set up correctly and that the compiler works.

---

## 4. Step 1 code, explained line by line

The file is `solar_estimator.cpp`. We will walk through its parts.

### 4.1 The comment block at the top

```cpp
/*
 * ============================================================================
 *  SOLAR PANEL EFFICIENCY ESTIMATOR
 *  Fundamentals of Computer Programming - Semester Project
 * ...
 * ============================================================================
 */
```

Text between `/*` and `*/` is a **comment**. The compiler ignores it. Comments are messages for
humans: they record the project name, team, course, and build command.

There are two comment styles in C++:

```cpp
// This comment runs to the end of the line.

/*
   This comment can span
   several lines.
*/
```

### 4.2 The `#include` lines

```cpp
#include <iostream>
#include <iomanip>
#include <string>
```

These lines bring in pre-written libraries:

| Include | What it gives us | Where we used it |
|---|---|---|
| `<iostream>` | input and output: `cin`, `cout` | reading the menu choice, printing text |
| `<iomanip>` | formatting tools such as `setw` | reserved for aligned tables later |
| `<string>` | the `string` text type | project title, version, menu text |

A **library** is code someone else already wrote. We reuse it instead of writing everything from
scratch.

### 4.3 `using namespace std;`

```cpp
using namespace std;
```

C++ puts standard library names inside a namespace called `std`. Without this line we would have
to write `std::cout`, `std::string`, and `std::endl` every time. This line lets us write `cout` and
`string` directly.

For a small course project this is normal and convenient. In very large projects, programmers
often write `std::` explicitly to avoid name conflicts.

### 4.4 Constants

```cpp
const string PROJECT_TITLE = "SOLAR PANEL EFFICIENCY ESTIMATOR";
const string PROJECT_VERSION = "v0.1 - Project Skeleton";
const int LINE_WIDTH = 78;
```

- `const` means **constant**: the value cannot be changed after it is created.
- `string` holds text.
- `int` holds a whole number.
- `LINE_WIDTH = 78` is the width of our terminal banner and menus.

Why use constants? If we later want an 80-character menu, we change one number instead of hunting
for every `78` in the file. Constants also prevent accidental changes.

### 4.5 The display helper functions

#### `printLine`

```cpp
void printLine(char symbol = '=', int length = LINE_WIDTH) {
    cout << string(length, symbol) << '\n';
}
```

- `void` means the function returns nothing.
- `printLine` is the function name.
- `char symbol` is a single character, default `'='`.
- `int length` is the number of characters, default `LINE_WIDTH` (78).
- `string(length, symbol)` creates text by repeating the symbol.
- `'\n'` moves the cursor to the next line.

Default arguments mean we can call it three ways:

```cpp
printLine();          // 78 '=' characters
printLine('-');       // 78 '-' characters
printLine('-', 40);   // 40 '-' characters
```

#### `printCentered`

```cpp
void printCentered(const string& text) {
    int padding = (LINE_WIDTH - static_cast<int>(text.length())) / 2;
    if (padding < 0) {
        padding = 0;
    }
    cout << string(padding, ' ') << text << '\n';
}
```

This function prints text in the middle of the 78-character line.

- `text.length()` returns how many characters the text has.
- `static_cast<int>(...)` converts the length to an `int`, so the subtraction works cleanly.
- `(LINE_WIDTH - length) / 2` calculates the left margin.
- If the text is longer than 78 characters, `padding` would become negative, so we clamp it to 0.
- `string(padding, ' ')` creates the spaces.
- `const string&` passes the text without copying it. The `&` means “reference”.

Example: a 30-character title on a 78-character line:

```text
padding = (78 - 30) / 2 = 24
24 spaces + title
```

#### `printBanner`

```cpp
void printBanner() {
    printLine();
    printCentered(PROJECT_TITLE);
    printCentered(PROJECT_VERSION);
    printLine();

    cout << " Course   : Fundamentals of Computer Programming\n";
    ...
}
```

This calls the helpers to draw the top of the screen, then prints the course, section, and team.

#### `printMenu`

```cpp
void printMenu() {
    printLine('-');
    cout << " MAIN MENU\n";
    printLine('-');
    cout << "  1. Quick estimate                 (coming soon)\n";
    ...
}
```

This only prints text. Each future menu number has a placeholder message for now.

### 4.6 The `main` function

Every C++ program starts at `main`.

```cpp
int main() {
    printBanner();
    ...
    return 0;
}
```

- `int main()` returns an integer to the operating system.
- `return 0;` means “program finished successfully”.
- A non-zero return value usually means an error.

Inside `main`:

```cpp
int choice = -1;
while (choice != 0) {
    cout << " Enter choice: ";

    if (!(cin >> choice)) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << " Please enter a valid number.\n\n";
        continue;
    }

    if (choice == 0) {
        cout << "\n Goodbye!\n";
    } else if (choice >= 1 && choice <= 9) {
        cout << " Option " << choice << " is not implemented yet...\n\n";
    } else {
        cout << " Invalid choice. Enter 0 to exit.\n\n";
    }
}
```

What each part does:

- `int choice = -1;` creates a variable that stores the user's menu choice.
- `while (choice != 0)` repeats the menu until the user chooses 0.
- `cin >> choice` reads a number from the keyboard.
- `if (!(cin >> choice))` checks whether reading failed. This happens if the user types letters.
- `cin.clear();` removes the error flag.
- `cin.ignore(10000, '\n');` throws away the bad input so the loop does not get stuck.
- `continue;` jumps back to the start of the loop.
- `if / else if / else` chooses what to do for 0, 1–9, or anything else.
- `&&` means “and”. Both conditions must be true.

### 4.7 Building the program

The command was:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic solar_estimator.cpp -o solar_estimator
```

| Part | Meaning |
|---|---|
| `g++` | the C++ compiler |
| `-std=c++17` | use the C++17 language standard |
| `-Wall` | show common warnings |
| `-Wextra` | show extra warnings |
| `-pedantic` | warn about non-standard code |
| `solar_estimator.cpp` | the source file to compile |
| `-o solar_estimator` | name of the output program |

A **compiler** translates human-readable C++ into machine instructions. The result is an
**executable**. With zero warnings, we know the skeleton follows the language rules cleanly.

### 4.8 Running the program

```bash
./solar_estimator
```

Output:

```text
==============================================================================
                       SOLAR PANEL EFFICIENCY ESTIMATOR
                           v0.1 - Project Skeleton
==============================================================================
 Course   : Fundamentals of Computer Programming
 Section  : BSAI-3A
 Team     : Hamail Ahmad (585160), Manahil Fatima (593296), Zaib Fatima (612199)
==============================================================================

 Project skeleton is ready.
 The calculator will be built one step at a time.

------------------------------------------------------------------------------
 MAIN MENU
------------------------------------------------------------------------------
  1. Quick estimate                 (coming soon)
  ...
  0. Exit
------------------------------------------------------------------------------
 Enter choice:
```

Selecting `1` prints “not implemented yet”; selecting `0` exits.

### 4.9 Git

Git is a version-control tool. It records snapshots of the project so we can go back if something
breaks.

- A **repository** (repo) is the project folder tracked by Git.
- A **commit** is a saved snapshot with a message.
- `main` is the name of our main branch.

Commands used:

```bash
git init -b main
git add .
git commit -m "Step 1: create project skeleton"
```

The first commit was `7b9d39f`. From now on, each step ends with a commit, so the GitHub history
shows steady progress.

### 4.10 What we learned in Step 1

- How a C++ program is structured.
- How to print formatted text with functions.
- How to read and validate integer input.
- How a `while` loop keeps a menu running.
- How to compile with warnings enabled.
- How to record work with Git.

---

## 5. Step 2 — build and run scripts

**Date:** Saturday, 12 December 2026  
**Goal:** turn the long compile and run commands into two simple scripts.

### 5.1 Why we added these files

Without a build script, every test requires this long command:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic solar_estimator.cpp -o solar_estimator
```

It is easy to mistype a flag, forget a file, or compile the wrong version. A script stores the
command once and runs it the same way every time.

| Script | What it does | Why it exists |
|---|---|---|
| `build.sh` | compiles `solar_estimator.cpp` | one correct, repeatable build command |
| `run.sh` | starts the compiled program | no need to remember the binary path |

These are **Bash scripts**, not C++ files. They do not change the calculator; they only automate
terminal commands.

> On Windows, you do not need these scripts. Open `solar_estimator.cpp` in Code::Blocks or Visual
> Studio and press **Build & Run**. The same source file works there.

### 5.2 The folder now

```text
FoCP-Solar-Panel-Efficiency-Estimator/
├── .gitignore
├── README.md
├── solar_estimator.cpp      the C++ source
├── solar_estimator           compiled binary (ignored by Git)
├── build.sh                  compile with one command
├── run.sh                    run with one command
├── docs/
│   ├── EXPLANATION.md
│   └── screenshots/
└── web/
```

### 5.3 `build.sh` explained

#### The first line

```bash
#!/usr/bin/env bash
```

This is called a **shebang**. It tells Linux to run the file with Bash. `/usr/bin/env` finds
`bash` wherever it is installed, which makes the script portable.

#### Fail-fast settings

```bash
set -euo pipefail
```

| Option | Meaning |
|---|---|
| `-e` | stop immediately if any command fails |
| `-u` | stop if we use an undefined variable |
| `-o pipefail` | a pipeline fails if any part of it fails |

This prevents the script from printing “success” after a failed compile.

#### Finding the project folder

```bash
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
```

- `BASH_SOURCE[0]` is the path of this script.
- `dirname` extracts its folder.
- `cd` moves into that folder.
- `pwd` prints the absolute path.

The result is stored in `PROJECT_DIR`. This means you can run the script from anywhere:

```bash
./build.sh
# or
/home/zaib/Desktop/UNIVERSITY/FoCP-Solar-Panel-Efficiency-Estimator/build.sh
```

Both work.

#### The compiler flags

```bash
FLAGS=(-std=c++17 -Wall -Wextra -pedantic)
```

This is a Bash **array**. Later, `"${FLAGS[@]}"` expands it into separate arguments. Using an
array avoids quoting problems.

#### The normal compiler branch

```bash
if command -v g++ >/dev/null 2>&1; then
    g++ "${FLAGS[@]}" "$SOURCE_FILE" -o "$OUTPUT_FILE"
```

- `command -v g++` checks whether `g++` exists.
- `>/dev/null 2>&1` hides the path output.
- If found, compile normally.

This is the branch most teammates will use.

#### The Flatpak fallback

```bash
elif command -v flatpak-spawn >/dev/null 2>&1; then
```

This laptop runs the editor inside a **Flatpak sandbox**. The sandbox does not include `g++`, but
the real Fedora system outside it has the Flatpak **SDK**, which includes a C++ compiler.

The script:

1. Uses `flatpak-spawn --host` to run a command on the real Fedora host.
2. Finds the newest SDK folder.
3. Uses `bwrap` to create a tiny temporary environment.
4. Mounts the project at `/work` (writable).
5. Mounts the SDK at `/usr` (read-only).
6. Runs `/usr/bin/g++` inside that environment.

The important `bwrap` options:

| Option | Meaning |
|---|---|
| `--bind "$PROJECT_DIR" /work` | the project folder is visible and writable |
| `--chdir /work` | start inside the project |
| `--ro-bind "$SDK_DIR" /usr` | compiler and libraries are visible, read-only |
| `--proc /proc` | provides the process filesystem the compiler expects |
| `--dev /dev` | provides basic device files |

This is advanced environment handling. It does **not** affect the solar code, and a normal Fedora
machine with `g++` installed will never use it.

#### The final check

```bash
if [[ ! -x "$OUTPUT_FILE" ]]; then
    echo "Error: the build finished but $OUTPUT_FILE was not created." >&2
    exit 1
fi
```

`-x` checks that the output exists and is executable. If not, the script fails loudly instead of
letting you run an old binary by mistake.

### 5.4 `run.sh` explained

```bash
if [[ ! -x "$BINARY" ]]; then
    echo "Program not found. Build it first:" >&2
    echo "  ./build.sh" >&2
    exit 1
fi
```

Before running, the script checks that the program exists. The error message tells the user exactly
what to do next.

```bash
cd "$PROJECT_DIR"
exec "$BINARY" "$@"
```

- `cd` ensures that files such as `weather_monthly.csv` and saved reports are found relative to the
  project folder.
- `exec` replaces the script process with the program, so keyboard input, Ctrl+C, and the exit code
  behave normally.
- `"$@"` forwards any extra arguments. Later we can add `./run.sh --server` for the web version
  without changing how the basic command works.

### 5.5 How to use it

```bash
./build.sh
./run.sh
```

If a copied file loses its executable permission:

```bash
chmod +x build.sh run.sh
```

Current output:

```text
==============================================
 Building Solar Panel Efficiency Estimator
==============================================
Compiler : Flatpak SDK (host fallback)
----------------------------------------------
Build successful: .../solar_estimator
Run it with:      ./run.sh
```

Then the menu from Step 1 appears.

### 5.6 Test result

- `./build.sh` completed with **zero compiler warnings**.
- `./run.sh` displayed the banner and menu.
- Option `1` correctly reported “not implemented yet”.
- Option `0` exited cleanly.

### 5.7 What we learned

- How to automate a long compiler command.
- How to make a script fail safely with `set -euo pipefail`.
- How to find the script's own folder so it works from anywhere.
- How to detect the available compiler and fall back when needed.
- How to pass future command-line options with `"$@"`.

---

## 6. Step 4 — data structures and menu

**Date:** Saturday, 12 December 2026  
**Goal:** replace the placeholder skeleton with real data structures, all city data, input helpers,
and a working menu.

### 6.1 Step 3 recap

Step 3 was documentation only: it created [`FORMULAS.md`](FORMULAS.md), the short formula
reference. Step 4 is the first real code expansion since the original skeleton.

### 6.2 Why we need structures

Before Step 4, the program could only print text. It had no way to store a city, a panel
configuration, or a result.

We could use separate variables:

```cpp
string city1Name;
double city1Latitude;
double city1January;
double city1February;
// ... this gets out of control quickly
```

A **struct** groups related values under one name. It is like a form with labelled fields. This
keeps the program organised and prevents us from mixing up values.

### 6.3 The `CityProfile` struct

```cpp
struct CityProfile {
    string name;
    double latitude;
    double monthlySun[NUM_MONTHS];
    double annualSun;
};
```

| Field | Meaning |
|---|---|
| `name` | city name shown in the menu |
| `latitude` | used by the tilt formula |
| `monthlySun[12]` | peak sun hours for January to December |
| `annualSun` | average peak sun hours per day, used for a quick estimate |

`monthlySun` is an **array inside a struct**. Each city carries its own twelve values.

### 6.4 The `PanelConfig` struct

```cpp
struct PanelConfig {
    string name;
    double panelWatts;
    int panelCount;
    double tilt;
    int orientationIndex;
};
```

| Field | Meaning |
|---|---|
| `name` | label for this configuration, for example “Rooftop A” |
| `panelWatts` | rated watts of one panel |
| `panelCount` | number of panels |
| `tilt` | panel angle in degrees |
| `orientationIndex` | 0–7, pointing into the orientation arrays |

`orientationIndex` is a number instead of a string so the program can look up both the display
name and the correction factor with the same index.

### 6.5 The `Result` struct

```cpp
struct Result {
    PanelConfig config;
    double dailyKWh;
    double monthlyKWh[NUM_MONTHS];
    double annualKWh;
    double performance;
};
```

This stores everything calculated for one configuration:

- a copy of the configuration that produced the result,
- daily energy,
- all twelve monthly values,
- yearly total,
- performance ratio as a percentage.

Step 5 will write the functions that fill these fields. Step 6 will print them.

### 6.6 All eight cities in one array

```cpp
const CityProfile CITIES[NUM_CITIES] = {
    {"Karachi", 24.8607, {4.51, 5.04, ...}, 5.38},
    ...
};
```

Explanation:

- `CityProfile CITIES[NUM_CITIES]` is an **array of structs**.
- `const` means the reference data cannot be changed while the program runs.
- The inner braces `{4.51, 5.04, ...}` initialise the twelve-element `monthlySun` array.
- `NUM_CITIES` is 8, so the compiler expects exactly eight entries.

The eight cities are:

```text
Karachi, Lahore, Islamabad, Quetta, Peshawar, Bagh (AJK), Multan, Faisalabad
```

The full monthly table is in [`FORMULAS.md`](FORMULAS.md#7-reference-data--eight-pakistani-cities).

### 6.7 Orientation, weather, and month tables

Three more sets of reference data are stored as `const` arrays:

```cpp
const string ORIENTATION_NAMES[8] = {...};
const double ORIENTATION_FACTORS[8] = {...};

const string WEATHER_NAMES[5] = {...};
const double WEATHER_FACTORS[5] = {...};

const string MONTH_NAMES[12] = {...};
const int MONTH_DAYS[12] = {...};
```

The orientation arrays are **parallel**: index 0 is South in both arrays, index 1 is Southeast in
both, and so on. That is why `PanelConfig` only needs to store `orientationIndex`.

### 6.8 Input helpers

The program now has four reusable input functions.

#### `clearInputLine`

```cpp
void clearInputLine() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}
```

- `cin.clear()` removes any error flag.
- `cin.ignore(...)` throws away the rest of the current line.
- `numeric_limits<streamsize>::max()` means “ignore as many characters as needed”.

This prevents bad input from getting stuck in the buffer and breaking the next prompt.

#### `readInt`

```cpp
int readInt(const string& prompt, int minValue, int maxValue) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            if (value >= minValue && value <= maxValue) {
                return value;
            }
            cout << " Please enter a number between ...";
        } else {
            cout << " That is not a number. Please try again.\n";
            clearInputLine();
        }
    }
}
```

It keeps asking until the user enters a whole number inside the allowed range. This is how the
menu rejects `99` or `abc`.

#### `readDouble`

The same pattern for decimal values. It will be used for panel watts, tilt angles, and tariff
values in later steps.

#### `waitForEnter`

```cpp
void waitForEnter() {
    cout << "\n Press Enter to return to the menu...";
    clearInputLine();
    cin.get();
    cout << '\n';
}
```

The menu choice leaves a newline in the input buffer. `clearInputLine()` removes it, then
`cin.get()` waits for the user to press Enter. The final newline keeps the next menu from starting
on the same line.

### 6.9 A real menu with dispatch

The menu is printed by `printMenu()`. The choice is read with `readInt(" Enter choice: ", 0, 9)`.

A `switch` sends the choice to the correct feature function:

```cpp
switch (choice) {
    case 1: runQuickEstimate(); break;
    case 2: runComparison(); break;
    // ...
    case 0: cout << "\n Goodbye!\n"; break;
}
```

Each feature currently calls `showPlaceholder()`:

```cpp
void runQuickEstimate() {
    showPlaceholder("QUICK ESTIMATE", "Step 6");
}
```

Why separate functions?

- Step 6 can replace the body of `runQuickEstimate()` without touching the menu.
- Step 7 can replace `runComparison()`.
- The menu structure stays stable while features are added one by one.

### 6.10 Program output

At startup the program reports what it loaded:

```text
 Data loaded: 8 cities, 8 orientations, 5 weather presets, 10 configuration slots.
 The real menu is active. Calculations will be added in Step 5.
```

Choosing option 1 shows:

```text
==============================================================================
 QUICK ESTIMATE
==============================================================================

 This feature is planned for Step 6.
 Step 4 prepared the data structures, city data, and menu only.

 Press Enter to return to the menu...
```

### 6.11 Test results

- `./build.sh` completed with **zero warnings**.
- The banner reported **8 cities, 8 orientations, 5 weather presets**.
- Menu options 1–9 each opened the correct placeholder screen.
- Typing `abc` printed “That is not a number” and re-prompted.
- Typing `99` printed the allowed range and re-prompted.
- Option `0` exited cleanly.
- Pressing Enter returned to the menu without leaving text on the same line.

### 6.12 What we learned

- How to group related data with `struct`.
- How to create an array of structs with nested initialisation.
- Why reference data should be `const`.
- How parallel arrays link names to factors through an index.
- How to validate integer and decimal input safely.
- How a `switch` dispatches menu choices to separate feature functions.
- How to build a program one layer at a time without rewriting everything.

---

## 7. Step 5 — calculation engine

**Date:** Saturday, 12 December 2026  
**Goal:** turn the formulas from the reference sheet into tested C++ functions.

### 7.1 The calculation pipeline

The engine follows one clear path:

```text
PanelConfig + CityProfile
        │
        ├── system size in kW
        ├── tilt factor
        ├── orientation factor
        ├── performance ratio
        │
        ▼
   daily kWh ──► monthly kWh[12] ──► yearly kWh
```

Every formula lives in a small function. The menu does not contain any mathematics; it only calls
these functions.

### 7.2 New constants

```cpp
const double PI = 3.14159265358979323846;
const double SYSTEM_DERATE = 0.85;
```

`PI` converts degrees to radians because C++'s `cos()` expects radians:

```text
radians = degrees × PI / 180
```

`SYSTEM_DERATE` is the default performance ratio: 85% of ideal output.

### 7.3 System size

```cpp
double systemSizeKW(const PanelConfig& config) {
    return config.panelWatts * config.panelCount / 1000.0;
}
```

Example: `550 × 10 / 1000 = 5.5 kW`.

The `const PanelConfig&` parameter passes the configuration without copying it. The `&` means
reference; `const` promises the function will not modify it.

### 7.4 Tilt factor

```cpp
double tiltFactorFor(double tilt, double latitude) {
    double optimalTilt = fabs(latitude);
    double difference = tilt - optimalTilt;
    double radians = difference * PI / 180.0;
    double factor = cos(radians);

    if (factor < 0.0) factor = 0.0;
    if (factor > 1.0) factor = 1.0;

    return factor;
}
```

- `fabs(latitude)` takes the absolute value.
- `difference` is how far the panel is from the best fixed tilt.
- `cos()` converts that angular difference into a 0–1 factor.
- The two `if` statements clamp the result.

For Islamabad at 34°:

```text
difference = 34 − 33.6844 = 0.3156°
factor = cos(0.3156°) ≈ 0.999985
```

### 7.5 Orientation and weather factors

```cpp
double orientationFactorFor(int orientationIndex) {
    if (orientationIndex < 0 || orientationIndex >= NUM_ORIENTATIONS) {
        return 0.0;
    }
    return ORIENTATION_FACTORS[orientationIndex];
}

double weatherFactorFor(int weatherIndex) {
    if (weatherIndex < 0 || weatherIndex >= NUM_WEATHER) {
        return 1.0;
    }
    return WEATHER_FACTORS[weatherIndex];
}
```

The bounds checks prevent an invalid index from reading outside the array.

`weatherFactorFor` is not used in city-profile mode because the city sun hours already include
cloud effects. It will be used for manual weather mode later.

### 7.6 Daily energy

```cpp
double calculateDaily(const PanelConfig& config, double latitude,
                      double sunHours, double weatherFactor = 1.0) {
    return systemSizeKW(config)
         * sunHours
         * tiltFactorFor(config.tilt, latitude)
         * orientationFactorFor(config.orientationIndex)
         * weatherFactor
         * SYSTEM_DERATE;
}
```

The default `weatherFactor = 1.0` means “no extra weather reduction”. City profiles use the
default; manual mode will pass the selected weather factor explicitly.

Example for Islamabad, 5.5 kW, 34°, South:

```text
5.5 × 4.64 × 1.00 × 1.00 × 1.00 × 0.85 = 21.69 kWh/day
```

### 7.7 Monthly energy

```cpp
double calculateMonthly(const PanelConfig& config, const CityProfile& city,
                        int monthIndex) {
    if (monthIndex < 0 || monthIndex >= NUM_MONTHS) {
        return 0.0;
    }
    return calculateDaily(config, city.latitude, city.monthlySun[monthIndex])
         * MONTH_DAYS[monthIndex];
}
```

Each month uses its own sun hours and its own number of days. January uses 3.01 h/day × 31 days;
May uses 6.08 h/day × 31 days.

### 7.8 Yearly energy

```cpp
double calculateAnnual(const PanelConfig& config, const CityProfile& city) {
    double total = 0.0;

    for (int month = 0; month < NUM_MONTHS; ++month) {
        total += calculateMonthly(config, city, month);
    }

    return total;
}
```

The `for` loop visits all twelve months and adds each monthly value to `total`.

### 7.9 Filling a `Result`

```cpp
void calculateResult(Result& result, const PanelConfig& config,
                     const CityProfile& city) {
    result.config = config;
    result.dailyKWh = calculateDaily(config, city.latitude, city.annualSun);
    result.annualKWh = 0.0;

    for (int month = 0; month < NUM_MONTHS; ++month) {
        result.monthlyKWh[month] = calculateMonthly(config, city, month);
        result.annualKWh += result.monthlyKWh[month];
    }

    double idealDaily = systemSizeKW(config) * city.annualSun;
    result.performance = (idealDaily > 0.0)
        ? (result.dailyKWh / idealDaily) * 100.0
        : 0.0;
}
```

This one function fills every field of the `Result` structure:

- a copy of the configuration,
- daily energy from the annual average sun hours,
- all twelve monthly values,
- the yearly total,
- the performance percentage.

The ternary operator `condition ? valueIfTrue : valueIfFalse` avoids dividing by zero.

### 7.10 Self-test mode

The program now accepts a command-line flag:

```bash
./run.sh --test
```

`main` checks the argument before printing the menu:

```cpp
int main(int argc, char* argv[]) {
    if (argc > 1 && string(argv[1]) == "--test") {
        return runEngineTests();
    }
    // normal menu...
}
```

The self-test runs the three parity vectors from
[`FORMULAS.md`](FORMULAS.md#9-parity-test-vectors--c-and-web-must-match):

| Test | Tilt | Direction | Expected daily | Expected annual | Result |
|---|---:|---|---:|---:|---|
| 1 | 34° | South | 21.69 kWh | 7,926.30 kWh | **PASS** |
| 2 | 0° | South | 18.05 kWh | 6,595.61 kWh | **PASS** |
| 3 | 34° | East | 17.35 kWh | 6,341.04 kWh | **PASS** |

Actual output:

```text
==============================================================================
 CALCULATION ENGINE SELF-TEST
==============================================================================
 City    : Islamabad
 System  : 550 W x 10 = 5.5 kW
 Derate  : 0.85
------------------------------------------------------------------------------
 Test 1: 34 deg, South
   Daily  : 21.69 kWh  (expected 21.69)
   Annual : 7926.30 kWh  (expected 7926.30)
   Status : PASS
...
 Result: 3 of 3 tests passed.
==============================================================================
```

The function returns `0` when all three pass and `1` when any test fails. That makes it usable as
an automated check.

### 7.11 Why the self-test matters

At the time of Step 5, the menu screens were still placeholders. Without the self-test, we would
have no way to know whether the engine was correct until the screens were connected.

The self-test gives us:

- a repeatable correctness check,
- protection against accidentally changing a formula later,
- the exact same test values the web app must reproduce,
- a quick demonstration for the viva.

### 7.12 What we learned

- How to translate a formula into a small C++ function.
- Why parameters are passed by `const` reference.
- How degrees are converted to radians for `cos()`.
- How to clamp a factor to a valid range.
- How to build monthly and yearly totals with loops.
- How to fill a struct through a reference parameter.
- How to add a command-line test mode without disturbing the menu.
- Why automated tests are useful even in a small course project.

---

## 8. Step 6 — quick estimate screen

**Date:** Saturday, 12 December 2026  
**Goal:** connect the tested engine to the first real user interface.

### 8.1 What the screen does

```text
Select one of 8 cities
        │
        ▼
Enter panel watts, panel count, tilt, and orientation
        │
        ▼
calculateResult() fills a Result
        │
        ▼
Display daily, monthly average, and yearly kWh
        │
        ▼
Save the result as the latest analysis
```

This is the first menu option that actually calculates and shows numbers.

### 8.2 The `Analysis` struct

The program now keeps a small memory of the latest calculation:

```cpp
struct Analysis {
    Result results[MAX_CONFIGS];
    int count;
    CityProfile city;
    bool valid;
};
```

- `results` can hold up to 10 configurations for the comparison screen in Step 7.
- `count` says how many slots are filled.
- `city` remembers the selected location.
- `valid` says whether a calculation has been performed yet.

`main` creates one `Analysis` object and passes it to the quick estimate:

```cpp
Analysis analysis;
analysis.count = 0;
analysis.valid = false;
...
case 1: runQuickEstimate(analysis); break;
```

This avoids global variables. Later screens receive the same object by reference.

### 8.3 The `formatDouble` helper

```cpp
string formatDouble(double value, int decimals) {
    ostringstream output;
    output << fixed << setprecision(decimals) << value;
    return output.str();
}
```

- `ostringstream` builds a string instead of printing immediately.
- `fixed` and `setprecision` control the number of decimal places.
- The function returns the formatted text.

Why not just use `cout << fixed << setprecision(2)` everywhere? Because formatting flags stay active
and can affect the next screen. This helper keeps each number independent.

Examples:

```cpp
formatDouble(21.6934, 2)   // "21.69"
formatDouble(5.5, 2)       // "5.50"
formatDouble(550.0, 0)     // "550"
```

### 8.4 City selection

```cpp
int selectCity() {
    for (int i = 0; i < NUM_CITIES; ++i) {
        cout << "  " << (i + 1) << ". " << CITIES[i].name
             << " ... " << CITIES[i].annualSun << " h/day\n";
    }
    return readInt(" Select city: ", 1, NUM_CITIES) - 1;
}
```

The user sees numbers 1–8. The program subtracts 1 because C++ arrays start at index 0.

The display includes latitude and the annual average sun hours, so the user can compare cities
before choosing.

### 8.5 Orientation selection

```cpp
int selectOrientation() {
    for (int i = 0; i < NUM_ORIENTATIONS; ++i) {
        cout << "  " << (i + 1) << ". " << ORIENTATION_NAMES[i]
             << " factor " << ORIENTATION_FACTORS[i] << "\n";
    }
    return readInt(" Select orientation: ", 1, NUM_ORIENTATIONS) - 1;
}
```

Again, the menu is 1-based and the array is 0-based. The `- 1` converts between them.

### 8.6 Collecting the configuration

The screen asks four values:

| Input | Allowed range | Why |
|---|---|---|
| Panel wattage | 50–1000 W | covers small portable panels to large residential panels |
| Panel count | 1–100 | prevents impossible systems |
| Tilt | 0–90° | a panel cannot be tilted below flat or past vertical |
| Orientation | 1–8 | eight compass directions |

The values are stored in a `PanelConfig`:

```cpp
PanelConfig config;
config.name = "Quick estimate";
config.panelWatts = panelWatts;
config.panelCount = panelCount;
config.tilt = tilt;
config.orientationIndex = orientationIndex;
```

Then one engine call does all the mathematics:

```cpp
Result result;
calculateResult(result, config, city);
```

### 8.7 Saving the result

```cpp
analysis.city = city;
analysis.results[0] = result;
analysis.count = 1;
analysis.valid = true;
```

This is important for later steps:

- Step 7 can compare this result with new configurations.
- Step 8 can reuse the city and configuration for monthly tables and tilt optimization.
- Step 9 can save the analysis to a report file.

### 8.8 Reading the output

Example for Islamabad, 550 W × 10, 34°, South:

```text
==============================================================================
 QUICK ESTIMATE RESULT
==============================================================================
 City             : Islamabad
 Latitude         : 33.68 degrees
 Sun hours        : 4.64 h/day (annual average, weather included)
------------------------------------------------------------------------------
 Panels           : 550 W x 10
 System size      : 5.50 kW
 Tilt             : 34.0 degrees (factor 1.00)
 Orientation      : South (factor 1.00)
 Performance      : 85.00 %
------------------------------------------------------------------------------
 Daily output     : 21.69 kWh/day
 Monthly average  : 660.52 kWh/month
 Yearly output    : 7926.30 kWh/year
==============================================================================
```

`Monthly average` is the yearly total divided by 12. It is not a real month; the exact monthly
table is added in Step 8.

### 8.9 Why there is no weather question yet

The selected city profile already comes from real radiation data, which includes clouds, haze, and
rain. Asking for weather again in city mode would count the same loss twice.

Manual sunlight hours with a weather factor will be added as a separate mode later.

### 8.10 Test results

The quick estimate was tested with the same vectors as the engine self-test.

**Test 1 — Islamabad, 550 W × 10, 34°, South:**

```text
Daily  : 21.69 kWh
Yearly : 7926.30 kWh
Performance : 85.00 %
```

**Test 2 — same system, 0° flat, South:**

```text
Tilt factor : 0.83
Daily       : 18.05 kWh
Yearly      : 6595.61 kWh
Performance : 70.73 %
```

**Test 3 — invalid inputs:**

- City `9` was rejected with “enter a number between 1 and 8”.
- Panel wattage `2000` was rejected with “enter a value between 50 and 1000”.
- Valid values were then accepted, and the result was correct.
- Pressing Enter returned to the menu cleanly.
- Build completed with **zero warnings**.

### 8.11 What we learned

- How to connect a calculation engine to a user interface.
- Why array indexes are one less than menu numbers.
- How to store and reuse the latest result with a struct.
- Why formatting helpers prevent output bugs.
- How range validation protects the calculation from impossible values.
- Why city-profile mode does not ask for weather separately.

---

## 9. Step 7 — configuration comparison

**Date:** Saturday, 12 December 2026  
**Goal:** calculate several panel setups for one city, rank them, and identify the best.

### 9.1 What the screen does

```text
Choose one city
        │
        ▼
Enter how many configurations (2–10)
        │
        ▼
For each configuration: name, watts, panels, tilt, orientation
        │
        ▼
calculateResult() for every configuration
        │
        ▼
Sort from highest yearly output to lowest
        │
        ▼
Show ranked table + bar chart + best setup
```

The quick estimate handles one configuration. Comparison handles up to ten and answers:

> “Which of these setups produces the most energy?”

### 9.2 Reusing the `Analysis` struct

The comparison fills the array that was prepared in Step 6:

```cpp
struct Analysis {
    Result results[MAX_CONFIGS];   // 10 slots
    int count;
    CityProfile city;
    bool valid;
};
```

After the comparison:

- `results[0]` is the best configuration,
- `results[1]` is second best,
- `count` is how many were compared,
- `city` is the location used,
- `valid` is true.

The result is kept in memory, so Step 8 can reuse the same city and best configuration.

### 9.3 Reading configuration names

The program now has a `readLine` helper:

```cpp
string readLine(const string& prompt) {
    cout << prompt;
    string value;
    getline(cin, value);
    return value;
}
```

`getline` reads spaces, so names like `Large 700W x 6` work correctly.

Before calling it, the comparison screen calls `clearInputLine()` because the previous input used
`cin >>`, which leaves a newline in the buffer. Without clearing, `getline` would read an empty line
immediately.

If the user presses Enter without typing a name:

```cpp
config.name = name.empty() ? ("Config " + to_string(i + 1)) : name;
```

The ternary operator gives a default name such as `Config 1`.

### 9.4 Reusing the panel input helper

The prompt sequence is now in one function:

```cpp
void readPanelValues(PanelConfig& config) {
    config.panelWatts = readDouble(" Panel wattage (W, 50-1000): ", 50.0, 1000.0);
    config.panelCount = readInt(" Number of panels (1-100): ", 1, 100);
    config.tilt = readDouble(" Tilt angle (0-90 degrees): ", 0.0, 90.0);
    config.orientationIndex = selectOrientation();
}
```

Both the quick estimate and the comparison use it. If we change a range or a prompt, we change it
in one place only.

### 9.5 Collecting the configurations

The user chooses how many setups to compare:

```cpp
int count = readInt(" How many configurations (2-10): ", 2, MAX_CONFIGS);
```

The loop then collects each one:

```cpp
for (int i = 0; i < count; ++i) {
    // read name and panel values
    calculateResult(analysis.results[i], config, city);
}
```

After each calculation, the screen prints the yearly output immediately, so the user can catch a
mistake before entering the remaining setups.

### 9.6 Sorting the results

The table is ranked with a **bubble sort**:

```cpp
for (int i = 0; i < count - 1; ++i) {
    for (int j = 0; j < count - i - 1; ++j) {
        if (results[j].annualKWh < results[j + 1].annualKWh) {
            Result temp = results[j];
            results[j] = results[j + 1];
            results[j + 1] = temp;
        }
    }
}
```

- The outer loop repeats the passes.
- The inner loop compares neighbouring results.
- If the left result is smaller, the two are swapped.
- After all passes, the largest value is at index 0.

This is not the fastest sorting algorithm, but it is easy to read, easy to explain, and more than
fast enough for ten configurations.

### 9.7 The ranked table

```text
------------------------------------------------------------------------------
Rank Configuration           kW   Tilt  Direction      Daily     Yearly    Perf
------------------------------------------------------------------------------
1    Large 700W x 6        4.20   34.0  South          16.56    6052.81   85.0%
2    Standard 550W x 4     2.20   34.0  South           8.68    3170.52   85.0%
3    Flat 550W x 4         2.20    0.0  South           7.22    2638.24   70.7%
4    East 550W x 4         2.20   34.0  East            6.94    2536.41   68.0%
5    Budget 550W x 2       1.10   34.0  South           4.34    1585.26   85.0%
------------------------------------------------------------------------------
```

The columns are built with `setw`, `left`, and `right`. Long names are shortened to 17 characters
so they do not push the numbers out of alignment.

The table shows:

- rank,
- configuration name,
- system size,
- tilt,
- direction,
- daily output,
- yearly output,
- performance.

### 9.8 The bar chart

Below the table, each configuration gets a relative bar:

```text
 ANNUAL OUTPUT CHART
------------------------------------------------------------------------------
 Large 700W x 6     | #################################### 6053 kWh
 Standard 550W x 4  | ################## 3171 kWh
 Flat 550W x 4      | ############### 2638 kWh
 East 550W x 4      | ############### 2536 kWh
 Budget 550W x 2    | ######### 1585 kWh
------------------------------------------------------------------------------
```

The best result gets **36 characters**. Every other bar is scaled:

```text
barLength = annual kWh / best annual kWh × 36
```

This makes the differences visible without needing a graphics library.

### 9.9 The best configuration

After sorting, the winner is simply the first result:

```cpp
analysis.results[0]
```

The screen prints:

```text
Best configuration: Large 700W x 6 (6052.81 kWh/year)
```

It also reminds the user that the highest output is not automatically the best **value**:

> “The best setup has the highest yearly output, not necessarily the lowest cost.”

Cost comparison can be added later.

### 9.10 Test results

Five Islamabad configurations were compared:

| Rank | Configuration | kW | Tilt | Direction | Daily kWh | Yearly kWh | Perf |
|---:|---|---:|---:|---|---:|---:|---:|
| 1 | Large 700W × 6 | 4.20 | 34° | South | 16.56 | 6,052.81 | 85.0% |
| 2 | Standard 550W × 4 | 2.20 | 34° | South | 8.68 | 3,170.52 | 85.0% |
| 3 | Flat 550W × 4 | 2.20 | 0° | South | 7.22 | 2,638.24 | 70.7% |
| 4 | East 550W × 4 | 2.20 | 34° | East | 6.94 | 2,536.41 | 68.0% |
| 5 | Budget 550W × 2 | 1.10 | 34° | South | 4.34 | 1,585.26 | 85.0% |

Checks:

- The largest system ranked first.
- Flat and east-facing systems lost output as expected.
- Entering only one configuration was rejected; the minimum is two.
- Blank names produced `Config 1`, `Config 2`, and so on.
- The build completed with **zero warnings**.

### 9.11 What we learned

- How to reuse one struct to store a whole analysis.
- How to read text containing spaces with `getline`.
- Why input buffers must be cleared when mixing `cin >>` and `getline`.
- How to collect several records into an array.
- How bubble sort ranks results from highest to lowest.
- How to format a readable comparison table.
- How to draw a relative bar chart with plain characters.
- Why “best output” and “best value” are different questions.

---

## 10. Step 8 — monthly, tilt, and orientation analysis

**Date:** Saturday, 12 December 2026  
**Goal:** turn the stored analysis into three deeper reports.

### 10.1 Sharing the latest analysis

All three screens use the result saved by Quick Estimate or Comparison. A helper checks that
something exists:

```cpp
bool requireAnalysis(const Analysis& analysis) {
    if (analysis.valid && analysis.count > 0) {
        return true;
    }
    printLine();
    cout << " NO ANALYSIS AVAILABLE\n";
    cout << " Run Quick Estimate (menu 1) or Compare Configurations (menu 2) first.\n";
    waitForEnter();
    return false;
}
```

If no analysis exists, the screen explains what to do instead of crashing or printing zeroes.

When an analysis exists, `printAnalysisHeader` shows the city, configuration, system size, tilt,
and direction at the top of every report.

### 10.2 The 12-month simulation

The monthly table uses the values already stored in `Result`:

```cpp
result.monthlyKWh[month]
```

Each row shows:

- month name,
- that month's sun hours,
- number of days,
- monthly kWh,
- a bar scaled to the strongest month.

Example for Islamabad, 5.5 kW, 34°, South:

```text
Month        Sun h  Days   Monthly kWh   Bar
------------------------------------------------------------------------------
January       3.01    31         436.2   ##############
February      3.59    28         469.9   ###############
March         4.94    31         715.9   ########################
April         6.05    30         848.5   ############################
May           6.08    31         881.1   ##############################
June          6.15    30         862.5   #############################
July          5.23    31         757.9   #########################
August        5.26    31         762.3   #########################
September     5.10    30         715.3   ########################
October       4.28    31         620.3   #####################
November      3.45    30         483.9   ################
December      2.57    31         372.5   ############
------------------------------------------------------------------------------
 Annual total  : 7926.30 kWh
 Average day   : 21.72 kWh/day
 Best month    : May (881.1 kWh)
 Weakest month : December (372.5 kWh)
```

Best and worst months are found with simple loops:

```cpp
int best = 0;
for (int month = 1; month < NUM_MONTHS; ++month) {
    if (result.monthlyKWh[month] > result.monthlyKWh[best]) {
        best = month;
    }
}
```

The table proves why we do not multiply one daily value by 365. Winter and summer are very
different.

### 10.3 The tilt-angle optimizer

The tilt optimizer keeps the panel count, wattage, and direction, then tries different tilt angles:

```cpp
for (int angle = 0; angle <= 90; ++angle) {
    PanelConfig test = baseConfig;
    test.tilt = angle;
    double annual = calculateAnnual(test, city);
    // keep the largest annual value
}
```

The search uses **1-degree steps** for accuracy. The printed table shows every **5 degrees** so it
fits on one screen.

Example output:

```text
Tilt        Annual kWh   Bar
------------------------------------------------------------------------------
0 deg           6595.6   ############################
5 deg           6953.7   #############################
...
30 deg          7910.0   #################################
35 deg          7924.3   #################################
...
90 deg          4396.1   ##################
------------------------------------------------------------------------------
 Best fixed tilt : 34 deg (7926.30 kWh/year)
 Current tilt    : 34.0 deg (7926.30 kWh/year)
 Gain if changed : 0.00 %
```

Why is the best 34° when the printed table jumps from 30° to 35°? Because 34° **is** the nearest
whole degree to the latitude of 33.68°, and the 1-degree search found it. The 5-degree table maps
the trend but does not print every angle.

Seasonal advice:

```cpp
summerTilt = |latitude| - 15;
winterTilt = |latitude| + 15;
yearRound  = |latitude|;
```

For Islamabad:

```text
 Summer (Apr-Sep) : 19 deg
 Year-round       : 34 deg
 Winter (Oct-Mar) : 49 deg
```

### 10.4 Orientation comparison

The orientation screen keeps the chosen tilt and tries all eight directions:

```cpp
for (int i = 0; i < NUM_ORIENTATIONS; ++i) {
    PanelConfig test = baseConfig;
    test.orientationIndex = i;
    annualByOrientation[i] = calculateAnnual(test, city);
}
```

Example:

```text
Direction     Factor    Annual kWh   Bar
------------------------------------------------------------------------------
South           1.00        7926.3   ##################################  <-- best
Southeast       0.95        7530.0   ################################
Southwest       0.95        7530.0   ################################
East            0.80        6341.0   ###########################
West            0.80        6341.0   ###########################
Northeast       0.60        4755.8   ####################
Northwest       0.60        4755.8   ####################
North           0.45        3566.8   ###############
------------------------------------------------------------------------------
 Best direction : South (7926.30 kWh/year)
```

This confirms the rule of thumb: in Pakistan, south is best.

### 10.5 Weather factor reference

The same screen lists the weather presets:

```text
 Clear / Sunny     1.00
 Partly Cloudy     0.80
 Cloudy            0.55
 Rainy             0.25
 Hazy / Smoggy     0.60
```

These factors are **not applied to city profiles**. The city sun-hour values already come from real
radiation data that includes clouds and haze. Applying a factor again would double count the loss.

The table is a reference for future manual weather mode, where the user supplies clear-sky hours
and then chooses a weather condition.

### 10.6 Test results

**Monthly simulation:**

- Annual total: **7,926.30 kWh**
- Average day: **21.72 kWh/day**
- Best month: **May — 881.1 kWh**
- Weakest month: **December — 372.5 kWh**

**Tilt optimizer:**

- Best fixed tilt: **34°**
- Annual at best tilt: **7,926.30 kWh**
- Flat 0°: **6,595.6 kWh** (same as the flat parity test)
- Summer / year-round / winter: **19° / 34° / 49°**

**Orientation:**

- South: **7,926.3 kWh** (best)
- East/West: **6,341.0 kWh**
- North: **3,566.8 kWh**

**Other checks:**

- Choosing menu 3 before any calculation showed “NO ANALYSIS AVAILABLE”.
- All three screens used the same saved analysis.
- Build completed with **zero warnings**.

### 10.7 What we learned

- How to reuse one stored result across several reports.
- How to build a monthly table from stored arrays.
- How to find best and worst values with loops.
- How to optimize a parameter by trying a range of values.
- Why a 1-degree search and a 5-degree display serve different purposes.
- How to compare all compass directions with the same formula.
- Why weather must not be applied twice.

---

## 11. Step 9 — reports, weather data, help, and demo

**Date:** Saturday, 12 December 2026  
**Goal:** finish every remaining console feature and prepare the viva demo.

### 11.1 Saving a report

Menu option 6 writes the current analysis to a text file:

```text
solar_report_20261212_222908.txt
```

The name contains the date and time so reports never overwrite each other.

The program uses an output file stream:

```cpp
ofstream report(filename);
```

The report contains:

- project, course, section, and team,
- generation date and time,
- city, latitude, and sun hours,
- configuration name, panels, system size, tilt, and direction,
- performance ratio,
- daily, monthly average, and yearly output,
- best and weakest months,
- the full 12-month table,
- the comparison table when more than one configuration exists,
- modelling notes and limitations.

Example section from a real report:

```text
------------------------------------------------------------------------------
 CONFIGURATION
 Name       : Large 700W x 6
 Panels     : 700.00 W x 6
 System     : 4.20 kW
 Tilt       : 34.00 degrees (factor 1.00)
 Direction  : South (factor 1.00)
 Performance : 85.00 %
------------------------------------------------------------------------------
 RESULTS
 Daily      : 16.56 kWh/day
 Monthly avg: 504.40 kWh/month
 Yearly     : 6052.81 kWh/year
 Best month : May (672.86 kWh)
 Weak month : December (284.42 kWh)
```

The file is plain ASCII text, so it opens in Notepad, VS Code, or any word processor.

Report files are ignored by Git:

```text
solar_report_*.txt
```

### 11.2 The timestamp helper

```cpp
string timestampText(const char* format) {
    time_t now = time(nullptr);
    tm* localTime = localtime(&now);
    char buffer[64];
    strftime(buffer, sizeof(buffer), format, localTime);
    return string(buffer);
}
```

- `time(nullptr)` gets the current time.
- `localtime` converts it to the local timezone.
- `strftime` formats it with codes such as `%Y` (year), `%m` (month), and `%H` (hour).

Two formats are used:

```text
%Y%m%d_%H%M%S   → 20261212_222908   (safe file name)
%d %b %Y %H:%M:%S → 12 Dec 2026 22:29:08  (readable report header)
```

### 11.3 Exporting weather data (all 8 cities)

Menu 7 option 2 writes **all eight built-in cities** to `weather_monthly.csv`. The file has
one row per city per month: `8 × 12 = 96` data rows plus the header.

```text
city,latitude,longitude,month,peak_sun_hours,radiation_mj_m2_day,avg_temp_c,avg_sunshine_hours,avg_cloud_cover,period,source
Karachi,24.8607,67.01040,1,4.51,16.24,19.7,10.18,7.5,2025,Open-Meteo Historical Weather API
Karachi,24.8607,67.01040,2,5.04,18.14,23.1,10.05,33.5,2025,Open-Meteo Historical Weather API
...
Faisalabad,31.4155,73.08969,12,2.85,10.26,15.9,8.44,47.1,2025,Open-Meteo Historical Weather API
```

To support the extra columns, the program stores a parallel climate structure:

```cpp
struct CityClimate {
    double longitude;
    double monthlyTemp[NUM_MONTHS];
    double monthlySunshine[NUM_MONTHS];
    double monthlyCloud[NUM_MONTHS];
};
```

`CITY_CLIMATE[NUM_CITIES]` has the same order as `CITIES`:

```text
index 0 = Karachi, index 1 = Lahore, ... index 7 = Faisalabad
```

The calculations still use `CITIES` only. The extra columns are reference data for the CSV and
for future web charts.

Export formatting:

- latitude: 4 decimals
- longitude: 5 decimals
- peak sun hours and radiation: 2 decimals
- temperature and cloud cover: 1 decimal
- sunshine hours: 2 decimals
- period: 2025
- source: Open-Meteo Historical Weather API

Why this format?

- One row per city-month is easy to open in Excel or Google Sheets.
- The console can import any city from it again.
- The future web app can read or download the same table.
- It holds **96 rows × 11 columns** of real data, not invented numbers.
- `radiation_mj_m2_day` is `peak_sun_hours × 3.6` because `1 kWh = 3.6 MJ`.

### 11.4 Importing weather data

The importer reads the table header first and maps each column name to its position:

```cpp
int cityCol  = findCsvColumn(headers, headerCount, "city");
int latCol   = findCsvColumn(headers, headerCount, "latitude");
int monthCol = findCsvColumn(headers, headerCount, "month");
int sunCol   = findCsvColumn(headers, headerCount, "peak_sun_hours");
```

`splitCsvLine` splits a line at commas into a fixed array of fields. `trim` removes spaces, tabs,
and Windows carriage returns.

Each data row is grouped into a temporary record:

```cpp
struct CsvCityRecord {
    CityProfile profile;
    CityClimate climate;
    bool monthsSet[NUM_MONTHS];
    int monthsFound;
    bool hasLatitude;
    bool hasLongitude;
};
```

Required columns:

- `city` — name of the city,
- `latitude` — between −90 and 90,
- `month` — 1 to 12,
- `peak_sun_hours` — between 0 and 24.

Optional columns:

- `longitude`,
- `avg_temp_c`,
- `avg_sunshine_hours`,
- `avg_cloud_cover`.

Rows with invalid numbers are skipped. A city is accepted only when it has a valid latitude and
all twelve months.

The program lists every complete city found in the file:

```text
 Cities found in weather_monthly.csv:
  1. Karachi        lat 24.86   avg 5.38 h/day
  2. Lahore         lat 31.52   avg 4.61 h/day
  3. Islamabad      lat 33.68   avg 4.64 h/day
  ...
  8. Faisalabad     lat 31.42   avg 4.73 h/day
 Select city to import:
```

The chosen city's average is calculated from its 12 monthly values. It appears as **city 9** in
the city-selection menus. If its name matches a built-in city, `(imported)` is appended.

### 11.5 The weather sub-menu

Menu 7 opens its own small menu:

```text
 WEATHER DATA
  1. Import a city from weather_monthly.csv
  2. Export all 8 cities to weather_monthly.csv
  0. Back to main menu
```

Both import and export work without an existing analysis, because the dataset contains all eight
built-in cities.

### 11.6 The help screen

Menu 8 prints a complete reference:

- core formulas,
- default performance ratio,
- orientation and weather factors,
- the no-double-counting rules,
- the CSV format,
- the Open-Meteo data source,
- limitations.

This is useful during the viva because the formulas and assumptions are visible without opening
the documentation.

### 11.7 Demo mode

Menu 9 runs five preset Islamabad configurations with no typing:

```text
Large 700W x 6
Standard 550W x 4
Flat 550W x 4
East 550W x 4
Budget 550W x 2
```

It calculates them, fills the `Analysis` object, sorts the results, and prints the same comparison
table and bar chart used by menu 2.

After the demo, menu 3 (monthly), menu 4 (tilt), and menu 5 (orientation) can analyse the saved
result immediately. This is the fastest way to demonstrate the whole project.

### 11.8 Test results

**Report:**

- Menu 6 created `solar_report_20261212_222908.txt`.
- The file contained location, configuration, daily/monthly/yearly results, best and worst months,
  the full monthly table, the comparison table, and notes.
- The report was readable as plain text.

**Weather CSV (all-cities dataset):**

- Export wrote `weather_monthly.csv` with **8 cities, 96 data rows, and 11 columns**
  (97 lines including the header).
- The file matched the generated Open-Meteo dataset (ignoring line endings).
- Import found all 8 cities and listed them for selection.
- Selecting Islamabad imported `Islamabad (imported)` with latitude 33.6844 and longitude 73.04329.
- A quick estimate using city 9 produced **7,926.30 kWh/year**, matching the built-in city.
- An invalid file (bad latitude, missing months) was rejected with
  “No complete city was found”.
- A file with missing header columns was rejected with
  “The CSV header is missing required columns”.
- Export worked before any calculation because it writes the built-in 8-city dataset.

**Help and demo:**

- Menu 8 displayed all formula, data, and limitation sections.
- Menu 9 calculated five configurations and highlighted `Large 700W x 6`.
- The demo result remained available to menus 3–5.
- Engine self-test still passed **3 of 3**.
- Build completed with **zero warnings**.

### 11.9 What we learned

- How to write a formatted text report with `ofstream`.
- How to create safe timestamped file names.
- How to read and parse CSV data line by line.
- How to validate imported values before using them.
- How to add an optional ninth city without changing the calculation engine.
- How to build a help screen that doubles as viva preparation.
- How a demo mode can preload the same `Analysis` object used by every other screen.

---

## 12. C++ words you will hear

| Word | Simple meaning |
|---|---|
| **Source code** | The text we write in `.cpp` files |
| **Compiler** | Translates source code into an executable program |
| **Executable** | The runnable program (for example `solar_estimator`) |
| **Terminal** | The text window where we run the program |
| **Variable** | A named box that stores a value and can change |
| **Constant** | A named box whose value cannot change (`const`) |
| **`int`** | Whole number: `-5`, `0`, `42` |
| **`double`** | Decimal number: `3.14`, `0.85`, `33.6844` |
| **`char`** | One character: `'A'`, `'-'`, `'='` |
| **`string`** | Text: `"Islamabad"`, `"South"` |
| **`bool`** | True or false |
| **Function** | A reusable block of code with a name |
| **Parameter** | A value passed into a function |
| **Return value** | The value a function sends back |
| **`if / else`** | Makes a decision |
| **Loop** | Repeats code (`for`, `while`) |
| **Array** | Many values of the same type stored together |
| **Struct** | A custom group of related values |
| **Comment** | Text ignored by the compiler, written for humans |
| **Header / include** | A library file brought into the program |
| **Namespace** | A container for names, such as `std` |
| **Git commit** | A saved snapshot of the project |

Examples of declarations:

```cpp
int panelCount = 10;             // whole number
double panelWatts = 550.0;       // decimal number
string city = "Islamabad";       // text
bool isRaining = false;          // true/false
const double DERATE = 0.85;      // cannot be changed
```

These will appear in the next steps.

---

## 13. The mathematics — how we estimate solar energy

This section explains where each formula comes from. Read it slowly; every symbol is defined.
A shorter quick-reference version is available in [`FORMULAS.md`](FORMULAS.md).

### 13.1 Units first

Solar calculations mix several units. Confusing them is the most common mistake.

| Unit | Meaning | Everyday comparison |
|---|---|---|
| **W (watt)** | Power: how fast energy is produced right now | A 550 W panel produces at most 550 W under standard test conditions |
| **kW (kilowatt)** | 1,000 watts | 10 × 550 W = 5,500 W = 5.5 kW |
| **kWh (kilowatt-hour)** | Energy: power used for a period of time | A 1 kW device running for 1 hour uses 1 kWh |
| **Peak sun hour (PSH)** | Daily sunlight expressed as equivalent hours at 1,000 W/m² | 4.64 PSH means the day's total sunlight equals 4.64 hours of full sun |
| **kWh/m²/day** | Solar energy falling on one square metre per day | Same number as PSH |
| **MJ/m²/day** | Solar energy in megajoules | 1 kWh = 3.6 MJ, so divide by 3.6 to get kWh |
| **Degree (°)** | Angle | Tilt and latitude are angles |
| **Percent (%)** | “Out of 100” | 85% efficiency = 0.85 as a decimal |

The key relationship:

```text
energy (kWh) = power (kW) × time (hours)
```

That is why the daily formula multiplies **kW** by **hours**.

### 13.2 System size

First we convert the panel setup into kilowatts:

```text
systemKW = panelWatts × panelCount / 1000
```

Why divide by 1000? Because there are 1,000 watts in a kilowatt.

Example:

```text
panelWatts = 550 W
panelCount = 10
systemKW = 550 × 10 / 1000 = 5,500 / 1000 = 5.5 kW
```

This is the **rated** size. It is the maximum under Standard Test Conditions: 1,000 W/m² of
sunlight and 25 °C panel temperature. Real conditions are usually different, which is why we apply
correction factors.

### 13.3 Peak sun hours

The sun does not shine at a constant 1,000 W/m² all day. It rises, strengthens, and sets. To make
the math simple, we convert the whole day's sunlight into **equivalent full-sun hours**:

```text
1 peak sun hour = 1 kWh of solar energy falling on 1 m²
```

So if a day receives 4.64 kWh/m² of sunlight, we call it **4.64 peak sun hours**. The panel's
output is then:

```text
ideal daily kWh = system kW × peak sun hours
```

Example:

```text
5.5 kW × 4.64 h = 25.52 kWh/day
```

That is the **ideal** output before real-world losses.

Our city data comes from the **Open-Meteo Historical Weather API**. It provides daily solar
radiation in **MJ/m²/day**. We convert it:

```text
kWh/m²/day = MJ/m²/day ÷ 3.6
```

For Islamabad, the average is about 16.7 MJ/m²/day:

```text
16.7 ÷ 3.6 ≈ 4.64 peak sun hours per day
```

This is why the city profile for Islamabad says **4.64 h/day**.

### 13.4 Tilt factor — and how we made the formula

A panel produces the most when sunlight hits it as directly as possible.

In the Northern Hemisphere, the sun is generally in the southern sky, so the **year-round best
fixed tilt is roughly equal to the location's latitude**.

- Islamabad latitude ≈ **33.7°**
- So the best fixed tilt is about **34°**.

If the panel is not exactly at the best angle, some sunlight arrives at a slant. The loss can be
approximated with a cosine:

```text
difference = |tilt − latitude|
tiltFactor = cos(difference)
```

Why cosine?

- At 0° difference, `cos(0°) = 1.00` → full output.
- At 60° difference, `cos(60°) = 0.50` → half output.
- At 90° difference, `cos(90°) = 0.00` → no direct output.

The factor is **clamped** between 0 and 1:

```text
if tiltFactor < 0 → 0
if tiltFactor > 1 → 1
```

A negative cosine would mean “more than full sun”, which is impossible in this model.

For Islamabad:

| Tilt | Difference from 33.7° | `cos(difference)` | Meaning |
|---:|---:|---:|---|
| 0° | 33.7° | 0.83 | flat roof, noticeable loss |
| 15° | 18.7° | 0.95 | good |
| 34° | 0.3° | 1.00 | essentially optimal |
| 45° | 11.3° | 0.98 | good |
| 60° | 26.3° | 0.90 | steeper than needed |
| 90° | 56.3° | 0.55 | nearly vertical, large loss |

**Seasonal rule of thumb:**

```text
summer tilt  ≈ latitude − 15°
winter tilt  ≈ latitude + 15°
year-round   ≈ latitude
```

For Islamabad:

```text
summer ≈ 19°
winter ≈ 49°
year-round ≈ 34°
```

Why? In summer the sun is higher in the sky, so a flatter panel faces it better. In winter the sun
is lower, so a steeper panel is better.

**Honest limitation:** this is a simplified model. Real solar geometry also depends on the day of
the year, the time of day, and the sun's east-to-west path. Our model is good for comparing
configurations, not for a professional site survey.

### 13.5 Orientation factor

The compass direction also matters. In Pakistan, south-facing panels receive the most annual
sunlight because the sun spends most of its time in the southern part of the sky.

We use these rule-of-thumb factors:

| Direction | Factor | Reasoning |
|---|---:|---|
| **South** | 1.00 | best annual direction in the Northern Hemisphere |
| **Southeast** | 0.95 | strong morning sun, slightly less afternoon sun |
| **Southwest** | 0.95 | strong afternoon sun, slightly less morning sun |
| **East** | 0.80 | good morning sun, misses afternoon sun |
| **West** | 0.80 | good afternoon sun, misses morning sun |
| **Northeast** | 0.60 | mostly indirect sun |
| **Northwest** | 0.60 | mostly indirect sun |
| **North** | 0.45 | facing away from the sun most of the day |

These numbers are **engineering approximations**, not exact physics. They can be adjusted if we
find better local data. Their purpose is to rank configurations sensibly.

### 13.6 Weather factor

Weather affects output: clouds block sunlight, rain reduces it further, and haze or smog scatters
light.

We use these approximate factors for **manual mode**:

| Weather | Factor | Typical effect |
|---|---:|---|
| **Clear / Sunny** | 1.00 | no weather reduction |
| **Partly cloudy** | 0.80 | noticeable reduction |
| **Cloudy** | 0.55 | heavy reduction |
| **Hazy / Smoggy** | 0.60 | scattered light, reduced direct sun |
| **Rainy** | 0.25 | dark clouds and rain |

**Very important:** these factors are applied **only when the user types manual sunlight hours**.

When we use a city profile, the sunlight hours already come from real radiation measurements, and
those measurements **already include the effect of clouds**. Multiplying by a weather factor again
would count the same loss twice.

This is a key modelling decision:

```text
city profile mode   → weather is already inside the sun-hour data → do not apply weather again
manual mode         → user gives clear-sky hours → apply the weather factor
```

### 13.7 Performance ratio (system derate)

No real solar system delivers 100% of its rated power. Energy is lost in several places:

| Loss | Approximate share |
|---|---:|
| Inverter conversion | ~4% |
| Wiring and connections | ~2% |
| Heat (panels get hot) | ~5% |
| Dust, dirt, soiling | ~3% |
| Panel mismatch and ageing | ~1% |
| **Total** | **~15%** |

If we know the inverter efficiency and total losses, the performance ratio is:

```text
PR = inverter efficiency × (1 − system losses)
```

Example:

```text
inverter efficiency = 0.96  (96%)
system losses       = 0.12  (12%)
PR = 0.96 × (1 − 0.12) = 0.96 × 0.88 = 0.8448
```

For simplicity, our default is:

```text
PR = 0.85
```

That means we expect the system to deliver **85%** of its ideal output. The user can change this
later through inverter and loss inputs.

### 13.8 The daily energy formula

Now we combine everything:

```text
daily kWh = system kW
          × peak sun hours
          × tilt factor
          × orientation factor
          × performance ratio
```

Unit check:

```text
kW × hours = kWh
```

The three correction factors are dimensionless (they have no units), so the result stays in kWh.

**Worked example — Islamabad, 5.5 kW, 34° tilt, south-facing:**

| Input | Value |
|---|---:|
| System size | 5.5 kW |
| Average sun hours | 4.64 h/day |
| Tilt factor | 1.00 |
| Orientation factor | 1.00 |
| Performance ratio | 0.85 |

```text
daily kWh = 5.5 × 4.64 × 1.00 × 1.00 × 0.85
          = 25.52 × 0.85
          = 21.69 kWh/day
```

So this system should produce about **21.7 kWh per day** on an average day.

### 13.9 Monthly and yearly energy

A year is not 365 identical days. Each month has different sun hours and a different number of
days. So we calculate each month separately:

```text
monthly kWh = daily kWh for that month × days in that month
```

Days per month:

```text
Jan 31, Feb 28, Mar 31, Apr 30, May 31, Jun 30,
Jul 31, Aug 31, Sep 30, Oct 31, Nov 30, Dec 31
```

Example for January in Islamabad:

```text
January sun hours = 3.01 h/day
January days      = 31

monthly kWh = 5.5 × 3.01 × 1.00 × 1.00 × 0.85 × 31
            = 436.2 kWh
```

Example for May:

```text
May sun hours = 6.08 h/day
May days      = 31

monthly kWh = 5.5 × 6.08 × 1.00 × 1.00 × 0.85 × 31
            = 881.1 kWh
```

The yearly total is the sum of all twelve months:

```text
annual kWh = January + February + ... + December
           = 7,926 kWh/year  (for this example)
```

Average daily output:

```text
7,926 ÷ 365 = 21.72 kWh/day
```

This is close to the 21.69 estimate from the annual average sun hours. The small difference exists
because months have different lengths and different sunlight. Using the monthly table is more
accurate.

### 13.10 Performance ratio check

The performance ratio tells us what fraction of the ideal output we actually got:

```text
performance ratio = actual daily kWh / (system kW × sun hours)
```

For our example:

```text
ideal = 5.5 × 4.64 = 25.52 kWh
actual = 21.69 kWh
ratio = 21.69 / 25.52 = 0.85 = 85%
```

This matches our chosen PR, which is a good sanity check. If the number came out above 100%, we
would know there is a bug (or double counting).

### 13.11 Comparing configurations

To find the best setup, we do the same calculation for each configuration and compare the annual
results.

Pseudo-code:

```text
for each configuration:
    calculate annual kWh
    store the result

sort results from highest to lowest
the first result is the best configuration
```

Example comparison for Islamabad:

| Rank | Configuration | Annual kWh |
|---:|---|---:|
| 1 | 550 W × 20, 34°, South | 15,853 |
| 2 | 550 W × 10, 34°, South | 7,926 |
| 3 | 550 W × 10, 0°, South | 6,595 |
| 4 | 550 W × 10, 34°, East | 6,341 |
| 5 | 550 W × 5, 34°, South | 3,963 |

What this table teaches:

- **Panel count has the biggest effect.** Doubling the panels roughly doubles the energy.
- **Tilt matters.** A flat roof in Islamabad loses about 17% compared with the optimal tilt.
- **Direction matters.** East-facing loses about 20% compared with south-facing.
- The “best” configuration is the one with the highest annual kWh, not necessarily the cheapest.
  Cost and payback can be added as extra comparison columns.

### 13.12 Money and environmental formulas (planned optional features)

These are not part of the first working version, but they are useful for the final demo.

#### System cost

```text
system cost = system kW × 1,000 W/kW × cost per watt
```

Example with **PKR 150 per watt**:

```text
5.5 × 1,000 × 150 = 825,000 PKR
```

#### Annual savings

```text
annual savings = annual kWh × tariff per kWh
```

Example with **PKR 50 per kWh**:

```text
7,926 × 50 = 396,315 PKR per year
```

#### Simple payback

```text
payback years = system cost / annual savings
```

Example:

```text
825,000 / 396,315 = 2.08 years
```

This is a simplified payback: it assumes the tariff never changes and ignores maintenance,
financing, and panel degradation.

#### CO₂ avoided

A common estimate for grid electricity in Pakistan is about **0.42 kg CO₂ per kWh**:

```text
CO₂ avoided = annual kWh × 0.42
```

Example:

```text
7,926 × 0.42 = 3,329 kg CO₂ per year
```

#### Trees equivalent

A mature tree absorbs roughly **21 kg CO₂ per year**:

```text
trees = CO₂ avoided / 21
```

Example:

```text
3,329 / 21 ≈ 158.5 trees
```

This is a communication number, not a scientific guarantee. It helps non-technical people
understand the benefit.

#### Battery sizing (future extension)

```text
battery Ah = daily kWh × autonomy days × 1,000
             / (battery voltage × depth of discharge × 0.9)
```

- `autonomy days` = how many cloudy days the battery should cover.
- `depth of discharge` = how much of the battery we are allowed to use (for example 0.8).
- `0.9` is an efficiency allowance.
- `× 1,000` converts kWh to Wh so the result can be in amp-hours.

#### Inverter sizing (future extension)

```text
inverter kW = peak load in watts × 1.25 / 1,000
```

The **1.25** is a safety margin for surge currents when appliances start.

### 13.13 What the model ignores

We must be honest about limitations:

- No shading from trees, buildings, or mountains.
- No detailed dust and cleaning schedule.
- No panel ageing curve over 25 years.
- No roof geometry or structural limits.
- Weather is historical average data, not a forecast.
- Tilt and orientation factors are simplified rules of thumb.
- Financial results assume a constant tariff and no maintenance.
- Panel wattage is rated at Standard Test Conditions, not real roof temperature.

The tool is for **learning and comparing options**, not for signing a installation contract.

---

## 14. How we check that the program is correct

We do not trust a program just because it runs. We compare it with hand calculations.

### Test 1 — Islamabad, 5.5 kW, 34°, South

| Item | Value |
|---|---:|
| Panel | 550 W × 10 |
| System | 5.5 kW |
| Sun hours (annual average) | 4.64 h/day |
| Tilt | 34° |
| Orientation | South |
| Performance ratio | 0.85 |

Hand calculation:

```text
5.5 × 4.64 × 1.00 × 1.00 × 0.85 = 21.69 kWh/day
```

Expected program output: **21.69 kWh/day**, **7,926 kWh/year** (within rounding).

### Test 2 — same system, flat tilt (0°)

```text
tilt factor = cos(0 − 33.7) = cos(33.7°) = 0.83

daily = 5.5 × 4.64 × 0.83 × 1.00 × 0.85
      = 18.05 kWh/day

annual = 7,926 × 0.83 = 6,595 kWh/year
```

Expected program output: **~18.05 kWh/day**, **~6,595 kWh/year**.

### Test 3 — same system, east-facing

```text
orientation factor = 0.80

daily = 5.5 × 4.64 × 1.00 × 0.80 × 0.85
      = 17.35 kWh/day

annual = 7,926 × 0.80 = 6,341 kWh/year
```

Expected program output: **~17.35 kWh/day**, **~6,341 kWh/year**.

Later, the web app must produce the **same numbers** for these three tests. If the console says
21.69 and the web says something else, we have a bug.

A tolerance of about **±1%** is acceptable for display rounding. Larger differences mean a real
problem.

---

## 15. Progress log

### Done

- [x] **Step 1 — Project skeleton**
  - Created the folder structure.
  - Wrote and compiled the first C++ program.
  - Verified the banner, menu, input validation, and exit.
  - Added `README.md`, `.gitignore`, and this explanation guide.
  - First Git commit: `7b9d39f`.

- [x] **Step 2 — Build and run scripts**
  - Added `build.sh` and `run.sh`.
  - Tested one-command build and launch from the new folder.
  - Build completed with **zero warnings**.
  - Added a native `g++` path and a Flatpak SDK fallback for this laptop.

- [x] **Step 3 — Formula reference sheet**
  - Added `docs/FORMULAS.md`.
  - Included units, defaults, core formulas, city data for all eight cities, worked example, and parity test vectors.
  - Cross-checked all numbers against the hand calculations in this guide.

- [x] **Step 4 — Data structures and menu**
  - Added the `CityProfile`, `PanelConfig`, and `Result` structs.
  - Loaded all eight city profiles, eight orientations, five weather presets, and month data.
  - Added validated integer and decimal input helpers.
  - Wired all nine menu options to their feature screens.
  - Build verified with **zero warnings**.

- [x] **Step 5 — Calculation engine**
  - Added `systemSizeKW`, `tiltFactorFor`, `orientationFactorFor`, and `weatherFactorFor`.
  - Added `calculateDaily`, `calculateMonthly`, `calculateAnnual`, and `calculateResult`.
  - Added the `./run.sh --test` self-test mode.
  - All three parity vectors passed with **zero warnings**.

- [x] **Step 6 — Quick estimate screen**
  - Added city and orientation selection menus.
  - Added panel wattage, panel count, and tilt inputs with range validation.
  - Connected the screen to `calculateResult`.
  - Stored the latest result in an `Analysis` object for later steps.
  - Verified exact parity values and invalid-input handling.

- [x] **Step 7 — Configuration comparison**
  - Added support for comparing 2–10 configurations.
  - Added configuration names with defaults.
  - Calculated and stored every setup in the `Analysis` array.
  - Sorted results by yearly output with bubble sort.
  - Added a ranked table, relative bar chart, and best-setup line.
  - Verified ranking with five Islamabad configurations.

- [x] **Step 8 — Monthly, tilt, and orientation analysis**
  - Added a shared “no analysis available” check.
  - Added the 12-month table with bars and best/worst months.
  - Added the tilt optimizer with a 1-degree search and seasonal advice.
  - Added the eight-direction orientation comparison.
  - Added the weather factor reference with a no-double-counting note.
  - Verified all results against the parity values.

- [x] **Step 9 — Reports, weather data, help, and demo**
  - Added the timestamped text report with full monthly and comparison sections.
  - Added weather CSV export and import.
  - Added the imported weather profile as an optional ninth city.
  - Added the complete formulas and help screen.
  - Added the one-key five-configuration demo mode.
  - Verified report contents, CSV round-trip, help, and demo.

- [x] **Step 10 — Testing and 25% submission package**
  - Added `TESTING.md` with 19 passing checks and actual output.
  - Captured the complete scripted session as `sample_run.txt`.
  - Created six terminal screenshots with real program output.
  - Added the 3-minute viva script and 25% package notes.
  - Expanded `weather_monthly.csv` to 96 rows (8 cities × 12 months) with temperature,
    sunshine hours, and cloud cover; updated the menu 7 importer/exporter and help screen.
  - Verified the final build and packaged the ZIP.

### Next

- [ ] **Phase 4 — Web application**
- [ ] **Phase 5 — Final submission**

This log gets updated after every working session. If a step is not checked, it is not finished.

---

## 16. Questions friends and teachers may ask

### “Why C++? Why not Python?”

Because the course is Fundamentals of Computer Programming, and the required language is C++. We
use a small, clear subset: variables, loops, arrays, functions, structs, and file handling.

### “Why does the console version not use live weather?”

Live weather needs the internet, an API, and error handling. For the viva, an offline program that
always works is safer. Live weather can be added to the web version later.

### “Why is the performance ratio 0.85 and not 1.0?”

Because real systems lose energy in the inverter, wiring, heat, and dust. 85% is a common planning
assumption.

### “Why don't you multiply by panel efficiency?”

The panel's rated wattage already includes its efficiency at Standard Test Conditions. Multiplying
again would count the same thing twice.

### “Why don't you apply weather to the city data?”

The city sun-hour values are calculated from real radiation measurements, which already include
clouds. Applying a weather factor again would double count the loss.

### “Why is south best?”

Pakistan is in the Northern Hemisphere. The sun spends most of the day in the southern sky, so a
south-facing panel collects the most annual energy.

### “Why does a flat panel still produce electricity?”

Because sunlight still reaches it, just at a slant. The tilt factor for a flat panel in Islamabad
is about 0.83, not zero.

### “Why is the yearly number not just daily × 365?”

Because months have different lengths and different average sunlight. We calculate each month with
its own sun hours and day count, then add them up.

### “Are these results exact?”

No. They are engineering estimates. The model is useful for comparing configurations and learning
the relationships, not for replacing a professional site survey.

### “What is the web app for?”

It makes the same calculations visual and interactive: sliders, charts, and comparisons. It is an
interface, not a second set of formulas.

### “What should each team member be able to explain?”

Everyone should be able to explain the full chain:

```text
input → system kW → sun hours × tilt × orientation × PR → kWh → comparison → best setup
```

You do not need to memorise every line of code, but you should understand why each factor exists.

---

## 17. The one-minute team explanation

If someone asks what our project does, say this:

> “We built a solar panel estimator. The user enters the panel wattage, number of panels, tilt,
> direction, location, and weather. We convert the panel setup to kilowatts, multiply by the
> location's peak sun hours, and apply correction factors for tilt, direction, and system losses.
> That gives daily kWh. We repeat the calculation for all twelve months to get the yearly total.
> Then we compare configurations and show the one with the highest output. The console app and the
> web app use exactly the same formulas.”

That is the project in under a minute.

---

## 18. What comes next

**Step 10 is complete.** The console application is tested and packaged at **v1.0**:

- All nine menu features working.
- Engine self-test passing 3 of 3.
- Test report with 19 passing checks.
- Six real terminal screenshots and a complete sample run.
- 3-minute viva script and 25% package notes.
- Full 96-row, 8-city weather dataset with working multi-city import/export.
- ZIP package prepared for the 16 December deadline.

**Phase 4 — Web application** is next. It will use the same formulas, the same test values, and the
same `weather_monthly.csv` format as the console.

Every time we finish a step, this guide gets a new entry in the progress log, and the relevant
section is expanded with the code we actually wrote.
