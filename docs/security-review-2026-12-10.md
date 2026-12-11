# PiOS güvenlik incelemesi — 10 Aralık 2026

Kapsam: masaüstü başlatıcı güveni, mağaza kataloğu ve işlem yardımcıları,
dosya yöneticisi açma yolu, çekirdek sertleştirme varsayılanları ve yeni
PiProtect uygulaması. Bu bir kaynak incelemesidir; derleme ve testler bu
çalışmada Windows geliştirme makinesinde WSL açılamadığı için çalıştırılamadı.

## Bulgular ve düzeltmeler

| Önem | Alan | Bulgu | Düzeltme |
| --- | --- | --- | --- |
| Yüksek | Masaüstü/Dosyalar | `.desktop` başlatıcısı yalnızca çalıştırma biti ve yazma izinlerine göre güvenilir sayılıyordu. `tar`/`zip` arşivleri çalıştırma bitini korur; İndirilenler'den çıkarılan ve `Fatura.pdf` gibi görünen bir başlatıcı çift tıklamayla rastgele komut çalıştırabiliyordu. | Güven artık içeriğe bağlı: başlatıcı, kurulu bir uygulama girdisiyle bayt bayt aynı olmalı ya da kullanıcı açıkça güvenmiş olmalı (SHA-256, `~/.local/share/fidan/trusted-launchers`). Güvenilmeyen başlatıcı metin düzenleyicide açılır. Dosyalar'a "Bu başlatıcıya güven ve çalıştır" eklendi; dosya değişirse güven düşer. "Masaüstüne ekle" otomatik güvenir. |
| Orta | Mağaza | Kurulu sistemde `/usr/libexec/fidan/store-transaction` yoksa derleme zamanındaki kaynak dizini yolundaki betik çalıştırılabiliyordu. Bu yol hedef cihazda yoktur ve bir kullanıcı tarafından oluşturulabilir. | Kaynak ağacı yardımcısı yalnız geliştirme derlemesinde (`/usr` dışından çalışırken) kullanılır; yoksa işlem başlatılmaz. |
| Düşük | Mağaza | APT kimlik düzeni sondaki `-` karakterine izin veriyordu (APT bunu kaldırma isteği sayar). `--no-remove` bunu engelliyordu. | Ek savunma: kimlik `-` ile bitemez. Yeni ek katalog testi bunu doğrular. |
| Sertleştirme | Çekirdek | Varsayılan imajda proje tanımlı sysctl sertleştirmesi yoktu. | `/usr/lib/sysctl.d/90-fidan-hardening.conf`: `kptr_restrict`, `dmesg_restrict`, ayrıcalıksız eBPF kapalı, `ptrace_scope=1`, korumalı symlink/hardlink/FIFO/dosya, `suid_dumpable=0`, ICMP yönlendirme ve kaynak yönlendirme kapalı. |

## Yeni koruma katmanları

- **Başlatıcı güveni** (yukarıda) — indirilen arşivlerden gelen başlatıcılar çalışmaz.
- **Ek katalog güveni** — `catalog.d` dosyaları yalnızca root sahipli, sembolik
  bağlantı olmayan ve grup/diğerleri tarafından yazılamayan dosyalardan okunur;
  kullanıcı olarak çalışan bir program mağazaya kurulum girdisi ekleyemez.
- **PiProtect Koruma sayfası** — güvenilmeyen başlatıcılar, İndirilenler'deki
  ELF/betik programlar, otomatik başlatma kayıtları, geniş izinli Flatpak
  uygulamaları, güncelleme/SSH/güvenlik duvarı durumu.
- **Sabit eylemli kök yardımcısı** — `protect-helper` yalnızca dört sabit eylem
  kabul eder, `python3 -I` ile çalışır ve PATH'i sabitler.

## Gözden geçirilen ve sorun bulunmayanlar

- Mağaza paket işlemleri kabuk kullanmaz; APT/Flatpak kimlikleri düzenli ifadeyle sınırlı.
- Dosyalar kopyalama işlemi setuid/setgid bitlerini taşımaz (Qt izin maskesi).
- `fidan-lock` `/tmp` geri dönüş dizinini `O_NOFOLLOW`, sahiplik ve mod ile doğruluyor.
- Uzak erişim geçidi ve aracısı 11 Kasım incelemesinden beri değişmedi.

## Açık kalanlar

- Bu değişiklikler derlenmedi ve CTest çalıştırılmadı (WSL dağıtımı açılmıyor).
  Yayımlamadan önce Debian 13 üzerinde `cmake --build --preset dev` ve
  `ctest --preset dev` çalıştırılmalı.
- `ptrace_scope=1`, `gdb -p` ile başka süreçlere bağlanmayı yalnız root'a bırakır.
- Varsayılan güvenlik duvarı kuralı eklenmedi; kurulum portalı ve isteğe bağlı
  SSH/RDP akışları gerçek Pi üzerinde doğrulanmadan nftables varsayılanı
  açılmamalı. PiProtect durum gösterir, Mağaza'da Gufw sunulur.
- Virüs taraması (ClamAV) henüz uygulanmadı.
