# Compatibility

**Only the original, unpatched Switch has been tested.**

| Console | Model number | Support |
|---|---|---|
| Original (unpatched) | HAC-001 | **Supported** |
| Original (patched) | HAC-001 | Not tested |
| Longer battery life model (V2) | HAC-001(-01) | Not supported |
| Switch Lite | HDH-001 | Not supported |
| OLED model | HEG-001 | Not supported |

The model number is printed near the bottom of the back of the console.

## Original (unpatched)

These consoles can start [hekate](https://github.com/CTCaer/hekate) through a mode called RCM. The project is developed on one of them.

The model number does not tell you whether a console is patched: both kinds are HAC-001. The serial number does.

## Original (patched)

The main chip (Tegra X1, T210) is the same as in unpatched consoles, but RCM cannot start hekate. If you can start hekate another way, it may work. Nobody on this project has tried it.

## V2, Lite and OLED

These use a newer chip (T210B01, known as Mariko). Power and memory are different too, so the current UEFI cannot be used.

::: danger Do not try it on a V2, Lite or OLED
The UEFI sets voltages and clocks for the parts in the original model.
:::

## Windows versions

| Windows | Status |
|---|---|
| Windows 11 Arm64 23H2 (build 22631) | Tested |
| Windows 11 Arm64 22H2 (build 22621) | Tested |
| Windows 11 Arm64 24H2 and later | Not tested |
