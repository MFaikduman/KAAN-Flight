![KAAN P1 • Gölge 03 • Flight Simulator V18](docs/heading.svg)

<p align="center">
  <b><a href="#kurulum">Kurulum</a>　 ·　 <a href="#kokpit">Kokpit</a>　 ·　 <a href="#galeri">Galeri</a>　 ·　 <a href="docs/EN.md">English</a>　 ·　 <a href="https://github.com/MFaikduman/KAAN-Flight/releases/tag/v18.0.0">V18 uçuş videosu ↗</a></b>
</p>

[![Gün batımında bulut denizinin üzerinde uçuş](docs/images/Flight.png)](https://github.com/MFaikduman/KAAN-Flight/releases/tag/v18.0.0)

# KAAN P1　/　Gölge 03

Nehir yatağını takip ederek vadiye gir, kokpitten sağdaki şelaleyi izle ve bulutların üzerine tırman. **Gölge 03**, Unreal Engine 5.7 ve JSBSim ile geliştirilen bağımsız bir uçuş simülasyonu. Fotoğraflardaki tüm sahneler oyun içinde oluşturuldu.

| Görüntü | Hareket | Dünya | Platform |
|:--|:--|:--|:--|
| UE 5.7.4 · DX12 | JSBSim · 120 Hz | Akışla yüklenen dağ vadisi | Windows x64 |

## Kokpit

![Kuru havada kanopi ve vadi geçişi](docs/images/Cockpit18.png)

**V18** ile kanopide bakış açısına göre değişen yansımalar, kavisli güneşlik, kadran halkaları ve anahtar korumaları eklendi. Navigasyon ekranındaki nehir çizgisi, dışarıdaki vadinin koordinatlarından hesaplanıyor.

| Panel yakın planı | Yağmurda kanopi |
|:--|:--|
| [![Kokpit gösterge panelinin yakın planı](docs/images/Panel18.png)](docs/images/Panel18.png) | [![Yağmur altında kokpit kanopisi](docs/images/RainGlass14.png)](docs/images/RainGlass14.png) |

## Kurulum

[Kurulum hatalarını incele](docs/TROUBLESHOOTING.md) · [Uçuş testlerini yeniden çalıştır](docs/NOTES.md#uçuş-testlerini-yeniden-çalıştırma)

Windows x64, DirectX 12 uyumlu bir ekran kartı, **Unreal Engine 5.7.4** ve Visual Studio 2022'nin C++ oyun geliştirme araçları ile Windows SDK gerekir. İlk çalıştırmada bağımlılıklar ve gölgelendiriciler hazırlanır.

```powershell
git clone https://github.com/MFaikduman/KAAN-Flight.git
cd KAAN-Flight
$env:UE_5_7_ROOT = 'C:\Program Files\Epic Games\UE_5.7'
.\Setup.ps1
.\Fly.ps1 -Scene Valley
```

Motor farklı bir klasördeyse üçüncü satırdaki yolu değiştir. Kurulum, Unreal'ın Python ortamını kullanarak NumPy ve JSBSim'i proje içindeki `Tools/Runtime` dizinine kurar, uçuş testlerini çalıştırır, C++ modülünü derler ve `JetField.uasset` yoksa 23 ses efektini yerel olarak üretir. Oyun Unreal'ın `-game` modunda açılır.

### Unreal Engine farklı bir klasördeyse

`UE_5_7_ROOT` değişkenini PowerShell'de ayarladıysan değeri o oturum için geçerlidir. Yeni bir pencere açtığında motorun kurulu olduğu klasörü `-Engine` ile doğrudan da belirtebilirsin.

```powershell
.\Setup.ps1 -Engine 'D:\Epic Games\UE_5.7'
.\Fly.ps1 -Engine 'D:\Epic Games\UE_5.7' -Scene Valley
```

- Kurulum `-Engine` ile yeniden çalıştırmanı isterse seçtiğin dizinde `Engine\Build\BatchFiles\Build.bat` ve `Engine\Binaries\ThirdParty\Python3\Win64\python.exe` dosyalarının bulunduğunu kontrol et.
- `Run Setup.ps1 first` mesajı, `Binaries\Win64\UnrealEditor-KaanSim.dll` dosyasının bulunamadığını gösterir. Proje klasöründe kurulum komutunu çalıştır. Kurulum başarıyla tamamlandığında uçuş komutunu yeniden dene.

### Başlangıç sahneleri

| Başlangıç | Komut |
|:--|:--|
| Hangarda hazır bekle | `.\Fly.ps1 -Scene Hangar` |
| Vadiye otomatik gir | `.\Fly.ps1 -Scene Valley` |
| Altın saatte bulutların üzerine çık | `.\Fly.ps1 -Scene Sunset` |
| Yıldızların altında uç | `.\Fly.ps1 -Scene Night` |
| Yüksek irtifada manuel uçuşa başla | `.\Fly.ps1 -Scene High` |
| Bulut içinde başla | `.\Fly.ps1 -Scene CloudStart` |

Sahne seçmeden `.\Fly.ps1` komutunu çalıştırırsan uçuş `Valley` sahnesinde başlar. Herhangi bir sahneyi sessiz açmak için `-Quiet` ekle. Örneğin, `.\Fly.ps1 -Scene High -Quiet` ile yüksek irtifada sessiz başlayıp **M** tuşuyla sesi açabilirsin.

## İlk uçuş

[Oyun kumandası ve fareyle kamera kullanımı](docs/CONTROLS.md)

Hangarda başlıyorsan **Enter** ile otomatik uçuşu başlat. Vadi sahnesinde uçuş zaten otomatik başlar. **Home** ile kokpite geç, ardından kumandayı almak için **F** tuşuna bas. Otomatik uçuşa dönmek için **Enter** yeterli.

| Tuşlar | Kontrol |
|:--|:--|
| **Home** · **Z** · **End** | Kokpit · panel yakın planı · takip kamerası |
| **F** · **W / S** | Otomatik ve manuel kumanda geçişi · gaz |
| **A / D** · **↓ / ↑** | Yatış · burun yukarı / aşağı |
| **Q / E** | Burnu sola / sağa çevir |
| **P** · **R** | Duraklat veya sürdür · uçuşu sıfırla |
| **1** · **2** · **3** · **4** | Gündüz · gece · gün batımı · yağmur |
| **Tab** · **M** · **H** | Göstergeler · ses · yardım |

**Page Up** ve **Page Down** ses seviyesini sekizer puan değiştirir ve sessiz modu kapatır. Uçuşu duraklattığında **P** ile aynı kumanda modunda devam edebilirsin.

## Galeri

[![Göl üzerinden vadiye dönüş](docs/images/Basin14.png)](docs/images/Basin14.png)

| Su perdesi ve sürüklenen sis | Ladin, çam ve kızılağaç |
|:--|:--|
| [![Şelalenin önünde sürüklenen sis](docs/images/Foam18.png)](docs/images/Foam18.png) | [![Vadideki ladin, çam ve kızılağaçlar](docs/images/Trees18.png)](docs/images/Trees18.png) |
| **Dönüşte gövde ışığı** | **Bulutların üzerinde gece** |
| [![Dönüş sırasında uçağın gövdesine vuran ışık](docs/images/Turn.png)](docs/images/Turn.png) | [![Bulutların üzerinde yıldızlı gece uçuşu](docs/images/Night14.png)](docs/images/Night14.png) |

## Projenin içinde

- [Uçuş modeli](Tools/flight.py) özel kuvvet ve momentleri JSBSim ile 120 Hz'de işler. [Testler](Tools/verify_flight.py) ardışık Mach geçişlerini, dönüşü, tırmanışı ve uzun vadi uçuşunu denetler.
- [Kokpit parçaları](Source/KaanSim/Coaming.inl) çalışma anında çizilir. [Optik malzeme](Tools/optics.py) ekran dokusunu, güneş yönünü ve yağmuru birlikte kullanır.

### Vadideki ağaçlar

[İlhan Kılıç](https://github.com/ilhanbuilds) vadideki ladin, çam ve kızılağaç modellerini hazırladı. [Orman görüntüsünde](docs/images/Trees18.png) üç türü bir arada görebilirsin.

| Tür | Temel model | V18 modelleri |
|:--|:--|:--|
| Ladin | `Spruce17` | `Spire18`, `Wind18`, `OldFir18` |
| Çam | `Pine17` | `Parasol18`, `Slope18`, `Fork18` |
| Kızılağaç | `Alder17` | `Young18`, `Grove18`, `Lean18` |

[Blender betiği](Tools/canopy18.py) dokuz V18 modelinin dal ve gövde geometrisini üretir. [Yerleşim kodu](Source/KaanSim/Landscape.inl) çok dik yamaçları eler, ardından yüksekliğe ve kıyıya uzaklığa göre tür seçer. Örneğin, kızılağaçlar yalnızca kıyıya yakın, alçak kesimlerde yetişir.

**Kapsam**　Bu bağımsız projenin uçuş modeli ve kokpiti yaklaşık bir yorumdur. Gerçek KAAN uçuş verileriyle doğrulanmamıştır. TUSAŞ ile resmî bir bağlantısı yoktur. [Kaynaklar, sürüm farkları ve teknik notlar](docs/NOTES.md)

