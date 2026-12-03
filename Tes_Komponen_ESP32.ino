// TES KOMPONEN SATU PER SATU - ELDERCAT ESP32
// Tanpa Wi-Fi & Supabase, khusus cek hardware lewat Serial Monitor (115200 baud)
// Pin: TRIG=26, ECHO=25, SERVO=19, LED=21, BAT=34

#include <ESP32Servo.h>

#define TRIG_PIN  26
#define ECHO_PIN  25
#define SERVO_PIN 19
#define LED_PIN   21
#define BAT_PIN   34

Servo servoTes;

void tampilkanMenu() {
  Serial.println("\n==============================");
  Serial.println("   MENU TES KOMPONEN HARDWARE ");
  Serial.println("==============================");
  Serial.println("Ketik angka lalu Enter:");
  Serial.println("  1 = Tes LED (GPIO 21)");
  Serial.println("  2 = Tes SERVO (GPIO 19: 0 -> 90 -> 0)");
  Serial.println("  3 = Tes HC-SR04 (TRIG 26, ECHO 25)");
  Serial.println("  4 = Tes BATERAI ADC (GPIO 34)");
  Serial.println("==============================");
}

void tesLED() {
  Serial.println("[TES 1] Menyalakan LED (GPIO 21) selama 2 detik...");
  digitalWrite(LED_PIN, HIGH);
  delay(2000);
  digitalWrite(LED_PIN, LOW);
  Serial.println("[TES 1] LED dimatikan.");
}

void tesServo() {
  Serial.println("[TES 2] Menggerakkan Servo (GPIO 19) ke 90 derajat...");
  servoTes.write(90);
  delay(1200);
  Serial.println("[TES 2] Mengembalikan Servo ke 0 derajat...");
  servoTes.write(0);
  delay(800);
  Serial.println("[TES 2] Selesai. Jika tidak gerak, cek tegangan 5V & kabel SIN.");
}

void tesUltrasonik() {
  Serial.println("[TES 3] Membaca HC-SR04 sebanyak 5 kali...");
  for (int i = 1; i <= 5; i++) {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    long durasi = pulseIn(ECHO_PIN, HIGH, 30000);
    if (durasi == 0) {
      Serial.printf("  #%d -> Timeout (tidak ada pantulan / kabel ECHO lepas)\n", i);
    } else {
      float cm = (durasi * 0.0343f) / 2.0f;
      Serial.printf("  #%d -> Durasi: %ld us | Jarak: %.1f cm\n", i, durasi, cm);
    }
    delay(400);
  }
}

void tesBaterai() {
  int raw = analogRead(BAT_PIN);
  float voltPin = (raw / 4095.0f) * 3.3f;
  Serial.printf("[TES 4] ADC GPIO 34 -> Raw: %d | Tegangan pin: %.2f V\n", raw, voltPin);
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(TRIG_PIN, LOW);

  ESP32PWM::allocateTimer(0);
  servoTes.setPeriodHertz(50);
  servoTes.attach(SERVO_PIN, 500, 2400);
  servoTes.write(0);

  delay(500);
  tampilkanMenu();
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == '1') {
      tesLED();
      tampilkanMenu();
    } else if (cmd == '2') {
      tesServo();
      tampilkanMenu();
    } else if (cmd == '3') {
      tesUltrasonik();
      tampilkanMenu();
    } else if (cmd == '4') {
      tesBaterai();
      tampilkanMenu();
    }
  }
}
