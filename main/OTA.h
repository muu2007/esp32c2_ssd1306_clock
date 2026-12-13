#include "esp_https_ota.h"
#include "esp_ota_ops.h"

static int32_t ota_version = 0;

static void readOTAVersion()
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

static void writeOTAVersion()
{
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open("storage", NVS_READWRITE, &my_handle);
    if (err != ESP_OK) return;
    nvs_set_i32(my_handle, "ota_version", ota_version);
    nvs_commit(my_handle);
    nvs_close(my_handle);
}

static void runOTA()
{
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group, TIME_SYNCED_BIT, pdFALSE, pdFALSE, pdMS_TO_TICKS(8000));
	if (bits & TIME_SYNCED_BIT) {
    
        memset(ssd1306_canvas + 1, 0, 1024); // clear
        SSD1306_print(16, 2, (const uint8_t*)"updating..");
        ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));

        esp_http_client_config_t config = {
            .url = "https://github.com/muu2007/esp32c2_ssd1306_clock/releases/latest/download/i2c_oled.bin",
            .timeout_ms = 15000,
            .buffer_size = 4096,
            .buffer_size_tx = 2048,
            .event_handler = http_event_handler,
            .crt_bundle_attach = esp_crt_bundle_attach,
        };
        esp_https_ota_config_t ota_config = {
            .http_config = &config,
        };
        esp_err_t ret = esp_https_ota(&ota_config);
        if (ret == ESP_OK) {
            ESP_LOGI("OTA", "OTA update successful, restarting...");
            writeOTAVersion();
            esp_restart();
        } else {
            ESP_LOGE("OTA", "OTA update failed, error: %s", esp_err_to_name(ret));
        }
        // update = updateClock;
    }
}

// githubのtlsは4kbでは足りなかった。8kbにした
static void checkOTAVersion()
{
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group, TIME_SYNCED_BIT, pdFALSE, pdFALSE, pdMS_TO_TICKS(8000));
	if (bits & TIME_SYNCED_BIT) {
        esp_http_client_config_t config = {
            .url = "https://raw.githubusercontent.com/muu2007/esp32c2_ssd1306_clock", //ブラウザで閲覧するパスとは別
            // .transport_type = HTTP_TRANSPORT_OVER_TCP,
            .timeout_ms = 15000,
            .buffer_size = 4096,
            .buffer_size_tx = 2048,
            .event_handler = http_event_handler,
            .crt_bundle_attach = esp_crt_bundle_attach,
        };
        esp_http_client_handle_t client = esp_http_client_init(&config);
            
        response_len = 0;
        memset(response_buffer, 0 ,sizeof(response_buffer));

        esp_http_client_set_url(client, "https://raw.githubusercontent.com/muu2007/esp32c2_ssd1306_clock/refs/heads/main/ota_version.json");
        esp_err_t err = esp_http_client_perform(client);
        int32_t new_version = 0;

        if (err == ESP_OK) {
            int status = esp_http_client_get_status_code(client);
            ESP_LOGI("OTA", "HTTP status = %d len = %d", status, response_len);

            if (status == 200 && response_len > 0) {
                cJSON *root = cJSON_Parse(response_buffer);
                if (root == NULL) {
                    ESP_LOGE("JSON", "JSON Parse error");
                } else {
                    int32_t new_version = cJSON_GetObjectItemCaseSensitive(root, "version")->valueint;
                    ESP_LOGI("OTA", "OTA version = %d new = %d", ota_version, new_version);
                    // if (ota_version < new_version) {
                    //     update = runOTA;
                    //     ota_version = new_version;
                    // }
                    cJSON_Delete(root);
                }
            }
        }
        esp_http_client_cleanup(client);

        if (ota_version < new_version) {
            ota_version = new_version;
            runOTA();
        }

    }
}


static void OTA_self_test()
{
    const esp_partition_t *running = esp_ota_get_running_partition();
    esp_ota_img_states_t ota_state;
    if (esp_ota_get_state_partition(running, &ota_state) == ESP_OK) {
        if (ota_state == ESP_OTA_IMG_PENDING_VERIFY) {
            if (1) {
                /* When self-test was passed */
                printf("Self test was passed\n");
                esp_ota_mark_app_valid_cancel_rollback();
            }
            else {
                /* When self-test was failed */
                printf("Self test was failed !!!!!\n");
                printf("Will be rollback & reboot !!!!!\n\n");
                vTaskDelay(5000 / portTICK_PERIOD_MS);
                esp_ota_mark_app_invalid_rollback_and_reboot();
            }
        }
    }
}
