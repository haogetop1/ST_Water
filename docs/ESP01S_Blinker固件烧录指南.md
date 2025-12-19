# ESP01S Blinker 固件烧录指南

## 概述

本指南说明如何给 ESP01S 模块烧录 Blinker Arduino 固件，实现与点灯科技云平台的连接。

---

## 准备工作

### 硬件需求

- ESP-01S 模块
- USB-TTL 串口模块（CH340 或 CP2102）
- 杜邦线若干

### 软件需求

- [Arduino IDE](https://www.arduino.cc/en/software)
- [Blinker Arduino 库](https://github.com/blinker-iot/blinker-library)

---

## 第一步：配置 Arduino IDE

### 1.1 添加 ESP8266 开发板支持

1. 打开 Arduino IDE
2. 点击 **文件** → **首选项**
3. 在 **附加开发板管理器网址** 中添加：

   ```
   http://arduino.esp8266.com/stable/package_esp8266com_index.json
   ```

4. 点击 **确定**

### 1.2 安装 ESP8266 开发板

1. 点击 **工具** → **开发板** → **开发板管理器**
2. 搜索 `esp8266`
3. 安装 **esp8266 by ESP8266 Community**（建议版本 3.0.2 或更高）

### 1.3 安装 Blinker 库

1. 下载 [blinker-library](https://github.com/blinker-iot/blinker-library/archive/refs/heads/master.zip)
2. 点击 **项目** → **加载库** → **添加 .ZIP 库**
3. 选择下载的 ZIP 文件

---

## 第二步：获取 Blinker Secret Key

1. 下载并安装 **Blinker App**（iOS/Android）
2. 注册并登录账号
3. 点击右上角 **+** → **添加设备** → **独立设备** → **网络接入**
4. 选择 **点灯科技** 服务器
5. 复制生成的 **Secret Key**（如：`abc12345`）

---

## 第三步：编写 ESP01S 固件代码

在 Arduino IDE 中创建新项目，粘贴以下代码：

```cpp
#define BLINKER_WIFI

#include <Blinker.h>

// 填入你的设备信息
char auth[] = "xxxxxxxx";      // Blinker App 中的 Secret Key
char ssid[] = "Mi14U";         // WiFi 名称
char pswd[] = "88888888";      // WiFi 密码

// 定义按钮组件
BlinkerButton Button1("btn-motor");
BlinkerButton Button2("btn-mode");
BlinkerButton Button3("btn-timer");

// 定义数值组件
BlinkerNumber Number1("num-temp");
BlinkerNumber Number2("num-humi");
BlinkerNumber Number3("num-timer");

// 定义文本组件
BlinkerText Text1("txt-mode");
BlinkerText Text2("txt-status");

// 定义滑块组件
BlinkerSlider Slider1("sli-temph");
BlinkerSlider Slider2("sli-templ");
BlinkerSlider Slider3("sli-humih");
BlinkerSlider Slider4("sli-humil");
BlinkerSlider Slider5("sli-timer");

// 串口接收缓冲区
String serialBuffer = "";

// 按钮回调函数 - 转发到 STM32
void button1_callback(const String & state) {
    Serial.print("{\"btn-motor\":\"");
    Serial.print(state);
    Serial.println("\"}");
}

void button2_callback(const String & state) {
    Serial.print("{\"btn-mode\":\"");
    Serial.print(state);
    Serial.println("\"}");
}

void button3_callback(const String & state) {
    Serial.print("{\"btn-timer\":\"");
    Serial.print(state);
    Serial.println("\"}");
}

// 滑块回调函数 - 转发到 STM32
void slider1_callback(int32_t value) {
    Serial.print("{\"sli-temph\":");
    Serial.print(value);
    Serial.println("}");
}

void slider2_callback(int32_t value) {
    Serial.print("{\"sli-templ\":");
    Serial.print(value);
    Serial.println("}");
}

void slider3_callback(int32_t value) {
    Serial.print("{\"sli-humih\":");
    Serial.print(value);
    Serial.println("}");
}

void slider4_callback(int32_t value) {
    Serial.print("{\"sli-humil\":");
    Serial.print(value);
    Serial.println("}");
}

void slider5_callback(int32_t value) {
    Serial.print("{\"sli-timer\":");
    Serial.print(value);
    Serial.println("}");
}

// 心跳回调 - 请求 STM32 发送状态
void heartbeat_callback() {
    Serial.println("{\"get\":\"state\"}");
}

// 解析 STM32 发送的 JSON 数据并更新 App
void parseSTM32Data(String data) {
    // 简单解析 JSON，提取数值
    // 格式: {"num-temp":25,"num-humi":60,"num-timer":30,"txt-mode":"AUTO","btn-motor":"off"}
    
    if (data.indexOf("num-temp") > 0) {
        int start = data.indexOf("num-temp") + 10;
        int end = data.indexOf(",", start);
        if (end < 0) end = data.indexOf("}", start);
        int temp = data.substring(start, end).toInt();
        Number1.print(temp);
    }
    
    if (data.indexOf("num-humi") > 0) {
        int start = data.indexOf("num-humi") + 10;
        int end = data.indexOf(",", start);
        if (end < 0) end = data.indexOf("}", start);
        int humi = data.substring(start, end).toInt();
        Number2.print(humi);
    }
    
    if (data.indexOf("num-timer") > 0) {
        int start = data.indexOf("num-timer") + 11;
        int end = data.indexOf(",", start);
        if (end < 0) end = data.indexOf("}", start);
        int timer = data.substring(start, end).toInt();
        Number3.print(timer);
    }
    
    if (data.indexOf("txt-mode") > 0) {
        int start = data.indexOf("txt-mode") + 11;
        int end = data.indexOf("\"", start);
        String mode = data.substring(start, end);
        Text1.print(mode);
    }
    
    if (data.indexOf("btn-motor") > 0) {
        int start = data.indexOf("btn-motor") + 12;
        int end = data.indexOf("\"", start);
        String state = data.substring(start, end);
        Button1.print(state);
    }
}

void setup() {
    // 初始化串口（与 STM32 通信）
    Serial.begin(115200);
    
    // 初始化 Blinker
    Blinker.begin(auth, ssid, pswd);
    
    // 注册回调函数
    Button1.attach(button1_callback);
    Button2.attach(button2_callback);
    Button3.attach(button3_callback);
    
    Slider1.attach(slider1_callback);
    Slider2.attach(slider2_callback);
    Slider3.attach(slider3_callback);
    Slider4.attach(slider4_callback);
    Slider5.attach(slider5_callback);
    
    Blinker.attachHeartbeat(heartbeat_callback);
}

void loop() {
    Blinker.run();
    
    // 读取 STM32 发送的数据
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n' || c == '\r') {
            if (serialBuffer.length() > 0) {
                parseSTM32Data(serialBuffer);
                serialBuffer = "";
            }
        } else {
            serialBuffer += c;
        }
    }
}
```

---

## 第四步：硬件连接（烧录模式）

将 ESP01S 连接到 USB-TTL 模块，进入**烧录模式**：

| ESP01S | USB-TTL |
|--------|---------|
| VCC    | 3.3V    |
| GND    | GND     |
| TX     | RX      |
| RX     | TX      |
| **IO0** | **GND**（烧录时接地）|
| EN     | 3.3V（或悬空）|

> ⚠️ **重要**：ESP01S 使用 3.3V 供电，不可接 5V！

---

## 第五步：烧录固件

1. 在 Arduino IDE 中选择：
   - **开发板**：Generic ESP8266 Module
   - **Flash Size**：1MB (FS:none OTA:~502KB)
   - **端口**：选择 USB-TTL 对应的 COM 口

2. 点击 **上传**

3. 等待上传完成，显示 "Done uploading"

4. **断开 IO0 与 GND 的连接**，重新上电进入正常运行模式

---

## 第六步：安装到 STM32 系统

烧录完成后，将 ESP01S 重新连接到 STM32 板子：

| ESP01S | STM32 |
|--------|-------|
| VCC    | 3.3V  |
| GND    | GND   |
| TX     | PA10 (USART1_RX) |
| RX     | PA9 (USART1_TX)  |
| IO0    | PA5 (悬空或高电平) |
| RST    | PA6 (悬空或高电平) |

---

## 第七步：配置 Blinker App

在 Blinker App 中为设备添加组件：

| 组件类型 | 组件ID | 功能 |
|---------|--------|------|
| 按钮 | btn-motor | 电机开关 |
| 按钮 | btn-mode | 模式切换 |
| 按钮 | btn-timer | 定时开关 |
| 数字显示 | num-temp | 当前温度 |
| 数字显示 | num-humi | 当前湿度 |
| 数字显示 | num-timer | 定时剩余 |
| 文本 | txt-mode | 当前模式 |
| 滑块 | sli-temph | 温度上限 (0-99) |
| 滑块 | sli-templ | 温度下限 (0-99) |
| 滑块 | sli-humih | 湿度上限 (0-100) |
| 滑块 | sli-humil | 湿度下限 (0-100) |
| 滑块 | sli-timer | 定时分钟 (1-180) |

---

## 测试验证

1. 给 STM32 和 ESP01S 上电
2. 打开 RTT Viewer 查看日志
3. 预期看到：
   - `Connecting WiFi: Mi14U`
   - `WiFi Connected!`
   - `Blinker Ready!`
4. 打开 Blinker App，设备应显示"在线"
5. 点击按钮测试控制功能

---

## 常见问题

### Q1: WiFi 连接失败？

- 检查 WiFi 名称和密码是否正确
- 确保路由器工作在 2.4GHz 频段（ESP8266 不支持 5GHz）

### Q2: 设备离线？

- 检查 Secret Key 是否正确
- 确保网络能访问外网

### Q3: 串口通信异常？

- 确认波特率为 115200
- 检查 TX/RX 是否交叉连接
