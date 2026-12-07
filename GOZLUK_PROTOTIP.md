# Gözlük prototipi (ESP32-CAM) — kurulum

Durum: **derlenmedi ve denenmedi.** Aşağıdaki adımlar ilk denemede bir şey
çıkabilir; çıkan hatayı yazın, birlikte düzeltelim.

## Nasıl çalışır

```
Gözlüğe takılı ESP32-CAM ──Wi-Fi──▶ Telefon (hotspot açık)
   · sayfayı sunar (http://IP/)        · sayfa Chrome'da çalışır
   · /capture ile JPEG kare verir      · nesne algılama ve Gemini telefonda
                                       · ses, Bluetooth kulaklığa gider
```

Telefon hotspot'u açık olduğu için internette kalır, Gemini çalışır.
Kart ve telefon aynı ağda olduğundan kamera görüntüsü telefona gider.

## Gerekenler

- ESP32-CAM (AI Thinker tipi, OV2640) ve USB programlayıcı kartı (ESP32-CAM-MB)
- Bir bilgisayar (kartı bir kez programlamak için), Arduino IDE
- 5V güç kaynağı, en az 500 mA (ilk denemede USB kablosu yeter)
- Bluetooth açık kulaklık (uyarıları duymak için)

## Adımlar

1. **Arduino IDE:** Boards Manager'dan "esp32" (Espressif) kurun. Kart olarak
   **AI Thinker ESP32-CAM** seçin.
2. **Sayfayı gömün:** proje klasöründe `python3 araclar/gom.py` çalıştırın.
   `firmware/gozluk_kamera/index_html.h` oluşur.
3. **Wi-Fi bilgisi:** `gozluk_kamera.ino` içinde `WIFI_SSID` ve `WIFI_SIFRE`'yi
   telefonunuzun hotspot adı ve şifresiyle değiştirin.
4. **Yükleyin:** ESP32-CAM-MB'yi USB ile takıp yükleyin. Yükleme sırasında
   kart yeni bir kartsa genelde ek işlem gerekmez; gerekirse IO0 pinini GND'ye
   bağlayıp yeniden başlatın.
5. **Hotspot'u açın.** Kart bağlanınca telefonun hotspot ayarlarında
   "bağlı cihazlar" altında görünür. IP adresi orada ya da Arduino IDE seri
   monitöründe (115200) yazar, örneğin `192.168.43.57`.
6. **Chrome'da bir kez izin verin** (aşağıdaki bölüm), sonra
   `http://192.168.43.57/` adresini açın.
7. Sayfada **Başlat**'a basın. "Diğer" altında kamera düğmesi **Kamera: Gözlük**
   yazmalı (http adresinde bu varsayılandır).

## Neden Chrome ayarı gerekiyor

Sayfa güvenli olmayan bir adresten (`http://IP`) açılıyor. Chrome bu durumda
mikrofonu (sesli komut) ve konumu (hava durumu) kapatır. Kamera görüntüsü
bundan etkilenmez; nesne algılama, "Önümde ne var", "Çevreyi anlat" ve
"Levha oku" ayarsız da çalışmalıdır.

Sesli komut ve hava durumu için, yalnızca prototipte:

1. Chrome'da `chrome://flags/#unsafely-treat-insecure-origin-as-secure` açın.
2. Kutuya kartın adresini yazın: `http://192.168.43.57` (kendi IP'niz).
3. Seçeneği **Enabled** yapıp Chrome'u yeniden başlatın.

Hotspot kartın IP'sini değiştirirse kutuyu güncellemek gerekir. Bu ayar
ürün için uygun değildir, ürün için sayfa gerçek bir Android uygulamasına
paketlenmelidir.

## Beklenen sınırlar

- Kamera 2 MP. Nesne algılama için yeterli, uzaktaki küçük yazı için zayıf.
  Yazı okurken yazıya yaklaşın.
- Akış yaklaşık 5 ila 10 kare/sn bekleyin. Gecikme olacaktır.
- Kart akarken epey akım çeker ve ısınır. Pil ömrünü ölçmeden söz vermeyin.
- Ses gecikmesi: Bluetooth kulaklık ek bir gecikme getirir.
- Bu cihaz bastonun ya da başka bir yardımın yerini tutmaz.

## Sorun giderme

| Belirti | Olası neden |
|---|---|
| Kart sürekli yeniden başlıyor, "Brownout" yazıyor | Güç zayıf, daha iyi kablo ya da kaynak |
| "Kamera başlatılamadı" | Kamera şeridi tam oturmamış, ya da kart AI Thinker tipi değil (pinler farklı) |
| Sayfa açılıyor, "Gözlük kamerasına ulaşılamıyor" | Telefon ve kart aynı ağda değil, ya da IP değişmiş |
| Görüntü ters | `DIKEY_CEVIR` / `YATAY_AYNALA` değerlerini değiştirin |
| Sesli komut çalışmıyor | Chrome ayarı yapılmamış (yukarıda) |
