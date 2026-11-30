# PiOS sistem sıkılaştırması

Bu sayfa imajda varsayılan olarak açık olan savunma katmanlarını ve bunların
nasıl doğrulanacağını/kapatılacağını anlatır. Ayrıntılı bulgular:
[30 Kasım 2026 güvenlik incelemesi](security-review-2026-11-30.md).

## Gelen trafik güvenlik duvarı

`fidan-firewall.service`, `/usr/share/fidan/firewall/fidan-firewall.nft`
kural setini yükler. Yalnızca kendi `inet fidan_firewall` tablosunu değiştirir;
NetworkManager'ın kurulum Wi-Fi erişim noktası için kullandığı paylaşım/NAT
tabloları ve yönlendirme (forward) zinciri etkilenmez. Giden trafik filtrelenmez.

Gelen bağlantılarda varsayılan politika **drop**'tur. İzin verilenler:

| Trafik | Neden |
| --- | --- |
| loopback, kurulmuş/ilişkili bağlantılar | normal ağ kullanımı |
| ICMPv6, sınırlı ICMPv4 | IPv6 komşu keşfi, hata mesajları |
| UDP 68, DHCPv6 546 | IP adresi alma |
| mDNS 5353 | `fidan.local` adı |
| UDP 67, 192.168.50.0/24'ten DNS 53 | kurulum erişim noktası |
| TCP 22, 443 | yalnızca sahibi SSH veya tarayıcı masaüstünü açtıysa yanıt verir |

Yerel ağdan gelen diğer TCP bağlantıları hızlıca reddedilir, geri kalan her şey
sessizce düşürülür. Kontrol ve geçici kapatma:

```sh
sudo nft list table inet fidan_firewall
sudo systemctl disable --now fidan-firewall.service   # kapat
sudo systemctl enable --now fidan-firewall.service    # yeniden aç
```

Ek bir hizmete (ör. bir oyun sunucusu) izin vermek için kural setini
`/etc` altına kopyalayıp bir systemd drop-in ile `ExecStart=` yolunu
değiştirin; paket güncellemesi `/usr/share` altındaki dosyanın üzerine yazar.

## Çekirdek ve ağ ayarları

`/usr/lib/sysctl.d/90-fidan-hardening.conf` çekirdek adreslerini ve günlüklerini
gizler, yetkisiz eBPF ve `kexec` yüklemesini kapatır, `ptrace` kapsamını
alt süreçlerle sınırlar, ICMP yönlendirme ve kaynak yönlendirmesini yok sayar,
SYN çerezlerini açar. IP yönlendirmesine dokunmaz. Çekirdekte olmayan anahtarlar
`-` önekiyle yok sayılır. Bir ayarı geçersiz kılmak için `/etc/sysctl.d/` altına
aynı adlı bir dosya koyun.

## SSH

SSH varsayılan olarak kapalıdır (`sudo fidan-ssh on`). Açıldığında root girişi,
boş parola, ajan/X11/Unix soketi yönlendirme, tünel ve `GatewayPorts`
kapalıdır. Yalnızca belgelenmiş RDP tüneli için yerel TCP yönlendirmesine izin
verilir. Kimliği doğrulanmamış bağlantı seli `MaxStartups` ile, yanıt vermeyen
istemciler `ClientAlive*` ile sınırlanır.

## Hizmet korumaları

`fidan-gateway` (yerel ağa açık HTTPS), `fidan-remote-broker` ve
`fidan-firstbootd` systemd korumalarıyla çalışır: çekirdek ayarları, modüller,
çekirdek günlükleri ve cgroup ağacı salt okunur/erişilemezdir; ad alanı
oluşturma, gerçek zamanlı zamanlama ve yabancı mimari sistem çağrıları
engellenir. Ağa açık ağ geçidi ayrıca cihazlara, diğer süreçlerin `/proc`
kayıtlarına ve setuid dosyalara erişemez.

Kontrol: `systemd-analyze security fidan-gateway.service`.
