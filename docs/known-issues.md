# Known issues and limits (0.9)

SeverianOS is close to 1.0 but has run on few machines that are not ours.
What it does not do, or not yet — read this before you install.

## Installation

- **The installer always uses a whole disk.** No dual boot next to Windows or
  another Linux, no manual partitioning. Use a separate disk, or install by
  hand with the Arch tools on the live medium.
- **Secure Boot must be off.** SeverianOS is not signed for Secure Boot.
- **Legacy BIOS works, UEFI is better.** Disk encryption is only offered on
  UEFI. Many computers boot USB sticks in legacy mode by default — set
  "UEFI only" (CSM off) in the firmware setup. The installer tells you when it
  started in BIOS mode.
- **The disk needs at least 12 GB,** and the processor has to be 64-bit.
- **The live medium needs a network** for installing (packages are downloaded).
- **The live medium starts with a US keyboard.** The installer asks for your
  layout first and switches to it before you type any password.

## Snapshots

- **Only on btrfs,** the installer's default. On ext4, which it suggests for
  disks under 32 GB, there is no way back from an update except installing
  older packages by hand.
- **`/home` is not part of a snapshot.** A program that has already converted
  its files for a newer version may complain in an older system.
- **A snapshot started from the boot menu is for looking and leaving.**
  Changes in it are thrown away with the next update, and pacman refuses to
  work in it. `sev rollback` makes it your system.
- **Snapshots from before 0.9 have no entry in the boot menu.** The first one
  taken with 0.9 installed has.

## Desktop

- **Glass is translucent, not frosted.** Sway cannot blur what is behind a
  window, so menus and the dropdown stay dense enough to read over text.
- **Window corners are square.** Plain Sway cannot round them.
- **Firefox theme:** uses Firefox's built-in dark theme; a Fuligin theme will
  follow once it is signed by Mozilla.

## Hardware

- **Nvidia:** not supported. On the one machine we tried, the live medium did
  not reach the desktop.
- **AMD graphics before GCN** (Radeon HD 2000–6000, APUs like the A10-6700):
  the `radeon` driver has **no Vulkan**. The desktop works (OpenGL); some games
  and apps that need Vulkan will not.
- **Temperature:** some sensors report nonsense (e.g. `k10temp` on AMD
  Trinity/Richland). `sevtemp` hides values outside 20–120 °C, so the bar may
  show no temperature on those machines.
- **Fingerprint readers, webcams:** not configured. They may or may not work.

## Updates

- Updates of the SeverianOS packages need the SeverianOS repository, which
  `sevinstall` sets up. Systems installed by hand do not get them.
- The signing key expires on **2028-11-04** and will be extended before; the
  new key arrives through `severian-keyring` like any update.
