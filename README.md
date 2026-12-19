# Bernoulli pipe simulation

A small C++ program that shows Bernoulli's principle in a pipe. Water flows through a pipe that changes width and height. The program draws the pipe, colours it by pressure, and moves particles along it at the real speed of the water.This is my School project,I  also use claude to help me in rendering and file reading.

![screenshot](screenshot000.png)

- **Red** means higher pressure, **blue** means lower pressure.
- The pipe is thinner where the area is smaller, and the particles move faster there.
- A height scale on the left shows the real height in metres.
- The pipe is described in a plain text file, `config.txt`, so you can change it without recompiling.

The fluid is ideal: constant density, steady flow, and no friction.

## Build

You need CMake (3.16 or newer) and a C++17 compiler. The graphics library, [raylib](https://www.raylib.com/), is downloaded automatically the first time you build, or used from your system if it is installed.

### Linux

Install the tools first.

Arch:

```
sudo pacman -S base-devel cmake raylib
```

Ubuntu / Debian:

```
sudo apt install build-essential cmake libx11-dev libgl1-mesa-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
```

Then, in the project folder:

```
cmake -S . -B build
cmake --build build
./build/bernoulli
```

Run it from the project folder, because the program reads `config.txt` from the folder you start it in.

### Windows

Install CMake and either Visual Studio (with "Desktop development with C++") or MinGW-w64. Then, in a terminal in the project folder:

```
cmake -S . -B build
cmake --build build --config Release
```

With Visual Studio the program is `build\Release\bernoulli.exe`. With MinGW it is `build\bernoulli.exe`. The build copies `config.txt` next to the program, so you can run it by double-clicking.

To hide the black console window, add `-DHIDE_CONSOLE=ON` to the first command.

### Windows build from Linux

Install MinGW-w64 (`mingw-w64-gcc` on Arch, `mingw-w64` on Ubuntu), then:

```
cmake -S . -B build-win -DCMAKE_TOOLCHAIN_FILE=mingw-toolchain.cmake
cmake --build build-win
```

The result is `build-win/bernoulli.exe`. It has no extra `.dll` files, so you can copy it with `config.txt` to any Windows computer. Windows may show a "protected your PC" warning because the file is not signed. Click "More info", then "Run anyway".

### After you change the code

Run only the build command again:

```
cmake --build build
```

You do not need to rebuild after editing `config.txt`. Close the program and start it again.

## Use

Start the program. A window opens with the pipe and the particles.

| Key | Action |
|---|---|
| `UP` | Make the animation faster |
| `DOWN` | Make the animation slower |
| `SPACE` | Pause and resume |

The speed keys only change how fast the animation plays. The physical numbers do not change. The window shows the flow rate `Q`, and a colour bar with the highest and lowest pressure in kPa.

## Config file

The program reads `config.txt` when it starts. This is an example:

```
mode     = inlet     # inlet or tank
g        = 10        # m/s^2
d        = 1000      # density, kg/m^3
p_atm    = 101325    # Pa
inlet_v  = 2.00      # speed at the start of the pipe, m/s
inlet_p  = 200000    # pressure at the start of the pipe, Pa (absolute)
p_vapor  = 2300      # Pa
lSys     = 10.00     # length of the pipe, m

# {area (m^2), height (m), position along the pipe (m)}
{0.010, -10.0,  0.0}
{0.004,   1.0,  5.0}
{0.010,  -1.0, 10.0}
```

### Settings

Write one `key = value` per line. Everything after `#` is a comment. Keys are case-sensitive.

| Key | Meaning | Unit | Used now |
|---|---|---|---|
| `mode` | `inlet` or `tank` | | read, but only `inlet` is calculated |
| `g` | gravity | m/s² | yes |
| `d` | density of the fluid (water is 1000) | kg/m³ | yes |
| `p_atm` | atmospheric pressure | Pa | not yet |
| `inlet_v` | speed at the first point | m/s | yes |
| `inlet_p` | pressure at the first point (absolute) | Pa | yes |
| `p_vapor` | pressure below which water boils | Pa | not yet |
| `lSys` | length of the pipe | m | yes |

### Pipe points

Each line `{area, height, position}` is one point of the pipe:

- **area** is the cross-section in m² and must be above 0.
- **height** is in metres, measured from any reference level you like.
- **position** is the distance along the pipe in metres.

The program draws a smooth curve through the points. Add more points for a more detailed pipe.

Rules the program checks when it loads the file:

- there are at least 2 points,
- the first position is `0.0` and the last equals `lSys`,
- the positions increase from one point to the next.

If something is wrong, the program prints the line number and closes.

## How it works

For each position `x` along the pipe, the program finds the area `A` and height `h` by interpolating between the points of the config. Then it uses two laws.

**Continuity** says that the same volume of water passes every point each second:

```
Q = A_first * inlet_v          (m^3/s)
v = Q / A                      speed at x
```

**Bernoulli's equation** gives the pressure from the speed and height:

```
P = inlet_p + 1/2 * d * (inlet_v^2 - v^2) + d * g * (h_first - h)
```

A narrow part makes the water faster, and faster water has lower pressure. A higher part also has lower pressure. This is what the colours show.

For the example config the program should give these values, which you can use as a check:

| Position | Speed | Pressure |
|---|---|---|
| 0 m (start) | 2 m/s | 200 kPa |
| 5 m (narrow hump) | 5 m/s | 79.5 kPa |
| 10 m (end) | 2 m/s | 110 kPa |

## Limits

- Only `inlet` mode is calculated. `tank` mode (a siphon fed from a water surface) is not in the program yet.
- The fluid is ideal. There is no friction, so the pressure comes back after a narrow part.
- The pipe thickness on the screen is exaggerated so that it is easy to see. The height and length scales are not equal.
- `p_vapor` is read from the config, but the program does not stop the flow when the pressure falls to it.

## Project layout

```
CMakeLists.txt         build file (Linux and Windows)
mingw-toolchain.cmake  for building the Windows version from Linux
config.txt             the pipe and the settings
lib/readF.h            declarations for the config reader
src/readF.cpp          reads and checks config.txt
src/main.cpp           physics and drawing
```

## Troubleshooting

- **"config error (line N)"**: the program found a problem on that line of `config.txt`. Check the commas, the braces and the numbers.
- **"cannot open config.txt"**: start the program from the folder that contains `config.txt`.
- **The animation is slow**: check that your computer uses its graphics card for OpenGL. On Linux, `glxinfo -B | grep "OpenGL renderer"` should not say `llvmpipe`.
