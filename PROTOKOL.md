# Sesli Göz — Bileşenler Arası Mesaj Protokolü (v0.1)

Tüm bileşenler (baston, gözlük, telefon uygulaması, Python sunucu) aynı JSON
mesaj biçimini kullanır. Mesaj hangi taşıma katmanından geçerse geçsin
(USB seri, BLE, WebSocket, HTTP) içeriği bu şemaya uyar.

Her mesaj tek bir JSON nesnesidir. Seri ve BLE üzerinde satır sonu (`\n`)
ile ayrılır.

## Ortak alanlar

| Alan    | Tip    | Zorunlu | Açıklama                                  |
|---------|--------|---------|-------------------------------------------|
| `tur`   | string | evet    | Mesaj türü (aşağıdaki tablo)              |
| `kaynak`| string | evet    | Gönderen bileşen, ör. `baston_on`         |
| `zaman` | number | hayır   | Milisaniye cinsinden zaman damgası        |

## Mesaj türleri

### `mesafe` — sensörden ölçüm (baston → telefon)
```json
{"tur":"mesafe","kaynak":"baston_on","deger_cm":42,"zaman":123456}
```
- `deger_cm`: santimetre. Ölçüm geçersizse `null`.

### `titresim` — titreşim komutu (telefon → baston)
```json
{"tur":"titresim","hedef":"baston_on","desen":[300,100,300],"siddet":0.8}
```
- `desen`: açık/kapalı süreleri (ms).
- `siddet`: 0.0 ile 1.0 arası.

### `uyari` — kullanıcıya verilecek uyarı (herhangi bir bileşen → telefon)
```json
{"tur":"uyari","seviye":"acil","metin":"önünde merdiven","kaynak":"algilama"}
```
- `seviye`: `acil` | `dikkat` | `bilgi`. Acil uyarılar sürmekte olan konuşmayı keser.

### `durum` — bileşen sağlığı (her bileşen → telefon, periyodik)
```json
{"tur":"durum","kaynak":"baston_on","baglanti":"tamam","pil":82}
```

### `komut` — kullanıcı komutu (sesli ya da düğme → uygulama)
```json
{"tur":"komut","ad":"cevre","kaynak":"ses"}
```

## Sürücü kuralları

1. Bir sürücü yalnızca kendi cihazının mesajlarını üretir ve kendine gelen
   komutları işler. Diğer sürücülerin iç durumunu bilmez.
2. Bilinmeyen `tur` değerleri yok sayılır, hata üretilmez.
3. Yeni alan eklemek serbesttir; eski alanlar değiştirilmez. Yeni tür
   eklenirse bu dosya güncellenir.
4. Zaman damgası cihazın kendi saatine göre tutulur, senkronizasyon telefon
   tarafında yapılır.
