# Changelog

## Unreleased

- Sev and the galaxy need less processor time
- Sev follows the pointer while the screen is being recorded, and after it. Sway
  does not report the position then, so he takes it from his own surface

## 0.9.2 — 2026-12-29

- The installer suggests btrfs, so updates can be taken back. On disks under
  32 GB it suggests ext4, because snapshots need space
- The first login asks whether Sev should live in the background, and on the
  live medium he does
- A living background made of characters: Sev, who blinks and follows the
  pointer, or a galaxy. `sevconf set look.live sev`, or Super+Comma →
  Appearance. It moves only on an empty workspace; with a window open it
  stands still and uses no processor time. On a slow processor it draws
  fewer pictures. Off unless you choose it
- With two screens it does not keep clicks and dropped windows from the empty
  one. Sev follows the pointer wherever it is, also over a window on another
  screen (Sway 1.11 or later), and does not have to be clicked first
- Sev as the background has a head with a front and a back, and turns it. He
  watches the screen somebody works on, starts when a window comes or goes,
  looks worried when something is wrong, and likes to be stroked. Click him
  for what he sees, right-click for his menu
- While he is the background he is not in the bar as well
- `sevrec full` records the screen you are working on. With two screens it
  used to wait forever for an answer to a question nobody saw
- `sevrec full audio` records the whole screen with sound
- A red dot in the bar while the screen is being recorded; click it to stop

## 0.9.1 — 2026-12-27

- File dialogs, Thunar, the volume control and every other GTK program wear
  the theme. They were white on every installation: we asked for a dark
  Adwaita by a name GTK 3 does not have, and it quietly took the light one
- `look.ui_font`, the icon and the cursor theme reach GTK 3 programs, which
  on Wayland read them from somewhere else than we wrote them
- Home and Recent in Thunar's side pane are visible: their icons were dark on
  dark, and now take the colour of the text
- Clicking into a text field in the settings window and leaving it again
  no longer writes its value down as yours. It kept updates from changing it
- A setting put back to its default leaves `user.toml` instead of being
  pinned there
- The order of the modules in the bar can be changed with the mouse, and a
  module can move to another side. The text field for it had never worked
- Text on a button of the accent colour is readable in Ash
- `sevupdate --help` explains itself instead of starting an update
- A new website and README, and the documentation checked against the system

## 0.9.0 — 2026-12-27

### A way back that needs no terminal

- Snapshots appear in the boot menu, with systemd-boot and with GRUB. What
  starts is a writable copy, so the desktop works as usual; the snapshot
  itself is never written to. `sev rollback` in there keeps it, a restart
  leaves it. btrfs only
- pacman refuses to run inside a snapshot: `/boot` belongs to the real
  system, and a kernel installed from in there could have cost it its own
- Replaced systems are really deleted. btrfs refused because of two
  subvolumes systemd puts into every root, and the space stayed taken

### Updates reach your files

- A generated file that is still one of our older defaults is updated at the
  next login, or right after `sevupdate`. Before, an old default looked like
  an edit and stayed for ever. What you really edited is left alone, and
  `sev doctor` lists it
- A setting that gets another name takes its value along

### Glass

- `sevconf set look.glass subtle` (or `full`) makes the bar, terminals, menus
  and notifications translucent. Off by default
- Behind it the backdrop becomes a gradient painted from the theme, so each
  theme brings its own light. A wallpaper you chose yourself stays;
  `look.backdrop` decides if you want it otherwise
- `look.bar_alpha`, `look.term_alpha`, `look.float_alpha` and
  `look.notify_alpha` override one surface each, in percent. The settings
  window has a "Glass" group
- `sevconf undo` no longer mistakes the files it restores for hand edits.
  Before, every later change skipped them

### The bar shows what you choose

- Processor, memory, disk, network, volume and battery each offer several
  values, and you combine them: percent, graph, load and clock speed, network
  speed down and up, address, time left, watts and more
- New in the bar, off until you want them: disk, brightness, power profile,
  what is playing, the window title, the tray, a switch that keeps the screen
  on, and a sign when the microphone or the screen is recorded
- Every reading can be switched off. All of it is under Bar in the settings
  window, or `sevconf set bar.net "signal down up"`
- Super+F12 hands every key to one window, for virtual machines and remote
  desktops

### Themes reach everything

- Terminals that are already open change with the theme. foot reads its file
  only once, but it can be told
- The sev tools, `sevfetch` and the prompt take their colours from the
  terminal instead of carrying the ember with them, so Ash is ash everywhere
- "Bright black", which most programs use for comments, is light enough to
  read, in the text console too
- `sevfetch` shows the version of SeverianOS and not that of a package

### Smaller things

- Notifications grow with their text. They used to stop after three lines,
  which cut off half of the welcome on the live medium
- A freshly installed system can install packages right away, not only after
  its first update
- Sev offers "Snapshot" and "Go back" only where they work, asks for the
  password when he takes one, and opens as a floating window
- Switches in the settings window wear the accent colour instead of blue
- Building: `packages` asks for the passphrase before it starts, `publish`
  refuses a build that did not finish and waits until GitHub serves the
  new database

## 0.8.0 — 2026-12-09

Everything between 0.1.0 and here, in one image. Installed systems already
have it through `pacman -Syu`; this is the first medium that carries it.

### Settings live in one place

- `/etc/severian/system.toml` holds what belongs to the machine,
  `~/.config/severian/user.toml` what belongs to you. Everything else is
  generated from them: the Sway drop-in, Waybar, foot, fuzzel, mako,
  swaylock, swaynag, GTK, the idle times and the night light
- `sevconf list | get | set | unset | diff | apply | undo | export | edit`.
  One `sevconf set look.accent 7f9a65` changes the accent in eight files
- A file you changed by hand is never overwritten without `--force`,
  `sevconf undo` goes a step back, and if Sway refuses the result the
  previous files come back by themselves
- `sevconf verify-defaults` proves the defaults render exactly the files the
  packages ship, so an update changes nobody's system on its own
- `sevsettings` (Super+Comma) covers network, Bluetooth, sound, displays,
  keyboard, touchpad, power profile, default apps, appearance and reset, and
  writes through `sevconf`

### Updates you can undo

- `sevupdate` shows new Arch Linux news before it starts, clears a lock left
  by an interrupted update, and offers fresh mirrors and a second try when an
  update fails
- On btrfs it takes a snapshot before every update, kernel included, and
  keeps the newest three. `sev rollback` returns to one after a reboot.
  /home is never touched
- Mirrors are refreshed weekly

### The ember

- `sev` shows how the system is doing — failed services, a full disk, pending
  updates — as a small mascot in the bar. Right click opens settings, update,
  doctor, keys and power; `sev mascot off` if you would rather not
- `sev doctor` checks the system, `sev clean` clears the package cache, old
  logs and orphans, `sev mem` shows where the memory goes, `sev hw` what the
  graphics can do, `sevbench` measures RAM, disk and boot time the same way
  every time

### Keys

- Super+Space fullscreen, Super+T a terminal, Super+Shift+Return a floating
  one, Super+Tab between tiled and floating, Super+Shift+- puts any window
  away and Super+- brings it back
- Ctrl+Q closes a window and Ctrl+B opens the browser. Sway takes both keys
  before the program sees them; `unbindsym` in a `config.d` file gives them
  back
- Resize without a mode: Super+Ctrl with h j k l or the arrow keys. Hold
  Super and drag a window to move it, right button to resize
- Super+Alt+T opens a dropdown terminal that slides in from the top edge and
  keeps everything running when it goes away. With tmux installed the session
  survives closing the window; its prefix there is Ctrl+A, because Ctrl+B
  belongs to the browser
- Media keys work, and so does Super+Alt+Space / Right / Left on a keyboard
  that has none
- Super+Shift+V clipboard history, Super+Shift+N night light, Super+Shift+R
  screen recording, Super+Shift+P displays, Super+Shift+A packages,
  Super+D the launcher
- Super+F1 lists every key. The list is read from the Sway config that is
  really loaded, so it cannot drift from the keys, and your own bindings show
  up in it

### First start and hardware

- `sevwelcome` opens a short setup on the first login: keyboard, Wi-Fi, night
  light, updates, keys
- Video decoding works on Haswell and older Intel graphics
- Memory settings suited to compressed swap, an I/O scheduler chosen per disk
  type, and the journal capped at 200 MB
- Displays are arranged with `sevdisplay` and remembered per profile; closing
  the laptop lid turns the internal screen off

### A settings window

`sevsettings` was a menu, and a hand-written one: it had fallen to eight of
the settings the system has, and every new key in the schema made that
gap wider. There is a window now, and **it is generated from the schema**, so
it cannot fall behind — a new line there appears in the window by itself, the
way `sevhelp` reads the keys out of the live Sway config instead of keeping a
copy of them.

- **Every setting**, in eleven sections, with the description from the
  schema as the label and the key underneath it. The type decides the control:
  a switch for a yes-or-no, a dropdown for a choice, a number field, a colour
  swatch, a text field
- **Search reaches all of them at once.** The window is one long list, not a
  stack of pages — with pages, searching for "swap" could only ever filter the
  page you happened to be on, and hid the setting you meant
- **A setting you changed says so** and offers to go back to its default
- **Themes** are a section of their own, each with its colours beside it
- **Machine settings ask once.** The window never runs as root; it collects
  what you changed and asks for the password a single time through pkexec
- Nothing is written directly. Every change goes through `sevconf`, so a file
  you edited by hand is still refused and `sevconf undo` still steps back —
  and when something is refused, the window says so instead of pretending
- It wears the palette it is editing, and `Escape` closes it
- `sevsettings --menu` still opens the old menu, which keeps the everyday
  handful on the keyboard and the things that are really other programs
- Costs one new package, `python-gobject`. Python itself was already here:
  reflector, which fetches our mirrors, is a Python program

### Twenty error lines, and two of them ours

The first look at `journalctl -b -p 3` on a machine that had been running for
weeks. Eighteen of the twenty were a USB device that will not enumerate, an
`android` udev rule belonging to no package looking for a group Arch does not
have, and the management engine on Haswell giving up after three tries. None
of those is a fault and none of those is ours.

The other two were, and they appeared every time the bar was reset:

- **`sevconf apply` reloaded the bar twice.** Our Sway config starts it with
  `swaybar_command`, so reloading Sway restarts the bar already; the SIGUSR2
  we sent afterwards landed on an instance Sway was tearing down, and it said
  `Bar need to run under Wayland` on the way out. The signal is sent now only
  when Sway was left alone
- **`sev doctor` counted the lines without naming them.** "20 error line(s)"
  reads like a sick machine. It now adds where they come from, most first:
  `mostly: 7×kernel, 6×systemd-udevd, 2×waybar`

### Publishing tells you how to install what it just published

`pacman -Sy` asks GitHub whether the database changed, GitHub says no right
after an upload, and `severian is up to date` then hides the packages of a
minute ago. The `sevconfig reset` that usually follows then restores the
configuration of the version before — which is how 0.16 was first installed
without `sevface` and with the old bar. `build.sh publish` ends by saying to
use `pacman -Syyu`.

### Sev, at a size where the eyes read as eyes

Clicking the face in the bar used to open a terminal with `sev` in it. It
opens Sev now.

- **The same drawing, larger.** Not a second, bigger Sev: the four lines in
  the window are byte for byte the ones `sev` prints in a terminal, at 30px
  instead of the bar's 14. Inventing a grander version would have given
  SeverianOS two of him
- **He reacts to where you point.** Over *Update* he is awake, over *Go back*
  he is worried, over *Colours* he is pleased. That is the whole of his
  conversation, and it is the reason the window reads as a creature and not
  as a dialog
- **Click him and he blinks back.** The only thing he does that is not about
  the system
- **What he sees is also what you can do about it:** update, snapshot, go
  back, look me over, settings, colours. An action whose program is missing
  is left out rather than offered and then failing
- `sev.size` makes him bigger in the bar as well. At `large` he wants
  `bar.height` of about 30; the setting says so rather than clipping quietly
- `sevsettings --page NAME` opens on a section. It existed as an environment
  variable for testing; a button needs a real argument

### Sev

`sev` was a command. He is a resident now: the face at the left end of the
bar, where the ember used to be. The eyes are the ones the terminal face has
always had, so it is recognisably the same creature — calm `(-  -)`, awake
`(o  o)`, worried `(°  °)`.

- **He never speaks unasked.** The mood is the message; the words are in the
  tooltip and in `sev` itself. A system that is quiet everywhere else has no
  business growing a chatty mascot
- **He breathes rather than blinks.** A slow change of colour is a stylesheet
  animation and costs nothing, where changing the face would mean running a
  script every few seconds. At `sev.mood = lively` he does blink as well,
  once a minute, and the mood is then cached for a minute so the bar asking
  every five seconds costs a file read rather than a `df` and a `systemctl`
- **Click him** and he shows what he sees
- **A Sev section in the settings**, first in the list: whether he is there
  at all, how much he moves, and the two numbers that decide when he starts
  to worry. `sev.ram_warn` and `sev.disk_warn` were hardcoded until now —
  one of them was the 900 MiB regression alarm that had no business being
  invisible

### One setting for how fast things move

`look.anim` — off, slow, normal, fast — covers what SeverianOS animates
itself: the dropdown terminal's slide and Sev's breathing. It does not
promise window animation, which needs a different compositor and is not
something we are going to have.

The branching lives in `derive()`, not in the templates: at `off` the
stylesheet gets `animation: none`, not `animation: … 0ms`.

### A machine that could not start the desktop restarted for ever

Found on an HP Z8 workstation with NVIDIA graphics, the first foreign
hardware SeverianOS has ever run on. The report was "the last step, where
the picture loads". It was worse than that:

- `profile.d` ran `exec severian-session`, which ran `exec sway`. When sway
  failed, the login session ended, agetty logged in again, and it all began
  again — several times a second, for ever. A black screen that is really a
  restart loop looks exactly like a broken image, a broken stick and a
  broken machine, and gives the person nothing to tell them apart
- Neither script execs any more. When sway cannot start you land at a shell
  with the reason above it: which display devices the kernel bound a driver
  to, what sway exited with, and — where the only card is NVIDIA — that this
  is a decision of ours and not a fault of theirs
- It also suggests `WLR_RENDERER=pixman severian-session`, which usually
  draws a picture where the driver path is the problem
- `severian-session` takes `SEVSESSION_DRM`, so the no-device, NVIDIA-only
  and mixed-card cases could be tested here against a made-up `/sys` tree

### Two more of the same bug, and a version that lied

- **`upd` stood in the bar with no number** whenever there was nothing to
  update — the same mistake as the temperature, one module to the left. It
  is fixed the other way round this time: the label stays in the format
  string and a class takes the whole module away, so an older stylesheet
  ignores it instead of showing the word twice. That is the upgrade path
  0.14.2 did not have
- **`severian-branding` was still at `pkgrel=2`** while `VERSION` had moved
  to 0.8.0. The package was rebuilt with the new os-release and kept its old
  version string, so pacman never offered it: a machine upgraded from the
  repository went on calling itself SeverianOS 0.1.0 while a fresh install
  from the same ISO called itself 0.8.0

### Found by booting the ISO

The first build since November, tried in QEMU, showed two things that never
appear on a machine with real hardware:

- **A temperature reading with no sensor left the word behind.** `sevtemp`
  correctly printed nothing where there is no usable sensor, but the label
  `temp` lived in Waybar's format string, so the bar showed a heading with
  no value — on the one kind of machine most people try a distribution on
  first. The label is part of `sevtemp`'s own output now, so an empty
  reading takes the whole module with it
- **`scripts/vm.sh` checked for the UEFI firmware but not for QEMU itself**,
  so a machine with neither reported the missing packages one at a time

`sevtemp` also takes `SEVTEMP_HWMON` now, which is how the four cases above
(sensor, critical, implausible reading, no sensor at all) could be tested
without the hardware.

### Two small repairs

- **`sevconfig reset` takes more than one app.** `sevconfig reset sway mako`
  silently dropped `mako` and reset only sway — it read a single argument
  and ignored the rest. It now takes any number of them, and says how it
  works when given none
- **The archiver dependency was a dead name.** Arch replaced `p7zip` with
  `7zip`; the old name still resolves through `7zip`'s `Provides`, so the
  install test never noticed. `./build.sh check`, which looks for a real
  package, did

### Screens are arranged in the window

The first thing people looked for in the settings window was the monitors,
and the first thing they found was a button that opened a different program.

- **Drag the screens where they belong.** The window draws the layout from
  the running Sway session, and dropping a screen writes it. Edges snap to
  the screen beside them, so two monitors line up without arithmetic
- Resolution, scale, rotation and on/off, one row per screen
- The window writes none of this itself: it calls `sevdisplay`, which has
  the same `persist` it always used for the menu, so the two cannot drift
  apart. `sevdisplay place NAME X Y`, `mode`, `scale`, `rotate`, `on`, `off`
  and `list` work from a terminal and in scripts now as well
- Drawn with ordinary widgets, not a canvas: `python-cairo` is only an
  *optional* dependency of `python-gobject`, and anything drawn would have
  been a blank rectangle on a system that does not have it
- Saved layouts and the laptop-lid behaviour stay in `sevdisplay`'s menu,
  reachable from the window

### Ten settings that were missing

Things the system could do but nothing could set:

- **Focus follows the mouse pointer** (`input.follow_mouse`)
- **The mouse, apart from the touchpad**: scroll direction, acceleration
  profile and pointer speed. One setting could not serve both — a touchpad
  and a mouse want opposite scroll directions
- **Smart borders and smart gaps**: hide the frame, or the gaps, when a
  window is alone on its workspace. `smart_borders on` had been a hardcoded
  line in the Sway config since the beginning, where nothing could change it
- **Notifications**: how long one stays, how wide it is, which corner it
  appears in
- **Set the clock from the network**, beside hostname and time zone

### Everything else the window can reach

The window no longer stops where the schema stops:

- **Devices** — network, Bluetooth, sound, keyboard layout, packages,
  updates, snapshots, clipboard history and the home folders, each a row
  that opens the program that does it
- **Checks** — doctor, the measurements, what your config files have that
  the defaults do not, and resetting them. Reset asks first: it overwrites
  config files, and it is the one button here you cannot take back
- **Keys** — every shortcut, read from the Sway config that is really
  loaded through a new `sevhelp --tsv`, so the list cannot drift from the
  keys. Editing them in the window is still to come
- **About** — version, kernel, uptime, packages, memory and disk
- **The background image** has a file picker instead of a path to type
- `./build.sh verify` checks Python syntax now as well. It only ever ran
  `bash -n`, so a broken Python tool would have shipped

### The text you read all day

The look had never reached the text itself. A listing, a man page and a diff
came out in whatever colours the tools default to, which is nobody's palette.

- **How type is drawn is a setting now, and there was nothing before.** No
  fontconfig shipped at all, so hinting and subpixel order were whatever the
  defaults happened to be. `look.font_hinting`, `look.font_rgba`,
  `look.font_antialias`, `look.font_sans`, `look.font_serif` — and the
  Appearance menu asks in words, because "slight hinting" means nothing to
  most people and "sharp" does
- **`ls` is Fuligin.** Directories in brass, links in teal, a broken link in
  the ember, what runs in green, archives in violet, pictures in blue, and
  what you would rather not read — object files, backups, swap files — in
  muted grey. Plain text stays plain
- **Man pages** in brass and teal instead of a terminal's idea of bold, and
  wrapped at a width you can read without turning your head
- **`grep` and `git`** use the same colours, so a match and a diff look like
  they belong to the same system
- All of it goes through the terminal's own sixteen colours rather than a copy
  of the palette, so it follows a theme change by itself — and it is Fuligin
  in the console too, where `vt.default_*` already set those sixteen

### The palette is a thing you can swap

- **`sevtheme`** lists what there is, shows what a theme would set as colour
  next to colour, and applies it through `sevconf` — so every file is
  regenerated, a file you edited by hand is still refused, and `sevconf undo`
  steps back out of a theme you dislike
- Four themes ship: **Fuligin** (the default), **Fuligin Deep** for a panel
  that washes out, **Ember** with the fire closer, and **Ash** for when the
  system should say almost nothing
- `sevtheme save NAME` keeps your own colours as a theme, `sevtheme reset`
  returns to the ones the packages ship. A theme of your own cannot take the
  name of one that ships
- `sevconf set --no-apply` exists for this: twenty keys in a row used to mean
  twenty full renders

### The login screen

- **`sevgreet`** gives the greeter the same frame as everything else: brass
  for the border and the title, the ember for the prompt that is waiting for
  you, and room to breathe. tuigreet takes colours by name and the names land
  in the console palette, which is already ours, so this carries no hex values
- If a later tuigreet ever refuses the theme, it brings up a plain greeter and
  says so in the journal. A login screen that does not come up is worse than
  one without colours
- New installs use it. On a system already installed,
  `sudo sevgreet --write-config` points `/etc/greetd/config.toml` here and
  keeps the old file beside it

### One surface, not seven

The bar and the menus are what you look at all day, and they had grown apart
from each other. The palette did not change; the way it is used did.

- **The bar reads as readings, not as a sentence.** Every label — cpu, ram,
  temp, wlan, bt, vol, bat — is muted and its value is not, so the eye lands
  on the numbers. Before, nine readings sat in one colour at one spacing and
  the whole right side was a wall of text
- **Three groups, told apart by space alone**: what the machine is doing, what
  it is connected to, and what is yours. No separators, because a separator is
  a line you have to look at
- **Colour means attention and nothing else.** cpu and ram warm up when they
  cross 70 and 80 percent and turn to the ember at 90 and 92; everything else
  stays quiet until it has a reason
- **Everything clickable says so.** Nine readings open something and only the
  workspaces used to react to the pointer
- Every label now lives in one file. `sevupdate` used to carry its own "upd"
  inside the script while the others sat in the config
- **One menu for the whole system.** Seven tools each called fuzzel with their
  own width and row count — 16, 40, 44, 60, 80 — so seven menus looked like
  seven programs. They all go through `sevmenu` now, which passes nothing but
  the prompt: the look lives in the generated `fuzzel.ini`, in one place
- `sevmenu` counts the list itself, so a menu is exactly as tall as its
  content and never taller than `look.menu_lines`. Four choices no longer open
  a menu with eight empty rows
- The menus are **larger, rounder and slightly see-through**: `look.menu_width`,
  `look.menu_radius`, `look.menu_alpha`, `look.menu_pad` and friends are
  settings. Nothing blurs behind them — that needs a different compositor —
  so the transparency stays gentle on purpose, because without blur a
  see-through panel over a busy background reads worse than a solid one
- **Alt+Tab lists every window** and goes to the one you pick, with the window
  you are in marked by the ember: `sevwin`, in the same menu as everything
  else. Sway has no window list of its own. Alt+Shift+Tab stays on this
  workspace, Super+Alt+W fetches a window here. Like Ctrl+Q and Ctrl+B, Sway
  takes Alt+Tab before the program sees it, and `unbindsym Mod1+Tab` gives it
  back

### The desktop is finished where it was not

These were not missing features, they were holes. A double click that does
nothing teaches people the system is unfinished, and five of them were open.

- **Emoji.** We shipped Noto but not Noto's emoji, which is a separate
  package, so every emoji on every page was an empty box
- **Thumbnails.** A folder of photos in the file manager was a wall of
  identical icons. Images, video and PDFs show themselves now
- **Archives.** Right-clicking a zip offered nothing and `unzip` was not even
  installed. "Extract here" works, and so do zip, tar, xz, zstd, 7z and rar
- **PDFs** open in zathura, which weighs a few megabytes, starts instantly,
  reads with the keyboard and wears Fuligin like everything else — instead of
  starting a whole browser to read one page. Ctrl+R inverts a page for reading
  in the dark, in our palette rather than grey. It uses the Poppler backend,
  which is already here for the thumbnails; the MuPDF one would have required
  tesseract and 76 MB of OCR data, and would have stopped the install to ask
  which language of it you wanted
- **Text files** open in your terminal editor through `sevedit`, because
  double-clicking a `.txt` used to do nothing. There is still no graphical
  editor, on purpose
- `xdg-utils` is named explicitly now: it is how a program says "open this
  with whatever handles it"

### Tuning you can see and change

- The kernel settings are settings now, not a file to edit: `sevconf list
  tune` shows them, `sevconf set --system tune.swappiness 100` changes one,
  and the file is written and applied for you. The schema carries human units
  — megabytes and seconds — and the kernel units are worked out from them
- What they do: swap early, because swap is compressed RAM; keep directory
  and inode caches longer, which is what you feel on a spinning disk or an
  old APU; and cap how much unwritten data may pile up, so a large copy no
  longer stalls the desktop when the kernel flushes it
- Popular tweaks we left out on purpose: a bigger network backlog and a
  higher file handle limit do nothing measurable on a desktop, and forcing
  SATA links to full power costs a laptop battery life for no gain
- The I/O scheduler per disk type is a setting too (`tune.iosched_hdd`,
  `_ssd`, `_nvme`) instead of a fixed rule
- `sev tune` shows what is set next to what the kernel actually has, and
  which scheduler each disk really ended up with. A setting that did not take
  effect is worth more than a setting you assume took effect

### English throughout

- The system, every tool and every message are in English. The installer asks
  only for your region, for units and paper size, and the keyboard layout is
  free to choose
- The home folders are English too, whatever language you install in:
  Documents, Downloads, Music, Pictures, Videos. `sevdirs` repairs an older
  install, `sevdirs fix --move` moves what is in the translated folders

### Fixes

- The weekly mirror refresh no longer ships a file that belongs to the
  reflector package, which used to make pacman refuse every update with
  "conflicting files"
- Sway no longer warns on every reload: what is generated is bound in the
  generated file only, not twice
- `sevbench` reads the boot time and the version again, and marks a reading
  taken while a browser is open as not being the baseline
- Settings saved by `sevsettings` can no longer break the Sway config

### For anyone building it

- `./build.sh verify` checks the built packages before they go anywhere, and
  `publish` runs it by itself. It refuses a package that ships a file another
  package owns, a file that is in two severian packages, and a script that
  does not parse. The ownership check tests itself against a known answer
  first, so a clean result means the check ran
- `./build.sh verify` also proves that the defaults render exactly the files
  the packages ship, so a schema change that forgets the shipped copy cannot
  be published, and that installing the whole set asks no questions — a
  dependency with several providers makes pacman stop and ask, and `pacstrap`
  would do the same in the middle of the installer. The check wants no network
  and no root, and resolves the installer's whole package set against an empty
  database, the way a fresh install sees it. `sevconf render TEMPLATE` produces those copies, and
  `sevconf verify-defaults` runs against a checkout as well as an installed
  system
- `sevbench --save` records whether a run was a baseline at all — long enough
  after login, nothing heavy running — so a figure cannot be mistaken for one
  later.
- `build.sh release` checks that every file arrived on GitHub

## 0.1.0 — 2026-11-09

First version of SeverianOS as a real distribution.

- Own packages: `severian-branding`, `severian-config`, `severian-tools`,
  `severian-desktop` (meta), `severian-installer`
- Local `[severian]` repo, built into the live medium
- Installer `sevinstall`: UEFI (systemd-boot) and BIOS (GRUB), ext4 or btrfs,
  optional LUKS2, timezone/locale/keyboard, greetd + tuigreet, dry-run mode
- Fuligin theme: boot menu, console colours, Sway, Waybar, foot, fuzzel, mako,
  swaylock, swaynag, GTK, imv, mpv, shell prompt
- Tools: sevfetch, sevhelp, sevupdate, sevconfig, sevkeyboard, sevpower,
  sevtemp, sevwelcome, severian-session
- System: NetworkManager with iwd, zram (zstd), systemd-oomd, paccache.timer,
  fstrim.timer
- Live medium in English with US keyboard (Super+F2 to change)
- sevbrowser (`severian-browser`): Firefox with SeverianOS policies – no
  telemetry, no studies, no Pocket, no sponsored content, local Fuligin start
  page, fewer content processes; default for web links and PDFs
- Bluetooth: bluez + bluetui, Waybar module (hidden without a controller)
- polkit agent (polkit-gnome), power-profiles-daemon
- sevidle: no screen lock on the live medium (no password there)
- Installer: EFI partition mounted as vfat explicitly, visible download
  progress, stray gpg-agent no longer blocks unmounting, window stays open
- First successful install: QEMU/KVM, UEFI, ext4
- 6 px rounded corners for the launcher, notifications, tooltips and the
  start page (window corners stay square – plain Sway cannot round them)
- Firefox uses its built-in dark theme; on first login GTK and portal-aware
  apps are told to prefer dark (gsettings)
- Start page no longer clips or overlaps in small windows
- Installer asks for the keyboard layout first and switches the live
  session to it, so passwords are typed exactly as they will be at boot
- Signed packages: `severian-keyring` ships the SeverianOS key
  (614E5176E3257EA92972F3D41CC2187B6745B29E); installed systems use
  `SigLevel = Required` for `[severian]`
- `./build.sh publish` uploads the signed repo to
  github.com/getseverianos/packages (release `x86_64`)
- sevfetch shows the SeverianOS release
- Installer removes the sync databases of the live medium, so the first
  update on the new system fetches a matching, signed database
- First update delivered through the signed [severian] repo
- `sevbattery`: notifications at 10 % and 5 % battery
- `sevshot`: Super+Print saves screenshots to ~/Pictures/Screenshots
- `sevconfig` no longer reports the installer's clock-language line as a change
- Installer explains legacy BIOS mode and how to switch to UEFI
- Versioned ISO (`severianos-0.1.0-x86_64.iso`), `./build.sh release`
- Docs: getting started, known issues, SECURITY.md, hardware results
- Tested: QEMU/KVM (all install paths), AMD A10-6700 (live, radeon),
  ThinkPad T440p (installed, all hardware working; under 600 MB RAM,
  4.3 GB disk)
