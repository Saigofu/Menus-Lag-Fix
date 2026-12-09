# Menus Lag Fix

An SKSE plugin that removes menu lag in Skyrim without requiring SkyUI (it also works with SkyUI). It targets three hot spots in the game's own code:

- **Item lists**: the inventory list builder re-walks the list from the start for every item, which is quadratic. The plugin resumes from where the previous request stopped.
- **Armor rating**: every worn-item check re-scans the inventory. The plugin caches the worn items for the duration of a burst of requests and validates the cache before reuse.
- **List sorting**: sorting compares item names through repeated lookups. The plugin caches names for the duration of one sort.

It does not touch SkyUI's ActionScript or icon mods.

## Supported versions

| Version | Offsets |
| --- | --- |
| Skyrim SE 1.5.97 | fixed, verified by byte pattern |
| Skyrim VR 1.4.15 | fixed, verified by byte pattern |
| Skyrim AE 1.6.1170, 1.6.1179, 1.7.104 | Address Library for SKSE Plugins |

Every patch site is checked against the expected bytes before it is written. If the game code does not match, that fix is skipped and the reason is written to the log. Other versions are not supported.

## Requirements

- SKSE for your game version
- Address Library for SKSE Plugins

## Install

Copy `MenusLagFix.dll` and `MenusLagFix.ini` to `Data/SKSE/Plugins/`.

## Configuration

`MenusLagFix.ini`:

```
[General]
Enabled=1
Logging=1
```

With logging on, `MenusLagFix.log` is written next to the DLL and states whether each fix was installed or skipped.

## Build

Requires `clang`, `lld-link` and `llvm-dlltool`. The plugin is freestanding and does not use CommonLib.

```
./build.sh
```

On Windows run `build.bat`. The output is `build/MenusLagFix.dll`.

## Status

Verified statically and in an offline harness against the game images. Not yet confirmed in-game for every version, so reports from the log are welcome.

## License

MIT
