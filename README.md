# FitnessBuddy

A desktop fitness and diet manager: C++17, Qt 6 Widgets, Qt Designer `.ui` files, CMake, SQLite.
All data is stored locally in one SQLite file, per user account.

## Features
Login/registration (PBKDF2-HMAC-SHA256 hashing, throttled logins) · Dashboard · Profile & goals · BMI calculator ·
Calorie calculator · Water tracker · Diet planner & meal tracking · Workout planner & exercise tracking ·
Progress tracker with interactive charts · Daily history calendar · Settings (light/dark/system theme, accent colour,
password change, JSON/CSV export, clear data, delete account, logout).

## Build on macOS (Qt 6)
1. Install the tools (Homebrew shown; the official Qt installer works too):

        xcode-select --install
        brew install cmake qt

2. Configure and build (Apple Silicon and Intel):

        cd FitnessBuddy
        cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
        cmake --build build -j

   With the Qt online installer use e.g. `-DCMAKE_PREFIX_PATH=~/Qt/6.6.0/macos`.
3. Run: `open build/FitnessBuddy.app`  (or `build/FitnessBuddy.app/Contents/MacOS/FitnessBuddy`)
4. Optional tests: `ctest --test-dir build --output-on-failure`
5. Optional, to make a self-contained app you can move to /Applications: `cmake --build build --target deploy`
   (runs macdeployqt, which also bundles the SQLite driver).

Notes: the database is created automatically on first launch in
`~/Library/Application Support/FitnessBuddy/` - no database file ships with the source.
If you see "could not load the Qt platform plugin" or "QSQLITE driver not loaded", the Qt install is incomplete;
reinstall Qt with the Sql module (Homebrew's `qt` includes it).

## Build (generic / Windows / Linux)
Requires Qt 6.2+ (Widgets, Sql, Svg; the SQLite driver plugin) and CMake 3.21+.

    cmake -S . -B build -DCMAKE_PREFIX_PATH=<path-to-Qt>   # e.g. ~/Qt/6.6.0/macos  or  C:/Qt/6.6.0/msvc2019_64
    cmake --build build --config Release
    ctest --test-dir build -C Release                      # runs tst_core and tst_ui (offscreen)

Options: `-DFITNESSBUDDY_BUILD_APP=OFF`, `-DFITNESSBUDDY_BUILD_TESTS=OFF`.
`cmake --build build --target deploy` copies the Qt runtime next to the app (windeployqt / macdeployqt).
Set `FITNESSBUDDY_DB=/path/file.db` to run against a scratch database.

## Layout
    src/core      models, DatabaseManager (schema migrations), SessionManager, maths, validators, events
    src/repo      one repository per table; every query is scoped by user_id
    src/services  AuthService, SummaryService, DataService
    src/ui        theme (light/dark, accents), icons, reusable components (cards, charts, calendar, ...)
    src/modules   one folder per feature: .h + .cpp + .ui  (auth, shell, dashboard, profile, bmi, calorie,
                  water, diet, workout, progress, history, settings)
    tests         tst_core (database/logic), tst_ui (drives the real widgets offscreen)
    tools         Python generator for the .ui files (optional: the .ui files are normal Designer files)

Database file location: the app-data folder shown in Settings > Your data.

## Limitations
- Built and tested on Linux (Qt 6.4, offscreen). macOS and Windows builds use only portable Qt APIs but were not compiled here.
- Metric units only. Calorie/BMI/water figures are estimates, not medical advice.
- Setting `FB_SHOTS=<dir>` when running `tst_ui` writes screenshots of every page in both themes.
