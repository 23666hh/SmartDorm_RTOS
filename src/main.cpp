#include <Arduino.h>

#include <freertos/FreeRTOS.h> // 引入FreeRTOS库
#include <freertos/task.h>

#define BLINKER_WIFI      // 使用WiFi连接
#include <Blinker.h>      // 引入Blinker库
#include <WiFiManager.h>  // wifi自动配网
#include <ESP32Servo.h>   // 舵机
#include <DHT.h>          // 温湿度

#include "config.h"
char auth[] = BLINKER_AUTH;  // Device Secret Key

bool linkTest = false;  // 连接提示

#define SERVO_DOOR_PIN 13        // 门
#define SERVO_LIGHT1_PIN 27      // 1灯
#define SERVO_LIGHT2_ON_PIN 12   // 2灯开
#define SERVO_LIGHT2_OFF_PIN 14  // 2灯关
#define SERVO_LIGHT3_PIN 26      // 3灯
Servo servo_door, servo_light1, servo_light2_on, servo_light2_off, servo_light3;

#define DHTPIN 25      // 温湿度
#define DHTTYPE DHT11  // DHT型号
DHT dht(DHTPIN, DHTTYPE);

const int buzzerPin = 33;     // 蜂鸣器
const int buzzerChannel = 6;  // LED通道  舵机占了四个通道，默认从0通道开始
const int resolution = 8;     // 分辨率为8位
const int freq = 2000;        // 频率为2kHZ

// #define redPin 32   // LED
// #define greenPin 23
// #define bluePin 22



void WiFiEvent(WiFiEvent_t event) {  // wifi断网检测
  switch (event) {
    case SYSTEM_EVENT_STA_DISCONNECTED:
      digitalWrite(LED_BUILTIN, HIGH);
      linkTest = false;
      // Serial.println("WiFi失去连接");
      break;
  }
}

BlinkerNumber runTime("run_time");  // 设备运行时间

BlinkerNumber signal_("signal");  // wifi信号强度

int open_door_number = 0;
BlinkerButton door("door");  // 开门
void door_callback(const String& state) {
  ledcWrite(buzzerChannel, 10);
  ledcWriteTone(buzzerChannel, 900);
  delay(25);
  ledcWriteTone(buzzerChannel, 0);  // 停止发声

  servo_door.write(180);
  delay(500);
  servo_door.write(0);
  door.text("已开门");
  door.print();
  open_door_number++;
}

int on = 0, off = 0;
BlinkerButton light1_on("light1_on");  // 灯1开
void light1_on_callback(const String& state) {
  servo_light1.write(2043);  // 1543+500
  delay(100);
  servo_light1.write(1542);
  delay(1000);
  on++;
}
BlinkerButton light1_off("light1_off");  // 灯1关
void light1_off_callback(const String& state) {
  servo_light1.write(984);  // 1484-500
  delay(100);
  servo_light1.write(1485);
  delay(1000);
  off++;
}

BlinkerButton light2_on("light2_on");  // 灯2开
void light2_on_callback(const String& state) {
  servo_light2_on.write(0);
  delay(500);
  servo_light2_on.write(180);
  on++;
}
BlinkerButton light2_off("light2_off");  // 灯2关
void light2_off_callback(const String& state) {
  servo_light2_off.write(180);
  delay(500);
  servo_light2_off.write(0);
  off++;
}

BlinkerButton light3_on("light3_on");  // 灯3开
void light3_on_callback(const String& state) {
  servo_light3.write(984);  // 1484-500
  delay(100);
  servo_light3.write(1485);
  delay(1000);
  on++;
}
BlinkerButton light3_off("light3_off");  // 灯3关
void light3_off_callback(const String& state) {
  servo_light3.write(2043);  // 1543+500
  delay(100);
  servo_light3.write(1542);
  delay(1000);
  off++;
}

BlinkerNumber temperature("T");  // 温湿度
BlinkerNumber humidity("RH");
BlinkerNumber apparentTemperature("AT");

BlinkerText weather_out("weather");  // 在线天气
BlinkerNumber temperature_out("T_out");
BlinkerNumber humidity_out("RH_out");
BlinkerText power_out("power_out");

String weather = "天气";
int temp;
int humi;
char power[100] = "风力";
char wind[100] = "风向";

void weatherData(const String& data) {
  // DynamicJsonDocument doc(1024); // 堆内存慢, >1k
  StaticJsonDocument<200> doc;  // 栈内存快, <1k
  deserializeJson(doc, data);

  weather = doc["weather"].as<String>();
  temp = doc["temp"].as<int>();
  humi = doc["humi"].as<int>();
  snprintf(power, sizeof(power), "%s级", doc["power"].as<String>().c_str());
  snprintf(wind, sizeof(wind), "%s风", doc["wind"].as<String>().c_str());
}

// void color(unsigned char red, unsigned char green, unsigned char blue)  // LED
// {
//   analogWrite(redPin, red);
//   analogWrite(greenPin, green);
//   analogWrite(bluePin, blue);
// }

void dataStorage() {  // 图表
  Blinker.dataStorage("open", open_door_number);
  Blinker.dataStorage("on", on);
  Blinker.dataStorage("off", off);
}

// int hhh;
void dataRead(const String& data)  // 接收手机发送来的数据
{
  // hhh = data.toInt();
  Blinker.vibrate();
  if (data == "restart") esp_restart();  // 重启
  if (data == "changeWiFi") {
    WiFi.begin("wrongSSID", "wrongPASSWORD");  // 使用错误的SSID和密码来清除配置
    esp_restart();
  }
}

void Task_BlinkerRun(void *pvParameters);     // Blinker运行
void Task_RuntimeUpdate(void *pvParameters);  // 设备运行时间更新
void Task_SignalUpdate(void *pvParameters);   // wifi信号强度更新
void Task_SensorReport(void *pvParameters);   // 传感器数据上报
void Task_WeatherUpdate(void *pvParameters);  // 天气数据更新



void setup() {
  Serial.begin(115200);
  WiFi.onEvent(WiFiEvent);  // 注册wifi回调

  pinMode(LED_BUILTIN, OUTPUT);  // 板载LED
  digitalWrite(LED_BUILTIN, HIGH);

  // WiFi.begin("wrongSSID", "wrongPASSWORD");  // 使用错误的SSID和密码来清除配置
  WiFiManager manager;
  manager.autoConnect("ESP32");  // 自动连接，连接失败转为AP模式

  String WiFiSSID = WiFi.SSID();  // 获取连接的SSID
  char ssid1[33] = {0};
  WiFiSSID.toCharArray(ssid1, sizeof(ssid1));  // String 转 char*
  // Serial.print("SSID:");
  // Serial.println(ssid1);

  String WiFiPSK = WiFi.psk();  // 获取连接的密码
  char pswd1[65] = {0};
  WiFiPSK.toCharArray(pswd1, sizeof(pswd1));
  // Serial.print("Password:");
  // Serial.println(pswd1);

  Blinker.begin(auth, ssid1, pswd1);  // 连接MQTT

  door.attach(door_callback);  // 注册第一个组件必须写在setup里面
  light1_on.attach(light1_on_callback);
  light1_off.attach(light1_off_callback);
  light2_on.attach(light2_on_callback);
  light2_off.attach(light2_off_callback);
  light3_on.attach(light3_on_callback);
  light3_off.attach(light3_off_callback);

  servo_door.attach(SERVO_DOOR_PIN, 500, 2500);  // 注册舵机
  servo_light1.attach(SERVO_LIGHT1_PIN, 500, 2500);
  servo_light2_on.attach(SERVO_LIGHT2_ON_PIN, 500, 2500);
  servo_light2_off.attach(SERVO_LIGHT2_OFF_PIN, 500, 2500);
  servo_light3.attach(SERVO_LIGHT3_PIN, 500, 2500);

  int init_angle_door = servo_door.read();  // 舵机初始化
  if (init_angle_door != 0) servo_door.write(0);

  int init_angle_light2_on = servo_light2_on.read();
  if (init_angle_light2_on != 0) servo_light2_on.write(180);

  int init_angle_light2_off = servo_light2_off.read();
  if (init_angle_light2_off != 0) servo_light2_off.write(0);

  dht.begin();  // 启动温湿度

  Blinker.attachWeather(weatherData);  // 注册天气函数

  ledcSetup(buzzerChannel, freq, resolution);  // 设置蜂鸣器PWM通道
  ledcAttachPin(buzzerPin, buzzerChannel);     // 将通道绑定到GPIO引脚

  // pinMode(redPin, OUTPUT); // LED
  // pinMode(greenPin, OUTPUT);
  // pinMode(bluePin, OUTPUT);

  Blinker.attachDataStorage(dataStorage);  // 注册历史数据存储

  Blinker.attachData(dataRead);  // 注册接收手机发来的数据

  // 创建 FreeRTOS 任务
  xTaskCreate(
    Task_BlinkerRun,     // 任务函数
    "BlinkerRun",        // 任务名称（调试用）
    4096,                // 堆栈大小（字节）
    NULL,                // 任务参数
    4,                   // 任务优先级（数字越大优先级越高）
    NULL                 // 任务句柄
  );
  xTaskCreate(Task_RuntimeUpdate, "Runtime", 2048, NULL, 1, NULL);
  xTaskCreate(Task_SignalUpdate, "Signal", 2048, NULL, 2, NULL);
  xTaskCreate(Task_SensorReport, "Sensor", 4096, NULL, 2, NULL);
  xTaskCreate(Task_WeatherUpdate, "Weather", 4096, NULL, 3, NULL);
}



void loop() {
  // Serial.println(Blinker.connected());
  // delay(1000);

  // 连接MQTT成功LED闪烁两下
  if (Blinker.connected() == true && !linkTest) {
    digitalWrite(LED_BUILTIN, LOW);
    delay(500);
    digitalWrite(LED_BUILTIN, HIGH);
    delay(100);
    digitalWrite(LED_BUILTIN, LOW);
    delay(50);
    digitalWrite(LED_BUILTIN, HIGH);
    delay(100);
    digitalWrite(LED_BUILTIN, LOW);
    linkTest = true;
  }

  // color(255,255,255); // LED

  // uint32_t freeHeap = ESP.getFreeHeap();  // 剩余内存
  // Serial.println(freeHeap);
  
  vTaskDelay(1000 / portTICK_PERIOD_MS);  // 所有工作已由 FreeRTOS 任务接管，这里只需让出 CPU
}



// Blinker运行任务
void Task_BlinkerRun(void *pvParameters) {
  while (1) {
    Blinker.run();
    vTaskDelay(10 / portTICK_PERIOD_MS); // 每10ms执行一次，保持响应灵敏
  }
}

// 设备运行时间更新任务
void Task_RuntimeUpdate(void *pvParameters) {
  while (1) {
    time_t run_time = Blinker.runTime();
    runTime.print(run_time);
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

// wifi信号强度更新任务
void Task_SignalUpdate(void *pvParameters) {
  while (1) {
    int dbm = WiFi.RSSI();
    switch (dbm / 10) {
        case -6: signal_.icon("fa-duotone fa-signal-bars-good"); break;   // 3格
        case -7: signal_.icon("fa-duotone fa-signal-bars-fair"); break;   // 2格
        case -8: signal_.icon("fa-duotone fa-signal-bars-weak"); break;   // 1格
        case -9: signal_.icon("fa-duotone fa-signal-bars-slash"); break;  // 无信号
        default: signal_.icon("fa-duotone fa-signal-bars"); break;        // 4格
    }
    signal_.print(dbm);
    // Serial.println(dbm);
    
    vTaskDelay(5000 / portTICK_PERIOD_MS); // 5秒
  }
}

// 传感器数据更新任务
void Task_SensorReport(void *pvParameters) {
  while (1) {
    float t = dht.readTemperature();        // 温度
    float h = dht.readHumidity();           // 湿度
    float at = dht.computeHeatIndex(false); // 体感温度

    temperature.print(t);
    humidity.print(h);
    apparentTemperature.print(at);

    // Serial.printf("温度：%.2f °C\n", t);
    // Serial.printf("湿度：%.2f %%RH\n", h);
    // Serial.printf("体感：%.2f °C\n\n", at);
    
    // UBaseType_t uxHighWaterMark = uxTaskGetStackHighWaterMark(NULL);
    // Serial.printf("Sensor task stack free: %d\n", uxHighWaterMark);
    
    vTaskDelay(2000 / portTICK_PERIOD_MS); // 2秒
  }
}

// 天气数据更新任务
void Task_WeatherUpdate(void *pvParameters) {
  static bool first = false;
  while (1) {
    // 第一次连上网就获取天气数据，后续每两小时更新一次
    if (!first && linkTest) {
      Blinker.weather(440100);
      first = true;
    } else if (Blinker.hour() % 2 == 0 && Blinker.minute() == 0 && Blinker.second() < 5) {
      Blinker.weather(440100);
    }
    weather_out.print(weather);
    temperature_out.print(temp);
    humidity_out.print(humi);
    power_out.print(power, wind);

    // Serial.printf("天气：%s\n", weather);
    // Serial.printf("温度：%d\n", temp);
    // Serial.printf("湿度：%d\n", humi);
    // Serial.printf("风力：%s\n", power);
    // Serial.printf("风向：%s\n\n", wind);
    
    vTaskDelay(60000 / portTICK_PERIOD_MS); // 60秒
  }
}
