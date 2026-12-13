#include "driver/gpio.h"
// #include "soc/gpio_reg.h" まとめて読む・書く時


// void inputTask(void* p)
// {
//     uint32_t prev_state = 0xffffffff;
//     uint32_t curr_state = 0xffffffff;

//     while (true) {
//         curr_state = REG_READ(GPIO_IN_REG);

//         // 前回High、今回Lowなら「押された瞬間（立ち下がりエッジ）」と判定
//         if ((prev_state & 0b1) == 0 && (curr_state & 0b1) != 0) {
//             // 他のタスクへ通知（QueueやTask Notificationを使用）
//             // xTaskNotifyGive(task1_handle);
//             drawずんだもん();
//         }

//         prev_state = curr_state;
//         vTaskDelay(20 / portTICK_PERIOD_MS);
//     }
// }

#include "esp_pm.h"
#include "esp_sleep.h"

// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "driver/gpio.h"
// #include "esp_sleep.h"

#define BUTTON_GPIO  GPIO_NUM_0  // 使用するピン番号に変更

static TaskHandle_t button_task_handle = NULL;

// 割り込みハンドラ（IRAMに配置）
static void IRAM_ATTR gpio_isr_handler(void* arg)
{
    // Light-sleep復帰直後の連続割り込みを防ぐため一時的に無効化
    gpio_intr_disable(BUTTON_GPIO);

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    vTaskNotifyGiveFromISR(button_task_handle, &xHigherPriorityTaskWoken);
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

// スイッチ処理用タスク
static void button_task(void* action)
{
    while (1) {
        // 割り込みが来るまで無期限待機（この間Light-sleepが可能になる）
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        // チャタリング除去（デバウンス）用の短い待機
        // vTaskDelay(pdMS_TO_TICKS(50));

        // 実際に押されているか確認
        if (gpio_get_level(BUTTON_GPIO) == 1) {
            // --- ここにスイッチが押された時の処理を書く ---
            ((void (*)())action)();
            
            // ボタンが離されるまで待つ（離すまで次の割り込みを発生させないため）
            while (gpio_get_level(BUTTON_GPIO) == 1) {
                vTaskDelay(pdMS_TO_TICKS(20));
            }
            vTaskDelay(pdMS_TO_TICKS(50));
        }

        // 割り込みを再度有効化
        gpio_intr_enable(BUTTON_GPIO);
    }
}

static void autosleep_init(void (*action)())
{
    // delayでLight Sleepに入る
    esp_pm_config_t pm_config = {
        .max_freq_mhz = 120,        // 最大CPU周波数 (チップに合わせて変更)
        .min_freq_mhz = 26,         // 最小CPU周波数 (通常10MHz以上)
        .light_sleep_enable = true  // 自動Light Sleepを有効化
    };
    ESP_ERROR_CHECK(esp_pm_configure(&pm_config));

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,      // 押された時 LOWか HIGHで変える
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_HIGH_LEVEL       // Light-sleep復帰はレベル指定が必要
    };
    gpio_config(&io_conf);

    // Light-sleepからのGPIO起床を有効化
    ESP_ERROR_CHECK(gpio_wakeup_enable(BUTTON_GPIO, GPIO_INTR_HIGH_LEVEL)); // ここもHIGH_LEVELに合わせる
    ESP_ERROR_CHECK(esp_sleep_enable_gpio_wakeup());

    // タスク作成とISR登録
    xTaskCreate(button_task, "button_task", 2 * 1024, (void*)action, 10, &button_task_handle);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_GPIO, gpio_isr_handler, NULL);
}
