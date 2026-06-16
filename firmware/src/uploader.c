#include "uploader.h"

#include "app_config.h"

#include "esp_http_client.h"
#include "esp_log.h"

#include <stdio.h>
#include <string.h>

static const char *TAG = "uploader";

typedef struct {
    /* 保存服务器响应体，便于串口日志里直接看返回内容。 */
    char body[256];
    size_t used;
} http_response_buffer_t;

/*
 * HTTP 事件回调。
 *
 * 这里只关心响应体数据，把它拼到本地缓冲区里用于调试输出。
 */
static esp_err_t http_event_handler(esp_http_client_event_t *evt) {

    http_response_buffer_t *buffer = (http_response_buffer_t *)evt->user_data;

    if (evt->event_id != HTTP_EVENT_ON_DATA || buffer == NULL || evt->data == NULL || evt->data_len <= 0)
        return ESP_OK;

    size_t copy_len = (size_t)evt->data_len;
    size_t remaining = sizeof(buffer->body) - buffer->used - 1;
    if (copy_len > remaining)
        copy_len = remaining;

    if (copy_len > 0) {

        memcpy(buffer->body + buffer->used, evt->data, copy_len);
        buffer->used += copy_len;
        buffer->body[buffer->used] = '\0';
    }

    return ESP_OK;
}

/*
 * 将解析后的业务字段组装成后端需要的 JSON 请求体。
 */
static int build_json_body(
    const solar_data_t *data, 
    char *out, 
    size_t out_len
) {

    int written = snprintf(
        out,
        out_len,
        "{"
        "\"deviceId\":\"%s\","
        "\"secret\":\"%s\","
        "\"data\":{"
        "\"voltage\":\"%s\","
        "\"current\":\"%s\","
        "\"power\":\"%s\","
        "\"energy\":\"%s\","
        "\"temperature\":\"%s\","
        "\"raw\":\"%s\""
        "}"
        "}",
        data->device_id,
        APP_DEVICE_SECRET,
        data->voltage,
        data->current,
        data->power,
        data->energy,
        data->temperature,
        data->raw
    );

    if (written < 0 || (size_t)written >= out_len)
        return -1;

    return written;
}

int uploader_send(const solar_data_t *data) {

    if (data == NULL) {

        ESP_LOGE(TAG, "uploader_send called with NULL data");
        return -1;
    }

    if (strlen(APP_UPLOAD_URL) == 0) {

        ESP_LOGE(TAG, "APP_UPLOAD_URL is empty");
        return -1;
    }

    char request_body[512];
    if (build_json_body(data, request_body, sizeof(request_body)) < 0) {

        ESP_LOGE(TAG, "Failed to build upload JSON body");
        return -1;
    }

    http_response_buffer_t response_buffer = { 0 };

    /* 配置 HTTP 客户端，请求目标就是 APP_UPLOAD_URL。 */
    esp_http_client_config_t config = {
        .url = APP_UPLOAD_URL,
        .method = HTTP_METHOD_POST,
        .timeout_ms = 10000,
        .event_handler = http_event_handler,
        .user_data = &response_buffer,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {

        ESP_LOGE(TAG, "Failed to initialize HTTP client");
        return -1;
    }

    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_post_field(client, request_body, (int)strlen(request_body)); // 构建 HTTP 请求体

    ESP_LOGI(TAG, "Uploading to %s", APP_UPLOAD_URL);
    ESP_LOGI(TAG, "Request body: %s", request_body);

    /* 同步发送 POST 请求，并等待服务器返回。POST 是一个存数据方法 */
    esp_err_t err = esp_http_client_perform(client);
    if (err != ESP_OK) {

        ESP_LOGE(TAG, "HTTP POST failed: %s", esp_err_to_name(err));
        esp_http_client_cleanup(client);
        return -1;
    }

    int status_code = esp_http_client_get_status_code(client);
    int content_length = esp_http_client_get_content_length(client);

    ESP_LOGI(TAG, "HTTP POST status=%d, content_length=%d", status_code, content_length);
    if (response_buffer.used > 0)
        ESP_LOGI(TAG, "Response body: %s", response_buffer.body);

    esp_http_client_cleanup(client);

    if (status_code < 200 || status_code >= 300) {
        
        ESP_LOGE(TAG, "Upload rejected by server, status=%d", status_code);
        return -1;
    }

    return 0;
}
