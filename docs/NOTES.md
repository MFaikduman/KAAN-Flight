# V18　/　Kaynaklar ve sınırlar

[← Uçuş sayfasına dön](../README.md)

### Oyun ve görüntüler

Ekran görüntüleri Unreal oyun modunda 1920 × 1080 çıktı çözünürlüğünde alındı. Bazı dosya adlarındaki 14 sayısı eski test sahnesi kimliğidir. Galerideki karelerin tamamı V18 çalıştırmasından gelir. Video 24 kare/sn hızında, sabit zaman adımıyla kaydedildi. Gerçek zamanlı kare hızını ölçmez.

### Bileşenler

- [Unreal Engine](https://www.unrealengine.com/) ayrı kurulur. Depoda motor kurulumu veya derlenmiş motor dosyaları yer almaz.
- [JSBSim 1.3.3](https://pypi.org/project/jsbsim/1.3.3/) ve [NumPy 1.26.4](https://pypi.org/project/numpy/1.26.4/) kurulum sırasında PyPI üzerinden indirilir. Bağımlılıkların kendi lisansları geçerlidir.
- Kayalar ve çevre yüzeyleri [Poly Haven CC0](https://polyhaven.com/license) arşivinden gelir. [Coastal Cliff 02](https://polyhaven.com/a/coastal_cliff_02), [Namaqualand Cliff 01](https://polyhaven.com/a/namaqualand_cliff_01), [Boulder 01](https://polyhaven.com/a/boulder_01), [Rock Face 03](https://polyhaven.com/a/rock_face_03), [Aerial Grass Rock](https://polyhaven.com/a/aerial_grass_rock), [Hangar Concrete Floor](https://polyhaven.com/a/hangar_concrete_floor), [Asphalt 02](https://polyhaven.com/a/asphalt_02), [Box Profile Metal Sheet](https://polyhaven.com/a/box_profile_metal_sheet) ve [Metal Plate 02](https://polyhaven.com/a/metal_plate_02) kullanıldı.
- Uçak geometrisi proje için hazırlanmış çalışma zamanı ağlarıyla gelir. Blender kaynak sahnesi ve ham tarama dosyaları paketin dışında tutuldu. UE içe aktarma yolları anonimleştirildi. Hazır malzemeler doğrudan kullanılabilir.
- Herkese açık sürüm, yerel ses arşivinin yerine [prosedürel sesler](../Tools/foley.py) kullanır. Yeniden üretmek için kurulum sırasında UE Python ile ses dosyaları oluşturulur ve SoundWave varlıkları olarak içe aktarılır.

### Uçuş testlerini yeniden çalıştırma

[Kurulum](../Setup.ps1) Python bağımlılıklarını yükledikten sonra [uçuş testlerini](../Tools/verify_flight.py) çalıştırır. `Flight worker verification failed` hatası alırsan ilk hata satırını görmek için proje klasöründe yalnızca testleri çalıştırabilirsin. `UE_5_7_ROOT` değerini motorun kurulu olduğu klasöre göre düzenle.

```powershell
$env:UE_5_7_ROOT = 'C:\Program Files\Epic Games\UE_5.7'
$python = Join-Path $env:UE_5_7_ROOT 'Engine\Binaries\ThirdParty\Python3\Win64\python.exe'
& $python '.\Tools\verify_flight.py'
$LASTEXITCODE
```

| Çıktı | Denetlenen davranış |
|:--|:--|
| `Two passes` | Dört hava ayarının her birinde ses hızını iki kez aşma ve arada ses altı hıza dönme |
| `Bank, vertical rates` | İki yöne yatış, kanatları düzleme, tırmanma ve alçalma |
| `High` | Yüksek irtifada hız ve irtifa kontrolü |
| `Valley metres` | Yirmi dakikalık simülasyonda vadi boyunca alınan yol |

Son satırda `0` görürsen testler başarıyla tamamlanmıştır. `Valley metres` satırı son kontrolden önce yazıldığı için tek başına başarı göstergesi değildir. Bu komut C++ modülünü derlemez.

### Bilinen sınırlar

Kokpitte bazı anahtarlar görsel ayrıntıdır. Kanopi yansıması ekran dokusu ve bakış yönünden hesaplanır. Şelaleler katmanlı yüzey animasyonuyla oluşturulur. İlk yüklemede sanal gölge kuyruğu için tek seferlik performans uyarısı görülebilir. İlk çalıştırmada gölgelendiricilerin hazırlanması sürebilir.

