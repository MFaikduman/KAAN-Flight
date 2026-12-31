[← Türkçe](../README.md)　·　[Flight video](https://github.com/MFaikduman/KAAN-Flight/releases/tag/v18.0.0)

![Gölge 03 at sunset](images/Flight.png)

# KAAN P1 / Gölge 03

Follow the river through an alpine valley, watch rain cross the canopy or start above the clouds at sunset. This independent simulator uses Unreal Engine 5.7.4 for rendering and JSBSim for the equations of motion at 120 Hz. Its cockpit and aerodynamics are approximations for entertainment. It has no official affiliation with Turkish Aerospace.

### Windows x64

Install Unreal Engine 5.7.4, Visual Studio 2022 with Game development with C++, and a Windows SDK. A DirectX 12 capable GPU is required. Open PowerShell in the project folder. If you cloned the repository into `KAAN-Flight`, run `cd KAAN-Flight` from its parent folder first.

```powershell
$env:UE_5_7_ROOT = 'C:\Program Files\Epic Games\UE_5.7'
.\Setup.ps1
.\Fly.ps1 -Scene Valley
```

[Setup](../Setup.ps1) installs JSBSim and NumPy in `Tools/Runtime`, checks the flight model and builds the editor module. It generates the sound bank if `Content/Flight/JetField.uasset` is missing.

If Unreal is installed elsewhere, point `UE_5_7_ROOT` to the folder that contains `Engine`. The setting lasts for the current PowerShell session. In a new window you can pass the path directly.

```powershell
.\Fly.ps1 -Engine 'D:\Epic Games\UE_5.7' -Scene Night -Quiet
```

If you see `Run Setup.ps1 first`, the launcher could not find `Binaries/Win64/UnrealEditor-KaanSim.dll`. Run `.\Setup.ps1` with the same `-Engine` path and let the build finish before launching again.

### Choose a starting scene

[Fly.ps1](../Fly.ps1) starts in `Valley` by default. Use `-Scene Hangar` to start on the ground or `-Scene High` to take manual control at altitude. The other presets are `Sunset`, `Night` and `CloudStart`. Add `-Quiet` to start muted and press **M** to restore sound.

![V18 canopy](images/Cockpit18.png)

### First flight

1. In the hangar, press **Enter** to start automatic flight. The Valley preset starts in automatic mode.
2. Press **Home** to enter the cockpit. Hold the right mouse button to look around, then release it to centre the view. Press **Z** to focus on the instrument panel.
3. Press **F** to switch to manual control. Use **W / S** for throttle, **A / D** for roll, **↓ / ↑** for pitch up and down, and **Q / E** for yaw.
4. Press **P** to pause and press it again to resume. **Enter** returns to automatic flight. **R** resets the flight.

| Action | Input |
|:--|:--|
| Follow the aircraft or cycle through cameras | **End** or **C** |
| Orbit the aircraft with help and menus closed | Drag with the left mouse button and use the wheel to adjust distance |
| Switch to day, night, sunset or rain | **1**, **2**, **3** or **4** |
| Toggle instruments or help | **Tab** or **H** |
| Mute or change volume | **M** or **Page Up / Page Down** |

[Gallery](../README.md#galeri) · [Asset credits and technical notes](NOTES.md)

