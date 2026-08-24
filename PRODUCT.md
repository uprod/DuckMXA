# Product

<!-- impeccable:product-schema 1 -->

## Platform

desktop

Native JUCE audio plugin (AU/VST3/Standalone, macOS 11+, Windows via CI). Sibling of the MXA suite; the family design authority is `../PhaserMXA/DESIGN.md` and the family product context is `../PhaserMXA/PRODUCT.md` (users, distribution, brand rules — all shared).

## Product Purpose

Sidechain pumping without a sidechain: a tempo-synced gain envelope ducks the signal on every beat and lets it swell back — the house/electro breathing, normally obtained by compressing against the kick. Success: a stranger drops it on a pad, presses play, and the track pumps on the grid, the exact curve drawn on FIG. 1.

## Capabilities and Constraints

- Exactly four parameters: `rate` (choice 1/2, 1/4, 1/8 — duck every half note, beat, eighth), `depth` (how far the gain falls, drawn as the curve's floor in dB), `length` (recovery time as % of the interval — where the curve rejoins 0 dB), `mix` (default 100 %).
- `DuckEngine::gainFor` is the single source of truth: the engine, FIG. 1's two-beat curve, FIG. 2's VCA and ENV glyphs all call the same formula (soft (1−r)^1.7 recovery); a 3 ms one-pole slew removes any click at the drop.
- Clock: host ppq while playing (dips sit exactly on the beats, survive locator jumps); free-run at the last tempo when stopped (120 BPM fallback).
- UI truth taps: atomics `uiPhase01`, `uiGain`, `uiBpm` — FIG. 1's dot is the real applied gain at the real position.
- Editor: Service Manual family sheet, 820×470, spot ink grenadine red #F04E63, DWG NO. MXA-DK-01.

## Roadmap (later phases)

- V2 candidates: dotted/offbeat phase offset, curve shape control, true sidechain input, stereo-alternate pumping.
