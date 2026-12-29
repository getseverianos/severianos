# Building SeverianOS

## Requirements

An Arch-based build machine with:

```sh
sudo pacman -S --needed archiso base-devel
sudo pacman -S --needed qemu-desktop edk2-ovmf   # for testing
```

About 10 GB of free space. Never build in `/tmp` (it is RAM on most systems).

## One command

```sh
./build.sh all
```

| step       | what happens                                                      |
|------------|-------------------------------------------------------------------|
| `check`    | every dependency of every package exists in the Arch repos        |
| `packages` | `makepkg` builds each folder in `packages/` into `build/repo/`    |
| `repo`     | `repo-add` creates the `[severian]` repo database                 |
| `verify`   | checks what would go out, see below                               |
| `iso`      | copies `iso/` to `build/profile/`, wires in the repo, runs `mkarchiso` |
| `publish`  | uploads the signed repo to github.com/getseverianos/packages      |
| `release`  | tags `v$(cat VERSION)` and creates a draft GitHub release with the ISO |

The finished ISO (`severianos-<VERSION>-x86_64.iso`) lands in `OUT_DIR`
(default `~/severian/out`) with `.sha256`, `.b2` and – when signing – `.sig`.

### How the repo reaches the ISO

- **At build time** `build/profile/pacman.conf` gets `[severian]` pointing at
  `build/repo/`, so `packages.x86_64` can list `severian-desktop`.
- **On the live medium** the repo is copied to `/opt/severian/repo` and the live
  `/etc/pacman.conf` points there, so `sevinstall` can install SeverianOS
  packages onto the target disk.
- **On installed systems** `[severian]` is only added once `REPO_URL` in
  `config.sh` is set (see [publishing.md](publishing.md)).

## Changing things

| you want to change …          | edit …                                              |
|-------------------------------|-----------------------------------------------------|
| desktop defaults              | `packages/severian-config/files/etc/skel/.config/`  |
| a tool                        | `packages/severian-tools/files/usr/bin/`            |
| the living background (C)     | `packages/severian-live/source/`                    |
| browser policies, start page  | `packages/severian-browser/files/`                  |
| what the desktop installs     | `depends` in `packages/severian-desktop/PKGBUILD`   |
| the installer                 | `packages/severian-installer/files/usr/bin/sevinstall` |
| logo, wallpaper, os-release   | `packages/severian-branding/files/`                 |
| boot menu                     | `iso/syslinux/`, `iso/efiboot/`                     |
| live-only behaviour           | `iso/airootfs/`, `iso/packages.x86_64`              |

After changing a package, **raise `pkgrel`** (or `pkgver` for features) in its
PKGBUILD. Installed systems only update when the version goes up.

After changing a **shipped default**, a template or the schema:

```sh
scripts/known-defaults.sh
```

It adds the new checksums to `known-defaults`. That list is how `sevconf`
tells an old default from a file somebody edited: the first is updated at the
next login, the second is left alone. If you rename or drop a setting, write
that into `packages/severian-config/files/usr/share/severian/renamed`, so
nobody loses a value. `./build.sh verify` stops you if you forget either.

Rule of thumb: anything an installed system needs goes into a **package**.
`iso/airootfs/` is only for the live medium (live user, autologin, keyboard).

## Before publishing

```sh
./build.sh verify
```

`publish` runs this by itself; run it on its own while you are still working.
It refuses to let these mistakes out of the door:

- **a file another package owns.** This is what broke 0.3.1: we shipped
  `/etc/xdg/reflector/reflector.conf`, which belongs to `reflector`, and every
  `pacman -Syu` stopped with "conflicting files". Put our settings in
  `/usr/share/severian/` and point the service at them with a drop-in in
  `/usr/lib/systemd/system/<unit>.d/`.
- **a file in two severian packages.** pacman refuses that too.
- **a script that does not parse** (`bash -n` on every `*.install` and
  everything in `files/usr/bin/`).
- **a dependency that makes pacman ask a question.** If anything in the set
  needs a choice between providers, pacman stops and waits — and so does
  `pacstrap` inside `sevinstall`, where it looks to the user like a freeze.
  This caught `zathura-pdf-mupdf`, which required tesseract, whose `tessdata`
  has 128 providers. The check resolves the set with stdin closed and fails if
  pacman prints a provider list.

  It needs neither the network nor root: it borrows this machine's synced
  databases, puts the freshly built repo beside them, and resolves against an
  **empty** local database — which is what `pacstrap` faces. The generated
  config drops the `[severian]` section this machine already has, because that
  one points at the published repo and demands a signature our freshly built
  database does not carry — and two sections of one name make pacman refuse
  the second as already registered. Resolving against
  the installed system would hide a provider question behind a package that
  happens to be installed already. The set it resolves is every package
  `sevinstall` can pacstrap, optional paths included.
- **a shipped default that no longer matches the schema.** `sevconf` renders
  every template with nothing but the defaults and compares the result with
  the file the package ships. Add a key and forget to regenerate the shipped
  copy, and the build stops here instead of a user finding out. Regenerate
  with `sevconf render TEMPLATE > path/to/shipped/file`.

The ownership check needs the pacman file database and refreshes it with
`sudo pacman -Fy` when it is older than two days. It tests itself against a
known file first — and on the exact answer (`bash` owns `usr/bin/bash`), not
on "did something come back". The loose version of that test once passed
while the parser was misreading every line, which reported all 100 of our own
files as foreign. A self-test that only asks whether output exists tests
nothing. If a shared
path is ever deliberate, list it in `packages/.verify-allow` — and write down
why.

## Testing

```sh
scripts/vm.sh live            # live medium, UEFI
scripts/vm.sh live bios       # live medium, legacy BIOS
scripts/vm.sh install         # live medium + 20 GB test disk
scripts/vm.sh disk            # boot what you installed
scripts/vm.sh reset           # start over with an empty disk
```

Then on real hardware: write the ISO to a USB stick and boot it.
