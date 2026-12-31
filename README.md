# Windows for Switch

![Windows for Switch](docs/images/social-preview.png)

Windows on ARM (ARM64) on the original Nintendo Switch (Tegra210 "Erista", unpatched
units that can enter RCM). Tested with Windows 11 Arm64 23H2 (build 22631) and 22H2
(build 22621). hekate starts this repository's EDK2 UEFI (`bl33.bin`), which boots
Windows from the microSD. The older coreboot boot chain is kept too.

This repository is a continuation of
[imbushuo/NintendoSwitchPkg](https://github.com/imbushuo/NintendoSwitchPkg) (the
EDK2 platform package, whose history is kept here). It adds:

- the UEFI changes needed to hand USB, power and the panel over to Windows;
- the UEFI for hekate (`bl33.bin`) and its settings screen;
- notes from bring-up.

The Windows drivers, the control center (SwitchCenter) and the SD tool (SwitchPatcher)
are in [Windows-for-Switch-Drivers](https://github.com/hayato41200/Windows-for-Switch-Drivers).

**Project site: <https://hayato41200.github.io/Windows-for-Switch/>** (installation guide, compatibility, troubleshooting)

日本語版: [README-ja.md](README-ja.md)

> **Warning:** Experimental. It runs untested power, clock and display code on real
> hardware. Nothing here writes to the eMMC, but use it at your own risk. CPU
> profiles above the default raise VDD_CPU, so use them at your own risk too.

## Getting started

The [installation guide](https://hayato41200.github.io/Windows-for-Switch/install) goes through it step by step.

The easiest way is **SwitchPatcher** (for the PC) from the
[Windows-for-Switch-Drivers releases](https://github.com/hayato41200/Windows-for-Switch-Drivers/releases).
It puts all of this on the SD:

- a Windows 11 Arm64 image (your own);
- the drivers, test signing and the control center;
- the hekate boot entry and this UEFI (`bl33.bin`, attached to the release);
- your own firmware (USB, Wi-Fi, Bluetooth, GPU).

Then pick "Windows (SwitchWOA)" in hekate. The control center updates the drivers and
the UEFI over the air.

## What works

| Feature | How |
|---|---|
| Boot to the desktop from microSD | hekate → BL31 → UEFI (`bl33.bin`, R4xxH) → Windows Boot Manager on the SD. The older chain is RCM → coreboot → UEFI |
| [UEFI settings screen](https://hayato41200.github.io/Windows-for-Switch/uefi-settings) (touch and buttons) | Since R453H. Opened with VOL+ during the logo: hardware state, boot options, rotation, brightness, Start Windows, Return to hekate, Power Off. Since R456H also Devices, Battery and Log pages. Since R457H rotation, brightness and the mode are kept after a restart |
| Windows restart and shutdown | `switchpwrbtn.sys`: restart goes back through hekate to Windows, shutdown powers off. Since 1.0.4.0 it keeps fast startup off so Shut down really powers off |
| USB host: HS and FS, hubs, keyboard, mouse, storage, RTL8153 Ethernet | UEFI brings XUSB up and leaves it running; Windows inbox `USBXHCI`. Since R389 the DSDT shows XHC0 only when XUSB came up |
| USB-C hot-plug under Windows (device: VBUS on/off; charger hub: charge + host) | UEFI R378 starts XUSB even with nothing attached; `switchbattery.sys` watches the BM92T |
| Charging through a USB-C PD hub | UEFI: BM92T sink + BQ24193 charge mode + DR_SWAP to host |
| CPU at 1020 MHz at boot; selectable 614–1766 MHz in Windows; 614 MHz while the screen is off | UEFI (PLLX + MAX77621) + `switchcpu.sys` + control center |
| Fan: automatic by temperature, or manual from the control center (100 % at 68 °C or more even in manual) | UEFI + `switchfan.sys` |
| Backlight brightness; off when Windows turns the display off | UEFI R376 (PWM0) + `switchfan.sys` + control center |
| Built-in display (WDDM display driver, rotation) | UEFI R408 (DSDT DISP) + `switchdisplay.sys` |
| GPU drawing of the screen (experimental, off by default) | UEFI R447H or later (DSDT GPU0 and its interrupts) + `switchgpu.sys` + `switchdisplay.sys`. Bring your own GPU firmware (linux-firmware `nvidia/gm20b`). Turned on under Display in the control center. The GPU powers off after 10 s idle |
| GPU mode: the whole desktop, Direct3D 9, 10 and 11, OpenGL and Vulkan programs (Arm64, x64, 32-bit) drawn on the GPU (experimental, off by default). Direct3D 9 and 10 are checked with test programs only | `switchdisplay.sys` 1.13.74 or later + `switchgpu.sys` 0.23.22 or later (DXVK, Mesa NVK and Zink are in the display driver package) |
| Joy-Con: on the rails or wireless, as one XInput controller with vibration | `switchjoy.sys` 0.6.3 or later + control center 0.19.0 or later. The left one has not been tested wirelessly yet |
| Volume buttons | DSDT `ACPI0011` + GPIO driver + inbox `hidinterrupt`; 20 ms debounce since R389 |
| Power button (display off / lock) | `switchpwrbtn.sys` (MAX77620 EN0) |
| Battery level, AC, charging | `switchbattery.sys` (MAX17050 + BQ24193) |
| Touch screen: multi-touch, press-and-hold | UEFI powers the FTM4 + `switchtouch.sys` |
| Screen auto-rotation | UEFI R379 (SPI4/I2C2 clocks, DSDT SENS) + `switchsensor.sys` (LSM6DS3H) + control center. No light sensor was found on this unit |
| Bluetooth (keyboard, audio) | UEFI R390 (chip power, DSDT BTH0) + `switchbt.sys` + inbox BthMini. Bring your own `BCM4356A3.hcd` patch. Range is very short for now |
| Wi-Fi: WPA2-Personal, DHCP, internet access, reconnects after a restart | UEFI R404/R405 (PCIe port 1, BCM4356, DSDT WLN0) + `switchwlan.sys`. Bring your own `brcmfmac4356(A3)-pcie.bin/.txt` firmware (tested 7.35.252.108). About 55 Mbit/s down / 39 Mbit/s up on fast.com |
| Audio: speakers and the 3.5 mm headphone jack (switches automatically when headphones are plugged in or out) | UEFI R402 (APE clocks, ADMA/ADMAIF/XBAR/I2S1, ALC5639 codec, DSDT AUD0) and R403 (headphone path, jack switch PV6), and on the hekate chain R445H or later (audio IO pads at 1.8 V) + `switchaudio.sys` (PortCls WaveRT, 48 kHz 16-bit stereo) |
| TV output over USB-C DisplayPort Alt Mode (a USB-C hub with DP Alt or a USB-C to HDMI adapter, with or without its own power), 1920x1080 when the TV takes it, else 1280x720, including plugging in after Windows has started | UEFI R424–R444H (BM92T DP Alt Mode, DPAUX1, SOR1 link training, DC-B and PLLD2, SOR1 pad rail LDO8, mode from the EDID, DP Alt also when the Switch powers VBUS) + `switchbattery.sys` + `switchdisplay.sys`. History in `docs/dp-alt-plan-ja.md` (Japanese) |
| The TV as a second display (Extend, Duplicate, TV only) | `switchdisplay.sys` 1.7.0 or later, chosen in Settings > Display |
| Sound on the TV | `switchaudio.sys` 1.1 or later + `switchdisplay.sys` 1.6 or later. Pick "Digital Output" (listed only while the TV is attached) |
| Timers fire on time while the screen is off | UEFI R448H (ACPI GTDT Always-on Capability). Before, a wait could last until the power button was pressed |
| Clock kept across reboots | `switchrtc.sys` reads the MAX77620 RTC (never writes it, Horizon keeps using it) and applies an offset learned at the last time sync |

Not done yet:
- The rest of sleep. Today the CPU clock drops while the screen is off; deeper CPU idle (`_LPI`) and real standby (modern standby) are not done. Hibernate writes the hibernation file, then restarts and resumes instead of staying off.
- Drawing Direct3D 12 programs, and Direct3D 8 and older ones, on the GPU. Steam's own windows and web browsers are still drawn on the CPU.
- TV output: a check with the official Nintendo dock (tested with third-party hubs and adapters); modes above 1920x1080 (the current link, two lanes at 2.7 Gbps, cannot carry 4K).
- Joy-Con gyro.
- Audio limits: the speakers and the headphones are one Windows output ("Speakers") and share one volume, so turn the volume down before plugging headphones in; the codec level is fixed (speakers -18 dB, headphones -24 dB); no microphone.

## Tested OS

- Windows 11 Arm64 23H2 (build 22631)
- Windows 11 Arm64 22H2 (build 22621)

Bring your own Windows image and license. This repository does not contain Windows.

## Which UEFI revision

- **Use R457H (the hekate build).** It is attached to the
  [Windows-for-Switch-Drivers releases](https://github.com/hayato41200/Windows-for-Switch-Drivers/releases)
  as `bl33-R457H.bin`; SwitchPatcher puts it on the SD and the control center updates it.
  - R447H: DSDT GPU0 gets the GPU interrupts (stall SPI 157, nonstall SPI 158).
  - R448H: ACPI GTDT Always-on Capability (timers wake the CPU while the screen is off).
  - R449H: with a TV adapter attached the UEFI USB stack is not started, so a restart no longer hangs. USB keyboards and drives do not work in the UEFI screens then.
  - R450H: a landscape logo during startup instead of the log (VOL- shows the log).
  - R451H: Windows starts as soon as the devices are set up, not after a fixed 45 s.
  - R453H: the settings screen (VOL+) replaces the touch boot menu.
  - R456H: Devices, Battery and Log pages in the settings screen. After the battery was unplugged, its charge comes from the voltage and unknown values are not shown.
  - R457H: the settings screen keeps rotation, brightness and the mode after a restart, in `SWOAUEFI.CFG` on the ESP (`Drivers/SdMmcDxe/SettingsFile.c`). Windows makes the file; the UEFI writes nothing else to the SD.
  - The trailing "H" marks a hekate build: the R411 work built with `-D SWITCH_HEKATE=1`. The change log per revision is at the top of `Tools/uefi/package-R457H.sh`.
- The last coreboot build is R411 (`docs/ja/uefi-revisions/`). Only the hekate builds are updated now.

## Repository layout

| Path | Contents |
|---|---|
| `AcpiTables/`, `Drivers/`, `Library/`, `NintendoSwitch.dsc/.fdf` | The EDK2 package. `Drivers/UsbPowerAuditDxe` does the board bring-up (USB/XUSB, PD and charging, DP Alt Mode, CPU clock, fan, backlight, touch power). |
| `Application/` | The settings screen (SwitchMenuApp). |
| `Firmware/` | Put the XUSB firmware here (not included; see its README). |
| `patches/edk2/` | One fix for edk2 `XhciDxe`: allocate non-coherent DMA buffers write-combined. |
| `patches/coreboot/` | Build fixes for [imbushuo/Coreboot](https://github.com/imbushuo/Coreboot) with current toolchains (coreboot chain). |
| `Tools/uefi/package-R*.sh` | The scripts the tested images were built with (paths are those of the original setup). Current: `package-R457H.sh`. |
| `Tools/Bl33/`, `Tools/make-bl33.py` | The small entry stub put in front of the UEFI FD for hekate, and the script that builds `bl33.bin`. |
| `Tools/rcm-mac/` | Sending the payload from macOS with shofel2 (coreboot chain). |
| `windows/` | Setup helpers: the login fix and the driver inventory script. The drivers themselves are in [Windows-for-Switch-Drivers](https://github.com/hayato41200/Windows-for-Switch-Drivers). |
| `website/` | Source of the [project site](https://hayato41200.github.io/Windows-for-Switch/) (VitePress). |
| `docs/` | Plans and notes such as DP Alt Mode. `docs/ja/uefi-revisions/` has per-revision notes and hardware results for the UEFI test images (Japanese). |

## Building the UEFI

1. Check out edk2 `edk2-stable202102`. Apply `patches/edk2/*.patch` (`patch -p1`).
2. Put this repository at `edk2/NintendoSwitchPkg`.
3. Build `NintendoSwitchPkg/NintendoSwitch.dsc` for AARCH64 with GCC5. Add `-D SWITCH_HEKATE=1` for the hekate build.
4. **For hekate:** build `bl33.bin` with `Tools/make-bl33.py`, which puts the `Tools/Bl33` stub in front of `TEGRA210_EFI.fd`. `Tools/uefi/package-R457H.sh` shows the exact commands.
   - On the SD's ESP, put `switchroot/switchwoa/bl33.bin` and `switchroot/switchwoa/bl31.bin`. `bl31.bin` (ARM Trusted Firmware) is not distributed; bring your own.
   - Add an entry with `l4t=1`, `boot_prefixes=switchroot/switchwoa/` and `id=SWOAHKT` to hekate's `bootloader/hekate_ipl.ini`. SwitchPatcher does this for you.
5. **For coreboot:** wrap `TEGRA210_EFI.fd` as an ELF payload and add it to a coreboot ROM built from imbushuo/Coreboot (with `patches/coreboot`), as `fallback/payload`.
   - `Tools/uefi/package-R411.sh` shows the exact commands: `objcopy` + `FvWrapper.ld` + `cbfstool`.
   - Send the ROM in RCM with shofel2. From Linux: `shofel2.py cbfs.bin coreboot.rom`. For macOS, see `Tools/rcm-mac/`.
6. Put the XUSB (USB host) firmware at the root of the SD card's ESP as `tegra21x_xusb_firmware`
   (see `Firmware/README.md`). The UEFI reads it from there at every boot; without it USB does not work.
   For a private build you can embed it instead with `-D EMBED_XUSB_FIRMWARE=TRUE`.

## What is and is not distributed

- **Distributed:** the hekate UEFI (`bl33-R4xxH.bin`), attached to the
  [Windows-for-Switch-Drivers releases](https://github.com/hayato41200/Windows-for-Switch-Drivers/releases). It contains no NVIDIA firmware.
- **Not distributed:**
  - coreboot ROMs (coreboot + UEFI). The coreboot part carries memory-training data from the console (`nx_abca2_0_3.bin`, `tegra_mtc_table_*.bin`), which cannot be redistributed; build your own as above.
  - `bl31.bin` (ARM Trusted Firmware).
  - NVIDIA firmware (XUSB, GPU) and the Wi-Fi and Bluetooth firmware. linux-firmware's `LICENCE.nvidia` allows redistribution only for use on open source operating systems. Put your own copies on the SD (SwitchPatcher or the control center can do it).
  - Windows.

## Installing the Windows drivers

The drivers, their install kits, the control center (SwitchCenter) and SwitchPatcher are in
[Windows-for-Switch-Drivers](https://github.com/hayato41200/Windows-for-Switch-Drivers).
SwitchPatcher puts everything on the SD; the manual steps are in that README. The control
center then updates the drivers and the UEFI over the air.

## Credits

- [imbushuo](https://github.com/imbushuo): NintendoSwitchPkg and the Switch coreboot.
- [CTCaer / Hekate](https://github.com/CTCaer/hekate) and Switchroot (L4T): the boot chain, and
  register sequences for the fan, touch panel, backlight, PMIC and charger.
- The Linux kernel Tegra drivers and device trees, e.g. the CPU CVB tables.
- fail0verflow: shofel2.
- Claude: Thank you for managing this GitHub repository and writing the README.

## License

GPL-2.0, the same as NintendoSwitchPkg (see `LICENSE`). Parts of the bring-up code
follow Hekate and Linux, which are also GPL-2.0.
