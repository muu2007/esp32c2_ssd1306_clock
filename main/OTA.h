#include "esp_https_ota.h"

static int32_t ota_version = 0;

static void getOTAVersion()
{
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open("storage", NVS_READWRITE, &my_handle);
    if (err != ESP_OK) return;
    err = nvs_get_i32(my_handle, "ota_version", &ota_version);
    // if (err == ESP_OK) {
    //     printf("Read value: %ld\n", ota_version);
    // }
    nvs_close(my_handle);
}

static void setOTAVersion(int version)
{
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open("storage", NVS_READWRITE, &my_handle);
    if (err != ESP_OK) return;
    nvs_set_i32(my_handle, "ota_version", version);
    nvs_commit(my_handle);
    nvs_close(my_handle);
}

static void checkOTAVersion()
{
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group, TIME_SYNCED_BIT, pdFALSE, pdFALSE, pdMS_TO_TICKS(8000));
	if (bits & TIME_SYNCED_BIT) {
        esp_http_client_config_t config = {
            .url = "https://github.com/muu2007/esp32c2_ssd1306_clock",
            .transport_type = HTTP_TRANSPORT_OVER_TCP,
            .timeout_ms = 15000,
            .event_handler = http_event_handler,
            // .crt_bundle_attach = esp_crt_bundle_attach,
        };
        esp_http_client_handle_t client = esp_http_client_init(&config);
            
        response_len = 0;
        memset(response_buffer, 0 ,sizeof(response_buffer));

        esp_http_client_set_url(client, "https://api.github.com/repos/muu2007/esp32c2_ssd1306_clock/contents/ota_version.json");
        esp_err_t err = esp_http_client_perform(client);

        if (err == ESP_OK) {
            int status = esp_http_client_get_status_code(client);
            ESP_LOGI("OTA", "HTTP status = %d len = %d", status, response_len);

            if (status == 200 && response_len > 0) {
                cJSON *root = cJSON_Parse(response_buffer);
                if (root == NULL) {
                    ESP_LOGE("JSON", "JSON Parse error");
                } else {
                    ota_version = cJSON_GetObjectItemCaseSensitive(root, "version")->valueint;
                    ESP_LOGI("OTA", "OTA version = %d", ota_version);
                    cJSON_Delete(root);
                }
            }
        }
        esp_http_client_cleanup(client);
    }
}

static void runOTA()
{
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group, TIME_SYNCED_BIT, pdFALSE, pdFALSE, pdMS_TO_TICKS(8000));
	if (bits & TIME_SYNCED_BIT) {
        esp_http_client_config_t config = {
            .url = "https://github.com/muu2007/esp32c2_ssd1306_clock/contents/build/i2c_oled.bin",
            .timeout_ms = 15000,
            .event_handler = http_event_handler,
            .crt_bundle_attach = esp_crt_bundle_attach,
        };
        esp_https_ota_config_t ota_config = {
            .http_config = &config,
        };
        esp_err_t ret = esp_https_ota(&ota_config);
        if (ret == ESP_OK) {
            ESP_LOGI("OTA", "OTA update successful, restarting...");
            esp_restart();
        } else {
            ESP_LOGE("OTA", "OTA update failed, error: %s", esp_err_to_name(ret));
        }
    }
}