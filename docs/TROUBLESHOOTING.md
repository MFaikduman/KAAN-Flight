# Kurulum hatasını bulma

[← Kurulum adımları](../README.md#kurulum)

PowerShell çıktısındaki ilk hatayı bul. [Setup.ps1](../Setup.ps1) bir adım başarısız olduğunda durur. Örneğin, uçuş testleri başarısızsa derleme henüz başlamamıştır.

| Hata | İlk kontrol |
|:--|:--|
| `Python dependency installation failed` | pip çıktısında hangi paketin kurulamadığına bak. Betik NumPy 1.26.4 ve JSBSim 1.3.3 paketlerini `Tools/Runtime` içine kurar. |
| `Flight worker verification failed` | [Uçuş testlerini](NOTES.md#uçuş-testlerini-yeniden-çalıştırma) tek başına çalıştır. İlk Python hatasını ve son test adını kontrol et. |
| `Editor build failed` | Derleme çıktısındaki ilk hatayı bul. Visual Studio 2022 kurulumunda C++ oyun geliştirme araçlarını ve Windows SDK’yı kontrol et. |
| `Procedural sound synthesis failed` | `Tools/foley.py` çıktısında NumPy yüklenirken veya `Intermediate/Foley` içine dosya yazılırken hata olup olmadığına bak. |
| `Audio import failed` | Unreal çıktısında `RELEASE_READY` satırını ve projede `Content/Flight/JetField.uasset` dosyasını ara. |

## Kurulumdan sonra oyun açılmıyorsa

[Fly.ps1](../Fly.ps1) `Run Setup.ps1 first` mesajını verdiğinde şu kontrolleri proje klasöründe çalıştır.

```powershell
Test-Path -LiteralPath '.\KaanSim.uproject'
Test-Path -LiteralPath '.\Binaries\Win64\UnrealEditor-KaanSim.dll'
```

İlk sonuç `False` ise proje klasörüne geç. Yalnızca ikinci sonuç `False` ise derlenen modül bulunamıyor. İlk kurulum hatasını giderdikten sonra aynı motor yoluyla kurulumu yeniden çalıştır.
