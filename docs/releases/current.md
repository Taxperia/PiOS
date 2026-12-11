PiOS 0.1.0-alpha.8 adds PiProtect, launcher protection, more store apps and kernel hardening.

## Değişiklikler

- **PiProtect** eklendi: RAM kullanımını ve en çok bellek kullanan uygulamaları gösterir, önbelleği boşaltır. Önbellek, küçük resimler, çöp kutusu, kullanılmayan Flatpak çalışma zamanları, APT paketleri, günlükler ve eski loglar temizlenebilir. Büyük dosyaları bulup çöp kutusuna taşır. Koruma sayfası sistemdeki riskli ayarları listeler. Virüs taraması sonraki sürümlerde gelecek.
- **Başlatıcı koruması:** masaüstüne veya İndirilenler'e konan `.desktop` dosyaları artık yalnızca çalıştırılabilir olduğu için çalışmaz. Güvenilmeyen başlatıcı metin düzenleyicide açılır. Dosyalar uygulamasında "Bu başlatıcıya güven ve çalıştır" seçeneği vardır.
- **Mağaza:** 22 yeni uygulama eklendi (Flatseal, ClamTk, Pika Backup, Thonny, GParted ve diğerleri). Ek kataloglar `catalog.d` klasöründen okunur; yalnızca root'a ait dosyalar kabul edilir.
- **Çekirdek sertleştirme:** ptrace, BPF, çekirdek adresleri, sembolik bağlantılar ve ağ yönlendirmeleri için güvenli varsayılanlar.

## Güncelleme

Pi'de **Ayarlar → Sistem** üzerinden denetleyip kurun, ardından yeniden başlatın. SD kartı yeniden yazmak gerekmez.

Bu Release, Debian 13 amd64/arm64 paketlerini ve imzalı güncelleme manifestini içerir. Raspberry Pi için yeni IMG içermez.

Release trust fingerprint: `1085 5324 032F 285A FB73 CCD4 C41F F807 5817 D3B6`.
