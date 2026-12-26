[← Türkçe](../README.md)　·　[Flight video](https://github.com/MFaikduman/KAAN-Flight/releases/tag/v18.0.0)

![Gölge 03 at sunset](images/Flight.png)

# KAAN P1 / Gölge 03

Follow the river through an alpine valley, watch rain cross the canopy or start above the clouds at sunset. This independent simulator uses Unreal Engine 5.7.4 for rendering and JSBSim for the equations of motion at 120 Hz. Its cockpit and aerodynamics are approximations for entertainment. It has no official affiliation with Turkish Aerospace.

### Windows x64

Install Unreal Engine 5.7.4, Visual Studio 2022 with Game development with C++, and a Windows SDK. A DirectX 12 capable GPU is required. Open PowerShell in the repository and set the path to your engine installation.

```powershell
$env:UE_5_7_ROOT = 'C:\Program Files\Epic Games\UE_5.7'
.\Setup.ps1
.\Fly.ps1 -Scene Valley
```

Setup installs JSBSim and NumPy into the project, runs regression checks, builds the editor module and synthesizes the public sound bank. The simulator runs in Unreal game mode. Other launch presets include `Hangar`, `Sunset`, `High`, `Night` and `CloudStart`. Append `-Quiet` to mute.

![V18 canopy](images/Cockpit18.png)

**Home** opens the cockpit, **Z** zooms the panel and **End** switches to chase view. **F** toggles manual control. Use **W / S** for throttle, **A / D** for roll and **↓ / ↑** for pitch up and down. Press **1–4** for daylight, night, sunset and rain. **H** shows help.

[Gallery](../README.md#galeri) · [Asset credits and technical notes](NOTES.md)
