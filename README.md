# Team Color Hitbox

Injectable DLL mod for Lunar Client (MC 1.8.9) that renders Seraph-style team-colored hitboxes around players.

## Features

- **Team detection** via 3-step fallback:
  1. Scoreboard team color prefix
  2. Leather armor color (Bedwars, etc.)
  3. Display name color
- **Wireframe hitbox outline** with configurable line width and opacity
- **Filled hitbox mode** with translucent team-colored boxes
- **Eye-height line** indicator
- **Through-walls** rendering toggle
- **Show/hide own team** and invisible players
- Supports both MCP and notch-obfuscated class names

## Building

### Prerequisites

- **Windows**: Visual Studio 2019+ or MinGW-w64
- **Linux (cross-compile)**: `mingw-w64` package

### Linux (cross-compile)

```bash
sudo apt install mingw-w64 cmake
chmod +x build.sh
./build.sh
```

### Windows (Visual Studio)

```cmd
mkdir build && cd build
cmake .. -G "Visual Studio 16 2019" -A x64
cmake --build . --config Release
```

### Windows (MinGW)

```cmd
mkdir build && cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build .
```

Output: `build/TeamColorHitbox.dll`

## Usage

1. Open **Lunar Client** and launch Minecraft 1.8.9
2. Join a server with teams (e.g. Hypixel Bedwars, Skywars)
3. Inject `TeamColorHitbox.dll` using any DLL injector (e.g. Process Hacker, Xenos, Extreme Injector)
4. Hitboxes will appear around players colored by their team

## Keybinds

| Key | Action |
|-----|--------|
| `INSERT` | Toggle hitboxes on/off |
| `HOME` | Toggle through-walls |
| `END` | Toggle filled mode |
| `PAGE UP` | Increase line width |
| `PAGE DOWN` | Decrease line width |
| `DELETE` | Eject/unload the mod |

## How It Works

The DLL attaches to the running JVM inside Lunar Client via `JNI_GetCreatedJavaVMs`, then uses JNI reflection to access Minecraft's game state (player positions, scoreboard teams, armor colors). It hooks `wglSwapBuffers` to render colored OpenGL hitboxes in the game's render loop.

## Disclaimer

Use at your own risk. This mod may violate Lunar Client's Terms of Service and could result in bans on multiplayer servers with anti-cheat.
