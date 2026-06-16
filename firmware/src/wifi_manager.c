#include "wifi_manager.h"

#include "app_config.h"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "nvs_flash.h"

#include <string.h>

static const char *TAG = "wifi_manager";

static EventGroupHandle_t s_wifi_event_group; // 事件组句柄，通知主函数是否连上
static int s_retry_count = 0;

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1
#define WIFI_MAX_RETRY     10

static void wifi_event_handler(
    void *arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void *event_data
) { // wifi 发生事件函数

    (void)arg;
    (void)event_data;

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {

        esp_wifi_connect(); // STA 启动，开始连接路由器
        ESP_LOGI(TAG, "Wi-Fi station started, connecting to '%s'", APP_WIFI_SSID);
        return;
    }

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) { // 重试

        if (s_retry_count < WIFI_MAX_RETRY) {

            s_retry_count ++;
            esp_wifi_connect();
            ESP_LOGW(TAG, "Wi-Fi disconnected, retry %d/%d", s_retry_count, WIFI_MAX_RETRY);
        } else {

            xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
            ESP_LOGE(TAG, "Wi-Fi connection failed after %d retries", WIFI_MAX_RETRY);
        }
        return;
    }

    if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {

        const ip_event_got_ip_t *event = (const ip_event_got_ip_t *)event_data;
        s_retry_count = 0;
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
        ESP_LOGI(
            TAG,
            "Wi-Fi connected, IP=" IPSTR,
            IP2STR(&event->ip_info.ip)
        );
    }
}

static esp_err_t wifi_prepare_nvs(void) { // NVS 初始化，用于保存内部校准数据

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {

        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    return err;
}

int wifi_manager_connect(void) { // 主连接函数

    if (strlen(APP_WIFI_SSID) == 0) { // 检查 SSID

        ESP_LOGE(TAG, "APP_WIFI_SSID is empty");
        return -1;
    }

    // 初始化底层组件
    ESP_ERROR_CHECK(wifi_prepare_nvs());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    s_wifi_event_group = xEventGroupCreate(); // 创建事件组
    if (s_wifi_event_group == NULL) {

        ESP_LOGE(TAG, "Failed to create Wi-Fi event group");
        return -1;
    }

    // 接下来是注册事件回调
    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;

    ESP_ERROR_CHECK(
        esp_event_handler_instance_register(
            WIFI_EVENT,
            ESP_EVENT_ANY_ID,
            &wifi_event_handler,
            NULL,
            &instance_any_id
        )
    );

    ESP_ERROR_CHECK(
        esp_event_handler_instance_register(
            IP_EVENT,
            IP_EVENT_STA_GOT_IP,
            &wifi_event_handler,
            NULL,
            &instance_got_ip
        )
    ); 

    // 配置 SSID 和密码
    wifi_config_t wifi_config = {
        .sta = {
            .threshold.authmode = WIFI_AUTH_WPA2_PSK, // 最低认证模式 WPA2
            .pmf_cfg = {
                .capable = true,
                .required = false
            }
        }
    };

    strncpy((char *)wifi_config.sta.ssid, APP_WIFI_SSID, sizeof(wifi_config.sta.ssid) - 1);
    strncpy((char *)wifi_config.sta.password, APP_WIFI_PASSWORD, sizeof(wifi_config.sta.password) - 1);

    // 启动 wifi
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    // 阻塞等待结果
    EventBits_t bits = xEventGroupWaitBits(
        s_wifi_event_group,
        WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
        pdFALSE,
        pdFALSE,
        pdMS_TO_TICKS(20000)
    );

    esp_event_handler_instance_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, instance_got_ip);
    esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, instance_any_id);

    if (bits & WIFI_CONNECTED_BIT) {

        ESP_LOGI(TAG, "Connected to Wi-Fi hotspot '%s'", APP_WIFI_SSID);
        vEventGroupDelete(s_wifi_event_group);
        s_wifi_event_group = NULL;
        return 0;
    }

    if (bits & WIFI_FAIL_BIT)
        ESP_LOGE(TAG, "Failed to connect to Wi-Fi hotspot '%s'", APP_WIFI_SSID);
    else
        ESP_LOGE(TAG, "Timed out while connecting to Wi-Fi hotspot '%s'", APP_WIFI_SSID);

    vEventGroupDelete(s_wifi_event_group);
    s_wifi_event_group = NULL;
    return -1;
}
