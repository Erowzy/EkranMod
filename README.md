# Ekran Modu

Ekran Modu, Windows masaüstü çözünürlüğünü ve AMD Radeon doygunluğunu birlikte değiştirir. Profili tek bir monitöre veya bağlı tüm monitörlere uygulayabilirsin.

**[Windows için indir · EkranModu.exe (64 bit)](https://github.com/Erowzy/EkranMod/releases/download/v1.1.0/EkranModu.exe)** · [v1.1.0 sürüm notları](https://github.com/Erowzy/EkranMod/releases/tag/v1.1.0)

Kurulum gerekmez. Önceki sürüm açıksa kapat ve indirdiğin `EkranModu.exe` dosyasını çalıştır.

![Ekran Modu v1.1 menüsünde monitör seçimi ve iki ekran profili](docs/ekran-modu.png)

| Menü | Çözünürlük | AMD doygunluğu |
| --- | --- | --- |
| Game Settings | 1440 × 1080 | 150 |
| Sıfırla | 1920 × 1080 | 100 |

**Sıfırla** her zaman tablodaki değerleri hedefler. **Geri al** ise son değişiklikten hemen önceki değerleri geri yüklemeyi dener.

## Gereksinimler

- Windows 10 (1607 veya üzeri) ya da Windows 11, x64
- AMD ADLX desteği olan bir Radeon sürücüsü ve doygunluk ayarını destekleyen bir ekran
- Seçilen çözünürlüğün Windows ekran modları arasında bulunması

Uygulamayı kaynak kodundan oluşturmak için [derleme adımlarını](#derleme) izleyebilirsin.

## v1.1 değişikliği

Sol üstte **v1.1** görünür. Uygulama, Windows ve AMD listelerinde yalnızca bir kez geçen monitör adını eşleştirir. Gerekirse Windows ekran kaynağını veya masaüstü konumunu kontrol eder. AMD ekran türünü okuyamadığında veya aynı ekranı iki kez bildirdiğinde artık doğrudan yansıtma uyarısı vermez. Eşleştirme belirsiz kaldığında ayarlar değiştirilmez.

## Kullanım

1. Windows'ta birden fazla monitör için **Win + P → Genişlet** seçeneğini kullan. Yansıtma ve Eyefinity grupları ayrı ayrı kontrol edilemez.
2. Uygulama ana ekranı seçerek açılır. Üstteki listeden başka bir ekranı veya **Tüm monitörler** seçeneğini belirleyebilirsin. Tek ekranda liste gizlenir.
3. İstediğin profile tıkla. Ekran kısa bir süre kararabilir. Çözünürlük değiştiyse görüntü düzgün geldiğinde **Koru** düğmesine bas. 15 saniye içinde onay vermezsen veya onay beklerken uygulamayı kapatırsan önceki ayarlara dönmeyi dener. Sadece doygunluk değiştiğinde ayrıca onay gerekmez.
4. Oyundan çıkınca **Sıfırla** düğmesine bas. Uygulamayı kapatsan da onayladığın profil geçerli kalır.

**Etkin** işareti seçili tüm ekranlarda çözünürlük ve doygunluk değerleri profille eşleştiğinde görünür. Ekran çözünürlüğü geçerli Windows oturumu için değiştirilir. Windows'un kayıtlı başlangıç çözünürlüğü üzerine yazılmaz. Doygunluk ayarının yeniden başlatma sonrasında korunması AMD sürücüsüne bağlıdır.

### Kısayollar

| Tuş | İşlev |
| --- | --- |
| F5 | Bağlı monitörleri ve görüntü ayarlarını yeniler |
| ↑ veya ↓ | Monitör listesini açar ve listede gezinir |
| ← veya → | Sıfırla veya Game Settings kartına odaklanır |
| Tab, Shift + Tab | Düğmeler arasında gezinir |
| Enter veya Boşluk | Seçimi uygular. Onay ekranında varsayılan seçim Koru'dur |
| Esc | Listeyi kapatır, bekleyen değişikliği geri alır veya ana menüden çıkar |

## Ayar uygulanamazsa

- **1440 × 1080 listede yoksa** Windows → Ayarlar → Sistem → Ekran bölümünden doğru ekranın desteklediği çözünürlüklere bak. Monitör ve bağlantı destekliyorsa AMD Software → Ekran → Özel Çözünürlükler bölümünden 1440 × 1080 ekleyip uygulamada F5'e bas. Uygulama özel zamanlama oluşturmaz. Destek dışı bir modu zorlamaz.
- **AMD doygunluğu okunamıyorsa** ekranın Radeon tarafından sürüldüğünü kontrol et. Güncel AMD Software Adrenalin Edition sürücüsünü kullan. İlgili ekran için **Özel Renk (Custom Color)** ayarını kontrol et. Gerekiyorsa etkinleştir ve uygulamayı yeniden aç. Dizüstü veya karma GPU sistemlerinde monitör farklı bir grafik işlemcisine bağlı olabilir. Başka bir siteden DLL indirmen gerekmez.
- **Tüm monitörler seçiliyken** her ekranın iki ayarı da desteklemesi gerekir. Bir ekran ön kontrolden geçmezse diğerlerine de değişiklik yapılmaz. Bu durumda destekleyen monitörü tek başına seçebilirsin. Uygulama sırasında hata oluşursa önceki ayarlar geri yüklenmeye çalışılır. Bağlantı kesilirse veya sürücü hata verirse geri alma garanti edilemez.
- **Yenileme hızı** mümkün olduğunda korunur. Hedef çözünürlükte aynı hız yoksa Windows'un sunduğu en yakın destekli hız seçilir. Eşit farkta düşük olan tercih edilir. Sürücüdeki ölçeklendirme ayarı ve oyun içi çözünürlük değiştirilmez.

## Derleme

C++17, Win32 ve GDI+ kullanılır. `src/profiles.hpp` profil değerlerini ve geri alma mantığını, `src/display.cpp` Windows ve AMD işlemlerini, `src/main.cpp` ile `src/art.hpp` menüyü içerir.

[Zig 0.14.1](https://ziglang.org/download/) sürümünü kurup `zig` komutunu PATH'e ekle. Gerekli AMD başlıkları depoya dahildir. Proje dizininde işletim sistemine uygun komutu çalıştır.

| Derleme ortamı | Komut |
| --- | --- |
| Windows PowerShell | `.\build.cmd` |
| Linux | `sh build.sh` |

Her iki komut da Windows x64 için `build/EkranModu.exe` üretir.

## Testler

Sanal monitör testleri için C++17 destekleyen bir derleyiciyle aşağıdaki komutu kullanabilirsin.

```sh
g++ -std=c++17 -Wall -Wextra -pedantic tests/test.cpp -o test
./test
```

Windows üzerinde sanal ADLX ile monitör eşleştirmesini ayrıca sınamak için proje dizininde aşağıdaki komutları çalıştır. Bu test AMD sürücüsünü yüklemez ve ekran ayarlarına yazmaz.

```bat
zig cc -target x86_64-windows-gnu -Os -isystem third_party/adlx -c tests/adlx_stub.c -o adlx_stub.o
zig c++ -target x86_64-windows-gnu -std=c++17 -Os -DUNICODE -D_UNICODE -DNOMINMAX -isystem third_party/adlx tests/radeon.cpp adlx_stub.o -luser32 -o test-adlx.exe
test-adlx.exe
```

Windows uygulaması Linux üzerinde Wine ile açıldı. Menü, profil geçişleri, çoklu ekran seçimi, zaman aşımı ve hata durumları sanal ekranlarla sınandı. AMD arayüzü ayrıca sanal sürücüyle kontrol edildi. Fiziksel Radeon kartında çözünürlük ve doygunluk geçişi doğrulanmadı. Önizlemedeki monitörler örnektir.

## Lisans

Ekran Modu [MIT lisansı](LICENSE) ile dağıtılır.

### AMD bileşenleri

[AMD Device Library eXtra (ADLX) SDK](https://github.com/GPUOpen-LibrariesAndSDKs/ADLX/tree/58f816d5e2d362cdd8ab6962bda0d16d0705d79f/SDK/Include) 2.0 başlıkları MIT lisanslıdır. Lisans metni [third_party/adlx/LICENSE](third_party/adlx/LICENSE) dosyasında ve uygulamanın kaynaklarında bulunur. Linux'ta derleme için `ADLXDefines.h` içindeki `Windows.h` dosya adı küçük harfe çevrilmiştir. AMD sürücüsü dağıtılmaz. Uygulama, yüklü sürücünün `amdadlx64.dll` dosyasını Windows sistem dizininden yükler.
