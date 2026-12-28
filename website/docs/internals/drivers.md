# Drivers

There are no Windows drivers for most of the Switch's hardware, so this project writes its own.

## Hardware and drivers

| Part | Chip | Driver |
|---|---|---|
| GPIO (signal lines for buttons and more) | Tegra X1 | `tegra210gpio` |
| I2C (the bus between chips) | Tegra X1 | `tegra210i2c` |
| Screen and TV | Tegra X1 | `switchdisplay` |
| GPU | Tegra X1 (GM20B) | `switchgpu` |
| CPU clock | Tegra X1, MAX77621 | `switchcpu` |
| microSD | Tegra X1 | `nvtsdhc` |
| Touch | STM FTM4 | `switchtouch` |
| Battery, charging, USB-C | MAX17050, BQ24193, BM92T | `switchbattery` |
| Fan, screen brightness | TMP451 (thermometer) | `switchfan` |
| Power button | MAX77620 | `switchpwrbtn` |
| Clock | MAX77620 | `switchrtc` |
| Motion sensor | LSM6DS3H | `switchsensor` |
| Sound | ALC5639 | `switchaudio` |
| Wi-Fi | BCM4356 | `switchwlan` |
| Bluetooth | BCM4356 | `switchbt` |
| Joy-Con | – | `switchjoy` |
| USB, volume buttons | – | Come with Windows |

The source is in the [drivers folder](https://github.com/hayato41200/Windows-for-Switch-Drivers/tree/main/drivers).

## The two that others build on

Many drivers depend on `tegra210gpio` and `tegra210i2c`. Touch, for example, works like this:

1. A finger touches the screen, and the touch chip signals it on a GPIO line.
2. `tegra210gpio` passes that on to `switchtouch`.
3. `switchtouch` reads the finger's position through `tegra210i2c`.
4. It reports the position to Windows as an ordinary touch screen would.

That last step matters most: Windows and its programs never need to know they are on a Switch. The battery looks like a laptop battery, and the Joy-Cons look like an Xbox controller (XInput).

## Some unusual ones

### Clock

We never change the clock that the original Switch OS uses. The driver remembers how far it is from Windows time and adds the difference at startup.

### Wi-Fi

The Wi-Fi chip is on PCIe, but the PCIe driver in Windows can't find it there. The UEFI brings up the link first, and `switchwlan` then talks to the chip directly.

### USB-C

One port does charging, USB devices and TV output. `switchbattery` sees what was plugged in and switches the port over. For a TV, it tells `switchdisplay`, which adds a second screen.

### Joy-Con

The Joy-Cons on the rails talk over a serial connection. The protocol code is ported from [hekate](https://github.com/CTCaer/hekate).

A service that comes with the driver, `switchjoysvc`, pairs a Joy-Con over Bluetooth when it is on the rail. It stays part of the same controller after you take it off.

### CPU and fan

`switchcpu` changes the CPU clock and, on the automatic setting, follows the load. Going up, it raises the voltage first; going down, it lowers the voltage last. `switchfan` sets the fan speed from the temperature. At 68 °C or more the fan runs at full speed, even on the manual setting.

## Firmware you bring yourself

The Wi-Fi, Bluetooth, USB and GPU hardware each run a small program of their own, called firmware. It has to be loaded again after every power-on.

We are not allowed to distribute these files, so the [installation guide](../install.md) explains how to get them. The UEFI loads the USB firmware, and the Windows drivers load the others.

## Why test mode is needed

Windows normally loads only drivers signed by Microsoft. Ours have a test signature, so Windows has to run in test mode. That is why "Test Mode" appears in the corner of the screen.

## Read next

- [From power-on to Windows](./boot.md)
- [Drawing on the GPU](./gpu.md)
