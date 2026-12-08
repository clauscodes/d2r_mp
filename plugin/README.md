# D2R Rooms — D2RLoader plugin

The room board inside the game. Open **TCP/IP** in D2R's multiplayer menu and
the rooms list opens beside it:

- **Join** — asks the board for the host's address, opens D2R's own *Join
  Game* box, types the address and presses OK. For a room with a password,
  type the password into the field at the bottom first.
- **Create** — lists a room (the field at the bottom is its name) and goes on
  like D2R's own *Host Game* button. The room stays listed while you play and
  is removed when you leave the game, or with *Close room*.

D2RLoader 1.3.1's **Multiplayer** button opens its own window (*HOST GAME* /
*BROWSE GAMES*) instead of D2R's TCP/IP screen. The plugin adds a **D2R Rooms**
tab right after *BROWSE GAMES*. Pressing it swaps that window for the D2R
Rooms window: the same size and spot, the same three tabs, and the board's
rooms (relay mark, VR version, players, Join, the password of a locked room).
*Host Game* / *Browse Games* there swap back to D2RLoader's window.

- **Host** with D2RLoader's own *CREATE GAME*: the plugin reads its game name
  and password and lists the room (through a relay when `mode` says so).
- **Join** brings D2RLoader's window back, opens its *Direct Join*, types the
  address (`127.0.0.1` through a relay) and presses Join; if the typing does
  not reach the box, the log says so and the player types it.

D2RLoader builds its window in its code and it is modal: a plugin cannot add
to it, and clicks there never reach a plugin's button. So the tab button is
the plugin's own panel at measured coordinates, and the plugin matches the
cursor against it on each click. A VR mod that lays the menus out somewhere
other than the whole window can say where, in a 48-byte shared-memory block
(`Local\D2RRooms.UiBand.v1.<game pid>`, layout in
[src/ui_band.h](src/ui_band.h)): its rect in window pixels, the game's own
size for it and the safe area. The plugin reads it at each click and it wins
over everything below. Without it, the game lays its interface out in the size
its client-size query answers (the game's GetClientRect of its window, found
in D2R.exe's code by its bytes; a VR mod's hook on its first bytes is
allowed). When that answer is 16:9 and wider than the picture's shape (D2R
VR's menus laid out at 16:9 at the picture's top; the answer is in the game's
pixels, which may be more than the window's), the map is that band across the
window's width, from its top. Each click's log line says which source the
map came from. Either way the game draws its whole interface shrunk to
its safe area round the middle (Options: "Safe Screen Percent" in D2R's
`Settings.json` in Saved Games), so the plugin reads that too.

Otherwise the game's picture can differ from the window (a game resolution
below the window's, D2R VR's render size), so the plugin learns where the
interface is: each press of one of D2RLoader's own buttons (*HOST GAME*,
*BROWSE GAMES*, *CREATE GAME*, *Join*) is a window pixel at a known place.
Presses on two rows (a tab and *CREATE GAME* or *Join*) give the interface's
height and top; the tabs alone are one row and teach nothing. Its width
follows: the guess's shape when the height is the guess's, and the window's
whole width when the interface is taller than the guess. That second case is
a picture stretched over the window, which is what D2R VR does to the game's
cursor, on each axis apart. The presses are kept in `d2r-rooms-clicks.txt`
beside the DLL, per window, picture, query answer and safe area (a square menu and a
16:9 band in the same window are different maps); until there are two rows,
the guess is the overlay's picture size centred on the window. **F9** opens
the D2R Rooms window from D2RLoader's whatever the clicks do.

Works with any D2RLoader setup — D2R VR Authentic, D2R VR Unleashed or no mod.
It is a client-only plugin: nothing in game data or saves, not needed by other
players in the game.

The board shows each room's mod and its version. The mod is the VR mod's own
plugin line in `d2rloader.log` (`D2R VR 0.225.0 by natpoh [mod]` = Authentic,
`D2R PCVR 0.3.36 ... [mod]` = Unleashed), so a game started with D2RLoader's
default mod and no `-mod` still counts; then `-mod`, D2RLoader's active mod, or
the mod's only plugin. The version comes from that same line, never from
another plugin in the mod folder or a `[global]` one.

## Install

Copy `d2rl-d2r-rooms.dll` into `<game>/d2rloader/plugins/`. Needs D2RLoader
1.3.1 or newer (plugin ABI 4, SDK 0.3.0 services: Panel, Resource,
SharedEvent, Widget, Thread, Http, Lifecycle). Players who host or join through
a relay all need it; others do not.

The DLL carries a Windows version resource (`FileVersion`, e.g. `0.9.7`, from
`src/version.h`), so installers and D2R VR Settings can read which plugin is there.

The board address defaults to `https://d2r-rooms.d2r-rooms.workers.dev`; the
environment variable `D2R_ROOMS_SERVER` points it elsewhere.

## Relay (0.2)

When D2RLoader reports the hosted port **unreachable from outside** (its own
UPnP / PCP / NAT-PMP could not open the router), the room goes through a relay
([relay/PROTOCOL.md](../relay/PROTOCOL.md)):

- **Host:** after Create, the plugin reads `d2rloader/logs/d2rloader.log` for
  D2RLoader's verdict. "Unreachable" (or a failed router mapping with no
  "reachable" 20 s later) picks the first relay of the list whose `/healthz`
  says `active`, claims a room there and sends `{url, room, key}` to the board
  in a heartbeat. Each joiner arriving there becomes a TCP connection to the
  game on `127.0.0.1:<game_port>`.
- **Joiner:** a room with a relay opens the relay socket first, then a listener
  on `127.0.0.1:<game_port>` (127.0.0.2 / .3 when taken), and types that address
  into Join Game. If the relay refuses or does not answer, the host's address is
  tried as before.
- **The list:** `d2rloader/plugins/d2r-rooms.ini`, written with ours on the
  first start. `enabled = yes | no` (the bridge on or off: off leaves D2RLoader's
  CREATE GAME alone, with its own error when the port is closed), `mode = auto |
  always | never`, `use = <relay name>` (the relay to host on; empty = the first
  that answers); one `name = wss://address [key]` line per relay. Read again on
  every CREATE GAME, so a change made while the game runs counts for the next
  room. Guide: [docs/host_a_relay.md](../docs/host_a_relay.md).
  `[board] url = https://...` is a group's own rooms server instead of ours
  (read once when the game starts; `D2R_ROOMS_SERVER` in the environment still
  wins, for tests). Guide: [docs/SELF_HOST.md](../docs/SELF_HOST.md).
- **Status file:** `d2rloader/plugins/d2r-rooms-status.json`, rewritten with every
  change while the game runs: the plugin's version, the bridge's settings, each
  relay's state and `usage` (0..1 of its quota, from `/healthz`), the room being
  hosted and the open rooms. D2R VR Settings' Multiplayer tab shows it.
- **Status:** the panel's status line shows every listed relay (active / near
  its limit / limit reached / not answering), and each room that uses a relay
  shows its relay's state, from the relay's `/healthz` (asked at most once a
  minute).
- `game_port` is read from `d2rloader/config/d2rloader.toml` before each host or
  join.
- **Traffic:** while a relay carries a game, `d2r-rooms.log` gets a line a
  minute and one at the end, with game bytes/s and WebSocket messages/s each
  way (`relay join: traffic up 2345 B/s 25.0 msg/s, down ...`; the host's
  covers all its joiners). Messages into the relay are what Cloudflare bills.

- **Quitting:** when the game quits (`FrontEndNavigation:ToExit`) or the plugin
  unloads, the relay sockets get a WebSocket close and their threads end before
  the process goes down, at most 1 s (`exit: relay closed in 31 ms` in the log).
  Left open, quitting after hosting through a relay crashed in `webio.dll`.
  At process exit itself (DllMain) nothing of WinHTTP is called any more.

All network work runs on the plugin's own threads (WinHTTP WebSockets,
Winsock), never on the UI or game thread; only the quit waits for the close.

## Build

```
cmake -S plugin -B plugin/build -G "Visual Studio 18 2026" -A x64
cmake --build plugin/build --config Release
plugin/build/Release/d2r_rooms_tests.exe
plugin/build/Release/relay_e2e.exe ws://127.0.0.1:8080   # with a relay running (relay/README.md)
python plugin/tests/exit_test.py                           # quitting with a relay host open; a wss:// url for a real relay
```

## Version 0.1 is a probe

What D2R's front-end allows is learned from the first runs, so 0.1 logs every
UI message to `d2rloader/logs/d2r-rooms.log` (the target:command:text of each
button press) and has console commands for trying things:

| Command | What |
|---|---|
| `rooms` | show or hide the rooms list |
| `rooms-ui <panel> [<child>...]` | log a widget's rectangle and input text, e.g. `rooms-ui JoinGameModal JoinGameInputScreen InputText` |
| `rooms-msg <target> <command> [<text>]` | send a UI message as a button would, e.g. `rooms-msg FrontEndNavigation ToTCPIP` |
| `rooms-type <text>` | clear the focused text box and type text |

Open questions it answers: which message opens the TCP/IP screen; whether a
plugin panel opens in the front-end; whether a re-registered layout shows the
new list on reopen; whether typed keys reach the Join Game box.
