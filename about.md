# Input Forgiveness

Corrects inputs that are off by a tiny amount of time, so a click that should have worked doesn't get you killed.

## What it does

- **Early clicks:** you tap while still falling and let go before landing. The click is remembered and replayed the moment you touch the ground.
- **Late clicks:** you tap a hair after leaving the edge of a block. The jump still happens.

Both work inside a **configurable margin** (in milliseconds of physics time). Set it to `0` to turn the effect off.

Only ground-based modes (cube, ball, robot, spider) are affected. Ship, UFO, wave and swing already respond in mid-air.

## Settings

- **Margin (ms)** – size of the forgiveness window (default 25 ms ≈ 6 ticks at 240 TPS)
- **Rescue early clicks / Rescue late clicks** – toggle each behaviour
- **Apply to Player 2**
- **Practice mode only**

## Fair-play note

This is an input assist. Don't present runs made with it as unassisted, and don't submit them to leaderboards that forbid it.
