# SeverianOS

**A quiet Sway desktop, based on Arch Linux.**

SeverianOS boots into a finished Sway desktop. One palette, *Fuligin*, runs
from the boot menu through the login screen and the desktop to the shell
prompt: near-black with a single ember accent. Nothing in it needs AVX2, so a
ten-year-old desktop runs the same system a current laptop does.

It is small on purpose:

| measured on a ThinkPad T440p (i5-4300M, 8 GB) | |
|---|---|
| memory in use after login (one terminal, nothing else) | **570–700 MB** |

Every new feature has to justify its weight against that number. `sevbench`
measures it on your own machine the same way every time, so you can check,
and it measures the disk too. The disk figure is not quoted here: the one
that used to be was measured on 0.1.0 and has not been true for a month.

![The two ends of the bar: Sev and the workspaces on the left, the readings on the right, with quiet labels and bright values](docs/screenshots/bar.png)

<p align="center">
  <img src="docs/screenshots/settings-search.png" width="49%" alt="The settings window with a search for 'swap', showing two kernel tuning settings">
  <img src="docs/screenshots/settings-themes.png" width="49%" alt="The settings window showing four themes and the screen arrangement">
</p>

<p align="center"><em>Every setting in one window, searchable. Screens are
arranged by dragging them.</em></p>

Website: <https://getseverianos.github.io/severianos/>

> SeverianOS is not affiliated with or endorsed by Arch Linux.
> Please report SeverianOS issues here, not on the Arch forums or bug tracker.

## What you get

- **Sway**, preconfigured, with Waybar, foot, fuzzel, mako, swaylock and swayidle
- Thumbnails in the file manager, "extract here" on an archive, emoji that are
  emoji, PDFs in zathura rather than a browser, and a text file that opens when
  you click it
- **sevbrowser**, Firefox with telemetry, studies, Pocket and sponsored content
  switched off, a local start page and lean defaults (check: `about:policies`)
- **greetd + tuigreet** login, **PipeWire** audio, **NetworkManager** (iwd),
  **Bluetooth**, **power profiles**
- **zram** swap and **systemd-oomd**, so low-memory machines stay responsive
- **Settings** live in two TOML files, and every config file is generated
  from them against one schema. A file you edited by hand is never
  overwritten behind your back
- **A settings window** built from that same schema, so a new setting appears
  in it without anyone adding it. Colours, fonts, gaps, notifications, idle,
  power, kernel tuning and the screen layout are all in there
- **Four themes.** Switching one repaints the bar, menus, terminal, GTK apps
  and the text console at once, because the colours come from one place
- **A bar you put together yourself.** Load, clock speed, network speed, free
  memory, watts, what is playing: each reading is a button in the settings
- **Glass, if you like it.** One setting makes the bar, terminals and menus
  translucent over a gradient that follows the theme. It needs no other
  compositor and is off until you ask for it
- **Sev**, the face at the left end of the bar. He changes expression when a
  service fails, the disk fills or updates are waiting, and says nothing
  otherwise. Click him and he gets big: what he sees, and the handful of
  things he can do about it
- **Snapshots before every update** on btrfs, and they are in the boot menu:
  if an update breaks the desktop, start yesterday's system instead
- **systemd-boot** on UEFI, GRUB on legacy BIOS, optional full-disk encryption
- **Signed updates** from the SeverianOS repository, on top of Arch Linux
- Small tools of its own:

  | tool          | does                                                   |
  |---------------|--------------------------------------------------------|
  | `sev`         | how the system is doing, in a terminal                 |
  | `sevface`     | Sev, large, with what he sees and what he can do       |
  | `sevinstall`  | the installer (ext4 or btrfs, optional encryption)     |
  | `sevupdate`   | update the system, with a snapshot first on btrfs      |
  | `sevconf`     | every setting: `list`, `get`, `set`, `diff`, `undo`    |
  | `sevsettings` | every setting in a window (Super+Comma)                |
  | `sevtheme`    | switch, save and restore colour themes                 |
  | `sevwin`      | switch windows across workspaces (Alt+Tab)             |
  | `sevconfig`   | compare your configs with the defaults, restore them   |
  | `sevsnap`     | snapshots on btrfs; `sev rollback` goes back           |
  | `sevpkg`      | search, install and remove packages (Super+Shift+A)    |
  | `sevdisplay`  | arrange screens, saved per profile (Super+Shift+P)     |
  | `sevdirs`     | keep the home folders English, repair an older install |
  | `sevclip`     | clipboard history (Super+Shift+V)                      |
  | `sevnight`    | night light, automatic or always (Super+Shift+N)        |
  | `sevrec`      | record the screen (Super+Shift+R)                      |
  | `sevosd`      | the volume, brightness and playback display            |
  | `sevbench`    | measure memory, disk and boot time the same way        |
  | `sevedit`     | open a text file in your terminal editor               |
  | `sevwelcome`  | the short setup on the first login                     |
  | `sevbrowser`  | the browser (Ctrl+B, also Super+Shift+B)               |
  | `sevkeyboard` | pick a keyboard layout (Super+F2)                      |
  | `sevhelp`     | the shortcuts, from your own config (Super+F1)         |
  | `sevpower`    | lock · log out · reboot · power off (Super+Shift+E)    |
  | `sevdrop`     | dropdown terminal that keeps running                   |
  | `sevshot`     | screenshots to ~/Pictures/Screenshots (Super+Print)    |
  | `sevbattery`  | warns at 10 % and 5 % battery                          |
  | `sevfetch`    | system info                                            |
  | `sevtemp`     | CPU temperature for the bar, hides implausible sensors |

## Hardware

- **CPU:** any x86-64 (baseline v1, no AVX2 needed)
- **Graphics:** AMD and Intel via Mesa. **Nvidia is not supported.**
- **Firmware:** UEFI recommended (Secure Boot off), legacy BIOS works
- **Memory:** 4 GB recommended · **Disk:** 12 GB minimum, 20 GB+ recommended
- Tested machines and details: [docs/hardware.md](docs/hardware.md)
- Before you install, read [docs/known-issues.md](docs/known-issues.md)

## Install

1. Download the ISO from the releases page and check it
   (`sha256sum -c severianos-*.iso.sha256`).
2. Write it to a USB stick (all data on the stick is lost):
   `sudo dd if=severianos-*.iso of=/dev/sdX bs=4M conv=fsync oflag=direct status=progress`
3. In the firmware setup: **Secure Boot off**, boot mode **UEFI only**.
4. Boot from the stick. The live desktop starts by itself.
5. Super+D → **Install SeverianOS**. The installer erases the whole disk you pick.

Try the installer without touching anything: `sevinstall --dry-run`.
First steps after installing: [docs/getting-started.md](docs/getting-started.md).

## Build it yourself

On an Arch-based system with `archiso` and `base-devel`:

```sh
./build.sh all          # packages → local repo → ISO
scripts/vm.sh live      # boot it in QEMU
```

See [docs/building.md](docs/building.md) and [docs/publishing.md](docs/publishing.md).

## Layout

```
packages/   PKGBUILDs: severian-keyring, -branding, -config, -tools,
            -browser, -desktop, -installer
iso/        archiso profile of the live medium
docs/       getting started, known issues, hardware, design, building, publishing
scripts/    vm.sh – test in QEMU/KVM
build.sh    one script for everything
config.sh   signing key, repo URL, output paths
VERSION     the release version
```

## Security

Packages, the repository and the ISO are signed with
`614E5176E3257EA92972F3D41CC2187B6745B29E` (SeverianOS Build Key).
How to report a vulnerability: [SECURITY.md](SECURITY.md).

## License

Code: GPL-3.0-or-later (see [LICENSE](LICENSE)).
Artwork (logo, wallpaper, boot splash): CC-BY-SA-4.0 (see [LICENSE-ASSETS.md](LICENSE-ASSETS.md)).
The name and the Fuligin palette nod to Gene Wolfe's *The Book of the New Sun*.
