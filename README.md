# SeverianOS

The Linux desktop with Sev in it.

![Sev as the background: a large face made of characters follows the pointer, then a terminal opens and he falls asleep behind it](docs/screenshots/sev.webp)

Sev lives in the background. He watches the screen you work on, sleeps behind
your windows and looks worried when something is wrong. He never says a word
unless you click him. Around him is Arch Linux with a finished Sway desktop:
the bar, the launcher, the terminal, the browser and the login screen belong
together from the first boot. It is built on a ThinkPad from 2013, for machines
with AMD or Intel graphics.

You can [meet him on the website](https://getseverianos.github.io/severianos/),
where his real code runs in your browser.

[Website](https://getseverianos.github.io/severianos/) ·
[Download](https://github.com/getseverianos/severianos/releases/latest) ·
[First steps](docs/getting-started.md) ·
[Known issues](docs/known-issues.md)

> SeverianOS is not affiliated with or endorsed by Arch Linux.
> Please report problems here, not on the Arch forums or bug tracker.

## What makes it different

**You see it in his face.** Sev's expression changes when a service fails, the
disk fills up or updates are waiting, and a click tells you why. The first login
asks where you want him: in the background, or small at the left end of the bar.
In the background he uses no processor time while a window is open.

![Sev and the workspaces at the left end of the bar, the readings at the right end](docs/screenshots/bar.png)

**If an update goes wrong, you start yesterday.** On btrfs, `sevupdate` takes a
snapshot first, and the newest three are in the boot menu. The desktop comes up
as it was. `sev rollback` keeps it, a restart leaves it.

**One place for settings.** 122 of them live in one searchable window
(Super+Comma) and in two short text files. The configuration of Sway, the bar,
the terminal, the menus and GTK is generated from those:

```sh
sevconf set look.accent 7f9a65        # one colour, everywhere
sevconf set bar.net "signal down up"  # what the bar shows
sevtheme apply ash                    # or a whole theme
sevconf undo
```

A file you edited by hand is never overwritten. A file you never touched moves
along with updates.

**It stays small.** A fresh install of 0.9.0 uses 587 MiB after login, measured
in a virtual machine with one terminal open. `sevbench` measures your own.

![The desktop on a ThinkPad T440p, with three tiled terminals and the bar on top](docs/screenshots/desktop.jpg)

## What is on it

- Sway, Waybar, foot, fuzzel, mako, swaylock and swayidle
- Four themes, and a translucent look if you turn it on (`look.glass`)
- `sevbrowser`: Firefox without telemetry, studies, Pocket and sponsored tiles
- Thunar with thumbnails and archives, mpv, imv, zathura
- PipeWire, NetworkManager with iwd, Bluetooth, power profiles
- zram swap and systemd-oomd for machines with little memory
- systemd-boot on UEFI, GRUB on legacy BIOS, LUKS2 if you want it
- Signed packages from our own repository, everything else from Arch

<details>
<summary>All the small tools</summary>

| tool | what it does |
|---|---|
| `sev` | how the system is doing; also `sev doctor`, `clean`, `mem`, `tune` |
| `sevface` | Sev at full size, with what he sees and what he can do |
| `sevsettings` | every setting in a window (Super+Comma) |
| `sevconf` | every setting from a terminal: `list`, `get`, `set`, `diff`, `undo` |
| `sevconfig` | compares your files with the defaults, takes ours back if you ask |
| `sevtheme` | switches, saves and restores themes |
| `sevupdate` | updates, with Arch news and a snapshot first |
| `sevsnap` | the snapshots; `sev rollback` goes back |
| `sevhelp` | all shortcuts, read from your own configuration (Super+F1) |
| `sevwin` | goes to any window on any workspace (Alt+Tab) |
| `sevdrop` | a terminal that drops down and keeps running (Super+Alt+T) |
| `sevpkg` | searches, installs and removes packages (Super+Shift+A) |
| `sevdisplay` | arranges screens and remembers the layout (Super+Shift+P) |
| `sevkeyboard` | keyboard layout (Super+F2) |
| `sevclip` | clipboard history (Super+Shift+V) |
| `sevnight` | night light (Super+Shift+N) |
| `sevrec` | records a region (Super+Shift+R); `full` the whole screen, `audio` with sound |
| `sevshot` | screenshots to `~/Pictures/Screenshots` (Super+Print) |
| `sevpower` | lock, log out, restart, switch off (Super+Shift+E) |
| `sevbrowser` | the browser (Ctrl+B) |
| `sevosd` | the display for volume, brightness and playback |
| `sevbattery` | warns at 10 % and 5 % |
| `sevtemp` | the temperature in the bar, without sensors that talk nonsense |
| `sevbackdrop` | paints the gradient behind the glass |
| `sevlive` | draws a living background, off by default: `sevconf set look.live sev` |
| `sevdirs` | keeps the home folders English |
| `sevedit` | opens a text file in your terminal editor |
| `sevfetch` | system info |
| `sevbench` | memory, disk and boot time, measured the same way each time |
| `sevwelcome` | the short setup on the first login |
| `sevinstall` | the installer |

</details>

## Will it run on mine?

- **Processor:** any 64-bit x86, AVX2 is not needed
- **Graphics:** AMD and Intel. **Nvidia is not supported**
- **Memory and disk:** 4 GB and 20 GB are comfortable, 12 GB of disk is the minimum
- **Firmware:** UEFI with Secure Boot off, or legacy BIOS

Few machines that are not ours have run it so far. The ones that have are in
[docs/hardware.md](docs/hardware.md). If yours does or does not work, an issue
with the output of `sev hw` helps a lot.

## Install

The installer takes a whole disk and needs a network. There is no dual boot.

1. Download the ISO and its `.sha256` from the
   [latest release](https://github.com/getseverianos/severianos/releases/latest)
   and check it: `sha256sum -c severianos-*.iso.sha256`
2. Find your USB stick with `lsblk -o NAME,SIZE,MODEL,TRAN` and write the ISO to
   it. This erases the stick:
   `sudo dd if=severianos-0.9.2-x86_64.iso of=/dev/sdX bs=4M oflag=direct conv=fsync status=progress`
3. Switch Secure Boot off and start from the stick. The live system is the whole
   desktop, so look around first.
4. Super+D, then **Install SeverianOS**. btrfs is the default and
   gives you the snapshots.

`sevinstall --dry-run` asks everything and changes nothing.

## Build it yourself

On an Arch-based system with `archiso` and `base-devel`:

```sh
./build.sh all          # packages, local repository, checks, ISO
scripts/vm.sh live      # start it in QEMU
```

| | |
|---|---|
| `packages/` | what an installed system gets: configuration, tools, installer, look |
| `iso/` | the archiso profile of the live system |
| `docs/` | [building](docs/building.md), [publishing](docs/publishing.md), [design](docs/design.md), [hardware](docs/hardware.md) |
| `site/` | the website; `scripts/sev-web.sh` rebuilds the Sev on it from sevlive's code |
| `build.sh` | does everything; `./build.sh verify` checks what goes out |

## Security

Packages, the repository and the ISO are signed with
`614E5176E3257EA92972F3D41CC2187B6745B29E` (SeverianOS Build Key).
How to report a vulnerability: [SECURITY.md](SECURITY.md).

## License

Code: GPL-3.0-or-later ([LICENSE](LICENSE)). Logo, wallpaper and boot splash:
CC-BY-SA-4.0 ([LICENSE-ASSETS.md](LICENSE-ASSETS.md)). Fonts on the website: OFL.

The name and the colour fuligin come from Gene Wolfe's *The Book of the New Sun*.
