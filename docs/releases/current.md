PiOS 0.1.0-alpha.14, masaüstü menülerini ve tarayıcı görüntüsünü iyileştiriyor. Uptime Kuma artık Mağaza’dan kurulabiliyor.

## Değişiklikler

- **Wi-Fi** — Anahtar küçültüldü. Ağların sinyal gücü çubuklarla gösteriliyor. Yeni tarama yönetici parolası gerektiriyorsa panel mevcut ağ listesini açıyor.
- **Chromium ve görev çubuğu** — Chromium’daki fazladan pencere başlığı kaldırıldı. Görev çubuğundaki sağ tık menüsü küçüldü ve ilgili uygulamanın yanında açılıyor. Başlat’ın güç menüsü simgeli ve daha kompakt.
- **Tarayıcıdan erişim** — Yüksek görüntü kalitesi varsayılan. Masaüstü tarayıcıya sığdığında görüntü özgün çözünürlüğünde çiziliyor. Sığdırma ve düşük veri modları Oturum araçlarından seçilebiliyor.
- **Mağaza** — Katalog yeni sekmeler, kategori seçimi ve uygulama kartlarıyla düzenlendi. Uptime Kuma için **Yükle**, Podman ile uygulamayı indirip başlatır. **Aç**, kurulumu yerel tarayıcıda açar. Uygulama kaldırıldığında verileri korunur.

## Güncelleme

PiOS’ta **Ayarlar → Sistem** üzerinden güncellemeyi denetleyip kurabilirsiniz. Masaüstü değişiklikleri yeni bir oturum açıldığında uygulanır.

Sürüm varlıkları Debian 13 için `amd64` ve `arm64` paketlerini ve imzalı güncelleme manifestini içerir.

Release trust fingerprint: `1085 5324 032F 285A FB73 CCD4 C41F F807 5817 D3B6`.
