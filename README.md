<div align="center">

# Debug Toolbox

![UE Version](https://img.shields.io/badge/UE-5.9-blue)
![GitHub release (latest by date)](https://img.shields.io/github/v/release/Lewisscrivens/TBDebug)
![GitHub issues](https://img.shields.io/github/issues/Lewisscrivens/TBDebug)
![GitHub discussions](https://img.shields.io/github/discussions/Lewisscrivens/TBDebug)

</div>
<br>

A set of debug tools for Unreal Engine, drawn with Dear ImGui. Works in PIE and packaged builds, in single player and multiplayer, and is easy to extend with your own windows.

I have had these tools in some form or another for years and have used them in various personal projects. I recently published my ImGui backend [TBImgui](https://github.com/Lewisscrivens/TBImGui), this is the debug system that goes with it.

<p>&nbsp;</p>

## 📄 Table of Contents

- [Preview](#-preview)
- [Features](#-features)
- [Requirements](#-requirements)
- [Installation](#-installation)
- [Example Project](#-example-project)
- [Getting Started](#-getting-started)
- [Windows](#-windows)
   - [World & Gameplay](#world--gameplay)
   - [Objects & Assets](#objects--assets)
   - [Performance & Rendering](#performance--rendering)
   - [Input, UI & Audio](#input-ui--audio)
   - [Networking](#networking)
   - [Object Windows](#object-windows)
- [Extending](#-extending)
   - [Module Setup](#module-setup)
   - [Custom Windows](#custom-windows)
   - [Menu Items](#menu-items)
   - [Graphs](#graphs)
   - [Watches](#watches)
   - [Custom Types](#custom-types)
- [Debug Drawing](#-debug-drawing)
- [Multiplayer](#-multiplayer)
- [Commands](#-commands)
- [Configuration](#-configuration)
   - [Project Settings](#project-settings)
   - [User Settings](#user-settings)
   - [Saved Files](#saved-files)
- [Build Configurations](#-build-configurations)
   - [View Modes](#view-modes)
- [Credits / Acknowledgements](#-credits--acknowledgements)

<p>&nbsp;</p>

## 👀 Preview

<img width="3424" height="1839" alt="UnrealEditor-Win64-DebugGame_cOydLjGwa6" src="https://github.com/user-attachments/assets/7717b2f1-7037-40ff-9b61-ed3c9d4feef5" />

<p>&nbsp;</p>

## ✨ Features

**TBDebug** adds a menu bar and a set of dockable windows on top of your game, using my [TBImGui](https://github.com/Lewisscrivens/TBImGui) plugin for rendering and input.

- **Inspect & Edit Anything** — Look through any actor, component, asset or object at runtime, change its properties and call its functions.
- **Watches & Graphs** — Watch properties as they change, record them, and plot them over time or export them to CSV.
- **Performance & Memory** — Record frame timings and hitches, and see what your textures, meshes and GPU resources use.
- **Networking Tools** — See, resend and test RPCs, watch bandwidth and emulate a bad connection.
- **Input Recording** — Record the input that reaches the game and play it back.
- **Unreal Insights** — Start and stop traces from the menu bar and pick which channels are recorded.
- **Layouts & Themes** — Dock windows how you like, save the layout, and pick or make a theme.
- **Extendable** — Add windows, menu items, graphs and custom property drawing from your own modules.
- **Debug Drawing** — A separate runtime module for drawing shapes, traces and collision from C++ and Blueprints.

And much more...

<p>&nbsp;</p>

## 💻 Requirements

- Unreal Engine **5.8** or greater.
- The [TBImGui](https://github.com/Lewisscrivens/TBImGui) plugin.

The following engine plugins are optional. Anything that needs one is compiled out when it's disabled in your project:

| Plugin                                         | Used For                                                             |
|------------------------------------------------|----------------------------------------------------------------------|
| **EnhancedInput**                              | Mapping contexts, input actions and bindings in the Input window.    |
| **OnlineSubsystem** & **OnlineSubsystemUtils** | Finding, creating and joining sessions in the Session window.        |
| **DataRegistry**                               | Browsing data registries in the Data window.                         |
| **TraceUtilities**                             | The Trace menu.                                                      |

<p>&nbsp;</p>

## 📥 Installation

1. Download the [latest release](https://github.com/Lewisscrivens/TBImGui/releases/latest) of TBImGui for your engine version.

2. Download the [latest release](https://github.com/Lewisscrivens/TBDebug/releases/latest) of TBDebug for your engine version.

3. Extract both of them into your project's plugins folder: `ProjectDirectory/Plugins/` OR your engines marketplace plugin folder: `UnrealEngineDirectory/Engine/Plugins/Marketplace/`

4. Launch your project and ensure **Debug Toolbox** is enabled in the plugins window.

<p>&nbsp;</p>

## 📦 Example Project

If you want to try the tools before adding them to your own project, check out the [Example Project](https://github.com/Lewisscrivens/TBDebugExamples).

It has a small playground level and a World Partition level to use the windows in, along with some example data tables, curves, a data registry, input actions and sounds to look at.

<p>&nbsp;</p>

## 🚀 Getting Started

There's no code needed to get going:

1. Play in editor, or run a packaged non-shipping build.
2. Press `F6` or `Gamepad Special Left` to open the debugger. to open the debugger. You can change this key in the [project settings](#project-settings), or use the `TB.Debug.Show` command.
3. Open a window from the **Engine** menu, or type its name into the search box on the right of the menu bar.
4. Press `F6` or `Gamepad Special Left` again to give control back to the game. Any windows you left open keep drawing.

<p>&nbsp;</p>

## 🧰 Windows

### World & Gameplay

| Window            | Description                                                                                                                  |
|-------------------|------------------------------------------------------------------------------------------------------------------------------|
| **World**         | Outliner, streamed levels, ticks, physics bodies, timers and live object counts, plus the World Partition grid if it's used. |
| **Game**          | General game info, the players in the game, and the maps you can open or travel to.                                          |
| **Player**        | The local player and its pawn, cheats, camera and post process settings, and what the camera is looking at.                  |
| **Map**           | Top-down map of the level with every pawn on it.                                                                             |
| **Collision**     | Run collision queries around the player and draw what they hit.                                                              |
| **Camera**        | A second view of the world that you can move around or attach to an actor.                                                   |
| **Fly Cam**       | Fly a camera around, key frame shots and play them back to capture for capturing trailer shots.                              |
| **Gameplay Tags** | Every registered gameplay tag.                                                                                               |

### Objects & Assets

| Window    | Description                                                                                 |
|-----------|---------------------------------------------------------------------------------------------|
| **Actor** | Details panel for any actor, with its properties, functions, transform and replication.     |
| **Find**  | Search all actors, components and properties in a tree.                                     |
| **Asset** | Browse every asset by folder and type without loading it, with its tags and references.     |
| **Data**  | Browse data assets, data tables, curve tables and data registries.                          |
| **Watch** | The current values of every property you're watching, with recording and CSV export.        |

### Performance & Rendering

| Window          | Description                                                                                             |
|-----------------|---------------------------------------------------------------------------------------------------------|
| **Performance** | Frame timings and hitches recorded over time, with CSV export.                                          |
| **Memory**      | System, graphics and texture memory, what uses it, and the packages that have been loaded.              |
| **Graph**       | Plot registered values and watched properties over time.                                                |
| **Rendering**   | Scalability settings, view modes and show flags.                                                        |
| **Commands**    | Search every console command and variable, run or change them, and favourite the ones you use a lot.    |

### Input, UI & Audio

| Window    | Description                                                                                          |
|-----------|------------------------------------------------------------------------------------------------------|
| **Input** | Active keys, input actions, bindings and history, with recording and playback.                       |
| **UI**    | The widgets on screen, a picker to find them with the mouse, and which of them use the player's input. |
| **Audio** | The sounds that are playing and have played, with mute, solo and replay, and your audio devices.     |

### Networking

| Window      | Description                                                                                                    |
|-------------|----------------------------------------------------------------------------------------------------------------|
| **Net**     | Client, server and connection info, an RPC history, RPC testing and network emulation. Hidden in standalone.   |
| **Session** | The online sessions this machine is in, with finding, joining and creating them.                               |

### Object Windows

Any object you open from the debugger gets its own window with its properties and functions. Some types get a window with additional tabs:

- **Static & Skeletal Meshes**, **Materials** and **Animations** — A 3D view you can look around in.
- **2D Textures & Render Targets** — A view of the texture.
- **Data Tables** — The rows of the table in a grid.
- **Sound Waves & Cues** — Controls to play the sound.
- **Input Actions & Mapping Contexts** — What's mapped and bound, with the state of each action.

Additional windows can be created by extending a child class from UTBDebugWindow_Object, see the examples listed above.

<p>&nbsp;</p>

## 🧩 Extending

### Module Setup

TBDebug isn't available in Shipping builds, so I recommend putting your debug code in its own module that isn't either.
The full source is available so this can be changed with ease but for most use cases test builds do the job for me.

1. Add the module to your `.uproject` or `.uplugin`:
```json
{
	"Name": "MyGameDebug",
	"Type": "DeveloperTool",
	"LoadingPhase": "Default",
	"TargetConfigurationDenyList": [ "Shipping" ]
}
```

2. Add TBDebug and TBImGui as dependencies in its `.Build.cs` file:
```csharp
PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "TBDebug", "TBImGui" });
```

If you do need it in one of your runtime modules, only add it when you aren't building for Shipping:

```csharp
bool bWithDebug = Target.Configuration != UnrealTargetConfiguration.Shipping;
if (bWithDebug)
{
	PrivateDependencyModuleNames.AddRange(new string[] { "TBDebug", "TBImGui" });
}

PublicDefinitions.Add(bWithDebug ? "WITH_TB_DEBUG=1" : "WITH_TB_DEBUG=0");
```

> [!IMPORTANT]
> A Shipping build with TBDebug as a dependency will fail to compile. This is on purpose, so the tools can't end up in your released game by accident.

### Custom Windows

Make a child of `UTBDebugWindow_Base` and it's registered and added to the menu bar for you:

```cpp
UCLASS()
class UMyDebugWindow : public UTBDebugWindow_Base
{
	GENERATED_BODY()

public:

	UMyDebugWindow()
	{
		WindowSettings.WindowTitle = "My Window";
		WindowSettings.MenuTitle = "My Window";
		WindowSettings.MenuCategory = "My Game"; // Use '.' for submenus, "My Game.Combat".
		WindowSettings.MenuTooltip = "Shows something useful";
		WindowSettings.WindowSize = FVector2D(600.0, 400.0);
	}

	virtual void DrawWindowContents() override
	{
		ImGui::Text("Hello from my window!");
	}
};
```

To add tabs for one of your own object types, make a child of `UTBDebugWindow_Object` instead and override `GetObjectClassType` and `DrawWindowTabs`. Your window is then used whenever an object of that type is opened.

### Menu Items

You can add your own buttons, commands, options and submenus to the menu bar. A good place to do this is in your own game instance subsystem:

```cpp
void UMyDebugSubsystem::Initialize(FSubsystemCollectionBase& InCollection)
{
	Super::Initialize(InCollection);

	UTBDebugSubsystem* const DebugSubsystem = InCollection.InitializeDependency<UTBDebugSubsystem>();
	if (!IsValid(DebugSubsystem) || !DebugSubsystem->IsInitialized())
	{
		return;
	}

	FTBDebugMenuItem_Button KillEnemiesMenuItem = FTBDebugMenuItem_Button("Kill All Enemies", "My Game");
	KillEnemiesMenuItem.SetTooltip("Kill every enemy in the level");
	KillEnemiesMenuItem.OnButtonPressed().BindUObject(this, &ThisClass::KillAllEnemies);
	DebugSubsystem->GetMenuBarManager()->RegisterMenuItem(KillEnemiesMenuItem);
}
```

| Item                             | Description                              |
|----------------------------------|------------------------------------------|
| `FTBDebugMenuItem_Button`        | Calls a function when pressed.           |
| `FTBDebugMenuItem_Command`       | Runs a console command when pressed.     |
| `FTBDebugMenuItem_Config`        | Turns a bool on and off.                 |
| `FTBDebugMenuItem_Window`        | Opens a debug window.                    |
| `FTBDebugMenuItem_CustomWindow`  | Opens a window drawn by your function.   |
| `FTBDebugMenuItem_Custom`        | A submenu drawn by your function.        |

### Graphs

Register any value as a source and it can be plotted in the Graph window. There are already graphs for performance, memory, network and player velocity.

```cpp
UTBDebugGraphManager* const GraphManager = DebugSubsystem->GetGraphManager();
GraphManager->RegisterGraphSource("Enemies Alive", "", [this]
{
	return static_cast<double>(Enemies.Num());
});

// Optionally add a graph to the list with the sources you want.
GraphManager->RegisterGraph(FName("Combat"), "My Game", { FName("Enemies Alive") });
```

> [!IMPORTANT]
> Call `UnregisterGraphSource` before anything your function uses is destroyed.

### Watches

Properties can be watched from code as well as from the windows:

```cpp
UTBDebugWatchManager* const WatchManager = FTBDebugLibrary::GetWatchManager();
if (IsValid(WatchManager))
{
	WatchManager->AddWatchProperty(this, "Stats.Health", true); // Use true to record it too.
}
```

### Custom Types

If one of your structs or enums would be easier to read or edit with a custom widget, register a draw function for it. It's used everywhere that type is drawn.

```cpp
FTBDebugPropertyLibrary::RegisterDrawFunction<FMyHealth>([] (void* InValue, bool bReadOnly)
{
	FMyHealth& Health = *static_cast<FMyHealth*>(InValue);

	ImGui::BeginDisabled(bReadOnly);
	const bool bModified = ImGui::SliderFloat("##Health", &Health.Current, 0.0f, Health.Max);
	ImGui::EndDisabled();

	return bModified;
});
```

> [!IMPORTANT]
> The module that registers a draw function needs to call `UnregisterDrawFunction` when it shuts down.

<p>&nbsp;</p>

## 🎨 Debug Drawing

`TBDebugDraw` is a separate runtime module that doesn't need ImGui, so you can use it from any of your game modules:

```csharp
PrivateDependencyModuleNames.Add("TBDebugDraw");
```

```cpp
#include "Library/TBDebugDrawLibrary.h"

#if WITH_TB_DEBUG_DRAW
FTBDebugDrawLibrary::DrawSphere(GetWorld(), GetActorLocation(), FQuat::Identity, 50.0f, 24.0f,
{
	.Color = FLinearColor::Green,
	.bForeground = true, // Draw it through walls.
	.ContextString = FString("Spawn Point")
});
#endif
```

> [!IMPORTANT]
> Wrap your calls with `WITH_TB_DEBUG_DRAW` in any module that's compiled for Shipping. The functions do nothing there, but your debug code and any text you pass in would still end up in your released game, where it can be found by decompiling it. Keep the include outside of the `#if`, as that's where it's defined.

There are functions for lines, arrows, axes, boxes, spheres, capsules, planes, frustums, traces, sweeps, overlaps, whole actors and more, as well as Visual Logger versions of some of them. Most of them are also available in Blueprints.

The Blueprint nodes are development only, but Unreal still cooks them into Shipping builds by default. To leave them out, turn off **Compile Blueprints in Development Mode** in _Project Settings > Engine > Cooker_ before you package for Shipping.

<p>&nbsp;</p>

## 🌐 Multiplayer

In a networked game, the server spawns the following to talk to the debugger on each client. You don't need a custom player controller or any setup for this.

- `UTBDebugServerLiaisonComponent` — Added to every player controller to send requests from a client to the server, like changing time dilation, teleporting, kicking a player or changing map.
- `ATBDebugServerProxy` — Replicates info about the server to every client, like its frame rate and actor count.

Both can be extended with your own RPCs and properties by making a child class and picking it in the [project settings](#project-settings).

If a tool needs its own replicated data, make a child of `ATBDebugServerActor` and spawn it with `RequestSpawnServerActor`. It's only replicated to the client that asked for it.

> [!WARNING]
> Any client with the debugger can use these on the server. Keep this in mind if you give a non-shipping build to other people.
> If you are distributing test builds to public users an admin system guarding this would be wise!

As everything is drawn through TBImGui, you can also view and control the debugger on another machine using [NetImgui](https://github.com/Lewisscrivens/TBImGui#-netimgui) even on a headless dedicated server.

<p>&nbsp;</p>

## 📟 Commands

| Command                    | Description                                                                                            |
|----------------------------|--------------------------------------------------------------------------------------------------------|
| `TB.Debug.Show`            | Open or close the debugger.                                                                            |
| `TB.Debug.OpenWindow`      | Open a window by its menu title, window title or class name. Args: [Name], e.g. `TB.Debug.OpenWindow Find` |
| `TB.Debug.CloseWindows`    | Close every open debug window.                                                                         |
| `TB.Debug.TimeDilation`    | Speed up or slow down time. Args: [Scale], e.g. `TB.Debug.TimeDilation 0.5`                            |

<p>&nbsp;</p>

## 🔧 Configuration

### Project Settings

These settings can be found under _Project Settings > Toolbox > Debug Toolbox_.

| Setting                       | Description                                                                     |
|-------------------------------|---------------------------------------------------------------------------------|
| **OpenDebuggerKey**           | The key that opens and closes the debugger. (**Default:** `F6`)                 |
| **bEnableImGuiDemoContent**   | Should the ImGui and ImPlot demo windows be in the menu bar?                    |
| **bUseViewportWindowScaling** | Should the default window sizes be scaled to the size of the viewport?          |
| **ServerLiaisonClass**        | Component added to each player controller for client to server requests.         |
| **ServerProxyClass**          | Actor that replicates server info to every client.                              |

> [!NOTE]
> The debugger is only created for the net modes that have an ImGui context. If it doesn't open, check **CreateContext** in the ImGui Toolbox settings.

### User Settings

These are saved per user and can be found in the menu bar under _File > Settings_.

| Setting                  | Description                                                                |
|--------------------------|----------------------------------------------------------------------------|
| **Enable Dockspace**     | Dock windows to the sides of the viewport. Also needed to save layouts.    |
| **Always Draw Windows**  | Keep drawing open windows while the debugger is closed.                    |
| **Input Passthrough**    | Pass input to the game when ImGui doesn't need it.                         |
| **Focus Search On Open** | Focus the menu bar search box when the debugger is opened.                 |

You can save and load layouts from the **Layout** menu, and change or create themes in _File > Theme_.

### Saved Files

Everything you export or record is saved to `Saved/TBDebug/` in your project folder:

| Folder             | Contents                               |
|--------------------|----------------------------------------|
| `Graphs`           | CSV files exported from graphs.        |
| `Watches`          | CSV files exported from watches.       |
| `Performance`      | CSV files of recorded frames.          |
| `InputRecordings`  | Input recordings, saved as JSON.       |

<p>&nbsp;</p>

## 🚢 Build Configurations

| Configuration               | Debugger                     | Debug Drawing          |
|-----------------------------|------------------------------|------------------------|
| **Editor**                  | Yes                          | Yes                    |
| **DebugGame / Development** | Yes                          | Yes                    |
| **Test**                    | Only with developer tools    | Yes                    |
| **Shipping**                | No                           | No, wrap your calls    |

> [!TIP]
> Test builds require sources build of the engine

Unreal leaves developer tool modules out of Test builds by default. 
To use the debugger in one, set `bBuildDeveloperTools = true;` in your `.Target.cs` file, and `BuildEnvironment = TargetBuildEnvironment.Unique;`. 
Some [view modes](#view-modes) are also not available in Test builds.

> [!NOTE]
> If your project also enables TBImGui itself, TBImGui will still be included in Shipping builds. Remove it from your `.uproject`, as TBDebug already enables it for you, or add Shipping to its `TargetConfigurationDenyList`.

### View Modes

Unreal turns most of its debug view modes off in packaged builds, so the Rendering window only lists the ones that work in the build you're running. 
To get more of them, add this to your `DefaultEngine.ini` before you cook and package:

```ini
[/Script/Engine.RendererSettings]
r.ForceDebugViewModes=1
```

| View Modes                                                                                     | DebugGame / Development | Test             |
|------------------------------------------------------------------------------------------------|-------------------------|------------------|
| **Unlit**, **Detail Lighting**, **Lighting Only**, **Reflections** & **Light Complexity**      | Yes                     | Yes              |
| **Buffer Visualization** & **Lightmap Density**                                                | With the setting        | With the setting |
| **Wireframe**, **Collision**, **Quad Overdraw** & **LOD Coloration**                           | With the setting        | No               |
| **Shader Complexity**, **Virtual Texture** & the texture streaming accuracy modes              | Editor only             | Editor only      |

> [!WARNING]
> This setting is for the whole project, Shipping builds included. Remove it from shipping builds, otherwise the debug materials and shaders will end up in your game!

<p>&nbsp;</p>

## ⭐ Credits / Acknowledgements

This plugin wouldn't be possible without the libraries it's built on:

| Developer                                             | Projects                                                |
|-------------------------------------------------------|---------------------------------------------------------|
| [ocornut](https://github.com/ocornut)                 | [imgui](https://github.com/ocornut/imgui)               |
| [epezent](https://github.com/epezent)                 | [implot](https://github.com/epezent/implot)             |
| [brenocq](https://github.com/brenocq)                 | [implot3d](https://github.com/brenocq/implot3d)         |
| [CedricGuillemet](https://github.com/CedricGuillemet) | [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo) |
| [sammyfreg](https://github.com/sammyfreg)             | [NetImgui](https://github.com/sammyfreg/netImgui)       |

See the [TBImGui](https://github.com/Lewisscrivens/TBImGui#-credits--acknowledgements) page for everyone else who helped make that plugin possible.
