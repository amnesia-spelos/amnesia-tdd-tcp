# Amnesia-TDD-TCP

_A fork of Frictional Games' Amnesia: The Dark Descent aiming to create a TCP communication protocol for client application to interact with or control the game_

## 🎯 Project Goals

Unlike other forks of the game, our project focuses primarily on:

- 🗃️ Language agnostic interface

_Control the game from any language, any environment, you bring your own tools._

- 🧪 Developer facing functions

_Developing a standard custom story? Don't ship with amnesia-tdd-tcp, use it to make your development life easier._

## 💻 Setting up your Development Environment

The Windows game build is verified with Visual Studio 2026 and its `v145` MSVC toolset. In the Visual Studio Installer, install the **Desktop development with C++** workload and make sure these individual components are selected:

- MSVC v145 C++ x86/x64 build tools
- A Windows 10 or Windows 11 SDK

The game is a 32-bit application, so the x86 compiler and libraries are required. CMake is not required for this Windows workflow.

From a PowerShell prompt at the repository root, run:

```powershell
.\scripts\build-windows.ps1
```

The script extracts `src/HPL2/dependencies.zip` when needed and builds the Amnesia game in Release configuration. The game project builds the HPL2 static library first through its project reference, so the engine is built once per run. The game precompiles `StdAfx.h`, which pulls in the engine's `hpl.h`, and force-includes it in every game source. Game sources therefore don't need to include it themselves, and editing an engine header rebuilds the precompiled header before the game sources. The executable is written to `artifacts/Release/Amnesia.exe`; it is not copied into a Steam installation automatically.

Builds are incremental. After you add, remove, or reorder a class's data members in a header, run `.\scripts\build-windows.ps1 -Rebuild`. Otherwise objects compiled against the old layout can stay in the build, and the game crashes at runtime even though the build succeeds. A rebuild compiles the engine and the game from scratch and takes about a minute; an incremental build after editing one game source takes a few seconds.

To run every test script and list any that fail, run `.\scripts\build-windows.ps1` first, then:

```powershell
.\scripts\test-all.ps1
```

The legacy Game Interaction Protocol contract can be exercised without an interactive game session:

```powershell
.\scripts\test-legacy-protocol.ps1
```

You can check the negotiated [Protocol Version 2](tests/game-interaction-protocol-version-2/README.md) contract the same way:

```powershell
.\scripts\test-protocol-version-2.ps1
```

Enemy perception and sticky target selection have a standalone harness:

```powershell
.\scripts\test-enemy-perception-model.ps1
```

See [enemy perception Controller checks](docs/testing/enemy-avatar-perception.md) for real-game lighting, chase, and search verification.

See [enemy attack Controller checks](docs/testing/enemy-attacks.md) for reporting attacks and resolving them on a driven copy.

See [enemy door break and callback Controller checks](docs/testing/enemy-doors-and-callbacks.md) for doors a Grunt breaks and collides it triggers.

See [enemy hallucination Controller checks](docs/testing/enemy-hallucinations.md) for hallucinations that end near either player and their disappearance on a driven copy.

See [Kaernk Shared Enemy Controller checks](docs/testing/enemy-kaernk.md) for Kaernk reports, Avatar hunts, bites, and the splashes a driven copy shows.

Shared Death episodes, their death-screen wait, and the agreed checkpoint count have a standalone harness:

```powershell
.\scripts\test-shared-death-model.ps1
```

See [Shared Death Controller checks](docs/testing/shared-deaths.md) for checkpoint reports, coordinated and preserving deaths, and driven-copy resets in the real game.

The Peer Settings rows of the TDD TCP options tab follow a standalone form model:

```powershell
.\scripts\test-peer-setting-form.ps1
```

See [Peer Settings checks](docs/testing/peer-settings.md) for the options rows, their live updates, and the stored values across a restart.

The check that an Avatar faces where its posing player looks links the engine's math, so it needs `build-windows.ps1` to have built HPL2 first:

```powershell
.\scripts\test-avatar-mesh-offset.ps1
```

The rules for naming and pruning the game's logs are checked without building the engine:

```powershell
.\scripts\test-log-files-model.ps1
```

So is the log line that names the game's Build Version:

```powershell
.\scripts\test-build-version.ps1
```

So is how the game reads back the endpoint it listens on from the options tab and the main config:

```powershell
.\scripts\test-game-interaction-endpoint.ps1
```

You can also open `src/amnesia/src/game/Lux.sln` in Visual Studio, select `Release` and `Win32`, and build the solution after extracting `src/HPL2/dependencies.zip` into `src/HPL2`.

### Building the Level Editor

The Level Editor builds with the same Visual Studio 2026 / `v145` / Win32 toolchain as the game, but it is not part of `build-windows.ps1` since most changes don't touch it. Build it separately:

```powershell
.\scripts\build-windows-level-editor.ps1
```

The script builds HPL2 first if its library is missing, then builds the Level Editor. The executable is written to `artifacts/Release/LevelEditor.exe`. To run it, copy it into an existing Amnesia install alongside the game's data files; the editor loads its GUI skin and other assets from there, not from this repository.

### Building MapView

MapView opens a `.map` file in the bare HPL2 engine with a free-flying camera, without the game's scripts or entity types. It builds with the same toolchain and is not part of `build-windows.ps1` either:

```powershell
.\scripts\build-windows-map-view.ps1
```

The script builds HPL2 first if its library is missing, then builds MapView. The executable is written to `artifacts/Release/MapView.exe`. Run it from an Amnesia install, or with an install as its working directory, and pass the map's path as its only argument:

```powershell
Start-Process .\artifacts\Release\MapView.exe -WorkingDirectory 'C:\path\to\Amnesia' -ArgumentList '"C:\path\to\Amnesia\maps\00_rainy_hall.map"'
```

It reads `resources.cfg` and `materials.cfg` from the working directory, and writes `mapview.log` and `mapview.cfg` to `Documents/HPL2/`. Like the game, it saves a `.map_cache` file next to the map it loads. Its log warns that it has no loader for game types such as `SwingDoor` or `Script` areas; MapView doesn't load them.

### Building ModelView

Run `./scripts/build-windows-model-view.ps1` to build `artifacts/Release/ModelView.exe` with the same Release/Win32 toolchain. Copy it into an Amnesia game directory to run it. A model path can be passed as its command-line argument.

ModelView also requires viewer assets, which are not bundled in this repository. For a game copy with the editors installed, create a `viewer` directory and copy `editor/models/editor_rect.dae` there as `modelview_rect.dae`, plus `editor/textures/editor_rect.mat`, `editor_rect.tga`, and `editor_rect_nrm.jpg` under their original names. Copy `editor_default_diffuse.jpg` as `modelview_diffuse_null.jpg` and `editor_rect_nrm.jpg` as `modelview_nmap_null.jpg` into that directory. These editor assets provide replacements for the original viewer floor and fallback textures. The game's `resources.cfg` must include `/viewer` with subdirectories enabled.

### Manual testing with the Controller

To exercise the Game Interaction Protocol against a running `Amnesia.exe`, use [amnesia-csharp-controller](https://github.com/amnesia-spelos/amnesia-csharp-controller), an internal development tool cloned next to this repository. It sends every typed line to the game unchanged and prints every received line with a timestamp. It needs the .NET 10 SDK:

```powershell
dotnet run --project ..\amnesia-csharp-controller\src\AmnesiaController
```

It connects to `127.0.0.1:5150` by default, and retries until the game listens. `/reconnect` starts a fresh Session. `/mute <category>` hides a category of received lines. Protocol Version 2 lines, such as `RESPONSE localpose ok subscribe 2` and `STATE ...`, are shown as `uncategorised`. To replay a setup, pipe a file of lines into it:

```powershell
dotnet run --project ..\amnesia-csharp-controller\src\AmnesiaController -- --linger 600000 < setup.txt
```

For example, to watch the local Pose, run it and type `protocol 2 localpose`, then `localpose subscribe 2`. Legacy Commands such as `exec:SetPlayerPos(0, 0, 0)` still work in a negotiated Session. They help trigger game behavior while you watch its output.

> The bundled Autodesk FBX SDK 2012 library is tied to the Visual Studio 2010 C++ ABI. Modern Windows builds therefore omit the raw `.fbx` mesh importer. Runtime `.msh` and Collada loading, the game, and its TCP interaction remain in the build.

### Game logs

Each run of the game writes its own pair of logs to its save folder (`Documents/Amnesia/<MainSaveFolder>/`):

- `hpl-yyyyMMdd-HHmmss.log`
- `hpl_update-yyyyMMdd-HHmmss.log`

The timestamp is the local time when the game started. The game no longer writes `hpl.log` or `hpl_update.log`. Those files belong to the original Amnesia, which shares the save folder when both run from the same install. The logs are not kept in a subfolder, because the game lists every folder in the save folder as a profile.

When it starts, the game deletes old logs so that only the newest 10 of each kind remain. A log that can't be deleted, for example because it is open in another program, is left for a later run. To keep a different number, add `LogFilesToKeep` to the `Main` element of `main_settings.cfg` in the save folder:

```xml
<Main LogFilesToKeep="3" ... />
```

Values below 1 keep 1. The game only reads this key and never writes it, so `main_settings.cfg` stays as the original game would write it.

Near the top, `hpl-*.log` names the Build Version and the Protocol Versions the game speaks:

```text
Amnesia TDD TCP v0.2.0-3-gff6db40-dirty (Protocol Versions: legacy, 2)
```

The Build Version is `git describe --tags --always --dirty` at build time: the release tag, then how many commits follow it and the commit, then `-dirty` if the build had uncommitted changes. A build made without git, or outside a git checkout, says `unknown`.

## 🚀 Projects using amnesia-tdd-tcp

| Name        | Technology |  Description                                     |
|-------------|------------|--------------------------------------------------|
| [**Streamnesia**](https://github.com/amnesia-spelos/streamnesia)   | C# .NET       | A web application for managing tasks.       |

_Working on something yourself? PR your project here!_ ☺️

## 💖 Help & Contribution

In the spirit of community, free and open source software, and our love for the game, we would **love** for you to help us out however you can. You don't even need to code!

Feel free to provide ideas, improvements, bug reports, or if you're technically skilled, code improvements!

Just browse through [the GitHub issues](https://github.com/amnesia-spelos/amnesia-tdd-tcp/issues) and take a pick. Or create a new one.

Thank you so much for considering helping out! 💕

Feel free to also read through our [CONTRIBUTING](CONTRIBUTING.md) and [Code of Conduct](CODE_OF_CONDUCT.md) documents.
