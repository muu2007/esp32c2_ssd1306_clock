#include <stdio.h>
#include <unistd.h>
#include <sys/param.h>
#include "esp_err.h"
#include "esp_log.h"
#include <sys/lock.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "nvsSerialize.h"
#include "wifiREST.h"
#include "OpenMeteo.h"
// #include "ssd1306LVGL.h"
#include "SSD1306.h"
#include "adore.h"
#include "buzzer.h"
#include "autosleep.h"

/////////////////////////////////////////////////////////////////////////////// tasks
// static TaskHandle_t task1_handle;
static SemaphoreHandle_t xMutex;

// 15分毎
void openMeteo_task(void* p)
{
    while (true) {
        if (xSemaphoreTake(xMutex, portMAX_DELAY) == pdTRUE) { // httpsリソースの排他制御
            ESP_LOGI("OpenMeteo", "Fetching OpenMeteo data...");
            getOpenMeteo();
            xSemaphoreGive(xMutex);
        }
        UBaseType_t high_water_mark = uxTaskGetStackHighWaterMark(NULL);
        ESP_LOGI("OpenMeteo", "残りスタックサイズ: %u", high_water_mark);
        vTaskDelay(15 * 60 * 1000 / portTICK_PERIOD_MS);
    }
}

static void checkOTAVersion();

// 1分毎
void p2pquake_task(void* p)
{
    while (true) {
        if (xSemaphoreTake(xMutex, portMAX_DELAY) == pdTRUE) {
            ESP_LOGI("P2PQuake", "Fetching P2PQuake data...");
            // getP2PQuake();
            checkOTAVersion();
            xSemaphoreGive(xMutex);
        }
        UBaseType_t high_water_mark = uxTaskGetStackHighWaterMark(NULL);
        ESP_LOGI("P2PQuake", "残りスタックサイズ: %u", high_water_mark);
        vTaskDelay(1 * 60 * 1000 / portTICK_PERIOD_MS);
    }
}

/////////////////////////////////////////////////////////////////////////////// main
static void (*update)(/*TickType_t**/) = NULL; // 状態をupdate関数で表す
static TaskHandle_t main_task_handle = NULL;


static void updateClock(/*TickType_t *previoustime*/) {
    memset(ssd1306_canvas + 1, 0, 1024); // clear
    time_t now; time(&now);
    struct tm timeinfo; localtime_r(&now, &timeinfo);
    char buf[22];
    // strftime(buf, sizeof(buf), "%Y %m %d(%a)", &timeinfo);
    sprintf(buf, "%4u %02u %02u(%s) %4.1f", (uint16_t)(timeinfo.tm_year + 1900), (uint8_t)(timeinfo.tm_mon + 1), (uint8_t)(timeinfo.tm_mday), weekofday2曜日(timeinfo.tm_wday), daily_moon_phase * 29.53);
    SSD1306_print(0, 0, (const uint8_t*)buf);
    strftime(buf, sizeof(buf), "%H:%M:%S", &timeinfo);
    // ESP_LOGI("TIME", "now: %s", buf);
    SSD1306_print2x3(16, 2, (const uint8_t*)buf, 0);
    SSD1306_print2x3(16, 3, (const uint8_t*)buf, 1);
    SSD1306_print2x3(16, 4, (const uint8_t*)buf, 2);
    sprintf(buf, "%s %4.1f'C %2u %%", WeatherCode2天気(current_weathercode), current_temperature, current_humidity);
    SSD1306_print(0, 6, (const uint8_t*)buf);
    sprintf(buf, "%s M%3.1f", quake_pref, quake_magnitude);
    SSD1306_print(0, 7, (const uint8_t*)buf);
    ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000)); // taskのpriorityが0だと、描画が遅い。-> 1にしたらそうではなくなった

    // vTaskDelayUntil(previoustime, pdMS_TO_TICKS(1000)); // 1秒ごと
}

static void updateずんだもん(/*TickType_t *previoustime*/) {
    beep(2000, 150);
    // drawZundamon();
    drawAdore();
    memset(ssd1306_canvas + 1, 0, 1024);
    update = updateClock;
    // xTaskNotifyGive(main_task_handle); // ずんだもん表示後、すぐに時計表示に戻す
}


static void buttonAction()
{
    update = updateずんだもん;
    xTaskNotifyGive(main_task_handle); // ボタン押下で、すぐにずんだもん表示に切り替える
    ESP_LOGI("BUTTON", "Button pressed!");
}

#include "OTA.h"

// メインタスクは、優先度1で、スタックサイズは3584b(変更可)、core0で実行される
void app_main(void)
{
   	setenv("TZ", "JST-9", 1); tzset();
    I2C_init();
    check_mac();
    SSD1306_init();
    memset(ssd1306_canvas + 1, 0, 1024);
    beep_init();
    nvs_init();
    wifi_init_sta();
    // wifi_scan_guest_and_init_sta(); // 0個になってしまう
    sync_ntp();
    OTA_self_test();
    readOTAVersion();

    xMutex = xSemaphoreCreateMutex();
    xTaskCreate(openMeteo_task, "openMeteo_task", 6 * 1024, NULL, 0, NULL); // 4kbほどで行ける
    xTaskCreate(p2pquake_task, "p2pquake_task", 8 * 1024, NULL, 0, NULL);
    autosleep_init(buttonAction);

    TickType_t previoustime = xTaskGetTickCount();
    update = updateClock;
    main_task_handle = xTaskGetCurrentTaskHandle();
    while (true) {
        update(/*&previoustime*/); // ~~内部でdelayが入っているので、ここではdelayしない~~
        vTaskDelayUntil(&previoustime, pdMS_TO_TICKS(1000)); // 1秒ごと
    }
}
