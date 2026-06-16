# ESP32 太阳能监测小程序项目学习笔记

> 项目目标：ESP32 接收外部设备传来的数据帧，通过帧头帧尾提取有效数据，不做校验；解析后连接校园网，将数据上传到云端，最后在微信小程序面板中展示。
> 当前工程：ESP32 固件使用 `PlatformIO + ESP-IDF + C`，微信端使用原生微信小程序工程。
> 当前状态：项目骨架已建立，协议字段、校园网认证方式、上传接口和云函数逻辑暂时留空。

---

## 1. 项目简介

本项目可以看成一个简单的“嵌入式采集端 + 云端数据中转 + 小程序可视化面板”系统。  
ESP32 并不是直接把数据发给微信小程序，而是先上传到后端或微信云开发数据库，小程序再从数据库读取最新值和历史值。

整体流程为：

```text
[外部设备/传感器]
        |
        | UART 数据流
        v
[ESP32]
  1. 读取串口字节
  2. 按帧头帧尾截取 payload
  3. 解析电压/电流/功率等字段
  4. 连接校园网
  5. HTTP/HTTPS 上传
        |
        v
[云函数/API + 数据库]
        |
        v
[微信小程序面板]
```

其中最核心的约束是：**只检测帧头帧尾，不做 CRC、校验和或签名校验**。  
所以后续协议设计时要注意，如果现场串口噪声较大，单纯依赖帧头帧尾可能会出现误截取。

---

## 2. 环境与硬件

### 2.1 当前识别到的硬件

| 项目 | 当前值 |
|------|--------|
| ESP32 转串口芯片 | CH9102 |
| 串口号 | `COM4` |
| 驱动状态 | 已识别，可访问 |
| 当前 PlatformIO 上传端口 | `COM4` |
| 串口监视器波特率 | `115200` |

### 2.2 工程依赖

| 模块 | 工具 | 用途 |
|------|------|------|
| ESP32 固件 | VS Code + PlatformIO | 编译、烧录、串口监视 |
| ESP32 框架 | ESP-IDF | Wi-Fi、UART、HTTP 等底层能力 |
| 小程序端 | 微信开发者工具 | 页面预览、调试、上传 |
| 云端 | 微信云开发或自建 HTTP 服务 | 接收 ESP32 上传数据 |

当前 `firmware/platformio.ini` 中使用的是：

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = espidf
upload_port = COM4
monitor_port = COM4
monitor_speed = 115200
```

> **注意**：如果后续发现你的开发板不是通用 `esp32dev`，需要把 `board` 改成具体型号，例如 `esp32-s3-devkitc-1` 一类。

---

## 3. 工程结构

当前目录结构主要分成两部分：

```text
solar_power_esp32/
├── firmware/                       # ESP32 固件工程
│   ├── include/
│   │   ├── app_config.h             # 全局配置：设备、Wi-Fi、协议、串口
│   │   ├── frame_parser.h           # 帧解析接口
│   │   ├── solar_data.h             # 业务数据结构
│   │   ├── uploader.h               # 上传接口
│   │   └── wifi_manager.h           # Wi-Fi/校园网连接接口
│   ├── src/
│   │   ├── main.c                   # ESP-IDF 主入口
│   │   ├── frame_parser.c           # 帧头帧尾查找逻辑
│   │   ├── solar_data.c             # payload -> 业务字段
│   │   ├── uploader.c               # HTTP/HTTPS 上传占位
│   │   └── wifi_manager.c           # 校园网连接占位
│   └── platformio.ini
│
├── miniprogram/                     # 微信小程序工程
│   ├── pages/
│   │   ├── dashboard/               # 实时面板
│   │   ├── history/                 # 历史记录
│   │   └── settings/                # 配置展示
│   ├── utils/api.js                 # 云数据库读取接口
│   ├── app.js
│   ├── app.json
│   └── sitemap.json
│
├── project.config.json              # 根目录导入微信开发者工具的配置
└── README.md
```

这里有一个小程序导入细节：如果微信开发者工具导入的是项目根目录，则根目录 `project.config.json` 必须指定：

```json
{
  "miniprogramRoot": "miniprogram/"
}
```

否则开发者工具会去根目录找 `app.json`，从而出现：

```text
Error: app.json: 在项目根目录未找到 app.json
```

---

## 4. 数据帧协议

### 4.1 基本定义

目前协议还没有给出，因此工程只保留占位配置：

```c
static const unsigned char APP_FRAME_HEADER[] = { 0x00 };
static const unsigned char APP_FRAME_FOOTER[] = { 0x00 };
#define APP_FRAME_HEADER_LEN   0
#define APP_FRAME_FOOTER_LEN   0
```

真实协议确定后，需要改成类似：

```c
static const unsigned char APP_FRAME_HEADER[] = { 0xAA, 0x55 };
static const unsigned char APP_FRAME_FOOTER[] = { 0x0D, 0x0A };
#define APP_FRAME_HEADER_LEN   2
#define APP_FRAME_FOOTER_LEN   2
```

也就是说，若串口收到：

```text
AA 55 31 32 2E 33 2C 30 2E 34 35 0D 0A
```

那么：

```text
帧头：AA 55
payload：31 32 2E 33 2C 30 2E 34 35
帧尾：0D 0A
```

如果 payload 是 ASCII，则它对应：

```text
12.3,0.45
```

### 4.2 当前解析逻辑

帧解析接口为：

```c
bool frame_parser_extract(
    const frame_parser_config_t *config,
    const uint8_t *buffer,
    size_t buffer_len,
    frame_view_t *out_frame
);
```

它的逻辑很直接：

1. 从 `buffer` 中寻找第一处帧头。
2. 从帧头之后继续寻找第一处帧尾。
3. 将中间区域作为 `payload`。
4. 返回 `true` 表示找到完整帧。

可以抽象为：

```text
buffer = [噪声][帧头][payload][帧尾][其他数据]
                  ^       ^
                  |       |
             payload 起点  payload 终点
```

> **注意**：当前版本只处理“单次 UART 读取缓冲区中已经完整出现的一帧”。  
> 如果后续串口出现半包、粘包或一帧跨多次读取，需要改成环形缓冲区或流式状态机。

---

## 5. ESP32 固件流程

ESP-IDF 的入口函数是：

```c
void app_main(void)
```

当前主循环可以写成如下伪代码：

```c
初始化 UART;
连接校园网;

while (true) {
    读取 UART 数据;

    if (没有读到数据) {
        continue;
    }

    if (没有找到完整帧) {
        continue;
    }

    将 payload 转换成 solar_data_t;
    上传 solar_data_t;
}
```

其中几个模块的关系为：

| 模块 | 文件 | 功能 |
|------|------|------|
| 串口读取 | `main.c` | 调用 ESP-IDF UART API 读取原始字节 |
| 帧解析 | `frame_parser.c` | 根据帧头帧尾提取 payload |
| 数据映射 | `solar_data.c` | 将 payload 解析为电压、电流等字段 |
| 网络连接 | `wifi_manager.c` | 连接校园网 |
| 数据上传 | `uploader.c` | 向后端 POST JSON |

---

## 6. 业务数据模型

当前固件端的数据结构为：

```c
typedef struct {
    char device_id[32];
    char voltage[16];
    char current[16];
    char power[16];
    char energy[16];
    char temperature[16];
    char raw[128];
} solar_data_t;
```

这里先全部使用字符串，是因为数据格式还没定。  
如果后续 payload 是二进制定长字段，也可以改成：

```c
typedef struct {
    char device_id[32];
    float voltage;
    float current;
    float power;
    float energy;
    float temperature;
    char raw[128];
} solar_data_t;
```

### 6.1 payload 解析位置

真正把原始数据拆成业务字段的位置是：

```c
void solar_data_from_payload(
    const uint8_t *payload,
    size_t payload_len,
    solar_data_t *out_data
);
```

目前该函数只做两件事：

1. 写入 `device_id`。
2. 把原始 payload 保存到 `raw`。

后续需要根据真实协议补充，例如：

```text
payload = "12.3,0.45,5.53,100.0,32.5"
```

则可以映射为：

| 字段 | 含义 | 示例 |
|------|------|------|
| `voltage` | 电压 | `12.3` |
| `current` | 电流 | `0.45` |
| `power` | 功率 | `5.53` |
| `energy` | 累计电量 | `100.0` |
| `temperature` | 温度 | `32.5` |

---

## 7. 校园网连接

校园网连接是本项目中最不确定的一部分，因为不同学校认证方式差别很大。

### 7.1 普通 WPA/WPA2

如果校园网只需要 SSID 和密码，流程最简单：

```text
esp_netif_init
esp_event_loop_create_default
esp_wifi_init
esp_wifi_set_config
esp_wifi_start
等待 IP_EVENT_STA_GOT_IP
```

需要填写：

```c
#define APP_WIFI_SSID          ""
#define APP_WIFI_PASSWORD      ""
```

### 7.2 Web Portal

如果连接 Wi-Fi 后还会弹出网页登录页，则属于 Portal 认证。  
这种情况下，ESP32 通常需要：

1. 先连接开放 Wi-Fi 或带密码 Wi-Fi。
2. 访问 Portal 登录地址。
3. 用 HTTP POST 提交账号密码。
4. 判断返回内容或访问公网测试地址确认是否登录成功。

配置位置为：

```c
#define APP_CAMPUS_PORTAL_URL  ""
#define APP_CAMPUS_USERNAME    ""
#define APP_CAMPUS_PASSWORD    ""
```

> **注意**：Portal 参数通常不能凭空猜，需要抓包或查看浏览器登录请求。  
> 如果 Portal 使用复杂加密、验证码、动态 token，则 ESP32 端会明显复杂。

### 7.3 802.1X

如果校园网是企业认证，例如需要用户名、密码、证书或 EAP 方法，则一般属于 802.1X。  
这类连接不能简单地当作普通 Wi-Fi 或 Portal，需要使用 ESP-IDF 的 enterprise Wi-Fi 配置。

---

## 8. 上传接口设计

ESP32 上传建议使用 HTTP/HTTPS POST，数据格式使用 JSON。  
后续 `uploader.c` 可以基于 `esp_http_client` 实现。

推荐请求：

```http
POST /uploadSolarData
Content-Type: application/json
```

请求体：

```json
{
  "deviceId": "",
  "secret": "",
  "data": {
    "voltage": "",
    "current": "",
    "power": "",
    "energy": "",
    "temperature": "",
    "raw": ""
  }
}
```

推荐返回：

```json
{
  "ok": true,
  "message": ""
}
```

数据库集合建议：

| 集合 | 用途 |
|------|------|
| `devices` | 设备 ID、密钥、绑定用户、备注 |
| `solar_data` | 每次上传的太阳能监测数据 |

`solar_data` 中建议至少保存：

```json
{
  "deviceId": "",
  "voltage": "",
  "current": "",
  "power": "",
  "energy": "",
  "temperature": "",
  "raw": "",
  "timestamp": ""
}
```

---

## 9. 微信小程序端

### 9.1 页面结构

当前小程序包含三个页面：

| 页面 | 路径 | 功能 |
|------|------|------|
| 实时面板 | `pages/dashboard/dashboard` | 展示最新电压、电流、功率等数据 |
| 历史记录 | `pages/history/history` | 展示最近 30 条历史数据 |
| 设置页 | `pages/settings/settings` | 展示 AppID、云环境、设备 ID 等占位配置 |

页面入口配置在：

```json
{
  "pages": [
    "pages/dashboard/dashboard",
    "pages/history/history",
    "pages/settings/settings"
  ]
}
```

### 9.2 数据访问接口

小程序端读取云数据库的接口集中在：

```text
miniprogram/utils/api.js
```

当前有两个函数：

```js
getLatestData(deviceId)
getHistory(deviceId, limit = 20)
```

它们默认读取云数据库集合：

```js
const collectionName = "solar_data";
```

也就是说，云函数或后端接口写入数据时，字段名最好和小程序读取逻辑保持一致。  
否则小程序页面能打开，但面板值会一直显示 `--`。

### 9.3 小程序配置

根目录 `project.config.json` 负责让微信开发者工具从项目根目录导入：

```json
{
  "miniprogramRoot": "miniprogram/"
}
```

`miniprogram/app.js` 中保留了两个需要后续填写的全局字段：

```js
globalData: {
  cloudEnv: "",
  deviceId: ""
}
```

| 字段 | 含义 |
|------|------|
| `cloudEnv` | 微信云开发环境 ID |
| `deviceId` | 默认查看的 ESP32 设备 ID |

---

## 10. 调试流程

### 10.1 ESP32 串口侧

1. 插入 ESP32。
2. 确认 Windows 识别为 `COM4`。
3. 在 PlatformIO 中编译并烧录。
4. 打开串口监视器：

```ini
monitor_port = COM4
monitor_speed = 115200
```

如果串口无输出，优先检查：

| 现象 | 可能原因 |
|------|----------|
| 无法烧录 | 端口被微信开发者工具、串口助手或其他程序占用 |
| 串口乱码 | 波特率不一致 |
| 一直提示找不到完整帧 | `APP_FRAME_HEADER_LEN` 和 `APP_FRAME_FOOTER_LEN` 仍为 0，或实际数据没有匹配帧头帧尾 |
| 能读到 raw 但字段为空 | `solar_data_from_payload` 还没实现字段解析 |

### 10.2 小程序侧

微信开发者工具导入项目时有两种方式：

```text
方式一：导入 E:\solar_power_esp32
方式二：导入 E:\solar_power_esp32\miniprogram
```

当前工程已经支持方式一，因为根目录配置了 `miniprogramRoot`。  
如果仍然提示根目录找不到 `app.json`，说明开发者工具还在读旧配置，可以关闭项目后重新导入。

### 10.3 云端侧

在没有真实 ESP32 上传前，可以先手动往 `solar_data` 集合插入一条测试数据：

```json
{
  "deviceId": "",
  "voltage": "12.3",
  "current": "0.45",
  "power": "5.53",
  "energy": "100.0",
  "temperature": "32.5",
  "raw": "12.3,0.45,5.53,100.0,32.5",
  "timestamp": "2026-06-09 15:00:00"
}
```

然后刷新小程序实时面板，若能看到对应数据，则说明小程序读取链路正常。

---

## 11. 常见问题

| 问题 | 原因 | 解决 |
|------|------|------|
| 微信开发者工具提示找不到 `app.json` | 导入了根目录但根目录配置没有指向 `miniprogram/` | 检查 `project.config.json` 的 `miniprogramRoot` |
| 页面能打开但数据全是 `--` | 云数据库没有数据或字段名不一致 | 检查 `solar_data` 集合和字段 |
| ESP32 一直找不到完整帧 | 帧头帧尾未配置或收到的数据不完整 | 填写真实帧头帧尾，并用串口助手确认原始数据 |
| 校园网连不上 | 认证方式不确定 | 先确认是普通 Wi-Fi、Portal 还是 802.1X |
| 上传失败 | URL、证书、网络或云函数权限问题 | 先用电脑 Postman/curl 测通接口，再移植到 ESP32 |
| 烧录失败 | COM 口被占用或板型不对 | 关闭串口监视器，检查 `board` 和 `upload_port` |

---

## 12. 后续实现路线

### 第一阶段：把串口协议跑通

核心目标：让 ESP32 能稳定从 UART 中截出 payload。

需要完成：

1. 填写真实帧头帧尾。
2. 用串口助手发送测试帧。
3. 在串口日志中打印 payload。
4. 验证半包、粘包场景。

### 第二阶段：完成 payload 解析

核心目标：把 raw 数据映射成电压、电流、功率等字段。

需要明确：

| 信息 | 当前状态 |
|------|----------|
| payload 是文本还是二进制 | 待填写 |
| 字段顺序 | 待填写 |
| 单位 | 待填写 |
| 缩放系数 | 待填写 |
| 异常值范围 | 待填写 |

### 第三阶段：完成联网

核心目标：ESP32 能连上校园网并访问外网或内网 API。

需要确认：

```text
SSID:
密码:
认证方式:
Portal 地址:
账号:
密码:
```

### 第四阶段：完成上传和云端写库

核心目标：ESP32 POST JSON 到云函数/API，后端写入 `solar_data`。

建议先用电脑模拟请求：

```bash
curl -X POST <upload_url> ^
  -H "Content-Type: application/json" ^
  -d "{\"deviceId\":\"test\",\"data\":{\"voltage\":\"12.3\"}}"
```

电脑测试通过后，再把同样的 JSON 组装逻辑移到 `uploader.c`。

### 第五阶段：完善小程序展示

核心目标：页面不只是能看，还要能用于调试和长期观察。

可以增加：

- 按设备 ID 筛选
- 曲线图
- 最近在线时间
- 上传失败次数
- 原始数据展开查看
- 阈值报警，例如电压过低、温度过高

---

## 13. 当前工程学习重点

这个项目虽然功能不复杂，但它包含了嵌入式联网项目的完整链路：

1. **串口协议**：字节流不是天然分包，需要帧头帧尾或状态机。
2. **数据建模**：payload 只是原始数据，小程序需要的是业务字段。
3. **网络接入**：普通 Wi-Fi 和校园网 Portal/802.1X 是完全不同的问题。
4. **后端中转**：小程序不适合作为设备直连目标，应该通过云函数/API 中转。
5. **可视化调试**：raw 字段必须保留，否则后续很难排查协议解析错误。

用一句话总结就是：

> 先把“数据能稳定到达”做出来，再追求“字段解析准确”和“页面展示好看”。
