# UEFI settings screen

This screen opens before Windows starts. You can check the state of the console, choose what to start, or go back to hekate.

This page describes **UEFI R457H**. The version is shown at the top left of the screen. The values in the pictures are samples.

## Open it

1. Choose **Windows (SwitchWOA)** in the hekate boot menu.
2. Press **Volume Up** while the logo is on the screen.

If you press nothing, Windows starts as usual.

## Controls

Use the touch screen or the buttons on the console.

| Control | What it does |
|---|---|
| Volume Up / Volume Down | Move to the previous or next item |
| Short press on the power button | Select |
| Hold the power button for about a second | Go back. In Easy Mode, close the screen and go on with the start |
| Touch | Select the item you touch |

With a USB keyboard, the arrow keys, Enter and Esc work too.

## Easy Mode

This is the first screen, with the most common things in one place.

![Easy Mode, with console information, temperature, battery, fan and the list of things to start](/images/uefi/easy.png)

- **Boot Priority:** what can be started. Touch an item to start it now
- **Display:** screen rotation and brightness
- **Start Windows:** starts Windows
- **Return to hekate:** restarts into hekate
- **Power Off:** turns the console off

**Advanced Mode** at the bottom right opens the detailed pages.

## Advanced Mode

Choose a page with the tabs at the top. **Easy Mode** at the bottom right goes back to the first screen.

| Tab | What it shows |
|---|---|
| Main | Console information and the UEFI version |
| Boot | Choose what to start |
| Display | Rotation (180°) and brightness |
| [Devices](#devices) | Whether each device was set up |
| [Battery](#battery) | The state of the battery |
| Tools | The standard UEFI Boot Manager and the UEFI Shell, a command line. Both are shown in portrait. The Shell needs a USB keyboard |
| Monitor | Temperature and fan |
| [Log](#log) | The startup log |
| Exit | Start Windows, return to hekate or power off |

### Devices {#devices}

This page shows whether each device was set up during startup.

![Devices page, with Ready, Off or Problem and the reason for each device](/images/uefi/devices.png)

| Shown | Meaning |
|---|---|
| Ready | It was set up |
| Off | It is not in use, for example when no TV is connected |
| Problem | It could not be set up. The small text below says why |

If a device is Ready here but does not work in Windows, the cause may be in its Windows driver.

### Battery {#battery}

![Battery page, with charge, voltage, temperature, full charge, health and charge cycles](/images/uefi/battery.png)

- **Voltage and current:** a current with + means charging, with − means the battery is being used
- **Full charge:** what the battery holds now, and what it held when new
- **Health:** how much a full charge holds compared with a new battery
- **Charge cycles:** roughly how many times it has been charged

If Full charge says "Not known", see [the FAQ](./faq.md#battery-not-known).

### Log {#log}

This is the record of what the UEFI did during startup.

![Log page, with the startup log as text and a possible problem in yellow](/images/uefi/log.png)

- **Older / Newer:** the previous or next page
- **First / Last:** the beginning or the end
- **Possible problems:** only the lines that may be a problem. Press it again to see all lines

Lines with words such as "FAIL" or "not found" are yellow. A yellow line does not always mean that something is broken.

## Good to know

- **Changes are saved automatically.** Rotation, brightness and the mode (Easy / Advanced) stay when the Switch is turned off. "Saved." appears at the bottom left.
- **If it says "Kept until the restart.",** the file for the settings is missing. In SwitchCenter 0.20.1 or later, open "Updates" on the "Drivers" page and press **Let the UEFI save its settings...**
- **The rotation of Windows** is changed in Windows itself.
- **If you start with a TV adapter connected,** USB keyboards and drives do not work on this screen. They work in Windows.

## When something doesn't work

Take photos of the **Devices** page and of "Possible problems" on the **Log** page, and attach them to [a report](https://github.com/hayato41200/Windows-for-Switch-Drivers/issues). They show where the startup went wrong and make the cause easier to find.
