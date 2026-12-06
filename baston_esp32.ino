// Sesli Göz — ESP32 baston, BLE sürümü (v0.1)
//
// Ne yapar:
//  - HC-SR04 ile ön mesafeyi ölçer, her 200 ms'de PROTOKOL.md "mesafe" mesajını
//    BLE notify ile telefona gönderir (satır sonu \n ile biten JSON).
//  - Telefondan gelen "titresim" mesajını (desen: açık/kapalı süreleri, ms)
//    alıp titreşim motorunu bloklamadan çalar.
//  - BLE bağlantısı kopunca yeniden reklam (advertising) başlatır.
//
// Bu sürüm iOS ile de uyumludur: klasik Bluetooth (SPP) değil BLE kullanır.
//
// DURUM: Derlenmedi ve kartta denenmedi. ESP32 Arduino çekirdeği 2.x ve 3.x
// için yazıldı (BLE kütüphanesi çekirdekle birlikte gelir).
//
// Bağlantı:
//   HC-SR04 TRIG -> GPIO 5, ECHO -> GPIO 18 (ECHO 5V verir: gerilim bölücü
//     kullanın, ESP32 pinleri 3.3V'tur), VCC 5V, GND GND
//   Titreşim motoru -> GPIO 19, transistör/MOSFET + diyot üzerinden,
//     doğrudan pine bağlamayın.

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#define SERVICE_UUID "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
#define TX_UUID      "6e400003-b5a3-f393-e0a9-e50e24dcca9e"  // baston -> telefon (notify)
#define RX_UUID      "6e400002-b5a3-f393-e0a9-e50e24dcca9e"  // telefon -> baston (write)

const int TRIG_PIN = 5;
const int ECHO_PIN = 18;
const int MOTOR_PIN = 19;
const unsigned long OLCUM_ARALIK_MS = 200;
const unsigned long ZAMAN_ASIMI_US = 30000UL;  // ~5 m
const int MAKS_ADIM = 12;                      // titreşim deseni en çok bu kadar adım

BLEServer* sunucu = nullptr;
BLECharacteristic* txKarakter = nullptr;
volatile bool bagli = false;
bool oncekiBagli = false;
unsigned long sonOlcum = 0;

// Titreşim durum makinesi (loop içinde, delay kullanmadan)
unsigned int desen[MAKS_ADIM];
int adimSayisi = 0;
int adim = 0;
unsigned long adimBaslangic = 0;
bool titresimAktif = false;
volatile bool yeniDesenVar = false;
unsigned int bekleyenDesen[MAKS_ADIM];
volatile int bekleyenSayisi = 0;

class SunucuCagrilari : public BLEServerCallbacks {
  void onConnect(BLEServer*) override { bagli = true; }
  void onDisconnect(BLEServer*) override { bagli = false; }
};

// "desen":[300,100,300] kısmını elle ayrıştırır (ek kütüphane gerektirmez).
int desenAyristir(const String& s, unsigned int* hedef) {
  int bas = s.indexOf("\"desen\"");
  if (bas < 0) return 0;
  int ac = s.indexOf('[', bas);
  int kapa = s.indexOf(']', ac);
  if (ac < 0 || kapa < 0) return 0;
  int n = 0;
  int i = ac + 1;
  while (i < kapa && n < MAKS_ADIM) {
    while (i < kapa && (s[i] == ' ' || s[i] == ',')) i++;
    if (i >= kapa) break;
    long deger = 0;
    bool sayiVar = false;
    while (i < kapa && s[i] >= '0' && s[i] <= '9') {
      deger = deger * 10 + (s[i] - '0');
      sayiVar = true;
      i++;
    }
    if (!sayiVar) break;
    if (deger > 2000) deger = 2000;  // tek adım en çok 2 sn
    hedef[n++] = (unsigned int)deger;
  }
  return n;
}

class RxCagrilari : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) override {
    String s = String(c->getValue().c_str());
    if (s.indexOf("\"titresim\"") < 0) return;  // bilinmeyen türler yok sayılır
    int n = desenAyristir(s, bekleyenDesen);
    if (n > 0) {
      bekleyenSayisi = n;
      yeniDesenVar = true;
    }
  }
};

float mesafeCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long sure = pulseIn(ECHO_PIN, HIGH, ZAMAN_ASIMI_US);
  if (sure == 0) return -1;
  return sure / 58.0;
}

void mesajGonder(float deger, unsigned long zaman) {
  String m = "{\"tur\":\"mesafe\",\"kaynak\":\"baston_on\",\"deger_cm\":";
  m += (deger < 0) ? String("null") : String(deger, 1);
  m += ",\"zaman\":";
  m += String(zaman);
  m += "}\n";
  if (bagli) {
    txKarakter->setValue((uint8_t*)m.c_str(), m.length());
    txKarakter->notify();
  }
  Serial.print(m);  // hata ayıklama için seri monitörde de görünür
}

void titresimiBaslat() {
  adimSayisi = bekleyenSayisi;
  for (int i = 0; i < adimSayisi; i++) desen[i] = bekleyenDesen[i];
  yeniDesenVar = false;
  adim = 0;
  adimBaslangic = millis();
  titresimAktif = adimSayisi > 0;
  // Çift adım indeksi = açık, tek = kapalı
  digitalWrite(MOTOR_PIN, titresimAktif ? HIGH : LOW);
}

void titresimiYurut() {
  if (yeniDesenVar) titresimiBaslat();
  if (!titresimAktif) return;
  if (millis() - adimBaslangic >= desen[adim]) {
    adim++;
    if (adim >= adimSayisi) {
      titresimAktif = false;
      digitalWrite(MOTOR_PIN, LOW);
      return;
    }
    adimBaslangic = millis();
    digitalWrite(MOTOR_PIN, (adim % 2 == 0) ? HIGH : LOW);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(MOTOR_PIN, OUTPUT);
  digitalWrite(MOTOR_PIN, LOW);

  BLEDevice::init("SesliGoz-Baston");
  sunucu = BLEDevice::createServer();
  sunucu->setCallbacks(new SunucuCagrilari());
  BLEService* servis = sunucu->createService(SERVICE_UUID);

  txKarakter = servis->createCharacteristic(TX_UUID, BLECharacteristic::PROPERTY_NOTIFY);
  txKarakter->addDescriptor(new BLE2902());

  BLECharacteristic* rx = servis->createCharacteristic(
      RX_UUID, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  rx->setCallbacks(new RxCagrilari());

  servis->start();
  BLEAdvertising* reklam = BLEDevice::getAdvertising();
  reklam->addServiceUUID(SERVICE_UUID);
  reklam->start();
}

void loop() {
  unsigned long simdi = millis();
  if (simdi - sonOlcum >= OLCUM_ARALIK_MS) {
    sonOlcum = simdi;
    mesajGonder(mesafeCm(), simdi);
  }
  titresimiYurut();

  // Bağlantı koptuysa yeniden reklam başlat
  if (!bagli && oncekiBagli) {
    delay(300);
    BLEDevice::startAdvertising();
  }
  oncekiBagli = bagli;
}
