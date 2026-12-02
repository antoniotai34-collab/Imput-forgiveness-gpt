# Input Forgiveness (Geode mod for Geometry Dash)

Rescues clicks that are a few ticks early or late, with a configurable margin.

## Files

- `mod.json`: mod manifest and settings
- `src/main.cpp`: mod logic
- `CMakeLists.txt`: build script
- `.github/workflows/build.yml`: automatically builds the `.geode` file on GitHub

## Build with GitHub Actions

1. Open the **Actions** tab in this repository.
2. Select **Build Geode Mod** and wait for the workflow to finish.
3. Download the **Build Output** artifact. It contains the compiled `.geode` file.
4. On Windows, place it in `%LOCALAPPDATA%\GeometryDash\geode\mods\` and restart the game.

## Settings

The mod includes an enable switch, a configurable forgiveness margin, early-click buffering, late-click grace, Player 2 support, and an optional practice-only mode.

## Fair-play note

This is an input assist. Do not present runs made with it as unassisted or submit them to leaderboards that forbid it.
