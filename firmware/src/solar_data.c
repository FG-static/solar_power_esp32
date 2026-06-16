#include "solar_data.h"

#include "app_config.h"
#include "esp_log.h"

#include <stdio.h>
#include <string.h>

static const char *TAG = "solar_data";

/*
 * 保存原始有效载荷。
 *
 * 当前协议未确定，所以先把 payload 当作可显示文本保存。
 * 如果后续 payload 是二进制数据，这里需要改成十六进制字符串或专门字段解析。
 */
static void copy_raw_payload(
    const uint8_t *payload, 
    size_t payload_len, 
    char *out, 
    size_t out_len
) {

    if (out_len == 0)
        return;

    size_t copy_len = payload_len;
    if (copy_len > out_len - 1)
        copy_len = out_len - 1;

    memcpy(out, payload, copy_len);
    out[copy_len] = '\0';
}

/*
 * 从逗号分隔的字符串中提取第 index 个字段。
 *
 * 示例：
 *   输入 src = "12.3,0.45,5.53,100.0,32.5"
 *   extract_field(src, 0, out, 16) → out = "12.3"
 *   extract_field(src, 1, out, 16) → out = "0.45"
 *   extract_field(src, 4, out, 16) → out = "32.5"
 *
 * 返回：
 * - true：成功提取。
 * - false：字段不存在或为空。
 */
static bool extract_field(
    const char *src, 
    int index, 
    char *out, 
    size_t out_len
) {

    if (src == NULL || out == NULL || out_len == 0)
        return false;

    const char *start = src;

    for (int i = 0; i < index; ++ i) {

        start = strchr(start, ',');
        if (start == NULL)
            return false;
        start += 1; /* 跳过逗号 */
    }

    /* 找到当前字段的结尾（下一个逗号或字符串末尾）。 */
    const char *end = strchr(start, ',');
    size_t field_len;

    if (end == NULL)
        field_len = strlen(start);
    else
        field_len = (size_t)(end - start);

    if (field_len == 0)
        return false;

    /* 截断防止溢出，留一位给 '\0'。 */
    if (field_len > out_len - 1)
        field_len = out_len - 1;

    memcpy(out, start, field_len);
    out[field_len] = '\0';
    return true;
}

// 转换串口数据为结构化业务数据
void solar_data_from_payload(
    const uint8_t *payload, 
    size_t payload_len, 
    solar_data_t *out_data
) {

    if (out_data == NULL)
        return;

    memset(out_data, 0, sizeof(*out_data));

    /* device_id 来自全局配置，用于后端区分不同 ESP32 设备。 */
    snprintf(out_data->device_id, sizeof(out_data->device_id), "%s", APP_DEVICE_ID);

    /* raw 保留原始数据，便于小程序先展示，也便于后续对照调试协议。 */
    copy_raw_payload(payload, payload_len, out_data->raw, sizeof(out_data->raw));

    /*
     * 按逗号分隔解析业务字段。
     * 预期格式：电压,电流,功率,电量,温度
     * 示例："12.3,0.45,5.53,100.0,32.5"
     */
    const char *raw = out_data->raw;

    if (!extract_field(raw, 0, out_data->voltage, sizeof(out_data->voltage)))
        ESP_LOGW(TAG, "Failed to parse voltage from payload");
    if (!extract_field(raw, 1, out_data->current, sizeof(out_data->current)))
        ESP_LOGW(TAG, "Failed to parse current from payload");
    if (!extract_field(raw, 2, out_data->power, sizeof(out_data->power)))
        ESP_LOGW(TAG, "Failed to parse power from payload");
    if (!extract_field(raw, 3, out_data->energy, sizeof(out_data->energy)))
        ESP_LOGW(TAG, "Failed to parse energy from payload");
    if (!extract_field(raw, 4, out_data->temperature, sizeof(out_data->temperature)))
        ESP_LOGW(TAG, "Failed to parse temperature from payload");

    ESP_LOGI(TAG, "Parsed data: V=%s, I=%s, P=%s, E=%s, T=%s",
             out_data->voltage[0] ? out_data->voltage : "-",
             out_data->current[0] ? out_data->current : "-",
             out_data->power[0]   ? out_data->power   : "-",
             out_data->energy[0]  ? out_data->energy  : "-",
             out_data->temperature[0] ? out_data->temperature : "-");
}
