#include "app_config.h"
#include "frame_parser.h"
#include "solar_data.h"
#include "uploader.h"
#include "wifi_manager.h"

#include "driver/uart.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <stdio.h>
#include <string.h>

static const char *TAG = "solar_app";

/*
 * 初始化 UART。
 *
 * 当前测试模式下不会真的等待串口输入，
 * 但保留这段初始化，后续切回真实串口时不用重写主流程。
 */
static void uart_init(void)
{
    const uart_config_t uart_config = {
        .baud_rate = APP_UART_BAUD_RATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    uart_driver_install(APP_UART_PORT_NUM, 2048, 0, 0, NULL, 0);
    uart_param_config(APP_UART_PORT_NUM, &uart_config);
    uart_set_pin(APP_UART_PORT_NUM, APP_UART_TX_PIN, APP_UART_RX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
}

/*
 * 处理一段完整字节流。
 *
 * 这里复用真实链路：
 * 帧解析 -> payload 提取 -> 业务字段转换 -> HTTP 上传
 */
static void process_frame_buffer(
    const frame_parser_config_t *parser_config,
    const uint8_t *buffer,
    size_t buffer_len
)
{
    frame_view_t frame;
    memset(&frame, 0, sizeof(frame));

    if (!frame_parser_extract(parser_config, buffer, buffer_len, &frame)) {
        ESP_LOGW(TAG, "No complete frame found in %u bytes", (unsigned)buffer_len);
        return;
    }

    solar_data_t data;
    solar_data_from_payload(frame.payload, frame.payload_len, &data);
    uploader_send(&data);

    ESP_LOGI(TAG, "Mock frame parsed, payload='%s'", data.raw);
}

/*
 * 构造一条模拟串口帧：
 * [帧头][ASCII payload][帧尾]
 *
 * 当前 payload 格式：
 * voltage,current,power,energy,temperature
 */
static size_t build_mock_frame(uint8_t *out_buffer, size_t out_len, unsigned counter)
{
    char payload[128];
    int payload_len = snprintf(
        payload,
        sizeof(payload),
        "%.1f,%.2f,%.2f,%.1f,%.1f",
        12.0f + (counter % 10) * 0.1f,
        0.40f + (counter % 5) * 0.03f,
        5.00f + (counter % 7) * 0.25f,
        100.0f + counter * 0.5f,
        30.0f + (counter % 6) * 0.8f
    );

    if (payload_len <= 0) {
        return 0;
    }

    size_t needed_len = APP_FRAME_HEADER_LEN + (size_t)payload_len + APP_FRAME_FOOTER_LEN;
    if (needed_len > out_len) {
        return 0;
    }

    size_t offset = 0;

    memcpy(out_buffer + offset, APP_FRAME_HEADER, APP_FRAME_HEADER_LEN);
    offset += APP_FRAME_HEADER_LEN;

    memcpy(out_buffer + offset, payload, (size_t)payload_len);
    offset += (size_t)payload_len;

    memcpy(out_buffer + offset, APP_FRAME_FOOTER, APP_FRAME_FOOTER_LEN);
    offset += APP_FRAME_FOOTER_LEN;

    return offset;
}

void app_main(void)
{
    ESP_LOGI(TAG, "Solar ESP32 firmware starting");
    uart_init();
    wifi_manager_connect();

    const frame_parser_config_t parser_config = {
        .header = APP_FRAME_HEADER,
        .header_len = APP_FRAME_HEADER_LEN,
        .footer = APP_FRAME_FOOTER,
        .footer_len = APP_FRAME_FOOTER_LEN,
    };

    if (APP_FRAME_HEADER_LEN == 0 || APP_FRAME_FOOTER_LEN == 0) {
        ESP_LOGE(TAG, "Frame header/footer not configured");
        while (true) {
            vTaskDelay(pdMS_TO_TICKS(2000));
        }
    }

    unsigned counter = 0;
    uint8_t mock_frame[256];

    while (true) {
        /* 每 2 秒构造一条模拟数据，模拟“已经从串口读到一帧完整数据”。 */
        size_t frame_len = build_mock_frame(mock_frame, sizeof(mock_frame), counter);
        if (frame_len == 0) {
            ESP_LOGE(TAG, "Failed to build mock frame");
            vTaskDelay(pdMS_TO_TICKS(2000));
            continue;
        }

        ESP_LOGI(TAG, "Sending mock serial frame #%u", counter);
        process_frame_buffer(&parser_config, mock_frame, frame_len);

        counter++;
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
