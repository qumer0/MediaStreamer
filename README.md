# MediaStreamer – C++ / FFmpeg öğrenme projesi

FFmpeg'in C API'lerini C++ ile kullanmayı öğrenmek için oluşturulmuş bir Visual Studio projesi. Amaç medya analizi, remux, zamanlama ve ileride HLS, RTP ve UDP gibi kaynaklar/hedefler arasında yayın aktarımı yapabilmek.

Şu anki çalışma MP4 kaynağını MPEG-TS formatına yeniden kodlama yapmadan (remux) dönüştürüyor. Gerçek zamanlı pacing henüz eklenmedi.

## Hızlı başlangıç — Yeni bilgisayarda

**Proje ayarları GitHub'da bulunan `MediaAnalyzer/MediaAnalyzer.vcxproj` dosyasına kaydedilmiştir.** Repo klonlandığında FFmpeg include ve lib yolları, linker bağımlılıkları ve DLL'leri otomatik kopyalayan Post-Build Event hazır gelir. Normal kurulumda bunları Visual Studio'da yeniden tanımlaman, DLL'leri elle kopyalaman veya FFmpeg'i sistem PATH'ine eklemen gerekmez.

1. Visual Studio C++ geliştirme araçları ve Git kurulu değilse kur (bkz. Bölüm 1).
2. Repoyu klonla.
3. Uyumlu FFmpeg x64 shared geliştirme paketini solution yanındaki `third_party/ffmpeg/` dizinine yerleştir.
4. Test videosunu yerleştir ve giriş yolunun erişilebilir olduğunu kontrol et.
5. `MediaAnalyzer.sln` dosyasını aç, x64 Debug seç, **Rebuild Solution** ile derle ve F5 ile çalıştır.

FFmpeg bağımlılığını yerleştirmek, önceden kurulmuş bir C++ geliştirme ortamında normalde gereken tek FFmpeg yapılandırmasıdır. Test medyası GitHub'da olmadığı için ayrıca sağlanır. Eski derslerde mutlak video yolu kalmışsa veya yerel çalışma dizini farklıysa yalnızca giriş yolu/çalışma dizini kontrolü gerekebilir.

**Bölüm 5'teki ayrıntılı Visual Studio ayarları normal kurulum adımı değildir. Yalnızca hazır ayarlar eksikse, bozulmuşsa veya sorun gidermen gerekiyorsa kullan.**

## 1. Gerekli kurulumlar

- Windows x64 (Windows 10/11).
- Visual Studio: Visual Studio Installer üzerinden **Desktop development with C++** iş yükü, MSVC x64/x86 derleyicisi ve uygun Windows SDK.
- Git for Windows: https://git-scm.com/download/win
- FFmpeg x64 **full shared** geliştirme paketi: https://www.gyan.dev/ffmpeg/builds/
- Gerekiyorsa 7-Zip: `.7z` arşivini açmak için.

FFmpeg paketinin `include`, `lib` ve `bin` klasörlerini içerdiğinden emin ol. Sadece `ffmpeg.exe` veya statik CLI paketi bu C++ projesi için yeterli değildir. Önceki testte `av_version_info()` çıktısı `9.1-full_build-www.gyan.dev` idi. Mümkünse çalışan bilgisayardaki aynı x64 shared paketi kullan; header, import library ve DLL sürümlerini karıştırma.

## 2. Repoyu indir

```cmd
git clone https://github.com/qumer0/MediaStreamer.git
cd MediaStreamer
```

Mevcut bir kopya varsa, yerel değişiklikleri kontrol ettikten sonra `git pull` kullan.

## 3. FFmpeg dosyalarını yerleştir

Solution dosyasının bulunduğu klasörde `third_party\ffmpeg` dizinini oluştur ve paketi aç. Klasör adının **third_party** olduğuna dikkat et.

```text
MediaStreamer/
├── .gitignore
├── README.md
├── MediaAnalyzer.sln
├── video.mp4                  (yerel test dosyası)
├── third_party/
│   └── ffmpeg/
│       ├── include/
│       │   ├── libavformat/
│       │   ├── libavcodec/
│       │   └── libavutil/
│       ├── lib/              (.lib dosyaları)
│       └── bin/              (.dll dosyaları)
└── MediaAnalyzer/
    ├── MediaAnalyzer.cpp
    ├── MediaAnalyzer.h
    ├── MediaRemuxer.cpp
    ├── MediaRemuxer.h
    ├── MediaStreamer.cpp
    ├── MediaStreamer.h
    ├── ModularMediaStreamer.cpp
    ├── ModularMediaStreamer.h
    ├── MediaAnalyzer.vcxproj
    ├── MediaAnalyzer.vcxproj.filters
    └── main.cpp
```

FFmpeg arşivinin kendi üst klasörünü iç içe bırakma. Örneğin `third_party\ffmpeg\include\libavformat\avformat.h` doğrudan erişilebilir olmalı.

## 4. Test videosu ve çalıştırma

`video.mp4` GitHub'a yüklenmediğinden uygun bir test videosunu ayrıca temin et ve solution ana dizinine yerleştir.

Eski ders dosyalarında bilgisayara özel `C:\Users\...` yolları olabilir. Çalıştırılan fonksiyondaki giriş yolunu kendi bilgisayarına göre değiştir. Taşınabilir kullanım için önerilen değer:

```cpp
const char* url = "video.mp4";
```

Göreceli yol çalışmıyorsa **Properties → Configuration Properties → Debugging → Working Directory** alanını `$(SolutionDir)` yap veya videoyu mevcut çalışma dizinine koy. Debugging ayarı bilgisayara özel `.vcxproj.user` dosyasında tutulabileceğinden bu ayarı yalnızca giriş yolu sorunu yaşarsan kontrol et. Göreceli çıktı yolları da çalışma dizinine bağlıdır.

Visual Studio'da x64 Debug seç, **Rebuild Solution** yap ve F5 ile çalıştır. `main.cpp` içinde çalıştırmak istediğin ders fonksiyonunun çağrıldığını kontrol et (ör. `runModularMediaStreamer()`).

Modüler remux çalışmasının beklenen çıktısı `modular_output.ts` dosyasıdır. H.264/AAC test dosyamızda MPEG-TS stream time base'leri header sonrasında `1/90000` olmuş, toplam 33.589 paket işlenmiştir (13.790 video, 19.799 ses). Farklı test dosyaları farklı paket sayıları üretir. Çıktıyı VLC veya başka bir uyumlu oynatıcıyla açarak kontrol et.

## 5. Sorun giderme — Visual Studio ayarlarını kontrol et

> **Bu bölüm isteğe bağlıdır.** Normal bir klonda bu ayarlar hazır gelir. Derleme veya DLL erişimi başarısızsa, ayarlar silinmişse ya da başka bir projeye FFmpeg ekliyorsan aşağıdaki referansı kullan.

`MediaAnalyzer.sln` dosyasını aç. Projeye sağ tıkla → **Properties**. Configuration: **All Configurations**, Platform: **x64**. Doğru olan mevcut değerleri yeniden değiştirme.

| Bölüm | Ayar | Değer |
| --- | --- | --- |
| C/C++ → General | Additional Include Directories | `$(SolutionDir)third_party\ffmpeg\include` |
| Linker → General | Additional Library Directories | `$(SolutionDir)third_party\ffmpeg\lib` |
| Linker → Input | Additional Dependencies | `avformat.lib;avcodec.lib;avutil.lib` (mevcut diğer bağımlılıkları ve inherited değerleri koru) |

`$(SolutionDir)` sayesinde kullanıcı adı veya proje dizini değiştiğinde mutlak FFmpeg yollarını yeniden ayarlamak gerekmez.

### DLL dosyalarının otomatik kopyalanması

**Configuration Properties → Build Events → Post-Build Event → Command Line** alanı:

```cmd
xcopy /D /Y /I "$(SolutionDir)third_party\ffmpeg\bin\*.dll" "$(TargetDir)."
```

Bu komut derleme sonrasında FFmpeg DLL'lerini EXE'nin bulunduğu dizine (örneğin `x64\Debug`) kopyalar. Uygulama için sistem PATH'ine FFmpeg eklemek gerekmez. İlk kurulumda **Build → Rebuild Solution** çalıştırarak post-build işlemini tetikle. DLL'lerin paketin `bin` dizininde ve EXE'nin yanında bulunduğunu kontrol et.

## 6. Git ve bilgisayarlar arası çalışma

Ana dizindeki `.gitignore` aşağıdaki gereksiz içerikleri dışarıda bırakır:

- `.vs/` ve diğer Visual Studio yerel önbellekleri.
- `x64/`, `x86/`, Debug/Release klasörleri ve derleme çıktıları.
- `third_party/ffmpeg/` (FFmpeg SDK diğer bilgisayara ayrı kopyalanır veya aynı paket indirilir).
- `video.mp4`, `output.ts`, `paced_output.ts`, `modular_output.ts` gibi test medyaları.
- `*.user`, `*.suo` gibi bilgisayara özel ayarlar.

Kaynak dosyalarını, `.sln`, `.vcxproj`, `.vcxproj.filters`, `.gitignore` ve bu README'yi GitHub'da sakla. Yeni test/çıktı dosyaları oluşturursan ignore kurallarını gerektiğinde genişlet.

Çalışmaya başlamadan önce:

```cmd
git pull
```

Ders veya ayar değişikliklerini gönderirken:

```cmd
git status --short
git add .
git diff --cached --stat
git commit -m "Describe the change"
git push
```

FFmpeg klasörünün ignore edildiğini doğrulamak için:

```cmd
git check-ignore -v third_party/ffmpeg/
```

Önceden takip edilen ancak ignore kurallarıyla eşleşen dosyaları tespit etmek için:

```cmd
git ls-files -ci --exclude-standard
```

Büyük DLL, video veya cache dosyalarını commit etme. Normal çalışmada force push kullanma. Bir bilgisayarda değişiklikleri göndermeden diğerinde aynı dosyalar üzerinde çalışmaya başlama.

## 7. Sık karşılaşılan sorunlar

| Belirti | Kontrol |
| --- | --- |
| `C1083`, FFmpeg header bulunamadı | Include yolu ve `include/libavformat/avformat.h` dosyası |
| `LNK1104`, `.lib` açılamadı | Library yolu ve `.lib` dosyalarının varlığı |
| `LNK2019` | Additional Dependencies, `extern "C"` ile FFmpeg include etme, fonksiyon tanımları ve uyumlu sürüm/mimari |
| DLL bulunamadı | Post-Build Event, `bin` dizini ve EXE yanındaki DLL'ler |
| Derleniyor ancak giriş açılamıyor | Video dosyası, göreceli/mutlak yol, Working Directory ve FFmpeg hata kodu |
| Platform/toolset hatası | x64 seçimi, .vcxproj'un istediği MSVC toolset ve Windows SDK'nın kurulu olması |

## Kaynaklar

- FFmpeg API dokümantasyonu: https://ffmpeg.org/doxygen/trunk/
- FFmpeg Windows geliştirme paketleri: https://www.gyan.dev/ffmpeg/builds/
- Visual Studio C++ MSBuild makroları: https://learn.microsoft.com/en-us/cpp/build/reference/common-macros-for-build-commands-and-properties

