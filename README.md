# Cylinder Collision for Unreal Engine 5

A **Cylinder Collision** component that works like Unreal's Box, Sphere and Capsule Collision, but shaped like a cylinder. It also has a **Trigger Cylinder** actor, the cylinder version of Trigger Box and Trigger Sphere.

- Add it from **Add Component** in any Blueprint, or use `UCylinderComponent` in C++.
- Same collision presets, overlap and hit events, traces, sweeps, physics and wireframe as the built-in shapes.
- Has its own icon in the Components list and the Add Component menu, in the style of the built-in shapes.
- Two settings: **Cylinder Radius** and **Cylinder Half Height**. Both can be changed at runtime.
- Nothing is cooked, so it can also be created and resized in a packaged game.

### Trigger Cylinder

Drag it into the level from **Place Actors > Basic**, next to Trigger Box and Trigger Sphere. It is a child of `ATriggerBase` and fires the same begin and end overlap events. The scale gizmo changes its size: X or Y changes the radius, Z changes the half height.

## Install

### Ready-made version (Unreal 5.9, Windows)

If [Releases](https://github.com/Tvejzer/CylinderCollision/releases) has `CylinderCollision-1.0-UE5.9-Win64.zip`, download it and unpack it into one of these places. Otherwise make the same thing with the `BuildPlugin` command below.

- **All your 5.9 projects:** `UE_5.9/Engine/Plugins/Marketplace/CylinderCollision`. Then switch it on in each project that needs it, under **Edit > Plugins**.
- **One project:** `YourProject/Plugins/CylinderCollision`. It is on by default there.

It includes the compiled files for the editor and for Development and Shipping games, so the plugin itself does not need compiling and Blueprint-only projects can use it.

### From source (other versions and platforms)

1. Download this repository as a ZIP into `YourProject/Plugins/CylinderCollision`, or add it as a submodule:
   `git submodule add https://github.com/Tvejzer/CylinderCollision Plugins/CylinderCollision`
2. Restart the editor and let it build the plugin.

Building needs a C++ compiler (Visual Studio on Windows, Epic's Linux toolchain on Linux). A Blueprint-only project also needs one C++ class so that Unreal compiles its plugins.

Do not copy the source version, or one that was only built for the editor, into the engine folder. Unreal does not compile plugins there, and game builds stop with "Missing precompiled manifest for 'CylinderCollision'". To make a full version for another engine, run:

`Engine/Build/BatchFiles/RunUAT.bat BuildPlugin -Plugin=<path>/CylinderCollision.uplugin -Package=<output folder> -TargetPlatforms=Win64`

## Use from C++

Add `"CylinderCollision"` to the dependencies in your `Build.cs`.

```cpp
#include "CylinderComponent.h"

UCylinderComponent* Cylinder = CreateDefaultSubobject<UCylinderComponent>(TEXT("Cylinder"));
Cylinder->InitCylinderSize(50.f, 100.f); // radius, half height
Cylinder->SetCollisionProfileName(TEXT("OverlapAll"));
```

## Supported versions

| Engine | Windows | Linux |
| --- | --- | --- |
| 5.9 | Built (editor, Development, Shipping) and tested | Sources compile (editor, Development, Shipping); not linked or run |
| 5.0 to 5.8 | Written to support, not compiled yet | Written to support, not compiled yet |

The code switches between the engine APIs that changed during UE 5. If a version does not build, please open an issue with the compiler output.

The Linux check compiled the sources for x86-64 Linux with Clang and libstdc++ against the 5.9 headers. It did not use Epic's own toolchain.

## Good to know

- Unreal's physics has no cylinder primitive. The collision is a convex prism with 24 sides, which stays within 0.9% of a true circle. The wireframe shows the exact shape that collides.
- A different X and Y scale gives an elliptical cylinder.
- On engine versions without the convex constructor that takes mass properties, the mass of a simulated cylinder is estimated from its bounding box, which makes it about 27% heavier.

## License

[MIT](LICENSE)
