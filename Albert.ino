#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <ESP8266HTTPClient.h>
#include <time.h>

// ================= PIN =================
#define DHTPIN   D3
#define DHTTYPE  DHT11
#define LED_SUHU D6   // pengganti beep suhu
#define LED_HUM  D7   // pengganti beep kelembapan

// ================= IDENTITAS =================
String NIM = "G.231.23.0025";
String topic_pub = "iot/" + NIM;
String clientID  = NIM;

// ================= OBJECT =================
DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);
WiFiClient espClient;
PubSubClient mqtt(espClient);

// ================= WIFI =================
const char* ssid = "AZBER";
const char* password = "Febriantoro27";

// ================= MQTT =================
const char* mqttServer = "x2.revolusi-it.com";
const char* mqttUser   = "usm";
const char* mqttPass   = "usmjaya25";

// ================= TIMER =================
unsigned long lastSend = 0;
unsigned long ledTimer = 0;

int blinkSuhu = 0;
int blinkHum  = 0;
int step      = 0;
int maxStep   = 0;
bool ledState = false;

const long gmtOffset = 7 * 3600;

// ================= LCD HELPER =================
void centerText(int row, String text){
  int pos = (16 - text.length()) / 2;
  if(pos < 0) pos = 0;
  lcd.setCursor(pos, row);
  lcd.print(text);
}

// ================= MQTT CONNECT =================
void mqttReconnect(){
  while(!mqtt.connected()){
    mqtt.connect(clientID.c_str(), mqttUser, mqttPass);
    delay(500);
  }
}

// ================= SETUP =================
void setup(){
  Serial.begin(115200);

  pinMode(LED_SUHU, OUTPUT);
  pinMode(LED_HUM, OUTPUT);
  digitalWrite(LED_SUHU, LOW);
  digitalWrite(LED_HUM, LOW);

  Wire.begin(D2, D1);
  lcd.init();
  lcd.backlight();

  lcd.clear();
  centerText(0,"THERMOMETER");
  centerText(1,"DIGITAL");
  delay(2000);

  WiFi.begin(ssid, password);
  lcd.clear();
  centerText(0,"WiFi");
  centerText(1,"Connecting");
  while(WiFi.status()!=WL_CONNECTED) delay(500);

  lcd.clear();
  centerText(0,"WiFi");
  centerText(1,"Connected");
  delay(1000);

  mqtt.setServer(mqttServer,1883);
  mqttReconnect();

  configTime(gmtOffset,0,"pool.ntp.org","time.nist.gov");
  while(time(nullptr) < 100000) delay(500);

  dht.begin();
}

// ================= LOOP =================
void loop(){
  if(!mqtt.connected()) mqttReconnect();
  mqtt.loop();

  // ====== KIRIM DATA TIAP 2 DETIK ======
  if(millis() - lastSend >= 2000){
    lastSend = millis();

    float suhu = dht.readTemperature();
    float hum  = dht.readHumidity();
    if(isnan(suhu) || isnan(hum)) return;

    time_t now = time(nullptr);
    struct tm* t = localtime(&now);
    char waktu[20];
    sprintf(waktu,"%04d-%02d-%02d %02d:%02d:%02d",
            t->tm_year+1900,t->tm_mon+1,t->tm_mday,
            t->tm_hour,t->tm_min,t->tm_sec);

    // ================= MQTT =================
    String payload =
      "{\"nim\":\""+NIM+
      "\",\"suhu\":"+String(suhu,1)+
      ",\"kelembapan\":"+String(hum,1)+
      ",\"waktu\":\""+String(waktu)+"\"}";
    mqtt.publish(topic_pub.c_str(), payload.c_str());

    // ================= HTTP POST =================
    if(WiFi.status()==WL_CONNECTED){
      WiFiClient httpClient;
      HTTPClient http;

      String postData =
        "suhu=" + String(suhu,1) +
        "&kelembapan=" + String(hum,1) +
        "&waktu=" + String(waktu);

      http.begin(httpClient,"http://192.168.1.3/Albert/api_post.php");
      http.addHeader("Content-Type","application/x-www-form-urlencoded");

      int httpCode = http.POST(postData);
      Serial.print("HTTP CODE: ");
      Serial.println(httpCode);

      http.end();
    }

    // ================= RESET LED COUNTER =================
    step = 0;

    // ================= LOGIKA SUHU (DOSEN) =================
    if(suhu < 29) blinkSuhu = 0;
    else if(suhu > 29 && suhu < 30) blinkSuhu = 1;
    else if(suhu >= 30 && suhu <= 31) blinkSuhu = 2;
    else blinkSuhu = 3;

    // ================= LOGIKA KELEMBAPAN (DOSEN) =================
    if(hum >= 30 && hum < 60) blinkHum = 0;
    else if(hum >= 60 && hum < 70) blinkHum = 1;
    else if(hum >= 70) blinkHum = 3;

    // Total step (1 kedip = ON + OFF = 2 step)
    maxStep = max(blinkSuhu, blinkHum) * 2;

    // ================= LCD =================
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.printf("T:%.1fC H:%.1f%%",suhu,hum);
    lcd.setCursor(4,1);
    lcd.printf("%02d:%02d:%02d",
               t->tm_hour,t->tm_min,t->tm_sec);
  }

  // ====== LED NON-BLOCKING (PENGGANTI BEEP) ======
  if(step < maxStep && millis() - ledTimer > 300){
    ledTimer = millis();
    ledState = !ledState;

    digitalWrite(LED_SUHU, (step < blinkSuhu * 2) ? ledState : LOW);
    digitalWrite(LED_HUM,  (step < blinkHum  * 2) ? ledState : LOW);

    step++;
  }
}
