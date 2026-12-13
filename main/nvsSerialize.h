#include "nvs_flash.h"
#include "nvs.h"

// NVSの初期化 (Wi-Fiの動作に必須)
void nvs_init(void)
{
	esp_err_t ret = nvs_flash_init();
	if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
		ESP_ERROR_CHECK(nvs_flash_erase());
		ret = nvs_flash_init();
	}
	ESP_ERROR_CHECK(ret);
}

// void loadSettings(void)
// {
//     // ネームスペース "settings" を 読み書きモード (NVS_READWRITE) で開く
//     esp_err_t err = nvs_open("setting", NVS_READWRITE, &g_settings);
//     if (err != ESP_OK) {
//         ESP_LOGE("NVS", "Error (%s) opening NVS handle!", esp_err_to_name(err));
//         return;
//     }

//     err = nvs_get_u8(g_settings, "timer_vol", &timer_vol);
//     switch (err) {
//         case ESP_OK:
//             // ESP_LOGI("NVS", "Done. Restart counter = %ld", restart_counter);
//             break;
//         case ESP_ERR_NVS_NOT_FOUND:
//             ESP_LOGI("NVS", "The value is not initialized yet!");
//             break;
//         default:
//             ESP_LOGE("NVS", "Error (%s) reading restart counter!", esp_err_to_name(err));
//     }
//     err = nvs_get_u8(g_settings, "music_vol", &music_vol);
//     err = nvs_get_u8(g_settings, "album_id", &album_id);
//     err = nvs_get_u8(g_settings, "song_id", &song_id);
// }

// 書き込み
// err = nvs_set_i32(g_settings, "restart_con", restart_counter);
// if (err != ESP_OK) ESP_LOGE("NVS", "Failed to write string!");
// err = nvs_commit(g_settings);
// if (err != ESP_OK) ESP_LOGE("NVS", "Failed to commit NVS!");
