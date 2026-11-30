# PiOS güvenlik incelemesi — 30 Kasım 2026

Kapsam: ağa açık HTTPS ağ geçidi ve PAM aracısı, root olarak çalışan ilk
kurulum D-Bus hizmeti, imzalı güncelleyici, mağaza/pkexec yolları, SSH, systemd
birimleri, imaj sonlandırma betikleri ve CI/yayın iş akışları. Bu bir kaynak
incelemesidir; fiziksel Pi üzerinde sızma testi değildir.

**Sınır:** Hiçbir denetim bilinmeyen (sıfır gün) açıkların olmadığını
kanıtlayamaz. Hedef, bilinen zayıflık sınıflarını kapatmak ve bir açık
bulunduğunda zararını sınırlayan katmanlar eklemektir.

## Arka kapı ve gizli bilgi taraması

Depoda özel anahtar, belirteç veya sabit parola bulunmadı. Yalnızca genel
güncelleme anahtarı (`data/keys`) var. Fabrika hesabı, `NOPASSWD` sudo kuralı,
gizli kullanıcı, telemetri veya uzaktan betik indirip çalıştıran bir yol yok.
İmajda varsayılan olarak dinleyen tek hizmet, yalnızca tek kullanımlık kurulum
parolası hazırlanmışsa çalışan yerel HTTPS kurulum portalıdır.

## Bu değişiklikte giderilenler

| Önem | Alan | Bulgu | Düzeltme |
| --- | --- | --- | --- |
| Orta | Ağ | Ana makine güvenlik duvarı yoktu. Sonradan kurulan bir paket (ör. yazıcı keşfi, stok xrdp, bir Flatpak sunucusu) yerel ağdan doğrudan erişilebilir olurdu. | Varsayılan olarak açık, gelen trafiği düşüren `fidan-firewall.service` (nftables). Kurulum AP'si ve yönlendirme etkilenmez. |
| Düşük–Orta | Çekirdek | Yetkisiz eBPF, `kexec`, çekirdek adresleri ve ICMP yönlendirmeleri Debian varsayılanlarındaydı; bunlar yerel yetki yükseltme açıklarında sık kullanılan yüzeylerdir. | `90-fidan-hardening.conf` sysctl seti. |
| Düşük | SSH | SSH açıldığında ajan/Unix soketi yönlendirme, tünel ve bağlantı seli sınırları stok ayarlardaydı. | Yönlendirme yalnızca RDP tüneli için yerel TCP; tünel/ajan kapalı; `MaxStartups`, `ClientAlive*`. `sshd -t` ile doğrulandı. |
| Düşük | Hizmetler | Ağ geçidi, aracı ve ilk kurulum hizmetleri çekirdek ayarlarına, modüllere, cgroup ağacına ve ad alanı oluşturmaya erişebiliyordu. | systemd `Protect*`, `RestrictNamespaces`, `LockPersonality`, `SystemCallArchitectures`; ağ geçidine ek olarak `PrivateDevices`, `ProtectProc`, `SystemCallFilter`. |
| Düşük | Uzak masaüstü | Aracı, masaüstü bağlantısı ve tanılama isteklerinde yalnızca boşta kalma süresini denetliyordu; 8 saatlik mutlak sınır yalnızca yenilemede uygulanıyordu. Mevcut kodda istismar yolu yok, ama gelecekteki bir değişiklik oturumu sınırsız uzatabilirdi. | Tüm yollar aynı `session_active` denetimini kullanır; test eklendi. |
| Düşük | Web | Portal COOP/CORP/Permissions-Policy başlıklarını göndermiyordu. | Başlıklar eklendi; test eklendi. |
| Düşük | Tedarik zinciri | GitHub Actions sürümleri elle izleniyordu. | Dependabot (`github-actions`). |

## Açık kalan öneriler (öncelik sırasıyla)

1. **Fiziksel erişim (Yüksek, fiziksel saldırgan için).** Secure boot ve disk
   şifreleme yok. SD kartı alan biri kök dosya sistemini değiştirebilir. Kurulum
   tamamlanana kadar FAT bölümündeki scrypt doğrulayıcısı çevrimdışı tahmin
   edilebilir; onarım kitleri bu bölümden root olarak çalışır. Pi 5 imzalı
   önyükleme (rpi-eeprom) ve isteğe bağlı LUKS kök bölümü önerilir.
2. **Yönetici parolası (Orta).** İlk hesap `sudo` grubunda ve en az 8 karakter
   isteniyor; SSH veya tarayıcı masaüstü açıldığında ağdan denenebilir. En az
   12 karakter ve `libpam-pwquality` önerilir.
3. **PAM kilitleme (Orta).** Giriş ekranı, kilit ekranı ve yerel masaüstü
   için `pam_faillock` yok. SSH'de `PerSourcePenalties`, web portalında hız
   sınırı var. Yanlışlıkla kilitlenmeyi önleyen ayarlarla etkinleştirilmeli.
4. **Temel sistem güncellemeleri (Orta, doğrulanmalı).** `unattended-upgrades`
   açık, ancak Debian'ın varsayılan kaynak listesi Raspberry Pi arşivindeki
   çekirdek/ürün yazılımı paketlerini kapsamayabilir. Cihazda
   `unattended-upgrade --dry-run -d` ile kontrol edilmeli.
5. **pkexec (Düşük).** Ayarlar ve güncelleyici genel `pkexec` eylemini
   kullanıyor. Özel Polkit eylemleri (`org.fidan.*`) yetki penceresinde ne
   istendiğini açıkça gösterir ve kapsamı daraltır.
6. **AppArmor (Düşük).** Ağ geçidi, Chromium ve PDF görüntüleyici için
   profiller saldırı sonrasını sınırlar.
7. **Yayın iş akışı (Düşük).** İmzalama anahtarını korumalı bir GitHub
   `environment` (onaylı) arkasına alın ve eylemleri commit SHA'sına sabitleyin.
8. **Web girişi DoS (Düşük).** Aracının dakikada 8 girişlik genel sınırı, yerel
   ağdaki bir cihazın meşru girişleri bir dakika engellemesine izin verir.
   Bilinçli bir ödünleşim; gerekirse istemci başına sınıra çevrilebilir.

## Doğrulama

- `tests/test_remote.py` (32 test) ve `tests/test_image_tools.py` geçti.
  Yeni oturum sınırı testi düzeltme olmadan başarısız olur.
- `nft -c` kural setini, `sshd -t`/`sshd -T` SSH yapılandırmasını,
  `systemd-analyze verify` birimleri doğruladı.
- **Henüz yapılmadı:** gerçek Pi 5'te güvenlik duvarı açıkken kurulum AP'si,
  `fidan.local`, SSH ve tarayıcı masaüstü; yeni systemd korumalarıyla ağ geçidi
  ve aracının çalıştığı. Yayından önce cihazda denenmelidir; sorun olursa
  `systemctl disable --now fidan-firewall.service` ile güvenlik duvarı kapatılır.
