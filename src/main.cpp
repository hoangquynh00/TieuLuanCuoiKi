#include <WiFi.h>
#include <PubSubClient.h>

const char* ssid = "Wokwi-GUEST";
const char* password = "";

const char* mqtt_server = "test.mosquitto.org";
const int mqtt_port = 1883;

const char* topic_motion = "quynh/nongtrai/cambien";
const char* topic_control = "quynh/nongtrai/control";

#define PIR_PIN 14
#define LED_PIN 27
#define BUZZER_PIN 18

WiFiClient espClient;
PubSubClient client(espClient);

// Bấm Play là hệ thống tự chạy
bool systemOn = true;

// Trạng thái chuyển động hiện tại
bool lastState = false;

// Biến nhấp nháy LED và buzzer
unsigned long previousBlinkMillis = 0;
const unsigned long blinkInterval = 300;
bool blinkState = false;

// Biến random mô phỏng chuyển động
unsigned long previousRandomMillis = 0;
const unsigned long randomInterval = 3000;
int motion = 0;

void setup_wifi() {
  Serial.print("Dang ket noi WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi OK");
}

void publishMotion(const char* message) {
  client.publish(topic_motion, message);
}

void callback(char* topic, byte* payload, unsigned int length) {
  String message = "";

  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  Serial.print("Nhan lenh tu topic: ");
  Serial.println(topic);
  Serial.print("Noi dung: ");
  Serial.println(message);

  if (String(topic) == topic_control) {
    if (message == "ON") {
      systemOn = true;
      Serial.println("He thong BAT");
    }
    else if (message == "OFF") {
      systemOn = false;
      lastState = false;
      motion = 0;
      blinkState = false;

      digitalWrite(LED_PIN, LOW);
      digitalWrite(BUZZER_PIN, LOW);

      Serial.println("He thong TAT");
      publishMotion("system_off");
    }
    else {
      Serial.println("Lenh khong hop le. Hay gui ON hoac OFF");
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Dang ket noi MQTT...");

    String clientId = "quynh_esp32_";
    clientId += String(random(1000, 9999));

    if (client.connect(clientId.c_str())) {
      Serial.println("OK");
      client.subscribe(topic_control);
      Serial.println("Da subscribe topic_control");
    } else {
      Serial.print("Loi: ");
      Serial.print(client.state());
      Serial.println(" thu lai sau 5s");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT); 
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);

  randomSeed(micros());

  Serial.println("He thong tu dong chay sau khi bam Play");
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }

  client.loop();

  // Nếu hệ thống tắt thì dừng mọi hoạt động
  if (!systemOn) {
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    blinkState = false;
    delay(50);
    return;
  }

  // Random trạng thái chuyển động mỗi 3 giây
  if (millis() - previousRandomMillis >= randomInterval) {
    previousRandomMillis = millis();
    motion = random(0, 2);

    if (motion == 1 && !lastState) {
      Serial.println("Phat hien chuyen dong");
      publishMotion("motion_detected");
      lastState = true;
    } 
    else if (motion == 0 && lastState) {
      Serial.println("Khong co chuyen dong");
      publishMotion("no_motion");
      lastState = false;
    }
  }

  // Nếu có chuyển động thì LED và buzzer cùng nhấp nháy
  if (lastState) {
    unsigned long currentMillis = millis();
    if (currentMillis - previousBlinkMillis >= blinkInterval) {
      previousBlinkMillis = currentMillis;
      blinkState = !blinkState;

      digitalWrite(LED_PIN, blinkState);
      digitalWrite(BUZZER_PIN, blinkState);
    }
  } else {
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    blinkState = false;
  }

  delay(10);
}