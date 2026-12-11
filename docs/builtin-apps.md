# PiOS günlük uygulamaları

Uygulama menüsünde **PiOS PDF Görüntüleyici**, **PiOS Hesap Makinesi**, **PiOS Saat**
ve **PiOS Takvim** bulunur. Dördü de aynı PiOS tema/aksan tercihlerini izler ve
`fidan-apps` Debian paketiyle kurulur.

Yeni tam masaüstü kurulumunda meta-paket bu uygulamaları önerir. Mevcut PiOS
kurulumuna ilk kez eklerken `fidan-apps` paketini ayrıca kur; sonraki sürümlerini
PiOS güncelleyicisi kurulu diğer PiOS paketleri gibi günceller. Yeni paket zorunlu
bağımlılık yapılmadığından önceki güncelleyiciler mevcut masaüstünü güncelleyebilir.

```sh
fidan-apps --pdf '/home/fidan/Documents/belge.pdf'
fidan-apps --calculator
fidan-apps --clock
fidan-apps --calendar
```

- PDF: Yerel dosya açma/sürükleme, sayfa küçük resimleri, sayfa seçimi, metin
  arama (Ctrl+F), seçim kopyalama, yakınlaştırma, sığdırma, döndürme ve parola
  isteyen belgeler için parola penceresi. PDF düzenleme ve yazdırma yoktur.
  `application/pdf` için sistem varsayılanı eklenir; kullanıcının mevcut MIME
  tercihi korunur. Tercihi değiştirmek için
  `xdg-mime default org.fidan.Pdf.desktop application/pdf` kullanabilirsin.
- Hesap makinesi: Klavyeden veya düğmelerden işlem; işlem önceliği, parantez,
  karekök, üs, yüzde, bellek ve son 30 işlemin kalıcı geçmişi. `%` sayıyı 100'e
  böler: `50% = 0.5`, `200*10% = 20`. Finansal kesin ondalık aritmetik yerine
  çift duyarlıklı aritmetik kullanır. Virgül ve nokta ondalık ayırıcı olarak kabul edilir.
- Saat: Yerel saat, gerçek zaman dilimlerine göre altı dünya saati, tur kayıtlı
  kronometre ve duraklatılabilir sayaç. Sayaç sonunda masaüstü bildirimi gösterilir.
  Sayaç/kronometre için uygulama açık veya küçültülmüş kalmalıdır. Uyku sırasında
  bildirim gecikebilir; kapalı uygulamada arka plan alarm servisi çalışmaz.
- Takvim: Pazartesi başlayan aylık görünüm, bugün/ay gezinmesi, günlük/tüm gün
  etkinlikleri, düzenleme ve silme onayı. Veriler yereldir; hesap/bulut eşitlemesi
  ve etkinlik hatırlatıcısı yoktur. Etkinlikler
  `~/.local/share/fidan/calendar/events.json` içinde atomik olarak kaydedilir;
  eşzamanlı yazan pencereler dosya kilidi kullanır. Bozuk veri üzerine yazılmaz.

Geliştirme: `qt6-pdf-dev`, `qml6-module-qtquick-pdf` ve
`qt6-image-formats-plugin-pdf` gereklidir; `scripts/setup-debian-dev` bunları kurar.
Yeni test grubu `fidan-utilities-tests`, aritmetik hata durumlarını, takvim
kalıcılığını, sayaç/kronometreyi ve gerçek PDF render/aramasını doğrular.

## PiProtect

**PiProtect** (`fidan-protect`), Windows'taki PC Manager benzeri bir bakım ve
koruma uygulamasıdır ve `fidan-apps` paketiyle kurulur.

```sh
fidan-protect                # Genel bakış
fidan-protect --memory       # Bellek
fidan-protect --storage      # Depolama temizliği
fidan-protect --large        # Büyük dosyalar
fidan-protect --protection   # Koruma denetimi
```

- **Genel bakış:** Bellek, disk ve koruma puanı; dikkat isteyen öneriler.
- **Bellek:** Kullanılan/kullanılabilir bellek, önbellek ve takas. Kullanıcının
  en çok bellek tüketen 10 programı listelenir ve kapatılabilir (SIGTERM).
  Oturumu çalıştıran süreçler (labwc, fidan-shell, PipeWire, D-Bus…) korunur.
  "Önbelleği boşalt" yönetici onayıyla `drop_caches` çalıştırır; Linux boş
  belleği önbellek olarak kullandığı için bu çoğunlukla geçici bir etkidir.
- **Depolama temizliği:** Uygulama önbelleği, küçük resimler, Çöp Kutusu,
  kullanılmayan Flatpak bileşenleri (kullanıcı); APT indirme önbelleği, eski
  journal kayıtları (son 100 MB korunur) ve döndürülmüş günlükler (yönetici).
  Kullanıcı temizliği yalnız ev klasöründe çalışır ve sembolik bağlantıların
  hedeflerini asla silmez.
- **Büyük dosyalar:** Ev klasörü 50 MB / 100 MB / 500 MB / 1 GB eşiğiyle taranır
  (Flatpak nesne deposu ve Çöp hariç). Dosya klasörde gösterilebilir veya
  onaydan sonra Çöp Kutusu'na taşınabilir; kalıcı silme yapılmaz.
- **Koruma:** Çekirdek sertleştirmesi, Masaüstü/İndirilenler'deki güvenilmeyen
  başlatıcı ve çalıştırılabilir dosyalar, oturumla başlayan programlar, geniş
  izinli Flatpak uygulamaları, otomatik güncelleme, SSH ve güvenlik duvarı
  durumu salt okunur denetlenir.
- **Virüs taraması:** Planlandı (ClamAV imzalarıyla isteğe bağlı tarama). Bu
  sürümde tarama yapılmaz; sayfa yalnızca durumu ve alternatifleri gösterir.

Yönetici gerektiren işlemler `/usr/libexec/fidan/protect-helper` üzerinden
`pkexec` ile çalışır. Yardımcı yalnızca `drop-caches`, `apt-clean`,
`journal-vacuum` ve `old-logs` eylemlerini kabul eder; hiçbir argümanı yol,
paket adı veya komut olarak kullanmaz.
