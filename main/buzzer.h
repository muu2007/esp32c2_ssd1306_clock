// Buzzer.hはcppが必要なので自分で書く
#include "driver/ledc.h"

#define BUZZER_GPIO GPIO_NUM_1

void beep_init(void) {
    // タイマー設定（周波数などを決定）
    ledc_timer_config_t ledc_timer = {
        .speed_mode       = LEDC_LOW_SPEED_MODE,
        .duty_resolution  = LEDC_TIMER_10_BIT,
        .timer_num        = LEDC_TIMER_0,
        .freq_hz          = 2000, // 2kHz
        .clk_cfg          = LEDC_AUTO_CLK
    };
    ledc_timer_config(&ledc_timer);

    // チャンネル設定（初期dutyは0で無音）
    ledc_channel_config_t ledc_channel = {
        .speed_mode     = LEDC_LOW_SPEED_MODE,
        .channel        = LEDC_CHANNEL_0,
        .timer_sel      = LEDC_TIMER_0,
        .intr_type      = LEDC_INTR_DISABLE,
        .gpio_num       = BUZZER_GPIO,
        .duty           = 0,
        .hpoint         = 0
    };
    ledc_channel_config(&ledc_channel);
}

// 音を鳴らす
void beep_on(void) {
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 512);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

// 音を止める
void beep_off(void) {
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, 0);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

// 音階（周波数）だけ変えたい場合
void beep_set_freq(uint32_t freq_hz) {
    ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freq_hz);
}


static void beep(uint32_t freq_hz, uint32_t duration_ms)
{
    beep_set_freq(freq_hz);
    beep_on();
    vTaskDelay(pdMS_TO_TICKS((uint32_t)duration_ms));
    beep_off();
}
