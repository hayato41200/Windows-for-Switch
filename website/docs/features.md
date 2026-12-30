# What works

| Feature | Status |
|---|---|
| Built-in screen, touch, auto-rotation, brightness | Works |
| Joy-Con on the rails | Works, as one XInput controller with vibration |
| Joy-Con, wireless | Right one tested, left one not tested yet |
| Quick menu and mouse mode | Works. Hold HOME on the controller to open the menu |
| Wi-Fi | Works. Measured at about 55 Mbit/s down, 39 Mbit/s up |
| Bluetooth | Works, but only at very short range |
| Sound (speakers and headphones) | Works |
| USB-C hubs, keyboards, mice, USB drives | Works |
| TV output over USB-C | Works, up to 1920x1080, with sound |
| Battery level, charging, fan, CPU clock | Works |
| Updates from the control center | Works for the drivers, the UEFI and the control center |
| Drawing the desktop and Direct3D 9 to 11, OpenGL and Vulkan programs on the GPU | Experimental, off by default. Heavy games are too slow to play. [What has been checked](./internals/gpu.md#apis) |
| [UEFI settings screen](./uefi-settings.md) | Works. Press Volume Up during startup. It also shows the state of each device, the battery and the startup log. Changes are not saved yet |

## What doesn't work yet

- Drawing Direct3D 12 programs, and Direct3D 8 and older ones, on the GPU
- Drawing Steam's own windows and web browsers on the GPU (the CPU draws them for now)
- Real sleep (for now, the screen turns off and the CPU clock drops)
- USB 3.0 speeds
- Joy-Con gyro
- TV output above 1920x1080

## What's planned

There are no dates, and plans can change.

- **UEFI settings screen:** save the changes you make
- **GPU:** make it faster and more stable
- **Charging:** lower the clocks automatically when the charger cannot keep up
- **TV:** switch to the TV only when docked in Nintendo's own dock
- **Power:** use less power in sleep and for Wi-Fi
- **Joy-Con:** gyro support

### Ideas for later

Work on these has not started, and some may turn out not to be possible.

- **Problem reports:** collect driver versions and logs in one ZIP with a button
- **GPU clock:** raise and lower it automatically with the load
- **On-screen readings:** fps, temperature and battery level while you play
- **Per-game settings:** switch the CPU, GPU and fan settings when a game starts
- **Launcher:** pick and start games with just the Joy-Cons
- **Driver rollback:** return to the previous version if an update causes trouble
- **Charge limit:** stop charging at a level such as 80% to make the battery last longer
- **USB boot:** choose an OS or a USB drive to start from in the UEFI
- **Sharing a card with emuMMC:** Windows and emuMMC on one SD card

## What it is made of

| Part | What it does |
|---|---|
| **UEFI** (`bl33.bin`) | Starts from hekate, prepares the console and boots Windows. [Source](https://github.com/hayato41200/Windows-for-Switch) |
| **Drivers and SwitchCenter** | Make the hardware work in Windows. SwitchCenter is the app for settings and updates. [Source](https://github.com/hayato41200/Windows-for-Switch-Drivers) |
| **SwitchPatcher** | A PC tool that puts everything on the SD card. [Download](https://github.com/hayato41200/Windows-for-Switch-Drivers/releases/latest) |

For more, see [From power-on to Windows](./internals/boot.md), [Drivers](./internals/drivers.md) and [Drawing on the GPU](./internals/gpu.md).
