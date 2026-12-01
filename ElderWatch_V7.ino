/*
 * ======================================================================================
 * ELDERWATCH V7 - SISTEM DETEKSI JATUH LANSIA BERBASIS ESP32-C3 & FIREBASE REALTIME DB
 * ======================================================================================
 * Target Board : ESP32-C3 SuperMini / ESP32-C3 Dev Module
 * Konfigurasi Pin Hardware:
 *   - I2C SDA (MPU6050 & OLED 0.96" 128x64) : GPIO 6
 *   - I2C SCL (MPU6050 & OLED 0.96" 128x64) : GPIO 4
 *   - Buzzer Aktif (via Transistor BC547)   : GPIO 3 (HIGH = ON, LOW = OFF)
 *   - Tombol Batal Darurat (Push Button)    : GPIO 2 (INPUT_PULLUP, Ditekan = LOW)
 *
 * Algoritma Deteksi Jatuh 4-Tahap Anti-Kesenggol:
 *   1. Tahap 1 (Free-Fall)        : Total akselerasi (SVM) < 0.45 g
 *   2. Tahap 2 (Impact/Benturan)  : Total akselerasi (SVM) > 2.80 g (dalam <= 600 ms)
 *   3. Tahap 3 (Fase Diam)        : Stabil & diam selama 2.5 detik (2500 ms) pasca benturan
 *   4. Tahap 4 (Perubahan Sudut)  : Perubahan orientasi/sudut kemiringan > 55.0 derajat
 *
 * Respon Pasca Deteksi:
 *   - Hitung mundur 15 detik pada layar OLED 0.96 inci 128x64 + bunyi beep peringatan.
 *   - Jika tombol Batal (GPIO 2) ditekan selama hitung mundur -> Alarm dibatalkan & kembali NORMAL.
 *   - Jika 15 detik habis tanpa dibatalkan:
 *       1. Kirim HTTP PATCH ke:
 *          https://elderwatch-12967-default-rtdb.asia-southeast1.firebasedatabase.app/elderwatch/status.json
 *       2. Kirim HTTP POST log kejadian ke:
 *          https://elderwatch-12967-default-rtdb.asia-southeast1.firebasedatabase.app/elderwatch/history.json
 * ======================================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

// ==========================================
// 1. KONFIGURASI WI-FI & FIREBASE RTDB
// ==========================================
const char* WIFI_SSID     = "[NAMA_WIFI_KAMU]";
const char* WIFI_PASSWORD = "[PASSWORD_WIFI_KAMU]";

const char* FIREBASE_STATUS_URL  = "https://elderwatch-12967-default-rtdb.asia-southeast1.firebasedatabase.app/elderwatch/status.json";
const char* FIREBASE_HISTORY_URL = "https://elderwatch-12967-default-rtdb.asia-southeast1.firebasedatabase.app/elderwatch/history.json";

// ==========================================
// 2. DEFINISI PIN ESP32-C3
// ==========================================
#define PIN_I2C_SDA     6
#define PIN_I2C_SCL     4
#define PIN_BUZZER      3   // Driver transistor NPN BC547 (HIGH = Buzzer Menyala)
#define PIN_BTN_CANCEL  2   // Tombol Batal (INPUT_PULLUP, LOW = Ditekan)

// ==========================================
// 3. KONFIGURASI LAYAR OLED 0.96" (128x64)
// ==========================================
#define SCREEN_WIDTH    128
#define SCREEN_HEIGHT   64
#define OLED_RESET      -1
#define OLED_ADDR       0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
bool oledReady = false;

// ==========================================
// 4. KONFIGURASI SENSOR MPU6050
// ==========================================
#define MPU6050_ADDR         0x68
#define MPU6050_REG_PWR_MGMT 0x6B
#define MPU6050_REG_ACCEL_CONFIG 0x1C
#define MPU6050_REG_ACCEL_XOUT_H 0x3B

// Skala +/- 8g (4096 LSB/g) agar mampu membaca benturan > 2.80g dengan akurat
#define ACCEL_SCALE_FACTOR   4096.0f

// ==========================================
// 5. PARAMETER ALGORITMA 4-TAHAP ANTI-KESENGGOL
// ==========================================
#define THRESHOLD_FREEFALL_G      0.45f   // Tahap 1: Free-fall < 0.45g
#define THRESHOLD_IMPACT_G        2.80f   // Tahap 2: Impact > 2.80g
#define STILLNESS_DURATION_MS     2500UL  // Tahap 3: Diam selama 2.5 detik (2500 ms)
#define THRESHOLD_ANGLE_DEG       55.0f   // Tahap 4: Perubahan sudut > 55 derajat
#define COUNTDOWN_SECONDS         15      // Hitung mundur 15 detik di OLED

#define FREEFALL_WINDOW_MS        600UL   // Maksimal jeda antara free-fall dan impact
#define STILLNESS_SETTLE_MS       400UL   // Waktu reda getaran awal pasca benturan
#define STILLNESS_MIN_G           0.70f   // Batas bawah akselerasi saat diam (~1g)
#define STILLNESS_MAX_G           1.35f   // Batas atas akselerasi saat diam (~1g)

// ==========================================
// 6. STATE MACHINE DETEKSI JATUH
// ==========================================
enum FallStage {
    STAGE_MONITORING = 0,     // Memantau gerakan normal (menunggu Tahap 1: Free-fall <0.45g)
    STAGE_FREEFALL_DETECTED,  // Tahap 1 terpenuhi, menunggu Tahap 2: Impact >2.80g
    STAGE_IMPACT_STILLNESS,   // Tahap 2 terpenuhi, memverifikasi Tahap 3 (Diam 2.5s) & Tahap 4 (Sudut >55 derajat)
    STAGE_COUNTDOWN_15S,      // Keempat tahap terpenuhi! Hitung mundur 15 detik di layar OLED
    STAGE_EMERGENCY_ACTIVE    // Darurat jatuh terkirim ke Firebase, alarm aktif hingga di-reset
};

FallStage currentStage = STAGE_MONITORING;

// Variabel pembacaan sensor & referensi orientasi sebelum jatuh
float ax_g = 0.0f, ay_g = 0.0f, az_g = 1.0f;
float current_svm_g = 1.0f;
float ref_ax = 0.0f, ref_ay = 0.0f, ref_az = 1.0f; // Vektor gravitasi referensi sebelum jatuh
float peak_impact_g = 0.0f;
float detected_angle_deg = 0.0f;

unsigned long stageTimestampMs = 0;
unsigned long lastRefUpdateMs  = 0;
unsigned long lastHeartbeatMs  = 0;
unsigned long lastOledUpdateMs = 0;
int countdownRemaining = COUNTDOWN_SECONDS;

// ==========================================
// FUNGSI HELPER BUZZER (BC547 GPIO 3)
// ==========================================
void setBuzzer(bool on) {
    digitalWrite(PIN_BUZZER, on ? HIGH : LOW);
}

void beepBuzzer(int durationMs, int count = 1, int pauseMs = 80) {
    for (int i = 0; i < count; i++) {
        setBuzzer(true);
        delay(durationMs);
        setBuzzer(false);
        if (i + 1 < count) delay(pauseMs);
    }
}

// ==========================================
// INISIALISASI & BACA SENSOR MPU6050
// ==========================================
bool initMPU6050() {
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(MPU6050_REG_PWR_MGMT);
    Wire.write(0x00); // Bangunkan MPU6050 dari mode sleep
    if (Wire.endTransmission(true) != 0) {
        return false;
    }

    // Set rentang akselerometer ke +/- 8g (0x10)
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(MPU6050_REG_ACCEL_CONFIG);
    Wire.write(0x10);
    Wire.endTransmission(true);
    return true;
}

bool readMPU6050Accel(float &outAx, float &outAy, float &outAz, float &outSvm) {
    Wire.beginTransmission(MPU6050_ADDR);
    Wire.write(MPU6050_REG_ACCEL_XOUT_H);
    if (Wire.endTransmission(false) != 0) {
        return false;
    }

    uint8_t bytesRead = Wire.requestFrom((uint16_t)MPU6050_ADDR, (uint8_t)6, true);
    if (bytesRead < 6) {
        return false;
    }

    int16_t rawX = (Wire.read() << 8) | Wire.read();
    int16_t rawY = (Wire.read() << 8) | Wire.read();
    int16_t rawZ = (Wire.read() << 8) | Wire.read();

    outAx = (float)rawX / ACCEL_SCALE_FACTOR;
    outAy = (float)rawY / ACCEL_SCALE_FACTOR;
    outAz = (float)rawZ / ACCEL_SCALE_FACTOR;
    outSvm = sqrtf(outAx * outAx + outAy * outAy + outAz * outAz);
    return true;
}

// Menghitung perubahan sudut orientasi (derajat) terhadap vektor referensi sebelum jatuh
float calculateAngleChangeDeg(float curX, float curY, float curZ, float refX, float refY, float refZ) {
    float normCur = sqrtf(curX * curX + curY * curY + curZ * curZ);
    float normRef = sqrtf(refX * refX + refY * refY + refZ * refZ);
    if (normCur < 0.05f || normRef < 0.05f) return 0.0f;

    float dot = (curX * refX + curY * refY + curZ * refZ) / (normCur * normRef);
    if (dot > 1.0f) dot = 1.0f;
    if (dot < -1.0f) dot = -1.0f;

    return acosf(dot) * (180.0f / M_PI);
}

// ==========================================
// TAMPILAN LAYAR OLED 0.96 INCI 128x64
// ==========================================
void renderOledNormal() {
    if (!oledReady) return;
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    // Header
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print("ELDERWATCH V7");
    display.setCursor(92, 0);
    display.print(WiFi.status() == WL_CONNECTED ? "WIFI" : "OFFL");
    display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

    // Status Utama
    display.setTextSize(2);
    display.setCursor(18, 18);
    display.print("STATUS:");
    display.setCursor(32, 36);
    display.print("AMAN");

    // Baris Bawah: G-Force & Uptime
    display.setTextSize(1);
    display.setCursor(0, 55);
    display.printf("G:%.2fg  Up:%lus", current_svm_g, millis() / 1000UL);
    display.display();
}

void renderOledCountdown(int secondsLeft) {
    if (!oledReady) return;
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    display.setTextSize(1);
    display.setCursor(6, 0);
    display.print("! JATUH TERDETEKSI !");
    display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

    // Angka Hitung Mundur Besar di Tengah
    display.setTextSize(3);
    if (secondsLeft >= 10) {
        display.setCursor(46, 17);
    } else {
        display.setCursor(55, 17);
    }
    display.print(secondsLeft);

    display.setTextSize(1);
    display.setCursor(4, 44);
    display.printf("Benturan: %.2f g", peak_impact_g);
    display.setCursor(4, 54);
    display.print("Tekan TOMBOL = BATAL");
    display.display();
}

void renderOledEmergency() {
    if (!oledReady) return;
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    display.setTextSize(1);
    display.setCursor(10, 0);
    display.print("ALARM DARURAT AKTIF");
    display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

    display.setTextSize(2);
    display.setCursor(10, 16);
    display.print("DARURAT!");

    display.setTextSize(1);
    display.setCursor(4, 36);
    display.printf("Impact: %.2fg (%.0f deg)", peak_impact_g, detected_angle_deg);
    display.setCursor(4, 46);
    display.print("Terkirim ke Firebase");
    display.setCursor(4, 56);
    display.print("Tombol GPIO2 = Reset");
    display.display();
}

// ==========================================
// KOMUNIKASI FIREBASE REALTIME DATABASE
// ==========================================
bool sendFirebaseStatusPatch(const char* stateStr, float impactVal, bool isFall) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[FIREBASE] Wi-Fi belum terhubung, lewati PATCH status.");
        return false;
    }

    WiFiClientSecure client;
    client.setInsecure(); // Mengizinkan koneksi HTTPS ke Firebase RTDB tanpa sertifikat root manual

    HTTPClient http;
    if (!http.begin(client, FIREBASE_STATUS_URL)) {
        Serial.println("[FIREBASE] Gagal inisialisasi HTTP PATCH ke status.json");
        return false;
    }

    http.addHeader("Content-Type", "application/json");
    unsigned long uptimeSec = millis() / 1000UL;

    String payload = "{";
    payload += "\"state\":\"" + String(stateStr) + "\",";
    payload += "\"fall_detected\":" + String(isFall ? "true" : "false") + ",";
    payload += "\"impact_g\":" + String(impactVal, 2) + ",";
    payload += "\"uptime_sec\":" + String(uptimeSec) + ",";
    payload += "\"device\":\"ElderWatch_V7\"";
    payload += "}";

    int httpCode = http.sendRequest("PATCH", payload);
    Serial.printf("[FIREBASE PATCH] /elderwatch/status.json -> HTTP %d | %s\n", httpCode, payload.c_str());
    http.end();
    return (httpCode >= 200 && httpCode < 300);
}

bool sendFirebaseHistoryPost(float impactVal, float angleVal) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[FIREBASE] Wi-Fi belum terhubung, lewati POST history.");
        return false;
    }

    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;
    if (!http.begin(client, FIREBASE_HISTORY_URL)) {
        Serial.println("[FIREBASE] Gagal inisialisasi HTTP POST ke history.json");
        return false;
    }

    http.addHeader("Content-Type", "application/json");
    unsigned long uptimeSec = millis() / 1000UL;

    String payload = "{";
    payload += "\"event\":\"FALL_DETECTED\",";
    payload += "\"state\":\"FALL_DETECTED\",";
    payload += "\"impact_g\":" + String(impactVal, 2) + ",";
    payload += "\"angle_deg\":" + String(angleVal, 1) + ",";
    payload += "\"uptime_sec\":" + String(uptimeSec) + ",";
    payload += "\"device\":\"ElderWatch_V7\"";
    payload += "}";

    int httpCode = http.POST(payload);
    Serial.printf("[FIREBASE POST] /elderwatch/history.json -> HTTP %d | %s\n", httpCode, payload.c_str());
    http.end();
    return (httpCode >= 200 && httpCode < 300);
}

// ==========================================
// CEK TOMBOL BATAL (GPIO 2) DENGAN DEBOUNCE
// ==========================================
bool isCancelButtonPressed() {
    if (digitalRead(PIN_BTN_CANCEL) == LOW) {
        delay(35); // Debounce singkat
        if (digitalRead(PIN_BTN_CANCEL) == LOW) {
            return true;
        }
    }
    return false;
}

// ==========================================
// SETUP UTAMA
// ==========================================
void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println("\n==========================================");
    Serial.println("   ELDERWATCH V7 - ESP32-C3 FIRMWARE");
    Serial.println("==========================================");

    // 1. Konfigurasi Pin I/O
    pinMode(PIN_BUZZER, OUTPUT);
    setBuzzer(false);
    pinMode(PIN_BTN_CANCEL, INPUT_PULLUP);

    // 2. Inisialisasi Bus I2C pada GPIO 6 (SDA) dan GPIO 4 (SCL)
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

    // 3. Inisialisasi Layar OLED 0.96" 128x64
    if (display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
        oledReady = true;
        display.clearDisplay();
        display.setTextColor(SSD1306_WHITE);
        display.setTextSize(1);
        display.setCursor(16, 12);
        display.println("ELDERWATCH V7");
        display.setCursor(10, 28);
        display.println("Inisialisasi Sensor");
        display.setCursor(10, 42);
        display.println("& Koneksi Wi-Fi...");
        display.display();
    } else {
        Serial.println("[PERINGATAN] Layar OLED 0.96\" tidak ditemukan pada alamat 0x3C!");
    }

    // 4. Inisialisasi Sensor MPU6050
    if (initMPU6050()) {
        Serial.println("[OK] Sensor MPU6050 berhasil diinisialisasi (SDA=GPIO6, SCL=GPIO4).");
        readMPU6050Accel(ref_ax, ref_ay, ref_az, current_svm_g);
    } else {
        Serial.println("[ERROR] Sensor MPU6050 gagal merespon pada alamat 0x68!");
    }

    // 5. Koneksi ke Jaringan Wi-Fi
    Serial.printf("[WIFI] Menghubungkan ke SSID: %s\n", WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    unsigned long wifiStart = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - wifiStart) < 12000UL) {
        delay(300);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("[WIFI] Terhubung! IP Address: ");
        Serial.println(WiFi.localIP());
        beepBuzzer(80, 2, 70);
        // Sinkronisasi awal status NORMAL ke Firebase
        sendFirebaseStatusPatch("NORMAL", 0.0f, false);
    } else {
        Serial.println("[WIFI] Belum terhubung ke Wi-Fi (Periksa WIFI_SSID & WIFI_PASSWORD).");
    }

    renderOledNormal();
}

// ==========================================
// LOOP UTAMA
// ==========================================
void loop() {
    unsigned long now = millis();

    // Baca akselerometer MPU6050
    readMPU6050Accel(ax_g, ay_g, az_g, current_svm_g);

    // =========================================================================
    // STATE MACHINE ALGORITMA DETEKSI JATUH 4-TAHAP ANTI-KESENGGOL
    // =========================================================================
    switch (currentStage) {

        // ---------------------------------------------------------------------
        // TAHAP 1: MONITORING & DETEKSI FREE-FALL (< 0.45g)
        // ---------------------------------------------------------------------
        case STAGE_MONITORING: {
            // Simpan referensi vektor gravitasi saat pengguna bergerak normal (~1.0g)
            if (current_svm_g > 0.85f && current_svm_g < 1.15f && (now - lastRefUpdateMs > 300UL)) {
                ref_ax = ax_g;
                ref_ay = ay_g;
                ref_az = az_g;
                lastRefUpdateMs = now;
            }

            // Cek Tahap 1: Free-fall (< 0.45g)
            if (current_svm_g < THRESHOLD_FREEFALL_G) {
                currentStage = STAGE_FREEFALL_DETECTED;
                stageTimestampMs = now;
                peak_impact_g = 0.0f;
                Serial.printf("[TAHAP 1] Free-Fall terdeteksi! SVM = %.2f g (< %.2f g)\n",
                              current_svm_g, THRESHOLD_FREEFALL_G);
            }

            // Perbarui OLED berkala setiap 500 ms
            if (now - lastOledUpdateMs >= 500UL) {
                lastOledUpdateMs = now;
                renderOledNormal();
            }

            // Kirim heartbeat status NORMAL ke Firebase setiap 10 detik
            if (now - lastHeartbeatMs >= 10000UL) {
                lastHeartbeatMs = now;
                sendFirebaseStatusPatch("NORMAL", 0.0f, false);
            }
            break;
        }

        // ---------------------------------------------------------------------
        // TAHAP 2: DETEKSI BENTURAN / IMPACT (> 2.80g) PASCA FREE-FALL
        // ---------------------------------------------------------------------
        case STAGE_FREEFALL_DETECTED: {
            if (current_svm_g > peak_impact_g) {
                peak_impact_g = current_svm_g;
            }

            // Cek Tahap 2: Impact > 2.80g dalam jendela waktu FREEFALL_WINDOW_MS
            if (current_svm_g > THRESHOLD_IMPACT_G) {
                currentStage = STAGE_IMPACT_STILLNESS;
                stageTimestampMs = now;
                Serial.printf("[TAHAP 2] Benturan (Impact) terdeteksi! Peak = %.2f g (> %.2f g)\n",
                              peak_impact_g, THRESHOLD_IMPACT_G);
            } else if (now - stageTimestampMs > FREEFALL_WINDOW_MS) {
                // Waktu habis tanpa benturan > 2.80g -> Bukan jatuh (hanya ayunan tangan / kesenggol)
                Serial.println("[ANTI-KESENGGOL] Free-fall tanpa benturan > 2.80g. Kembali ke monitoring.");
                currentStage = STAGE_MONITORING;
            }
            break;
        }

        // ---------------------------------------------------------------------
        // TAHAP 3 & 4: FASE DIAM 2.5 DETIK & PERUBAHAN SUDUT > 55 DERAJAT
        // ---------------------------------------------------------------------
        case STAGE_IMPACT_STILLNESS: {
            unsigned long elapsedSinceImpact = now - stageTimestampMs;

            // Catat puncak impact jika masih dalam 150ms pertama benturan
            if (elapsedSinceImpact < 150UL && current_svm_g > peak_impact_g) {
                peak_impact_g = current_svm_g;
            }

            // Setelah getaran awal reda (400 ms), pastikan pengguna diam (tidak sedang berjalan/aktivitas)
            if (elapsedSinceImpact >= STILLNESS_SETTLE_MS) {
                if (current_svm_g < STILLNESS_MIN_G || current_svm_g > STILLNESS_MAX_G) {
                    Serial.printf("[ANTI-KESENGGOL] Gerakan aktif terdeteksi saat fase diam (%.2f g). Dibatalkan.\n",
                                  current_svm_g);
                    currentStage = STAGE_MONITORING;
                    break;
                }
            }

            // Cek apakah sudah diam selama 2.5 detik (2500 ms)
            if (elapsedSinceImpact >= STILLNESS_DURATION_MS) {
                // Tahap 3 Terpenuhi -> Verifikasi Tahap 4: Perubahan Sudut > 55 derajat
                detected_angle_deg = calculateAngleChangeDeg(ax_g, ay_g, az_g, ref_ax, ref_ay, ref_az);
                Serial.printf("[TAHAP 3 & 4] Diam 2.5 detik selesai. Perubahan sudut = %.1f deg (Ambang > %.1f deg)\n",
                              detected_angle_deg, THRESHOLD_ANGLE_DEG);

                if (detected_angle_deg > THRESHOLD_ANGLE_DEG) {
                    // KEEMPAT TAHAP TERPENUHI -> Masuk ke Hitung Mundur 15 Detik di Layar OLED
                    Serial.println("[VALIDASI JATUH] 4-Tahap Terpenuhi! Memulai hitung mundur 15 detik...");
                    currentStage = STAGE_COUNTDOWN_15S;
                    stageTimestampMs = now;
                    countdownRemaining = COUNTDOWN_SECONDS;
                    renderOledCountdown(countdownRemaining);
                } else {
                    Serial.println("[ANTI-KESENGGOL] Perubahan sudut <= 55 derajat (hanya tersenggol/duduk). Dibatalkan.");
                    currentStage = STAGE_MONITORING;
                }
            }
            break;
        }

        // ---------------------------------------------------------------------
        // HITUNG MUNDUR 15 DETIK DI LAYAR OLED (BISA DIBATALKAN DENGAN TOMBOL GPIO 2)
        // ---------------------------------------------------------------------
        case STAGE_COUNTDOWN_15S: {
            // Cek Tombol Batal (GPIO 2)
            if (isCancelButtonPressed()) {
                setBuzzer(false);
                Serial.println("[BATAL] Tombol Batal (GPIO 2) ditekan oleh pengguna! Alarm jatuh dibatalkan.");
                beepBuzzer(60, 2, 60);
                currentStage = STAGE_MONITORING;
                renderOledNormal();
                break;
            }

            unsigned long elapsedCountdownMs = now - stageTimestampMs;
            int secondsElapsed = (int)(elapsedCountdownMs / 1000UL);
            int newRemaining = COUNTDOWN_SECONDS - secondsElapsed;

            // Bunyikan buzzer putus-putus selama hitung mundur (nyala 200ms setiap detik)
            unsigned long phaseInSec = elapsedCountdownMs % 1000UL;
            setBuzzer(phaseInSec < 250UL);

            if (newRemaining != countdownRemaining && newRemaining >= 0) {
                countdownRemaining = newRemaining;
                Serial.printf("[COUNTDOWN] Mengirim darurat dalam %d detik... (Tekan GPIO2 untuk batal)\n",
                              countdownRemaining);
                renderOledCountdown(countdownRemaining);
            }

            // Jika hitung mundur 15 detik selesai tanpa dibatalkan:
            if (elapsedCountdownMs >= (unsigned long)(COUNTDOWN_SECONDS * 1000UL)) {
                setBuzzer(true); // Nyalakan alarm darurat penuh
                currentStage = STAGE_EMERGENCY_ACTIVE;
                stageTimestampMs = now;
                renderOledEmergency();

                Serial.println("[DARURAT] Hitung mundur 15 detik habis! Mengirim PATCH & POST ke Firebase...");
                sendFirebaseStatusPatch("FALL_DETECTED", peak_impact_g, true);
                sendFirebaseHistoryPost(peak_impact_g, detected_angle_deg);
            }
            break;
        }

        // ---------------------------------------------------------------------
        // STATUS DARURAT AKTIF (ALARM MENYALA HINGGA TOMBOL BATAL DITEKAN)
        // ---------------------------------------------------------------------
        case STAGE_EMERGENCY_ACTIVE: {
            // Pola sirine buzzer darurat (toggle setiap 300 ms)
            bool buzzerBeat = ((now / 300UL) % 2UL) == 0;
            setBuzzer(buzzerBeat);

            // Jika tombol GPIO 2 ditekan saat darurat, reset kembali ke NORMAL
            if (isCancelButtonPressed()) {
                setBuzzer(false);
                Serial.println("[RESET] Tombol GPIO 2 ditekan. Mereset status ke NORMAL...");
                sendFirebaseStatusPatch("NORMAL", 0.0f, false);
                beepBuzzer(100, 1, 0);
                currentStage = STAGE_MONITORING;
                renderOledNormal();
                break;
            }

            // Perbarui uptime_sec pada status FALL_DETECTED setiap 10 detik
            if (now - lastHeartbeatMs >= 10000UL) {
                lastHeartbeatMs = now;
                sendFirebaseStatusPatch("FALL_DETECTED", peak_impact_g, true);
            }
            break;
        }
    }

    delay(15); // Sampling loop ~66 Hz
}
