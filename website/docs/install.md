# Installation

You make a microSD card with **SwitchPatcher** on a PC, then start it from hekate on the Switch.

::: warning The SD card will be erased
Making a new SD erases the **whole card**. Do not use the card that holds your emuMMC. Use a separate one.
:::

## 1. What you need

- **An original, unpatched Switch** ([compatibility](./compatibility.md)) and a way to start hekate
- **A microSD card**, 64 GB or larger recommended
- **A Windows PC (x64)** with an SD card reader
- **A Windows 11 Arm64 image** (ISO, WIM or ESD). 23H2 is recommended
- **A USB-C hub and a keyboard**. Optional, but handy if Windows setup gives you trouble
- **`bl31.bin`**, used to boot and required for a new SD. Take it from LineageOS for the Switch
- **The install files of Switchroot Linux** (Ubuntu or another), for the USB, Wi-Fi, Bluetooth and GPU firmware. Just unpack them on the PC; you do not need to start Linux

Windows, `bl31.bin` and the firmware cannot be distributed here for licensing reasons.

::: details Collecting the firmware by hand
Put these files in one folder and choose it in SwitchPatcher.

| File | Used by | Where it is in Switchroot Linux |
|---|---|---|
| `tegra21x_xusb_firmware` | USB | `/lib/firmware` |
| `brcmfmac4356A3-pcie.bin` and `.txt` | Wi-Fi | `/lib/firmware/brcm` |
| `BCM4356A3.hcd` | Bluetooth | `/lib/firmware/brcm` |
| The `nvidia/gm20b` folder | GPU (optional) | `/lib/firmware`. Unpack any `.zst` files |
:::

## 2. Start SwitchPatcher

1. Download `SwitchPatcher-<version>-x64.zip` from the [latest release](https://github.com/hayato41200/Windows-for-Switch-Drivers/releases/latest) and unpack it.
2. Put the microSD card in the PC.
3. Run `SwitchPatcher.exe` and allow it to run as administrator.

<!-- Photo: the "Before you start" page of SwitchPatcher -->

## 3. Make the SD card

Go through the pages in order.

1. **Before you start:** read the notes and agree.
2. **SD card:** choose the card for the Switch. Check its size to be sure it is not another drive.
3. **What to do:** the first time, choose "Install Windows on a new SD", then the Windows image and edition.
4. **What to add:** leave the drivers, test signing and the control center on. Press "Take from the install files" and choose `switchroot\install\l4t.00` in the unpacked Switchroot files. The files that follow it, such as `l4t.01`, must all be in the same place.
5. **hekate:** turn on "Boot from hekate" and choose your `bl31.bin`. Leave `bl33.bin` empty to use the one from the release. For a new SD, also turn on "Also add or update hekate".
6. **Check and start:** read the summary and start. You type the card's size to confirm.

When it is done, eject the card with "Safely Remove Hardware".

::: details Using a card that already has Windows for the Switch
On the "What to do" page, choose one of these:

- **Patch the Windows on the SD:** keeps Windows and your data, and adds the drivers and the rest.
- **Install a Windows image:** erases only the Windows partition and installs again.
:::

<!-- Photo: the "What to add" and hekate pages -->

## 4. Start it on the Switch

1. With the Switch turned off, insert the SD card.
2. Start hekate the way you usually do.
3. Choose **Windows (SwitchWOA)** in hekate's launch menu.
4. The UEFI prints a lot of text, then Windows starts.
5. Create an account in Windows setup. You do not need a Microsoft account or a network.

The first start takes a while, so charge the battery well beforehand.

## 5. First things to do

1. Open the **control center (SwitchCenter)**. It starts when you sign in.
2. On the "Drivers" page, check that nothing is missing.
3. Press "Check for updates". Install any updates and restart.
4. Connect to Wi-Fi.

Later updates, including the UEFI, come from the same page.

## Try GPU mode (optional)

This experimental mode draws the desktop on the GPU. A blue screen or a frozen screen is possible now and then, so save your work first.

1. Make sure the GPU firmware (`nvidia/gm20b`) is installed.
2. On SwitchCenter's "Display" page, turn on "Draw the screen with the GPU" and "GPU mode (experimental)".
3. Restart Windows.

If Windows cannot start in this mode, the next start goes back to the usual drawing by itself.
