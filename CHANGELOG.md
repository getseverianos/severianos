# Changelog

## 0.8.0 — unreleased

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
  later. `scripts/release-check.sh` turns three such runs plus the hardware
  and log checks into one block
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
