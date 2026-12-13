#include <time.h>
#include <sys/time.h>
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_sntp.h"

#define WIFI_SSID      "TP-Link_Guest_9AFC"
#define WIFI_PASS      ""


// イベントグループ用のビット定義
static EventGroupHandle_t s_wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0
#define TIME_SYNCED_BIT    BIT1


// Wi-Fiイベントハンドラ
static void event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI("WIFI", "Disconnected from Wi-Fi");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI("WIFI", "Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

// Wi-Fi初期化
void wifi_init_sta(void)
{
    s_wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, &instance_got_ip));

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
	// esp_wifi_set_max_tx_power(50); // 出力を制限したが、電流が上回ってしまってリセットがかかる-->電解コンデンサを付けた

	ESP_LOGI("WIFI", "wifi_init_sta finished. Waiting for connection...");
}


// スキャンした最大AP数
#define DEFAULT_SCAN_LIST_SIZE 20

void wifi_scan_guest_and_init_sta(void)
{
    s_wifi_event_group = xEventGroupCreate();

    // 2. TCP/IPスタックとイベントループの初期化
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    // 3. Wi-Fiのデフォルト設定とSTAモード起動
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    vTaskDelay(pdMS_TO_TICKS(1000)); // 少し待つ

    esp_wifi_scan_start(NULL, true);

    // 5. 見つかったAP数の取得とリストの確保
    uint16_t number = DEFAULT_SCAN_LIST_SIZE;
    wifi_ap_record_t ap_info[DEFAULT_SCAN_LIST_SIZE]; memset(ap_info, 0, sizeof(ap_info));
    uint16_t ap_count = 0;

    ESP_ERROR_CHECK(esp_wifi_scan_get_ap_records(&number, ap_info));
    ESP_ERROR_CHECK(esp_wifi_scan_get_ap_num(&ap_count));
    ESP_LOGI("WIFI", "合計 %u 個のネットワークが見つかりました", ap_count);

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, &instance_got_ip));

    // 6. 結果の解析とゲストポート判定
    for (int i = 0; (i < DEFAULT_SCAN_LIST_SIZE) && (i < ap_count); i++) {
        char *ssid = (char *)ap_info[i].ssid;
        // SSIDに "guest", "Guest", "-G" などが含まれるかチェック
        // bool is_guest = (strstr(ssid, "guest") != NULL || strstr(ssid, "Guest") != NULL || strstr(ssid, "GUEST") != NULL || strstr(ssid, "-G") != NULL);
        // パスワードなし（オープン）かどうかの判定
        bool is_open = (ap_info[i].authmode == WIFI_AUTH_OPEN);
        ESP_LOGI("WIFI", "[%d] SSID: %-25s | RSSI: %d | %s %s", i + 1, ssid, ap_info[i].rssi, is_open ? "[オープン]" : "[暗号化]");
        if (is_open) {
            wifi_config_t wifi_config; memcpy(wifi_config.sta.ssid, ap_info[i].ssid, 32);
            ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
            ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
            ESP_ERROR_CHECK(esp_wifi_start());
            break;
        }
    }
}


// Wi-Fi停止関数
void stop_wifi_and_deinit(void)
{
    ESP_LOGI("WIFI", "Stopping Wi-Fi to save power...");
    esp_wifi_disconnect();
    esp_wifi_stop();
    esp_wifi_deinit();
    ESP_LOGI("WIFI", "Wi-Fi successfully turned off.");
}


// NTP同期が完了したときに呼ばれるコールバック関数
void time_sync_notification_cb(struct timeval *tv)
{
    ESP_LOGI("NTP", "Notification of time sync event");
    // 同期完了フラグをセット
    xEventGroupSetBits(s_wifi_event_group, TIME_SYNCED_BIT);
}

void sync_ntp(void)
{
	// 2. Wi-Fi接続を待つ
	EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group, WIFI_CONNECTED_BIT, pdFALSE, pdFALSE, pdMS_TO_TICKS(8000)); //portMAX_DELAY);
	if (bits & WIFI_CONNECTED_BIT) {
		ESP_LOGI("WIFI_NTP", "Connected! Initializing SNTP...");

		// 3. SNTPの初期化と設定
		esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
		esp_sntp_setservername(0, "pool.ntp.org"); // NTPサーバーの指定

		// コールバック関数を登録（これによって同期の瞬間がわかる）
		sntp_set_time_sync_notification_cb(time_sync_notification_cb);

		esp_sntp_init();

		// 4. NTPの同期完了を待つ
		ESP_LOGI("WIFI_NTP", "Waiting for NTP time sync...");
		xEventGroupWaitBits(s_wifi_event_group, TIME_SYNCED_BIT, pdFALSE, pdFALSE, portMAX_DELAY);

		// 5. 【目的の処理】同期完了したので、すぐWi-FiをOFFにする
		// esp_sntp_stop(); // 1時間毎のNTPクライアントの定期タスクも停止
		// wifi_stop_and_deinit();
	}
}

// void print_clock(void)
// {
// 	if (xEventGroupGetBits(s_wifi_event_group) & TIME_SYNCED_BIT) {
// 		time_t now;
// 		struct tm timeinfo;
// 		time(&now);
// 		localtime_r(&now, &timeinfo);

// 		char strftime_buf[64];
// 		strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);
// 		ESP_LOGI("NTP", "The current date/time in Japan is: %s", strftime_buf);
// 	}
// }

#include "esp_mac.h"

static void check_mac(void)
{
    uint8_t mac[6];

    // Wi-Fi STA（ステーション）用のMACアドレスを取得
    esp_err_t ret = esp_read_mac(mac, ESP_MAC_WIFI_STA);

    if (ret == ESP_OK) {
        ESP_LOGI("WIFI", "STA MAC Address: %02X:%02X:%02X:%02X:%02X:%02X",
                 mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    } else {
        ESP_LOGE("WIFI", "Failed to read MAC address");
    }
}
