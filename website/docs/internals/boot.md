# From power-on to Windows

What happens between switching the console on and seeing the Windows desktop.

| Step | What runs | What it does |
|---|---|---|
| 1 | hekate | Reads its settings from the SD card and puts BL31 and the UEFI in memory |
| 2 | BL31 | A small program that keeps running at the CPU's highest privilege level. Among other things, it starts the CPU cores |
| 3 | UEFI (`bl33.bin`) | Prepares the hardware and describes it to Windows |
| 4 | SD loader | Adds the description of the SD card slot |
| 5 | Windows Boot Manager | Loads Windows |
| 6 | Windows drivers | Run the screen, touch, Wi-Fi and the rest |

## From hekate to the UEFI

This uses hekate's L4T support, the same one that starts Linux on the Switch. As far as hekate can tell, our UEFI is the Linux bootloader.

The first 4 KB of `bl33.bin` is a small entry point that takes over from hekate. It masks interrupts and jumps to the UEFI right behind it.

## What the UEFI does

It is built from [EDK2](https://github.com/tianocore/edk2), the open-source UEFI also used on PCs, and continues [imbushuo/NintendoSwitchPkg](https://github.com/imbushuo/NintendoSwitchPkg).

Windows knows nothing about the Switch hardware, so the UEFI gets it ready first:

- **Power and clocks:** turns on what each part needs and sets the CPU to about 1020 MHz
- **USB:** loads the controller's firmware and hands it to Windows already running
- **USB-C:** switches between charging, powering USB devices and TV output
- **Wi-Fi:** brings up the PCIe link to the chip
- **Sound:** does the first setup of the audio chip

A logo is on the screen meanwhile. Hold Volume Down while it is there to see the log of this work, or Volume Up to open the [settings screen](../uefi-settings.md).

### Describing the hardware (ACPI)

On a PC, Windows learns what is in the machine, and where, from tables called **ACPI**. The Switch has none, so we write them ourselves as part of the UEFI.

The entry for the touch panel, for example, says this:

```text
Device (TCH0)
    Name        SWOA0501
    Connected   I2C3, address 0x49
    Interrupt   GPIO 185
```

Windows sees the name `SWOA0501` and loads the driver that lists the same name, `switchtouch.sys`. The `SWOA` names are our own.

The full table is in [Dsdt.asl](https://github.com/hayato41200/Windows-for-Switch/blob/main/AcpiTables/Dsdt/Dsdt.asl).

## Booting from the SD card

This was one of the hardest parts, because the SD driver that comes with Windows 11 could not boot from the Switch's card slot.

We use our own driver, `nvtsdhc.sys`, instead. Windows itself is on the card, so this driver has to load at the very start of boot, ahead of most others.

The card is also presented as a fixed disk. That lets Windows keep its page file there and use the card when memory runs short.

If the card can't be read, the driver stops with a code that starts with `0xD…`. The [guide to the codes](https://github.com/hayato41200/Windows-for-Switch-Drivers#blue-screen-stop-codes) shows where it stopped.

## Restarting and shutting down

A plain reset would start the original Switch system instead.

So `switchpwrbtn.sys` puts the copy of hekate on the SD card (`bootloader\update.bin`) in memory and then resets the console. That brings you back to hekate. With a setting in SwitchCenter, hekate then picks the Windows entry by itself and takes you straight back to Windows. To shut down, the driver asks the power management chip directly.

## Read next

- [Drivers](./drivers.md)
- [Drawing on the GPU](./gpu.md)
