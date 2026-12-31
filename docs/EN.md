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

**Home** opens the cockpit, **Z** zooms the panel and **End** switches to chase view. **F** toggles manual control. Use **W / S** for throttle, **A / D** for roll and **↓ / ↑** for pitch up and down. Press **1–4** for daylight, night, sunset and rain. **H** shows help.

[Gallery](../README.md#galeri) · [Asset credits and technical notes](NOTES.md)

