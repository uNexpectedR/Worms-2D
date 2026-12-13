# Online room hook (not wired)

Worms 1P vs AI and 2P hot-seat are local. There is **no** live match over Logos Delivery in this package. This file is the exact module hook a later change would use. Do not treat the Online Match button as a network path.

## What gamekit actually ships

Inspected `https://github.com/vpavlin/gamekit` (SDK `GameShell.qml`, `gk::Host`, `gk::DeliveryNode`, Arcade lobby).

| Path | What it does |
| --- | --- |
| `sdk/qml/GameShell.qml` `start(practice)` | `logos.callModuleAsync(coreName, "newGame", [practice ? '{"practice":true}' : '{}'], …)` |
| `GameShell.tick()` | `call("frame", [gameId, JSON.stringify(inputFn())])` — local input only |
| `gk::Host::newGame` | Options are `practice`, `scored`, `beacon` — **not** `room` / `team` |
| `gk::DeliveryNode` | C++ client of Logos module **`delivery_module`**: `createNode`, `start`, `subscribe`, `send`, `storeQuery` |
| Arcade lobby | Content topic `/gk-arcade/1/lobby/json` (`arcade/core/src/lobby.h`) public chat |
| Scores | `/gk-{game}/1/scores/json` via `gk::deliveryTransport` (`sdk/gk/delivery_scores.h`) |

Turns never leave the process. Peers do not exchange `frame` payloads.

Skyway-style cores that use Delivery declare it in `metadata.json`:

```json
"dependencies": [{ "name": "delivery_module", "version": ">=0.4.0" }]
```

## What worms_core has today

`core/metadata.json` `dependencies` is **empty**. The core does not vendor `gk::DeliveryNode`. It is not a Delivery client.

`Host::newGame` reads `practice` and `seed` only. `Host::frame` can drop input when JSON `"team"` is set and is not the active team (`parseTeam`) — that is a **local** hot-seat filter, not a network apply.

`GameShell.qml` is vendored and must stay untouched, so the view cannot pass `{"room","team","seed"}` through `start()` without a GameShell change (or a bypass of `start()`, which would fight GameShell's `screen` / `info` state).

## Hook if Delivery is wired later

1. Optional `delivery_module` (+ `rln_module`) on `worms_core`, same as skyway.
2. `gk::DeliveryNode::get(me).join(topic)` / `.send(topic, bytes)` with a room topic such as `/gk-worms/1/room/{code}/json`.
3. `newGame({"room":"…","team":0|1,"seed":N})` so two clients share a seed; publish **local team** input; apply **remote team** bits in `Host::frame`. Keep it deterministic (same seed + same input bits per tick).
4. GameShell would need a `start` that can pass that JSON, or a dedicated method. Until then, Online Match stays a documented no-op.

QML must keep using `logos.callModuleAsync` (never a blocking core call in the view).
