PiOS 0.1.0-alpha.9 fixes Files and Videos, and refreshes icons and colors.

## Değişiklikler

- **Dosyalar** artık açılıyor. Pi'de kurulu olmayan, kullanılmayan bir Qt modülü yüzünden pencere hiç açılmıyordu.
- Kenar çubuğundaki **Videolar (VLC)** ve **Chromium** artık açılıyor. Bunlar imajda olmayan `gtk-launch` programına bağlıydı.
- Uygulama simgeleri renkli, gerçek uygulama simgeleriyle değiştirildi. Kenar çubuğu da artık bu simgeleri gösteriyor.
- Yeşil tema kaldırıldı: yalnızca nötr **Koyu** ve **Açık** tema var. Yeşil tema kullananlar Koyu'ya geçer; eski yeşil vurgu rengi maviye döner.
- Başlat menüsü masaüstüne tıklayınca kapanıyor.
- Ayarlar'da sayfaların arkasındaki duvar kâğıdı kaldırıldı.
- Terminal, temaya uyan yeni PiOS renk şemalarını kullanıyor.
- Chromium varsayılan tarayıcı, VLC varsayılan video ve müzik oynatıcı oldu.
- Web'den erişimde masaüstü artık bulanık değil: 1920×1080, %100 ölçek, en yüksek görüntü kalitesi.

## Güncelleme

Pi'de **Ayarlar → Sistem** üzerinden denetleyip kurun, ardından yeniden başlatın. SD kartı yeniden yazmak gerekmez.

Bu Release, Debian 13 amd64/arm64 paketlerini ve imzalı güncelleme manifestini içerir. Raspberry Pi için yeni IMG içermez.

Release trust fingerprint: `1085 5324 032F 285A FB73 CCD4 C41F F807 5817 D3B6`.
