# Multi-box

Several characters at once, with the games talking to each other. It works
between games on one computer: macOS, Windows, Linux and Steam Deck.

## Playing

Start each account from the launcher's list. Each gets its own window.
PlayOnline and private server accounts can play side by side.

In any window, `/multibox` (or `/mb`) does this:

| Command | What it does |
| --- | --- |
| `follow [name]` | Walks behind that character. The name can be left out when there is only one other. |
| `followme` | The other characters follow this one. |
| `stop`, `stop all` | Stops following, here or in every game. |
| `distance <yalms>` | How close to follow, 0.5 to 20. |
| `panel` | Shows or hides the list of the other characters. |
| `reset` | Puts the list back in its place. Shift+drag moves it. |

Following takes the way the other character went, round corners and over
zone lines. It waits while this character casts, shoots or uses an item, and
while the player moves it by hand. It does not follow a warp, but goes on
once both are in one zone again.

The settings are under Config > HUD > Multi-box.

## Other platforms

Browser tabs, phones and consoles have no link to other games. The messages,
the shared characters and the mod are built there too, and do nothing until
a link exists. A link is one file, see `host/svc/ipc_link.h`.

## Messages

| Part | File |
| --- | --- |
| What addons and mods call | `host/svc/ipc.h` |
| Channels, and a message's bytes | `host/svc/ipc.c` |
| How messages travel | a link (`host/svc/ipc_link.h`) |

Callers never see the link, so an addon or a mod works the same on every
platform. The bytes are little-endian and have no process ids or structs,
because the other end may be another kind of machine.

| Link | For | State |
| --- | --- | --- |
| Local (`ipc_local.c`) | macOS, Windows, Linux | Built |

Lua addons use it through Windower's `send_ipc_message` and `ipc message`,
so `send` runs unmodified. Any addon can call `xi.addons.ipc(text)` and
listen for the `ipc` event. Switch, Wii and Web have no Lua addons: there
the features must be native mods.

### Shared characters

`host/svc/peers.h` gives each game the characters of the others: name, zone,
position, HP, MP, TP, jobs, status, target and buffs. A change is sent at
once, at most 20 times a second. Without one, a message goes once a second.
A game that says nothing for 15 seconds is dropped, which leaves time for a
slow zone change.

Mods call `peers_at()` and `peers_find()`. Lua addons call
`xi.game.peers()`, a list of tables with Windower's names where it has them:

```lua
for _, p in ipairs(xi.game.peers()) do
    print(p.name, p.where, p.zone, p.hpp, p.main_job_id, #p.buffs)
end
```

`where` is `in`, `zoning` or `out`. While a character zones, the rest is
what it last was.

The message is a list of tagged fields. A game skips a tag it does not
know, so different versions of the client work together.

### A link over the network

There is none. A message can type commands into a game, so such a link must
not trust the network:

- Off until the player pairs two devices with a code shown on one of them.
- Messages are encrypted and signed with the key made at pairing.
- iOS also needs a local network usage text in its `Info.plist`.

## Shared files

Games on one computer share the data folder. On platforms that run one game
at a time, nothing here locks or merges.

| File | How it is kept safe |
| --- | --- |
| `texcache.pack` | A game locks its pack while it runs. The next game takes `texcache.2.pack`, and so on up to 8. Each may grow to `FFXI_TEXCACHE_MB`. |
| `addons.cfg` | The launcher gives each account's game its own file (`--addons-cfg`), from client 0.2.81. |
| `saved.reg`, `modern.cfg`, `mods.cfg`, `addons.cfg` | A save changes only the lines this game changed (`runtime/portable/savefile.h`). If two games change the same line, the last one wins. |
| `fx.txt`, `settings.reg`, `gamepads.txt` | Rewritten under the same lock, `games.lock`. |
| Shader lists in the cache folder | A record is added whole, under a lock (`runtime/portable/recfile.h`). A damaged end is cut off at the next start. |
| `USER` | One folder for each character, so two games write different files. The first copy out of a read-only install is made by one game while the other waits. |

A game reads its settings when it starts, so most changes made in one window
reach the others at their next start.

## Starting accounts together

Under the launcher's account list, **New group** picks the accounts that start
together. **Play** on the group starts their games one after another, in the
order of the account list, and leaves out those already playing. Each game
starts once the one before it has loaded, or after a minute. If an account
fails, the launcher says why and goes on. **Stop** on the group, or Cancel at a
password or a code, stops the rest.

## One window for all games

On a Mac, tick **Show all games in one window** in the launcher: see
[wall.md](wall.md).

## Tests

- `python3 tools/build_posix.py svctest` runs `tests/svc/ipc_test.c`, with
  real processes. It also builds for Windows.
- `svctest` runs `tests/svc/peers_test.c`: characters shared between two
  processes, damaged messages, and games that quit, crash or go silent.
- `svctest` runs `tests/host/trail_test.c`: the way a follower walks.
- `svctest` also runs `tests/runtime/savefile_test.c`: four processes saving
  to one file, and the file lock.
- `svctest` runs `tests/runtime/recfile_test.c` too: four processes adding to
  one shader list, and damaged lists.
- `tests/addons/texcache_test.sh --game <FFXI folder>` includes a second game
  while the first holds its pack.
- `tests/addons/ipc_test.sh --game <FFXI folder>` runs two games without a
  window, with the `send` addon between them.
