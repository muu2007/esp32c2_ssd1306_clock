const char* weekofday2曜日(int wday) {
    switch (wday) {
        case 0: return "Sun"; //"日";
        case 1: return "Mon"; //"月";
        case 2: return "Tue"; //"火";
        case 3: return "Wed"; //"水";
        case 4: return "Thu"; //"木";
        case 5: return "Fri"; //"金";
        case 6: return "Sat"; //"土";
        default: return "-";
    }
}

const char* WeatherCode2天気(int code) {
    switch (code) {
        case 0: return "Sunny";//"快晴";
        case 1: return "Sunny";//;// "晴";
        case 2: return "Sunny";//"晴一部曇";
        case 3: return "Cloudy";//"曇";
        case 45: return "Fog";//"霧";
        case 48: return "Fog";//"霜霧";
        case 51: return "Drizzle";//"弱い霧雨";
        case 53: return "Drizzle";//"霧雨";
        case 55: return "Drizzle";//"強い霧雨";
        case 56: return "Drizzle";//"弱い着氷性の霧雨";
        case 57: return "Drizzle";//"強い着氷性の霧雨";
        case 61: return "Rainy";//"小雨";
        case 63: return "Rainy";//"雨";
        case 65: return "Rainy";//"大雨";
        case 66: return "Rainy";//"弱い着氷性の雨";
        case 67: return "Rainy";//"強い着氷性の雨";
        case 71: return "Snowy";//"小雪";
        case 73: return "Snowy";//"雪";
        case 75: return "Snowy";//"大雪";
        case 77: return "Snow";//"雪粒";
        case 80: return "TmpRain";//"弱いにわか雨";
        case 81: return "TmpRain";//"にわか雨";
        case 82: return "TmpRain";//"強いにわか雨";
        case 85: return "TmpSnow";//"弱いにわか雪";
        case 86: return "TmpSnow";//"強いにわか雪";
        case 95: return "Thunder";//"雷雨";
        case 96: return "Thunder";//"弱いひょうを伴う雷雨";
        case 99: return "Thunder";//"強いひょうを伴う雷雨";
        default: return "Unkwon";//"不明";
    }
}
// 月齢は0.0~1.0で返るので29.53を掛ける
// 更新は15分毎
static int current_weathercode = -1;
static double current_temperature = 0.0;
static int current_humidity = 50;
static double current_wind_speed = 0.0;
static double daily_moon_phase = 0.0;
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "cJSON.h"

static char response_buffer[4096];
static int response_len = 0;

static esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {
        case HTTP_EVENT_ON_DATA:
            if (response_len + evt->data_len < 4096 - 1) {
                memcpy(response_buffer + response_len, evt->data, evt->data_len);
                response_len += evt->data_len;
                response_buffer[response_len] = '\0';
            } else {
                ESP_LOGW("HTTP", "Response buffer overflow");
            }
            break;
        case HTTP_EVENT_ERROR:
            ESP_LOGE("HTTP", "HTTP_EVENT_ERROR");
            break;
        default: break;
    }
    return ESP_OK;
}

static void getOpenMeteo()
{
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group, TIME_SYNCED_BIT, pdFALSE, pdFALSE, pdMS_TO_TICKS(8000));
	if (bits & TIME_SYNCED_BIT) {
        response_len = 0;
        memset(response_buffer, 0 ,sizeof(response_buffer));

        esp_http_client_config_t config = {
            // .url = "https://www.jma.jp/bosai/forecast/data/forecast/110000.json",
            .url = "https://api.open-meteo.com/v1/forecast?latitude=36.135&longitude=139.3901&current=weather_code,temperature_2m,relative_humidity_2m,wind_speed_10m&daily=moon_phase&timezone=Asia%2FTokyo",
            .timeout_ms = 15000,
            .event_handler = http_event_handler,
            .crt_bundle_attach = esp_crt_bundle_attach,
        };
        esp_http_client_handle_t client = esp_http_client_init(&config);
        esp_err_t err = esp_http_client_perform(client);

        if (err == ESP_OK) {
            int status = esp_http_client_get_status_code(client);
            ESP_LOGI("OpenMeteo", "HTTP status = %d len = %d", status, response_len);

            if (status == 200 && response_len > 0) {
                cJSON *root = cJSON_Parse(response_buffer);
                if (root == NULL) {
                    ESP_LOGE("JSON", "JSON Parse error");
                } else {
                    // cJSON *item1 = cJSON_GetArrayItem(root, 1);
                    // cJSON *msg = cJSON_GetObjectItemCaseSensitive(item1, "publishingOffice");
                    // if (cJSON_IsString(msg) && msg->valuestring != NULL) {
                    //     ESP_LOGI("JSON", "message: %s", msg->valuestring);
                    // }
                    cJSON *current = cJSON_GetObjectItemCaseSensitive(root, "current");
                    current_weathercode = cJSON_GetObjectItemCaseSensitive(current, "weather_code")->valueint;
                    current_temperature = cJSON_GetObjectItemCaseSensitive(current, "temperature_2m")->valuedouble;
                    current_humidity = cJSON_GetObjectItemCaseSensitive(current, "relative_humidity_2m")->valueint;
                    current_wind_speed = cJSON_GetObjectItemCaseSensitive(current, "wind_speed_10m")->valuedouble;
                    cJSON *daily = cJSON_GetObjectItemCaseSensitive(root, "daily");
                    cJSON *moon_phase = cJSON_GetObjectItemCaseSensitive(daily, "moon_phase");
                    daily_moon_phase = cJSON_GetArrayItem(moon_phase, 0)->valuedouble;

                    cJSON_Delete(root);
                }
            }
        }
        esp_http_client_cleanup(client);
    }
}

static const char* pref2県(const char* pref) {
    if (strcmp(pref, "北海道") == 0) return "Hokkaido";
    else if (strcmp(pref, "青森県") == 0) return "Aomori";
    else if (strcmp(pref, "岩手県") == 0) return "Iwate";
    else if (strcmp(pref, "宮城県") == 0) return "Miyagi";
    else if (strcmp(pref, "秋田県") == 0) return "Akita";
    else if (strcmp(pref, "山形県") == 0) return "Yamagata";
    else if (strcmp(pref, "福島県") == 0) return "Fukushima";
    else if (strcmp(pref, "茨城県") == 0) return "Ibaraki";
    else if (strcmp(pref, "栃木県") == 0) return "Tochigi";
    else if (strcmp(pref, "群馬県") == 0) return "Gunma";
    else if (strcmp(pref, "埼玉県") == 0) return "Saitama";
    else if (strcmp(pref, "千葉県") == 0) return "Chiba";
    else if (strcmp(pref, "東京都") == 0) return "Tokyo";
    else if (strcmp(pref, "神奈川県") == 0) return "Kanagawa";
    else if (strcmp(pref, "新潟県") == 0) return "Niigata";
    else if (strcmp(pref, "富山県") == 0) return "Toyama";
    else if (strcmp(pref, "石川県") == 0) return "Ishikawa";
    else if (strcmp(pref, "福井県") == 0) return "Fukui";
    else if (strcmp(pref, "山梨県") == 0) return "Yamanashi";
    else if (strcmp(pref, "長野県") == 0) return "Nagano";
    else if (strcmp(pref, "岐阜県") == 0) return "Gifu";
    else if (strcmp(pref, "静岡県") == 0) return "Shizuoka";
    else if (strcmp(pref, "愛知県") == 0) return "Aichi";
    else if (strcmp(pref, "三重県") == 0) return "Mie";
    else if (strcmp(pref, "滋賀県") == 0) return "Shiga";
    else if (strcmp(pref, "京都府") == 0) return "Kyoto";
    else if (strcmp(pref, "大阪府") == 0) return "Osaka";
    else if (strcmp(pref, "兵庫県") == 0) return "Hyogo";
    else if (strcmp(pref, "奈良県") == 0) return "Nara";
    else if (strcmp(pref, "和歌山県") == 0) return "Wakayama";
    else if (strcmp(pref, "鳥取県") == 0) return "Tottori";
    else if (strcmp(pref, "島根県") == 0) return "Shimane";
    else if (strcmp(pref, "岡山県") == 0) return "Okayama";
    else if (strcmp(pref, "広島県") == 0) return "Hiroshima";
    else if (strcmp(pref, "山口県") == 0) return "Yamaguchi";
    else if (strcmp(pref, "徳島県") == 0) return "Tokushima";
    else if (strcmp(pref, "香川県") == 0) return "Kagawa";
    else if (strcmp(pref, "愛媛県") == 0) return "Ehime";
    else if (strcmp(pref, "高知県") == 0) return "Kochi";
    else if (strcmp(pref, "福岡県") == 0) return "Fukuoka";
    else if (strcmp(pref, "佐賀県") == 0) return "Saga";
    else if (strcmp(pref, "長崎県") == 0) return "Nagasaki";
    else if (strcmp(pref, "熊本県") == 0) return "Kumamoto";
    else if (strcmp(pref, "大分県") == 0) return "Oita";
    else if (strcmp(pref, "宮崎県") == 0) return "Miyazaki";
    else if (strcmp(pref, "鹿児島県") == 0) return "Kagoshima";
    else if (strcmp(pref, "沖縄県") == 0) return "Okinawa";
    else return pref;
}

static double quake_magnitude = 0.0;
static const char* quake_pref = "";

static void getP2PQuake()
{
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group, TIME_SYNCED_BIT, pdFALSE, pdFALSE, pdMS_TO_TICKS(8000));
	if (bits & TIME_SYNCED_BIT) {
        esp_http_client_config_t config = {
            .url = /*buf,/*/"https://api.p2pquake.net/v2/history?codes=551&limit=1",
            .timeout_ms = 15000,
            .event_handler = http_event_handler,
            .crt_bundle_attach = esp_crt_bundle_attach,
        };
        esp_http_client_handle_t client = esp_http_client_init(&config);
            
        for (uint8_t i = 0; i < 5; i++) { // 適切なサイズのjsonが取れるまで繰り返す
            response_len = 0;
            memset(response_buffer, 0 ,sizeof(response_buffer));

            char buf[128];
            sprintf(buf, "https://api.p2pquake.net/v2/history?codes=551&limit=1&offset=%u", i);
            esp_http_client_set_url(client, buf);
            esp_err_t err = esp_http_client_perform(client);

            if (err == ESP_OK) {
                int status = esp_http_client_get_status_code(client);
                ESP_LOGI("P2PQuake", "HTTP status = %d len = %d", status, response_len);

                if (status == 200 && response_len > 0) {
                    cJSON *root = cJSON_Parse(response_buffer);
                    if (root == NULL) {
                        ESP_LOGE("JSON", "JSON Parse error");
                    } else {
                        cJSON *item0 = cJSON_GetArrayItem(root, 0);
                        quake_magnitude = cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(item0, "earthquake"), "hypocenter"), "magnitude")->valuedouble;
                        quake_pref = pref2県(cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(item0, "points"), 0), "pref")->valuestring); // 文字列は解放前に変換してしまう

                        cJSON_Delete(root);
                        break; // 取得できたら終了
                    }
                }
            }
            // esp_http_client_close(client);
        }
        esp_http_client_cleanup(client);
    }
}

#include "esp_https_ota.h"

static void getOTAVersion()
{
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group, TIME_SYNCED_BIT, pdFALSE, pdFALSE, pdMS_TO_TICKS(8000));
	if (bits & TIME_SYNCED_BIT) {
        esp_http_client_config_t config = {
            .url = "http://192.168.1.105:8000",
            .transport_type = HTTP_TRANSPORT_OVER_TCP,
            .timeout_ms = 15000,
            .event_handler = http_event_handler,
            // .crt_bundle_attach = esp_crt_bundle_attach,
        };
        esp_http_client_handle_t client = esp_http_client_init(&config);
            
        response_len = 0;
        memset(response_buffer, 0 ,sizeof(response_buffer));

        esp_http_client_set_url(client, "http://192.168.1.105:8000/ota_version.json");
        esp_err_t err = esp_http_client_perform(client);

        if (err == ESP_OK) {
            int status = esp_http_client_get_status_code(client);
            ESP_LOGI("OTA", "HTTP status = %d len = %d", status, response_len);

            if (status == 200 && response_len > 0) {
                cJSON *root = cJSON_Parse(response_buffer);
                if (root == NULL) {
                    ESP_LOGE("JSON", "JSON Parse error");
                } else {
                    double ota_version = cJSON_GetObjectItemCaseSensitive(root, "version")->valueint;
                    ESP_LOGI("OTA", "OTA version = %f", ota_version);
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
            .url = "http://192.168.1.105/24/i2c_oled.bin",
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