# Server launcher

A Python and tkinter version of the game's `ServerLauncher.exe` (2004), for Windows and Linux. It edits the
dedicated server configs in `ServerConfigs\` and starts one of three servers on them:

| Server choice  | Program                                                     |
|----------------|-------------------------------------------------------------|
| HD2 Original   | `HD2DS.exe` (under Wine off Windows)                        |
| HD2 Datadisk   | `HD2DS_SabreSquadron.exe` (under Wine off Windows)          |
| HD2 Port       | `OpenHD2DS.exe` on Windows; `OpenHD2DS` or `hd2ds_sabresquadron` elsewhere (or the older name, `HD2DS_Port`) |

The window works like the original's: a list of configs (New, Delete, Duplicate), the server to run, and the
Maps, General, Advanced and Coop tabs. Its texts come from the game's `ServerLauncher.dat`, so they follow the
game's language. Its map lists come from `mpmaplist.txt`. For HD2 Port, the changes in the game folder's
`Tables/OpenHD2/maps.toml` ([docs/Data_Tables.md](../../docs/Data_Tables.md)) count too, with Python 3.11 or later. The
launcher does not look into the archives in the `Mods` folder, so it does not show maps that only a mod there adds.

## Running it

Python 3.10 or later with tkinter. On Debian, Ubuntu or Mint tkinter is a separate package: `sudo apt install python3-tk`.

```
python server_launcher.py --game-dir <game folder>
```

Without `--game-dir` it looks for the game in the current folder, then next to the script, then in the folder
used last time. Failing those, it asks. A game folder is one with one of the servers in it.

`File > Settings...` holds:

- the game folder;
- the port's server program, if it is not in the game folder under one of the names above;
- off Windows, the Wine command for the original servers (default `wine`), and whether the port's server opens
  in a terminal window (default on).

They are kept in `%APPDATA%\hd2_server_launcher.json`, or `$XDG_CONFIG_HOME/hd2_server_launcher.json`
(`~/.config` by default).

## What it does the same as the original

- Config files are the same console commands in the same order, ending in `server`, written in the system's ANSI
  code page. A config the original wrote reads back and writes out byte for byte the same.
- The defaults, per-style defaults, slider ranges, field lengths and which controls each style turns off.
- The checks before a start: a session name, at least one map, every map in the style's list, the port in
  2000..65531, no running server with the same session name, the four ports from the chosen one free (internet
  only). For HD2 Original, the warnings about the cooperative style and about Datadisk maps.
- The config is saved before a start, on switching configs, and on closing. Double-clicking a config starts it.
  Changing the style asks first and resets the values to that style's defaults. With no configs at all,
  `Default.cfg` is made.
- The server starts in the game folder with `-cmd -exec <game folder>\ServerConfigs\<name>` and keeps running when
  the launcher closes.

## Where it differs

- It saves a config only when its values changed, so a config edited by hand keeps its comments and layout until
  it is changed here. Keywords it does not know are kept, before `dedicated 1`.
- On this branch it has no boxes for the settings of `main`'s server that the 1.12-compatible one does not have
  ([which](../../docs/1.12_Compatible_Build.md)). A config made for `main`'s server keeps them; this branch's server
  refuses each as an unknown command and goes on with the next line.
- `main`'s launcher has the port's own settings: Compass on the General tab (every style), and Knife takedowns, Carry bodies and
  Uniform disguise and stealth meter on the Coop tab. They can be changed with HD2 Port chosen as the server.
  A tick writes `compass 1`, `knifetakedowns 1`, `carrybodies 1` or `coopdisguise 1`, and an empty box writes a
  `0`. A dash (a shaded box in some themes) means the config does not give the setting, so the server's own
  `[Game]` setting decides. The original servers do not have these keywords: a config with any of them is started
  there from a copy without them, `ServerConfigs\ForOriginals\<name>`.
- It can start the port's server. On Windows that server gets its own console window.
- Off Windows, the original servers run under Wine with the config as `ServerConfigs\<name>`, and the port's
  server runs as `<program> -cmd -exec ServerConfigs/<name>`. The port's server runs in a terminal window so its
  console can be used: `$TERMINAL` if set, otherwise the first of `x-terminal-emulator`, `gnome-terminal`,
  `konsole`, `xfce4-terminal`, `mate-terminal`, `lxterminal`, `kitty`, `alacritty`, `foot` and `xterm` found.
  Turn the terminal off in Settings to run the server without one.
- On Linux, "a server with this session name is running" is the port's own lock file
  (`$TMPDIR/hd2ds_<session>.lock`), not a Windows mutex. Like the Windows mutex, the port takes it only when the
  config has `autorestart 1`. The original servers under Wine cannot be checked this way.
- While it is open, it says in its status line when a server it started exits with an error. (With a terminal,
  that is the terminal's exit code.)

## Files

- `launcher_core.py`: everything but the window: the config format, map lists, texts, checks and starting
  the servers. It does not need tkinter.
- `server_launcher.py`: the window.
- `test_launcher_core.py`: tests of the core. Run them with

  ```
  python -m unittest discover -s tools/server_launcher -v
  ```

  Set `HD2_GAME_DIR` to a game folder to also read that folder's `ServerLauncher.dat`, `mpmaplist.txt` and
  `ServerConfigs\Default.cfg`.
