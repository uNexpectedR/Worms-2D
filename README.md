# Worms

Logos Basecamp game module: 2D turn-based Worms (heightmap terrain, bazooka/grenade, craters) behind the gamekit GameShell contract (`newGame` / `frame` / `abandon`).

This tree is the Basecamp package (`core/` + `ui/`). Gameplay lives in `core/src/`; do not invent extra rules here.

## Module names

| Piece | `metadata.json` `name` | Directory | Flake |
| --- | --- | --- | --- |
| UI | `worms` | `ui/` | `mkLogosQmlModule` |
| Core | `worms_core` | `core/` | `mkLogosModule` |

The UI flake input is `worms_core.url = "path:../core"` (must match the UI dependency name). Builder pin: `github:logos-co/logos-module-builder/0.3.1`. Core also pins `delivery_module` `v0.4.0` (skyway) and follows `rln_module`.

## Portable LGX (`nix build '.#lgx-portable'`)

Nix only sees files Git tracks (`git add` new files before building). Quote the flake attr so the shell does not treat `#` as a comment. Released `logosctl` and Basecamp install portable variants only.

```bash
git add -A

cd core
nix build '.#lgx-portable'
# result/logos-worms_core-module-lib.lgx

cd ../ui
nix build '.#lgx-portable'
# result/logos-worms-module.lgx
```

## Basecamp catalog

Basecamp does not take a git clone URL. Paste this catalog identity card in Package Repositories:

https://raw.githubusercontent.com/uNexpectedR/Worms-2D/main/logos-repo.json

`indexUrl` is the rolling GitHub `index` release (schemaVersion 2), same as logos-tower. `worms_core` 0.1.5 includes `darwin-arm64` (`worms_core_plugin.dylib`) and `linux-amd64` (`worms_core_plugin.so`) from `lgx merge` of per-platform `nix build '.#lgx-portable'`. `trustedSigners` is empty. Online Match needs `delivery_module` (>= 0.4.0) on the host.

## Modes (1P / 2P / Online)

The start overlay in `ui/qml/Main.qml` (covers GameShell's Play/Practice):

| Button | Call | Who plays |
| --- | --- | --- |
| 1P vs AI | `GameShell.start(true)` → `newGame({"practice":true})` | Team 1 is the local AI |
| 2P Hot-Seat | `GameShell.start(false)` → `newGame({})` | Teams 0–1, one keyboard |
| Online Match (Room Code) | `newGame({"room","team":0–1,"teams":2,"seed"?})` then `frame` | Local team on Delivery topic `/gk-worms/1/room/{code}/json`; remote bits applied in Host |

See [docs/online-room.md](docs/online-room.md). Join as Red or Blue with the same room code. `teams:4` / `players:4` clamp to two teams. `GameShell.qml` is not edited.

## CMake smoke (`g++-13`, no Nix / no Qt)

Standalone Host + `worms_host_smoke` (bazooka crater, 2-player until `over=1`, `teams:4` clamp, practice AI fire). Glue also compiles against a stub `LogosModuleContext`.

```bash
cmake -S core -B /tmp/worms-core-build -DCMAKE_CXX_COMPILER=/usr/bin/g++-13
cmake --build /tmp/worms-core-build
/tmp/worms-core-build/worms_host_smoke /tmp/worms-gameplay.ppm
```

## Hot-seat vs practice

Gamekit has no create/join lobby. Two humans share one keyboard. GameShell `start(practice)` calls:

| Mode | `newGame` payload | Who plays |
| --- | --- | --- |
| Play (hot-seat) | `"{}"` | Team 0 Red and Team 1 Blue, same keyboard |
| Practice | `'{"practice":true}'` | Team 1 is a simple AI (aims at nearest Team 0 worm and fires). Human move/fire is ignored on the AI turn. Practice cannot be posted or claimed. |

Turns last 20–30 s at 30 Hz. After a shot settles or the timer hits 0, the next living team plays. Match over: `over:true` plus `winningTeam` (0 or 1) when only one team still has HP; `won` is true for a decisive match. Rematch is GameShell `start(false)` → `newGame("{}")`.

Controls (from the view): ←→/AD walk · ↑↓ aim · **Space always fires** (or hold the on-screen FIRE pad to charge) · Tab cycle weapons · 1 Bazooka (wind) · 2 Grenade (bounce+fuse) · 3 Shotgun · 4 Fire Punch · 5 Air Strike · 6 Holy Grenade · drag the map to pan · double-click to follow the active worm · **Z / mouse wheel / Zoom +/−** (zoom pads do not steal Space) · P pause · Esc give up.

Five maps (Hills, Islands, Cliffs, Cavern, Mesa) or Random on a **1280×640** battlefield with 4–6 stacked levels, denser islands, caves, and overhangs. `newGame` accepts `"map":0–4` or `"map":"random"`. Overlay groups map pick and play modes. Default view fills the playfield on the active worm; zoom out to see the whole island, drag to pan.

## GameShell is gamekit-compatible

`ui/qml/GameShell.qml` is vendored from gamekit (`sdk/vendor.sh`). Do not edit the copy. It is the same async shell every gamekit game uses: start screen (Play / Practice), ~30 Hz `frame` loop via `logos.callModuleAsync` (never a blocking call in the view), pause / give up, side panel, leaderboard / post score, claim after a checked win. The Worms view (`ui/qml/Main.qml`) only draws the picture and supplies `inputFn` / keys.

Core `worms::Host` uses the same method names and JSON as `gk::Host`.
