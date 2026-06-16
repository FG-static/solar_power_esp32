# solar_power_esp32

ESP32 太阳能数据采集固件 + 微信小程序数据面板。

## 目录结构

- `firmware/`：ESP32 PlatformIO 工程，主要业务代码使用 C 编写。
- `miniprogram/`：微信小程序工程，可直接用微信开发者工具导入。

## 当前需要后续填写的位置

真实联调前需要补齐：

- `firmware/include/app_config.h`：帧头、帧尾、Wi-Fi、校园网认证、上传接口、设备 ID。
- `firmware/src/solar_data.c`：根据实际 payload 格式提取电压、电流、功率等字段。
- `firmware/src/wifi_manager.c`：根据校园网类型实现普通 Wi-Fi、Portal 或 802.1X 连接。
- `firmware/src/uploader.c`：实现 HTTP/HTTPS POST 上传。
- `miniprogram/project.config.json`：填写微信小程序 AppID。
- `miniprogram/app.js`：填写云开发环境 ID 和默认设备 ID。
- 云函数/API：接收 ESP32 上传数据并写入 `solar_data` 集合。

## 打开方式

- ESP32：用 VS Code 打开 `firmware/`，PlatformIO 会识别 `platformio.ini`。
- 微信小程序：微信开发者工具选择“导入项目”，目录选择 `miniprogram/`。

## 当前硬件识别结果

已检测到 ESP32 转串口：

- CH9102
- 串口：`COM4`

## HTTP 联调

当前工程已提供一个最小本地 HTTP 服务：

- `server/index.js`：接口实现
- `server/data/records.json`：本地数据存储

接口如下：

- `GET /health`：服务健康检查
- `POST /uploadSolarData`：写入一条监测数据
- `GET /latestSolarData?deviceId=solar_esp32_001`：读取最新一条数据
- `GET /historySolarData?deviceId=solar_esp32_001&limit=30`：读取历史数据

使用方式：

```bash
cd server
node index.js
```

默认地址：

```text
http://10.63.107.137:3000
```

小程序当前默认会从这个地址读取数据，配置位置在：

- `miniprogram/app.js`
- `miniprogram/utils/api.js`
