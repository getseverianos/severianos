# SeverianOS

**A quiet Sway desktop, based on Arch Linux.**

SeverianOS is a minimal, deliberate tiling system. It boots into a finished
Sway desktop with one consistent look — *Fuligin*, a near-black palette with a
single ember accent — from the boot menu to the shell prompt. It aims to run
well on as many machines as possible, from a ten-year-old desktop to a current
laptop.

It is small on purpose:

| measured on a ThinkPad T440p (i5-4300M, 8 GB) | |
|---|---|
| memory in use after login (one terminal, nothing else) | **570–700 MB** |
| disk after installation | **4.3 GB** |

Every new feature has to justify its weight against these numbers. `sevbench`
measures them on your own machine the same way every time, so you can check.

![The bar: labels in a quiet colour, values in the bright one, three groups separated by space alone](docs/screenshots/bar.png)

<p align="center">
  <img src="docs/screenshots/settings-search.png" width="49%" alt="The settings window with a search for 'swap', showing two kernel tuning settings">
  <img src="docs/screenshots/settings-themes.png" width="49%" alt="The settings window showing four themes and the screen arrangement">
</p>

<p align="center"><em>Every setting in one window, searchable — and the window is
generated from the schema, so it cannot fall behind what the system can do.</em></p>

Website: <https://getseverianos.github.io/severianos/>

> SeverianOS is not affiliated with or endorsed by Arch Linux.
> Please report SeverianOS issues here, not on the Arch forums or bug tracker.

## What you get

- **Sway** with Waybar, foot, fuzzel, mako, swaylock, swayidle — preconfigured
- **It is finished where it counts:** thumbnails in the file manager, "extract
  here" on an archive, emoji that are emoji, PDFs in zathura rather than a
  browser, and a text file that opens when you click it
- **Fuligin** theme across boot menu, console, login, desktop, GTK apps and terminal
- **sevbrowser** — Firefox with telemetry, studies, Pocket and sponsored content
  switched off, a local start page and lean defaults (check: `about:policies`)
- **greetd + tuigreet** login, **PipeWire** audio, **NetworkManager** (iwd),
  **Bluetooth**, **power profiles**
- **zram** swap and **systemd-oomd**, so low-memory machines stay responsive
- **One place for settings:** two TOML files hold what you chose, everything
  else is generated from them — and a file you edited by hand is never
  overwritten behind your back
- **A settings window that cannot rot:** it is built from the same schema the
  files are generated from, so a new setting appears in it without anyone
  adding it. Screens are arranged by dragging them; colours, fonts, gaps,
  notifications, idle, power and kernel tuning are all in there
- **Four themes** that change every surface at once — bar, menus, terminal,
  GTK apps and the text console — because the colours come from one place
- **Snapshots before every update** on btrfs, and one command back if an
  update goes wrong
- **systemd-boot** on UEFI, GRUB on legacy BIOS, optional full-disk encryption
- **Signed updates** from the SeverianOS repository, on top of Arch Linux
- Small tools of its own:

  | tool          | does                                                   |
  |---------------|--------------------------------------------------------|
  | `sev`         | how the system is doing, as an ember in the bar        |
  | `sevinstall`  | the installer (ext4 or btrfs, optional encryption)     |
  | `sevupdate`   | update the system, with a snapshot first on btrfs      |
  | `sevconf`     | every setting: `list`, `get`, `set`, `diff`, `undo`    |
  | `sevsettings` | all 90 settings in a window (Super+Comma)              |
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

- **CPU:** any x86-64 (baseline v1 — no AVX2 needed)
- **Graphics:** AMD and Intel via Mesa. **Nvidia is not supported.**
- **Firmware:** UEFI recommended (Secure Boot off), legacy BIOS works
- **Memory:** 4 GB recommended · **Disk:** 12 GB minimum, 20 GB+ recommended
- Tested machines and details: [docs/hardware.md](docs/hardware.md)
- Before you install, read [docs/known-issues.md](docs/known-issues.md)

## Install

> The image on the releases page is still **0.1.0**. Everything described
> above is in the SeverianOS repository already and reaches an installed
> system with the first `sevupdate`. The 0.8.0 image that carries all of it
> is being prepared — see [CHANGELOG.md](CHANGELOG.md).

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
