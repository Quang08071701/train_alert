#include <WiFi.h>
#include <FirebaseESP32.h>
#include <ESP32Servo.h>
#include "time.h"

//cấu hình WiFi và Firebase
#define WIFI_SSID "Quang bang"
#define WIFI_PASSWORD "17012206"
#define API_KEY "AIzaSyAlzC7USzQ3eMw9IiPg3u3mYwkPuEyTpMw"
#define DATABASE_URL "https://esp32-e1ba6-default-rtdb.firebaseio.com/"
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

#define TRIG_PIN1 14
#define ECHO_PIN1 27
#define TRIG_PIN2 25
#define ECHO_PIN2 13
#define BUZZER_PIN 18
#define LED_R 4
#define LED_G 26
#define LED_B 33
#define SERVO_PIN 19

Servo myServo;
#define DIST_THRESHOLD 20           // khoảng cách(cm) phát hiện tàu

// lấy thời gian thực
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 7 * 3600;
const int   daylightOffset_sec = 0;

void setup() {
    Serial.begin(115200);

    // kết nối WiFi
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    while (WiFi.status() != WL_CONNECTED) {
        delay(300);
        Serial.print(".");
    }
    Serial.println("\nWiFi Connected");

    //cấu hình, khởi động Firebase
    config.api_key = API_KEY;
    config.database_url = DATABASE_URL;
    Firebase.begin(&config, &auth);
    Firebase.reconnectWiFi(true);

    
    //tài khoản ẩn danh Firebase
    if (Firebase.signUp(&config, &auth, "", "")) {
        Serial.println("Firebase SignUp OK");
    } else {
        Serial.printf("Firebase SignUp Failed: %s\n", config.signer.signupError.message.c_str());
    }

    //cấu hình thời gian
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

    pinMode(TRIG_PIN1, OUTPUT);
    pinMode(ECHO_PIN1, INPUT);
    pinMode(TRIG_PIN2, OUTPUT);
    pinMode(ECHO_PIN2, INPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    pinMode(LED_R, OUTPUT);
    pinMode(LED_G, OUTPUT);
    pinMode(LED_B, OUTPUT);

    myServo.attach(SERVO_PIN);
    myServo.write(0);       //servo về 0 độ
}

// đo khoảng cách
float getDistance(int trigPin, int echoPin) {
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);
    float duration = pulseIn(echoPin, HIGH);
    return duration * 0.034 / 2;                      // Tính khoảng cách theo công thức: (thời gian * vận tốc âm thanh) / Vận tốc âm thanh trong không khí  343m/s
}

// điều khiển màu của LED RGB
void setLEDColor(bool red, bool green, bool blue) {
    digitalWrite(LED_R, red ? HIGH : LOW);
    digitalWrite(LED_G, green ? HIGH : LOW);
    digitalWrite(LED_B, blue ? HIGH : LOW);
}

unsigned long previousMillis = 0;
const int interval = 200;

void loop() {
    unsigned long currentMillis = millis();
    if (currentMillis - previousMillis >= interval) {
        previousMillis = currentMillis;
        float dist1 = getDistance(TRIG_PIN1, ECHO_PIN1);
        float dist2 = getDistance(TRIG_PIN2, ECHO_PIN2);
        Serial.printf("Dist1: %.2f cm, Dist2: %.2f cm\n", dist1, dist2);

        bool trainDetected = (dist1 < DIST_THRESHOLD) || (dist2 < DIST_THRESHOLD);

        if (trainDetected) {
            setLEDColor(true, false, false);
            digitalWrite(BUZZER_PIN, HIGH);
            myServo.write(90);
        } else {
            setLEDColor(false, true, false);
            digitalWrite(BUZZER_PIN, LOW);
            myServo.write(0);
        }

        //Lấy thời gian để ghi timeDetected
        struct tm timeinfo;
        if (!getLocalTime(&timeinfo)) {
            Serial.println("Failed to obtain time");
        } else {
            char currentTime[30];
            strftime(currentTime, sizeof(currentTime), "%Y-%m-%d %H:%M:%S", &timeinfo);
            
            if (Firebase.setString(fbdo, "/timeDetected", currentTime)) {
                Serial.println("Set /timeDetected thành công");
            } else {
                Serial.println(fbdo.errorReason());
            }
        }


        // Gửi khoảng cách 2 cảm biến lên fb
        if (Firebase.setFloat(fbdo, "/sensor/distance1", dist1)) {
          Serial.println("dist1 sent");
        } else {
          Serial.println(fbdo.errorReason());
        }

        if (Firebase.setFloat(fbdo, "/sensor/distance2", dist2)) {
          Serial.println("dist2 sent");
        } else {
          Serial.println(fbdo.errorReason());
        }

        // Gửi trạng thái tàu lên fb
        if (Firebase.setBool(fbdo, "/trainDetected", trainDetected)) {
            Serial.println("Set /trainDetected thành công");
        } else {
            Serial.println(fbdo.errorReason());
        }
    }
}
