// ELDERCAT - SMART CAT FEEDER (ESP32 + HC-SR04 + SERVO + LED + SUPABASE)
// Pin Hardware: TRIG_PIN = 26, ECHO_PIN = 25, SERVO_PIN = 19, LED_PIN = 21, BAT_PIN = 34
// Library: ESP32Servo

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>

// 1. KONFIGURASI WI-FI (WAJIB 2.4 GHz)
const char* WIFI_SSID     = "YTTA";
const char* WIFI_PASSWORD = "Fahaddaffa";

// 2. KONFIGURASI SUPABASE
const char* SUPABASE_URL = "https://amroatabjplqigpmiyzu.supabase.co";
const char* SUPABASE_KEY = "sb_publishable_d-Y2aLit5ci8N7ufJZ4TxQ_WQG4ip1v";

// 3. PIN & PARAMETER SERVO (SESUAI RANGKAIAN)
#define TRIG_PIN  26
#define ECHO_PIN  25
#define SERVO_PIN 19
#define LED_PIN   21
#define BAT_PIN   34

Servo servoPakan;

const int POSISI_TUTUP = 0;
const int POSISI_BUKA  = 90;
const unsigned long DURASI_BUKA = 1000;

int ambangCm = 11;
int ayunanKincir = 1;
float jarak = 0;
bool prevMakananAda = false;

bool sedangMemberiPakan = false;
unsigned long waktuBuka = 0;
int sisaAyunan = 0;
bool menungguJedaTutup = false;
unsigned long waktuTutup = 0;

unsigned long lastSyncMs = 0;

float pingSekaliCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long durasi = pulseIn(ECHO_PIN, HIGH, 30000);
  if (durasi == 0) {
    return 99.0f; // Tidak ada pantulan = sangat jauh / mangkok kosong
  }
  return (durasi * 0.0343f) / 2.0f;
}

void bacaJarak() {
  // Ambil median dari 3 pembacaan agar tahan noise/pantulan acak
  float a = pingSekaliCm();
  delay(15);
  float b = pingSekaliCm();
  delay(15);
  float c = pingSekaliCm();

  // Cari nilai tengah (median)
  if ((a <= b && b <= c) || (c <= b && b <= a)) jarak = b;
  else if ((b <= a && a <= c) || (c <= a && a <= b)) jarak = a;
  else jarak = c;

  Serial.printf("Jarak pakan: %.1f cm (Ambang: %d cm | %s)\n",
                jarak, ambangCm, (jarak > 0 && jarak <= ambangCm) ? "ADA SISA" : "KOSONG");
}

int bacaPersenBaterai() {
  int raw = analogRead(BAT_PIN);
  if (raw < 100) return 100;
  int pct = map(raw, 2200, 3100, 0, 100);
  return constrain(pct, 0, 100);
}

void mulaiBeriPakan(int jumlahAyunan) {
  if (sedangMemberiPakan || menungguJedaTutup) return;
  sisaAyunan = max(1, jumlahAyunan);
  servoPakan.write(POSISI_BUKA);
  digitalWrite(LED_PIN, HIGH);
  sedangMemberiPakan = true;
  waktuBuka = millis();
  Serial.println("STATUS: Pemberian pakan dimulai");
  Serial.println("Servo: terbuka");
  Serial.println("LED: menyala");
}

bool extractJsonBool(const String& json, const String& key, bool fallback) {
  String pattern = "\"" + key + "\":";
  int idx = json.indexOf(pattern);
  if (idx < 0) return fallback;
  int start = idx + pattern.length();
  while (start < (int)json.length() && json[start] == ' ') start++;
  if (json.substring(start, start + 4) == "true") return true;
  if (json.substring(start, start + 5) == "false") return false;
  return fallback;
}

int extractJsonInt(const String& json, const String& key, int fallback) {
  String pattern = "\"" + key + "\":";
  int idx = json.indexOf(pattern);
  if (idx < 0) return fallback;
  int start = idx + pattern.length();
  while (start < (int)json.length() && json[start] == ' ') start++;
  int end = start;
  while (end < (int)json.length() && (isDigit(json[end]) || json[end] == '-')) end++;
  if (end == start) return fallback;
  return json.substring(start, end).toInt();
}

// Gabungkan kirim status (PATCH) + ambil perintah web dengan HTTP Keep-Alive (tanpa ulang TLS handshake)
bool syncSupabase(float jarakCm, bool makananAda, int baterai, bool resetFeedNow) {
  if (WiFi.status() != WL_CONNECTED) return false;

  static WiFiClientSecure client;
  static HTTPClient http;
  static bool initialized = false;

  String url = String(SUPABASE_URL) + "/rest/v1/eldercat_status?id=eq.1&select=feed_now,ambang_cm,ayunan_kincir";
  if (!initialized) {
    client.setInsecure();
    http.setReuse(true);
    http.setTimeout(3000);
    http.begin(client, url);
    initialized = true;
  }

  http.addHeader("apikey", SUPABASE_KEY);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Prefer", "return=representation");

  String ssid = WiFi.SSID();
  ssid.replace("\"", "");

  String payload = "{";
  payload += "\"jarak_cm\":" + String(jarakCm, 1) + ",";
  payload += "\"makanan_ada\":" + String(makananAda ? "true" : "false") + ",";
  payload += "\"baterai\":" + String(baterai) + ",";
  payload += "\"wifi_ssid\":\"" + ssid + "\",";
  payload += "\"rssi\":" + String(WiFi.RSSI()) + ",";
  payload += "\"updated_at\":\"now()\"";
  if (resetFeedNow) {
    payload += ",\"feed_now\":false";
  }
  payload += "}";

  int code = http.PATCH(payload);
  bool feedNow = false;
  if (code == 200) {
    String body = http.getString();
    feedNow = extractJsonBool(body, "feed_now", false);
    ambangCm = extractJsonInt(body, "ambang_cm", 11);
    ayunanKincir = extractJsonInt(body, "ayunan_kincir", 1);
  } else {
    Serial.printf("Supabase sync HTTP: %d (reconnecting...)\n", code);
    http.end();
    http.begin(client, url);
  }
  return feedNow;
}

void insertRiwayatPeringatan(float jarakCm) {
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;

  String url = String(SUPABASE_URL) + "/rest/v1/eldercat_riwayat";
  http.begin(client, url);
  http.addHeader("apikey", SUPABASE_KEY);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Prefer", "return=minimal");

  String payload = "{";
  payload += "\"tanggal\":\"Hari Ini\",";
  payload += "\"waktu\":\"Realtime ESP32\",";
  payload += "\"aksi\":\"PERINGATAN_SISA\",";
  payload += "\"keterangan\":\"Sensor mendeteksi sisa makanan di mangkok (Interlock Aktif)\",";
  payload += "\"jarak_cm\":\"" + String(jarakCm, 1) + " cm\",";
  payload += "\"status\":\"Terkunci\"";
  payload += "}";

  http.POST(payload);
  http.end();
}

// Riwayat tetap pakai helper POST terpisah (hanya dipanggil saat transisi ada sisa)

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  servoPakan.setPeriodHertz(50);
  servoPakan.attach(SERVO_PIN, 500, 2400);
  servoPakan.write(POSISI_TUTUP);
  digitalWrite(TRIG_PIN, LOW);

  Serial.println("==============================");
  Serial.println("   ELDERCAT / CATMOS SYSTEM   ");
  Serial.println("==============================");
  Serial.println("Sensor HC-SR04: aktif (TRIG 26, ECHO 25)");
  Serial.println("Servo (PIN 19): tertutup");
  Serial.println("LED (PIN 21): siap");
  Serial.println("Ketik P di Serial Monitor atau tekan tombol di Web");

  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);
  WiFi.disconnect();
  delay(200);

  WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {
    if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
      Serial.printf("\n[WiFi] Putus, reason code: %d\n", info.wifi_sta_disconnected.reason);
    }
  });

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Menghubungkan ke Wi-Fi");
  int retry = 0;
  while (WiFi.status() != WL_CONNECTED && retry < 30) {
    delay(500);
    Serial.print(".");
    retry++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi Terhubung! Sinkronisasi Supabase aktif.");
    Serial.print("IP ESP32: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.printf("\nWi-Fi gagal konek (status=%d). Tetap jalan mode Serial (P).\n", WiFi.status());
  }
}

void loop() {
  if (sedangMemberiPakan && millis() - waktuBuka >= DURASI_BUKA) {
    servoPakan.write(POSISI_TUTUP);
    digitalWrite(LED_PIN, LOW);
    sedangMemberiPakan = false;
    sisaAyunan--;
    Serial.println("Servo: tertutup");
    Serial.println("LED: mati");

    if (sisaAyunan > 0) {
      menungguJedaTutup = true;
      waktuTutup = millis();
    } else {
      Serial.println("STATUS: Pemberian pakan selesai");
    }
  }

  if (menungguJedaTutup && millis() - waktuTutup >= 400) {
    menungguJedaTutup = false;
    servoPakan.write(POSISI_BUKA);
    digitalWrite(LED_PIN, HIGH);
    sedangMemberiPakan = true;
    waktuBuka = millis();
    Serial.println("Servo: terbuka (ayunan berikutnya)");
    Serial.println("LED: menyala");
  }

  if (Serial.available() > 0) {
    char perintah = Serial.read();
    if ((perintah == 'P' || perintah == 'p') && !sedangMemberiPakan) {
      mulaiBeriPakan(1);
    }
  }

  // Sinkronisasi sensor & Supabase setiap 400 ms dengan HTTP Keep-Alive
  if (!sedangMemberiPakan && !menungguJedaTutup && millis() - lastSyncMs >= 400) {
    lastSyncMs = millis();
    bacaJarak();

    int baterai = bacaPersenBaterai();
    bool makananAda = (jarak > 0 && jarak <= ambangCm);

    if (makananAda && !prevMakananAda) {
      insertRiwayatPeringatan(jarak);
    }
    prevMakananAda = makananAda;

    bool feedNow = syncSupabase(jarak, makananAda, baterai, false);

    if (feedNow && !makananAda) {
      mulaiBeriPakan(ayunanKincir);
      syncSupabase(jarak, makananAda, baterai, true); // langsung reset feed_now
    } else if (feedNow && makananAda) {
      Serial.println("INTERLOCK: Sisa makanan masih ada, pemberian pakan dibatalkan!");
      syncSupabase(jarak, makananAda, baterai, true);
    }
  }
}
