/*
#define BLYNK_TEMPLATE_ID "TMPL6Vtjd3pX_"
#define BLYNK_TEMPLATE_NAME "Smart Bin"
#define BLYNK_AUTH_TOKEN "ogLbyR1j2KyXUvoZO6XiQGATE2K_nbtt"
*/
#define BLYNK_TEMPLATE_ID "TMPL6A-4oU_e9"
#define BLYNK_TEMPLATE_NAME "Smart Bin"
#define BLYNK_AUTH_TOKEN "rO3hk95XHPd4pD-DQJwtITrxjsc0_Ac0"
#define VPIN_STATUS V0
#define VPIN_BIN    V1
#define VPIN_METAL V2
#define VPIN_MODE  V3

#define BLYNK_PRINT Serial

#include <ESP32Servo.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>


char ssid[] = "JANE";
char pass[] = "Jane1234";

Servo myServo;

// PIN
#define TRIG_PIN 5
#define ECHO_PIN 18
#define METAL_PIN 19
#define SERVO_PIN 23
#define IR_PIN 15  
#define BIN_SWITCH_PIN 4

// SETTING
int servoTengah = 90;
int servoKiri   = 0;
int servoKanan  = 180;

long duration;
float distance;

// STATE
bool sedangDeteksi = false;
unsigned long startDeteksi = 0;
unsigned long lastDetectTime = 0;
bool notifFullSent = false;

//bool TEST_MODE = true;

int delayDetect = 2000; // cooldown antar siklus

// ================= FUNCTION =================

bool isBinAvailable() {
  return digitalRead(BIN_SWITCH_PIN) == LOW; // LOW = tong ada
}

bool isBinFull() {
  return digitalRead(IR_PIN) == LOW; // sesuaikan jika kebalik
}

bool isSystemReady() {

  if (!isBinAvailable()) {
    Serial.println("WARNING: Tong tidak terpasang!");
    myServo.write(servoTengah);
    return false;
  }

  if (isBinFull()) {
    Serial.println("STATUS: Sampah penuh!");
    myServo.write(servoTengah);

    // ===== KIRIM NOTIF SEKALI =====
    if (!notifFullSent) {
      Blynk.logEvent("tong_penuh", "⚠️ Tong sampah penuh!");
      notifFullSent = true;
    }

    return false;
  }

  // ===== RESET NOTIF SAAT SUDAH NORMAL =====
  if (!isBinFull()) {
  notifFullSent = false;
}

  return true;
}

void updateBlynkStatus() {
  
  int binStatus = digitalRead(BIN_SWITCH_PIN);
  int irStatus  = digitalRead(IR_PIN);
  int metal     = digitalRead(METAL_PIN);

  // ===== LED STATUS =====
  // 1 = FULL (merah), 0 = NORMAL (hijau)
  String fullValue = (irStatus == HIGH) ? "KOSONG" : "PENUH";
  Blynk.virtualWrite(VPIN_STATUS, fullValue);

  // ===== LABEL BIN =====
  if (binStatus == LOW) {
    Blynk.virtualWrite(VPIN_BIN, "TERPASANG");
  } else {
    Blynk.virtualWrite(VPIN_BIN, "TIDAK TERPASANG");
  }

    // ===== METAL =====
  if (metal == HIGH) {
    Blynk.virtualWrite(VPIN_METAL, "DETECTED");
  } else {
    Blynk.virtualWrite(VPIN_METAL, "TIDAK");
  }

  // ===== MODE =====
  if (sedangDeteksi) {
    Blynk.virtualWrite(VPIN_MODE, "MENUNGGU METAL");
  } else {
    Blynk.virtualWrite(VPIN_MODE, "IDLE");
  }
}

// ================= SETUP =================

void setup() {
  Serial.begin(115200);
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(METAL_PIN, INPUT);
  pinMode(IR_PIN, INPUT);
  pinMode(BIN_SWITCH_PIN, INPUT_PULLUP);

  myServo.setPeriodHertz(50);
  myServo.attach(SERVO_PIN, 500, 2400);

  myServo.write(servoTengah);

  Serial.println("System Ready...");
}

// ================= ULTRASONIC =================

float readUltrasonic() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return 999;

  return duration * 0.034 / 2;
}

// ================= LOOP =================

void loop() {

  Blynk.run();
  updateBlynkStatus();

  float jarak = readUltrasonic();
  int metal = digitalRead(METAL_PIN);
  
  int irStatus = digitalRead(IR_PIN);
  int binStatus = digitalRead(BIN_SWITCH_PIN);


//int irStatus  = TEST_MODE ? LOW : digitalRead(IR_PIN);
//int binStatus = TEST_MODE ? LOW  : digitalRead(BIN_SWITCH_PIN);

  Serial.print("BIN: ");
  Serial.print(binStatus);
  Serial.print(" | IR: ");
  Serial.print(irStatus);
  Serial.print(" | Jarak: ");
  Serial.print(jarak);
  Serial.print(" cm | Metal: ");
  Serial.print(metal);
  Serial.print(" | Mode: ");
  Serial.println(sedangDeteksi ? "MENUNGGU METAL" : "IDLE");


  // ===== CEK SISTEM =====
  if (!isSystemReady()) {
    delay(200);
    return;
  }

  // ===== MULAI DETEKSI =====
  if (jarak > 0 && jarak < 10 && !sedangDeteksi && millis() - lastDetectTime > delayDetect) {
    Serial.println("Objek terdeteksi, tunggu 3 detik...");

    sedangDeteksi = true;
    startDeteksi = millis();
  }

  // ===== TUNGGU 3 DETIK =====
  if (sedangDeteksi && millis() - startDeteksi >= 3000) {

    metal = digitalRead(METAL_PIN); // FIX: tidak redeclare

    Serial.print("Hasil Metal: ");
    Serial.println(metal);

    if (metal == HIGH) {
      Serial.println("LOGAM -> KIRI");
      myServo.write(servoKiri);
    } else {
      Serial.println("NON LOGAM -> KANAN");
      myServo.write(servoKanan);
    }

    delay(1500); // tunggu jatuh
    myServo.write(servoTengah);

    sedangDeteksi = false;
    lastDetectTime = millis();
  }

  delay(50);
}