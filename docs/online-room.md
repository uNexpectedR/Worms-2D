# Online Match (Room Code)

Up to four Basecamp clients play the same Worms match over Logos Delivery (teams 0–3: Red, Blue, Green, Yellow). 1P vs AI and 2P hot-seat stay local two-team matches (no Delivery). 4P hot-seat is local FFA.

## What gamekit actually ships

Inspected `https://github.com/vpavlin/gamekit` (`gk::DeliveryNode`) and `uNexpectedR/logos-ski` (`optional_dependencies`: `delivery_module`, `rln_module`; nix `libsodium` + `curl`; `extra_include_dirs` `src`, `gk`).

Skyway-style cores that **require** Delivery (leaderboard / live node) declare:

```json
"dependencies": [{ "name": "delivery_module", "version": ">=0.4.0" }],
"optional_dependencies": ["rln_module"]
```

`gk::DeliveryNode` talks to `delivery_module` (`createNode` / `start` / `subscribe` / `send` / `storeQuery`). Arcade lobby is `/gk-arcade/1/lobby/json`; scores are `/gk-{game}/1/scores/json`. Worms rooms use `/gk-worms/1/room/{code}/json`.

## What worms_core does

`core/metadata.json` depends on `delivery_module` >= 0.4.0 (flake pin `v0.4.0`, same as skyway). Optional `rln_module`. Vendored `core/gk/delivery_node.*` plus a small `b64` helper (sodium), not the full score/record tree.

| Mode | `newGame` | Who plays |
| --- | --- | --- |
| 1P vs AI | `{"practice":true}` via `GameShell.start(true)` | Team 1 is local AI (two teams) |
| 2P Hot-Seat | `{}` via `GameShell.start(false)` | Teams 0–1, one keyboard |
| 4P Hot-Seat | `{"teams":4}` from the overlay | Teams 0–3 FFA, one keyboard |
| Online Match | `{"room":"code","team":0–3,"teams":4,"seed":N?}` from `Main.qml` `startOnline` | Local team inputs published; remote bits applied in `Host::frame` |

`GameShell.qml` is vendored and must stay untouched. Online bypasses `start(practice)` by calling `newGame` itself and setting `screen` / `info` the same way `start` does.

Lockstep: before `step`, publish `{t:"gk-worms-in",tick,team,bits,seed}` on the room topic. The other client pauses that tick until that payload arrives (`history()` on join for late store hits). Seed defaults to a hash of the room code so both clients share terrain without typing a seed.

If `logos_lp_client.h` / `gk::DeliveryNode` are missing at compile, `makeDeliveryRoom()` is nullptr and `newGame` with a room returns `ok:false` naming those headers. Do not treat that as a local match.

QML keeps using `logos.callModuleAsync` (never a blocking core call in the view).
