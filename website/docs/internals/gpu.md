# Drawing on the GPU

The Switch has an NVIDIA **GM20B** GPU. It is from the Maxwell generation, like the GeForce GTX 900 series for PCs, but there is no Windows Arm64 driver for it.

This page is about **GPU mode**, which is experimental and off by default.

## Without it, the CPU draws

With GPU mode off, the CPU draws everything. Windows includes a way to do this when there is no GPU (WARP), so programs still work. They are just slow.

`switchdisplay` then sends the finished picture to the screen. If you turn on only "Draw the screen with the GPU", the GPU helps with that copy.

## The path in GPU mode

In GPU mode, the desktop reaches the screen in this order:

| Step | What runs | What it does |
|---|---|---|
| 1 | Windows (DWM) | Combines the windows into one desktop, using Direct3D 11 |
| 2 | `swrumd.dll` | Takes the Direct3D commands from Windows and passes them to DXVK |
| 3 | DXVK | Turns Direct3D into Vulkan |
| 4 | NVK (Mesa) | Turns Vulkan into commands the GM20B understands |
| 5 | `switchgpu.sys` | Manages the GPU's power, memory and command queues, and hands it the work |
| 6 | GM20B | Draws |
| 7 | `switchdisplay.sys` | Puts the finished picture in screen memory and switches to it |

[DXVK](https://github.com/doitsujin/dxvk) and [NVK](https://docs.mesa3d.org/drivers/nvk.html) are open-source projects also used for games on Linux. They do the largest part of the work: turning drawing commands into something the GPU can run.

This project adds the pieces around them: `swrumd.dll` connects them to Windows, `switchgpu.sys` runs the GPU, and `switchdisplay.sys` shows the result. NVK also has changes to make it work on Windows with `switchgpu`.

Vulkan programs skip steps 1 to 3 and start at NVK. OpenGL programs go through [Zink](https://docs.mesa3d.org/drivers/zink.html) (also part of Mesa), which turns OpenGL into Vulkan, and then NVK.

## Waking the GPU

Before the GPU accepts any commands, `switchgpu` has to:

1. Turn on the GPU's power and clocks.
2. Load firmware into the small processors inside the GPU, in order. The GPU checks signatures, so NVIDIA's own files are needed, unchanged.
3. Create the GPU's initial state once and save it.
4. Set up the channels that commands are sent through.

The first thing it ever drew this way was a 64×64 square in a single color.

When nothing uses the GPU, the driver turns its power off.

## When something goes wrong

GPU mode is experimental, so there are ways back:

- **The GPU stops responding:** the driver notices within a few seconds and restarts the GPU
- **Windows can't start in GPU mode:** a start only counts as successful after 90 seconds. If Windows stops before that, the next start goes back to the usual drawing

## What uses the GPU today {#apis}

| What is drawn | Drawn by |
|---|---|
| Desktop and Explorer | GPU |
| Direct3D 11 programs and games | GPU. Checked with benchmarks and games |
| OpenGL programs (up to 4.5) | GPU. Checked with test programs and CrystalMark Retro |
| Vulkan programs (up to 1.3) | GPU. Checked with test programs and three PSP games in PPSSPP |
| Direct3D 9 and Direct3D 10 programs | GPU. Checked with test programs only |
| Steam's own windows, browsers such as Edge | CPU |
| Direct3D 12, Direct3D 8 and older | Not supported on the GPU |

This is for Arm64, x64 and 32-bit programs; each kind has its own copy of these parts. Direct3D 11 uses the GPU since drivers-2026.12.29, the others since drivers-2026.12.30.

If a program does not work, please [report it](https://github.com/hayato41200/Windows-for-Switch-Drivers/issues) with its name, its kind (Arm64, x64 or 32-bit), what happens and the driver version.

Known problem: old OpenGL programs that draw thousands of single polygons one by one are very slow.

### Games tried so far {#games}

| Game | Result |
|---|---|
| Among Us (x64) | About 21 fps in practice mode |
| Human: Fall Flat (32-bit) | About 18 fps on the title screen with lowered graphics |
| osu! | Menus and song selection checked, playing not yet |
| SHRED A BILLION | Drawn correctly, but at about 3 fps, too slow to play |

#### PSP games in PPSSPP {#ppsspp}

Tried with the Arm64 version of [PPSSPP](https://www.ppsspp.org/) 2.0.1, Vulkan and the original resolution (1x).

| Game | Result |
|---|---|
| Final Fantasy II | Full speed (60 fps) in the movie, title and a battle |
| Monster Hunter Portable 2nd G | Full speed (30 fps) in the village. Hunting has not been measured yet |
| Gran Turismo | About 65% speed in a race. With frame skipping, almost full speed, drawing about 30 fps |

The Arm64 version is the better choice: the x64 version ran at about 50 to 90% speed on the PSP's home menu, where the Arm64 version ran at full speed.

### Low memory {#memory}

When a game needs more memory than there is, large textures are loaded at a lower resolution.

## Source code

- [switchgpu](https://github.com/hayato41200/Windows-for-Switch-Drivers/tree/main/drivers/SwitchGpu): the GPU driver
- [switchdisplay](https://github.com/hayato41200/Windows-for-Switch-Drivers/tree/main/drivers/SwitchDisplay): the display driver
- [swrumd](https://github.com/hayato41200/Windows-for-Switch-Drivers/tree/main/drivers/SwitchRender/umd): the Direct3D side
- [mesa](https://github.com/hayato41200/Windows-for-Switch-Drivers/tree/main/mesa): changes to NVK and how to build it
