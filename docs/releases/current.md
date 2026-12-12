PiOS 0.1.0-alpha.12 fixes updates, desktop clicks, icons, the terminal, archives and PiProtect.

alpha 10 ve alpha 11'in yayın derlemeleri testlerde durduğu için yayınlanmadı; bütün değişiklikleri bu sürümde.

## Değişiklikler

- **PiProtect:** Düğmeler ve listeler çalışmıyordu; arayüz verilere bağlanamıyordu. Düzeltildi.
- **Kararlılık:** Simgeler arka planda yüklenirken masaüstünün ve uygulamaların çökmesine yol açabilen bir hata giderildi.

- **Güncellemeler:** alpha 8'deki bozuk `fidan-artwork` paketi yarıda kalmış kurulumlara yol açıyordu. Artık içi okunamayan bir paket imzalanmıyor; güncelleyici her paketi kurmadan önce denetliyor ve yarıda kalmış bir güncellemeyi kendisi onarıyor.
- **Masaüstü:** Sağ tık menüsü ve sürükleyerek seçme yeniden çalışıyor. Başlat menüsü masaüstüne tıklayınca kapanmaya devam ediyor.
- **Simgeler:** Bluetooth, Wi-Fi, ses, güç, yeniden başlat, kilit, bildirim ve diğer sistem simgeleri Papirus simgeleriyle değişti; klasörler de Papirus klasörleri oldu.
- **Terminal:** PiOS koyu/açık renk şeması ve yazı tipi mevcut terminal ayarlarına da uygulanıyor.
- **Web'den erişim:** Masaüstü tarayıcı penceresinin boyutuna uyuyor; kenar boşluğu ve küçültmeden kaynaklanan bulanıklık yok.
- **Arşivler:** Zip, 7z, rar ve tar dosyaları LXQt Archiver ile açılıyor. Dosyalar'da sağ tık menüsüne **Buraya çıkar** eklendi.

## Güncelleme

Pi'de **Ayarlar → Sistem** üzerinden denetleyip kurun, ardından yeniden başlatın. SD kartı yeniden yazmak gerekmez.

Bu Release, Debian 13 amd64/arm64 paketlerini ve imzalı güncelleme manifestini içerir. Raspberry Pi için yeni IMG içermez.

Release trust fingerprint: `1085 5324 032F 285A FB73 CCD4 C41F F807 5817 D3B6`.
