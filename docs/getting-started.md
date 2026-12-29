# Getting started

## The first minute

| key                     | does                         |
|-------------------------|------------------------------|
| Super + Enter           | terminal                     |
| Super + D               | apps                         |
| Super + Shift + B       | browser                      |
| Super + F1              | all shortcuts                |
| Super + Shift + E       | lock · log out · reboot · power off |

The bar at the top is clickable: `eth`/`wlan` opens the network settings,
`bt` the Bluetooth manager, `vol` mutes (right-click: mixer), the layout code
(e.g. `de`) switches the keyboard. Sev, the face on the left, opens at full size
with what he sees; right-click him for a menu, middle-click for the settings.

## Wi-Fi and Bluetooth

- **Wi-Fi:** click `wlan` or `offline` in the bar, or run `nmtui`.
- **Bluetooth:** click `bt`, or run `bluetui`. Pair with `p`, connect with Enter.

## Updates

```sh
sevupdate
```

When updates are waiting, the bar shows `upd N` — click it. Updates come from
Arch Linux and from the signed SeverianOS repository. Reboot after a kernel
update; `sevupdate` tells you when.

New defaults reach the files you never touched by themselves. What you edited by
hand is left alone, and `sev doctor` lists it:

```sh
sevconfig status          # which configs differ
sevconfig diff waybar     # how
sevconfig reset waybar    # take the new default (yours is backed up)
```

## Settings

Every setting lives in one of two files, and everything else is generated
from them:

```sh
sevconf list                 # what is set, and where it comes from
sevconf set look.accent 7f9a65
sevconf set look.font_size 11
sudo sevconf set --system power.lid lock
sevconf diff                 # what applying would change
sevconf undo                 # one step back
```

Your settings go to `~/.config/severian/user.toml`, the machine's to
`/etc/severian/system.toml`. From those, SeverianOS writes the Sway drop-in
`50-severian.conf`, the Waybar, foot, fuzzel, mako, swaylock, swaynag and GTK
configs, the idle times and the night light. Generated files say so in their
first line.

Two rules make this safe: a file you changed by hand is never overwritten
(`sevconf apply` says which, `--force` overrides), and if Sway refuses a
change the previous files come back by themselves. `sevsettings` (Super+Comma)
is the same thing in a window.

## Make it yours

Your own Sway settings belong in **`~/.config/sway/config.d/*.conf`**. Those
files load last, override the defaults and survive `sevconfig reset sway`.

```sh
nano ~/.config/sway/config.d/my-keys.conf
```

```
# browser on Super+W
bindsym Mod4+w exec sevbrowser
# file manager on Super+E
bindsym Mod4+e exec thunar
# remove a default binding
unbindsym Mod4+Shift+b
```

Reload with **Super + Shift + C**.

A binding of yours appears in **Super+F1** on its own. Give it a name and a
place in the list with a marker line above it:

```
## more | file manager
bindsym Mod4+n exec thunar
```

The form is `## section | what it does`; the sections are start, windows,
layout, workspaces, screen and more. Without a marker the binding is listed
under "your own bindings".

- **Settings:** Super+Comma opens a window with every setting the system has,
  grouped and searchable. It is built from the schema, so nothing is missing
  from it. `sevsettings --menu` is the old quick menu if you prefer the
  keyboard.
- **Colours:** `sev theme` lists the themes and `sev theme apply ash` switches
  one. The bar, the menus and open terminals change at once, GTK programs when
  they next start, and `sevconf undo` steps back.
  `sevtheme save mine` keeps your own colours.
- **The bar shows what you want to see.** Super+Comma → Bar has a row of
  buttons for each reading, and any number of them may be down: processor in
  percent, as a graph, the load or the clock speed; the speed of the network
  down and up; time left or watts for the battery. Below are switches for
  extras like the window title, what is playing, or the tray. In a terminal:
  `sevconf set bar.net "signal down up"`, and `off` hides a reading.
- **Virtual machines and remote desktops:** Super+F12 hands every key to the
  window you are in, Super included. The bar says `passthrough` for as long
  as it lasts; Super+F12 again ends it.
- **Glass:** `sevconf set look.glass subtle` (or `full`) makes the bar,
  terminals, menus and notifications translucent over a gradient painted from
  your theme; `off` goes back. A wallpaper you set yourself stays. Terminals
  that are already open keep their look until you open a new one. Single
  surfaces: `look.bar_alpha`, `look.term_alpha`, `look.float_alpha` (the
  dropdown and popups), `look.notify_alpha`, in percent.
- **Type looks wrong?** `sevsettings` → Appearance → Text rendering. Sharper,
  softer, or subpixel rendering off — the last one is the answer on a screen
  that is turned on its side or that is not an ordinary LCD.
- **Alt+Tab** lists every window — workspace, program and title, with the one
  you are in marked by the ember — and goes to the one you pick.
  **Alt+Shift+Tab** stays on this workspace, **Super+Alt+W** fetches a window
  to where you are.
- **Every menu is the same menu.** The launcher, the window switcher and each
  sev tool open one surface. Its size, corners and transparency are settings:
  `sevconf set look.menu_width 52`, `look.menu_radius`, `look.menu_alpha`.
- **An update went wrong?** On btrfs every `sevupdate` takes a snapshot
  first, and the newest three are in the boot menu. Pick one, look around: it
  is your system as it was, with your files. `sev rollback` in there makes it
  your system again, a restart leaves it. If the desktop still starts, `sev
  rollback` works from there too.
- **Media keys:** a keyboard with play/next/previous keys works as it should.
  Without them: **Super+Alt+Space** play/pause, **Super+Alt+Right** next,
  **Super+Alt+Left** previous. Volume and brightness are on the usual keys.
- **Home folders:** Documents, Downloads, Music, Pictures and Videos, in
  English, whatever language you install in. `sevdirs` shows them; if an
  older install still has translated names, `sevdirs fix` writes the English
  ones and `sevdirs fix --move` moves what is in the old ones.
- **Tuning:** `sev tune` shows the kernel settings next to what the kernel
  actually has, and which scheduler each disk uses. Change one with
  `sudo sevconf set --system tune.swappiness 100`; `sevconf list tune` lists
  them all with their defaults. Every value has a reason, written next to it
  in `/usr/share/severian/schema`.
- **Keyboard layout:** Super+F2 (remembered). For the console and the login
  screen: `sudo localectl set-keymap de-latin1`.
- **Wallpaper:** Super+Comma → Appearance, or
  `sevconf set look.wallpaper ~/Pictures/image.png`.
- **Living background:** `sevconf set look.live sev` puts Sev on the empty
  workspace, made of characters; `galaxy` puts a galaxy there, `off` ends it.
  It moves only while no window is open and otherwise costs nothing. With two
  screens Sev follows the pointer only while both are empty; otherwise he
  watches the screen you work on. He takes his clicks along from the bar.
- **Default apps:** `~/.config/mimeapps.list`.

## Screenshots

| key                     | does                                   |
|-------------------------|----------------------------------------|
| Print                   | region → clipboard                     |
| Shift + Print           | whole screen → clipboard               |
| Super + Print           | region → `~/Pictures/Screenshots/`     |
| Super + Shift + Print   | whole screen → `~/Pictures/Screenshots/` |

## Software

SeverianOS is Arch Linux underneath: `sudo pacman -S <package>` installs
anything from the Arch repositories. Search with `pacman -Ss <word>`.

A long-term-support kernel as a fallback: `sudo pacman -S linux-lts`, then add
a boot entry in `/boot/loader/entries/` (copy `severian.conf`, change
`vmlinuz-linux` / `initramfs-linux.img` to the `-lts` names).

## When something goes wrong

- **Desktop does not start:** switch to another console (Ctrl+Alt+F2), log in,
  and read `journalctl -b -t sway`.
- **A service failed:** `systemctl --failed`.
- **Installer problems:** the log is in `/var/log/sevinstall.log` on the
  installed system.
- **Ask / report:** GitHub issues of SeverianOS — not the Arch forums.
