#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/*
 * 项目全局配置。
 *
 * 这里集中放设备身份、校园网、上传接口、串口和数据帧协议参数。
 * 当前大部分字段为空，占位等待后续补充；如果项目上传到公开仓库，
 * 设备密钥、校园网账号密码等敏感信息不要直接提交。
 */

/* 设备身份：ESP32 上传数据时带上，用于后端区分是哪块板子。 */
#define APP_DEVICE_ID          "solar_esp32_001"
#define APP_DEVICE_SECRET      "test_secret_001"

/* 校园网基础 Wi-Fi 配置：普通 WPA/WPA2 网络只需要填写这两个字段。 */
#define APP_WIFI_SSID          "your_ssid"
#define APP_WIFI_PASSWORD      "your_password"

/*
 * 校园网认证配置：
 * - 普通 Wi-Fi：下面三个字段保持空即可。
 * - Web Portal：填写登录页面地址、账号、密码，后续在 wifi_manager.c 里实现登录请求。
 * - 802.1X：通常不走 Portal，需要另写企业 Wi-Fi 配置逻辑。
 */
#define APP_CAMPUS_PORTAL_URL  ""
#define APP_CAMPUS_USERNAME    ""
#define APP_CAMPUS_PASSWORD    ""

/* ESP32 上传数据的 HTTP/HTTPS 接口地址。 */
#define APP_UPLOAD_URL         "http://your_server_ip:3000/uploadSolarData"

/*
 * 数据帧协议：
 * - APP_FRAME_HEADER：帧头字节序列。
 * - APP_FRAME_FOOTER：帧尾字节序列。
 * - LEN 为实际参与匹配的长度。
 *
 * 当前 LEN 为 0，表示还没配置协议，解析器会直接判定没有有效帧。
 * 例：帧头 AA 55，帧尾 0D 0A 时：
 *   APP_FRAME_HEADER[] = { 0xAA, 0x55 }; APP_FRAME_HEADER_LEN = 2
 *   APP_FRAME_FOOTER[] = { 0x0D, 0x0A }; APP_FRAME_FOOTER_LEN = 2
 */
static const unsigned char APP_FRAME_HEADER[] = { 0xAA, 0xFF };
static const unsigned char APP_FRAME_FOOTER[] = { 0xFF, 0xAA };
#define APP_FRAME_HEADER_LEN   2
#define APP_FRAME_FOOTER_LEN   2

/* ESP32 与外部传感器/下位机通信的 UART 参数。 */
#define APP_UART_PORT_NUM      1
#define APP_UART_TX_PIN        17
#define APP_UART_RX_PIN        16
#define APP_UART_BAUD_RATE     115200

#endif
