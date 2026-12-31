# Troubleshooting and FAQ

## Before installing

### Does it run on a V2, Lite or OLED?

No. They use a different chip. See [compatibility](./compatibility.md).

### Will I lose the data on my console?

This project does not write to the console's eMMC. What gets erased is the microSD card you choose in SwitchPatcher.

### Can I play PC games on it?

Some light ones. With GPU mode on, games are drawn on the GPU, including 32-bit ones, but not Direct3D 12 games. See [the games tried so far](./internals/gpu.md#games).

The games tried so far and their speed are on the [GPU page](./internals/gpu.md#games). The console has 4 GB of memory, so loading can take very long. Games with anti-cheat may not run.

### Can I go back to the original OS?

Yes. Take the Windows SD card out and start the console normally.

### Can it share an SD card with my emuMMC?

Not at the moment. "Install Windows on a new SD" in SwitchPatcher uses the whole card. Use separate cards.

### Can you give me Windows or the firmware?

No. They are not distributed here, and we cannot send them to you. Please get your own.

## It doesn't start

### Windows (SwitchWOA) is missing from hekate's menu

In SwitchPatcher, turn on "Boot from hekate" on the hekate page and write to the SD again. To keep your Windows, choose "Patch the Windows on the SD".

### A blue screen with a stop code starting with `0xD`

Windows could not read the SD card. With `0xD0000FF0`, the boot file that makes the SD usable probably did not run. Patch the SD again with SwitchPatcher.

For other codes such as `0xD1…` and `0xD2…`, please report them with a photo of the screen. There is also a [guide to the codes](https://github.com/hayato41200/Windows-for-Switch-Drivers/blob/main/README.md#blue-screen-stop-codes).

### Windows doesn't start and I want to go back to hekate

Press Volume Up while the logo is on the screen. The [UEFI settings screen](./uefi-settings.md) opens, and you can return to hekate or power off from there.

### It no longer starts after turning on GPU mode

Start it again. The next start goes back to the usual drawing by itself.

### A blue screen appears now and then

`CRITICAL PROCESS DIED` can appear, for example while Windows starts in GPU mode. The cause is not known yet.

If it stays at 0 %, hold the power button to turn the console off and start it again. Small text at the bottom of the screen may name the program that stopped. A photo that includes it is a great help when you [report it](#report-a-problem).

## Problems while using it

### USB doesn't work

Check that `tegra21x_xusb_firmware` is on the SD. The UEFI reads it at every start. You can add it in SwitchPatcher.

If you start with a TV connected, USB does not work in the UEFI screens. It does work in Windows.

### Wi-Fi or Bluetooth is missing

The firmware may not be installed. You can add it on SwitchCenter's "Drivers" page.

### Bluetooth keeps dropping

It only works at very short range for now, and the cause is still being looked into. Keep the device right next to the console.

### The right Joy-Con doesn't charge or respond

This is a bug in Joy-Con driver 0.6.0. Update to 0.6.3 or later in SwitchCenter.

### The battery drains while charging, or the level is wrong

Update the battery driver to 1.0.0.14 or later. It fixes charging that stayed weak and a level that reached 0 % too early.

With a weak charger the battery can still go down during heavy work. The automatic mode of CPU driver 1.0.0.7 or later then lowers the CPU clock step by step.

### No update is offered for the battery driver

Update SwitchCenter to 0.19.1 or later first. Replacing an old battery driver by hand can hang the restart.

### The battery page in the UEFI shows "Not known" {#battery-not-known}

The battery was unplugged at some point, and its meter chip lost its setup. The battery is not broken, and the charge is still shown. Starting the original Switch OS once should bring the setup back, but this has not been checked yet.

### My Joy-Con stopped working on the original Switch OS

After pairing a Joy-Con with Windows, attach it to the rail once while the original OS is running.

### A game sees double input from my Joy-Con

Windows also shows a wireless Joy-Con as its own gamepad (Wireless Gamepad). In the game's settings, choose only the XInput controller.

### Nothing shows on the TV

You need a USB-C hub or adapter that supports DisplayPort Alt Mode. Nintendo's own dock has not been tested yet.

### Games are slow

With GPU mode off, the CPU draws them. With it on, games use the GPU (not Direct3D 12 ones), but heavy 3D games are still too slow to play. Try lower graphics settings and a lower resolution.

### Task Manager doesn't show the GPU

The display driver does not support that view. SwitchCenter shows the GPU usage.

## Report a problem

Open an issue for the [drivers and apps](https://github.com/hayato41200/Windows-for-Switch-Drivers/issues) or for the [UEFI](https://github.com/hayato41200/Windows-for-Switch/issues).

With SwitchCenter 0.20.1 or later, **Create the report** on the "Logs" page puts the versions and logs in one ZIP. Nothing is sent; attach the ZIP to the issue yourself. These details also help:

- The console's model number and the Windows version
- The UEFI and driver versions (SwitchCenter's "Drivers" page)
- What you did and what happened
- A photo of the screen (for a blue screen, the stop code line)

::: warning Do not post ZIPs made by older versions
Up to SwitchCenter 0.19.3, the ZIP from "Save troubleshooting info" contains the Bluetooth address and the names of nearby Wi-Fi networks.
:::

Before sending, check that no serial number, MAC address or email address is visible.
