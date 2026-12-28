# Troubleshooting and FAQ

## Before installing

### Does it run on a V2, Lite or OLED?

No. They use a different chip. See [compatibility](./compatibility.md).

### Will I lose the data on my console?

This project does not write to the console's eMMC. What gets erased is the microSD card you choose in SwitchPatcher.

### Can I play PC games on it?

Some, but do not expect much speed yet. Most games are still drawn by the CPU, not the GPU.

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

Hold Volume Up while the Switch starts to open the UEFI menu, then choose to return to hekate or to power off.

### It no longer starts after turning on GPU mode

Start it again. The next start goes back to the usual drawing by itself.

## Problems while using it

### USB doesn't work

Check that `tegra21x_xusb_firmware` is on the SD. The UEFI reads it at every start. You can add it in SwitchPatcher.

If you start with a TV connected, USB does not work in the UEFI screens. It does work in Windows.

### Wi-Fi or Bluetooth is missing

The firmware may not be installed. You can add it on SwitchCenter's "Drivers" page.

### Bluetooth keeps dropping

It only works at very short range for now, and the cause is still being looked into. Keep the device right next to the console.

### My Joy-Con stopped working on the original Switch OS

After pairing a Joy-Con with Windows, attach it to the rail once while the original OS is running.

### A game sees double input from my Joy-Con

Windows also shows a wireless Joy-Con as its own gamepad (Wireless Gamepad). In the game's settings, choose only the XInput controller.

### Nothing shows on the TV

You need a USB-C hub or adapter that supports DisplayPort Alt Mode. Nintendo's own dock has not been tested yet.

### Games are slow

Most games are still drawn by the CPU. So far the GPU draws the desktop and Arm64 Vulkan programs.

### Task Manager doesn't show the GPU

The display driver does not support that view. SwitchCenter shows the GPU usage.

## Report a problem

Open an issue for the [drivers and apps](https://github.com/hayato41200/Windows-for-Switch-Drivers/issues) or for the [UEFI](https://github.com/hayato41200/Windows-for-Switch/issues). These details help:

- The console's model number and the Windows version
- The UEFI and driver versions (SwitchCenter's "Drivers" page)
- What you did and what happened
- A photo of the screen (for a blue screen, the stop code line)

Before sending, check that no serial number, MAC address or email address is visible.
