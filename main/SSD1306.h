#include "driver/i2c_master.h"

#define I2C_BUS_PORT  0
#define PIN_NUM_SDA   9
#define PIN_NUM_SCL   8
#define SSD1306_ADDR   0x3C

static i2c_master_bus_handle_t i2c_bus = NULL;

static void I2C_init()
{
    ESP_LOGI("I2C", "Initialize I2C bus");
    i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .i2c_port = I2C_BUS_PORT,
        .sda_io_num = PIN_NUM_SDA,
        .scl_io_num = PIN_NUM_SCL,
        .flags.enable_internal_pullup = true,
    };

    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &i2c_bus));
}

i2c_master_dev_handle_t ssd1306_handle;
uint8_t ssd1306_canvas[1025] = {0};

static void SSD1306_init()
{
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = SSD1306_ADDR,
        .scl_speed_hz = 400000,
    };

    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2c_bus, &dev_cfg, &ssd1306_handle));

    const uint8_t buf[] = {
        0x00,
        0xAE,       // Display OFF
        0xD5, 0xF0, //0x80, // クロック分周比・発振周波数
        0x21, 0x00, 0x7F, // 使うアドレス範囲
        0xA8, 0x3F, // Multiplex Ratio (64行: 0x3F / 32行: 0x1F)
        0xD3, 0x00, // Display Offset
        0x40,       // Display Start Line = 0
        0x8D, 0x14, // チャージポンプ有効化（内蔵昇圧を使う場合は必須）
        0x20, 0x00, // メモリアドレッシングモード: Horizontal Addressing Mode
        0xA1,       // Segment Re-map（左右反転: 0xA0 / 0xA1）
        0xC8,       // COM Output Scan Direction（上下反転: 0xC0 / 0xC8）
        0xDA, 0x12, // COM Pinsハードウェア構成（128x64: 0x12 / 128x32: 0x02）
        0x81, 0x01, // コントラスト設定 (0x00〜0xFF)
        0xD9, 0xF1, // Pre-charge Period
        0xDB, 0x40, // VCOMH Deselect Level
        0xA4,       // GDDRAMの内容を表示（0xA5にすると全点灯テスト）
        0xA6,       // 通常表示（0xA7で白黒反転）
        0x2E,       // スクロール停止
        0xAF        // Display ON
    };
    ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, buf, sizeof(buf), 1000));
    ssd1306_canvas[0] = 0x40;
}

static void SSD1306_setPosition(uint8_t x, uint8_t iy)
{
    uint8_t buf[] = {
        0x00,
        0xB0 + iy,
        x & 0xf, 0x10 + (x>>4)
    };
    ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, buf, sizeof(buf), 1000));
}

// static void SSD1306_clearPage(uint8_t iy)
// {
//     uint8_t buf[129] = {0}; buf[0] = 0x40;
//     ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, buf, sizeof(buf), 1000));
// }

const uint8_t font5x7[][5] = {
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, // space
    { 0x00, 0x00, 0x5F, 0x00, 0x00 },  // !
    { 0x00, 0x03, 0x00, 0x03, 0x00 },  // "
    { 0x14, 0x7F, 0x14, 0x7F, 0x14 },  // #
    { 0x46, 0x49, 0x7F, 0x49, 0x31 },  // $
    { 0x23, 0x13, 0x08, 0x64, 0x62 },  // % 左右反転した
    { 0x36, 0x49, 0x55, 0x22, 0x50 },  // &
    { 0x00, 0x00, 0x03, 0x00, 0x00 },  // '
    { 0x00, 0x1C, 0x22, 0x41, 0x00 },  // (
    { 0x00, 0x41, 0x22, 0x1C, 0x00 },  // )
    { 0x14, 0x08, 0x3E, 0x08, 0x14 },  // *
    { 0x08, 0x08, 0x3E, 0x08, 0x08 },  // +
    { 0x00, 0x80, 0x60, 0x00, 0x00 },  // ,
    { 0x08, 0x08, 0x08, 0x08, 0x08 },  // -
    { 0x00, 0x00, 0x60, 0x00, 0x00 },  // . 変更
    { 0x20, 0x10, 0x08, 0x04, 0x02 },  // /
    { 0x3E, 0x51, 0x49, 0x45, 0x3E },  // 0
    { 0x00, 0x42, 0x7F, 0x40, 0x00 },  // 1
    { 0x42, 0x61, 0x51, 0x49, 0x46 },  // 2
    { 0x21, 0x41, 0x45, 0x4B, 0x31 },  // 3
    { 0x18, 0x14, 0x12, 0x7F, 0x10 },  // 4
    { 0x27, 0x45, 0x45, 0x45, 0x39 },  // 5
    { 0x3C, 0x4A, 0x49, 0x49, 0x30 },  // 6
    { 0x01, 0x71, 0x09, 0x05, 0x03 },  // 7
    { 0x36, 0x49, 0x49, 0x49, 0x36 },  // 8
    { 0x06, 0x49, 0x49, 0x29, 0x1E },  // 9
    { 0x00, 0x66, 0x66, 0x00, 0x00 },  // :
    { 0x00, 0x80, 0x66, 0x00, 0x00 },  // ;
    { 0x08, 0x14, 0x22, 0x41, 0x00 },  // <
    { 0x14, 0x14, 0x14, 0x14, 0x14 },  // =
    { 0x00, 0x41, 0x22, 0x14, 0x08 },  // >
    { 0x02, 0x01, 0x51, 0x09, 0x06 },  // ?
    { 0x32, 0x49, 0x79, 0x41, 0x3E },  // @
    { 0x7E, 0x11, 0x11, 0x11, 0x7E },  // A
    { 0x7F, 0x49, 0x49, 0x49, 0x36 },  // B
    { 0x3E, 0x41, 0x41, 0x41, 0x22 },  // C
    { 0x7F, 0x41, 0x41, 0x22, 0x1C },  // D
    { 0x7F, 0x49, 0x49, 0x49, 0x41 },  // E
    { 0x7F, 0x09, 0x09, 0x09, 0x01 },  // F
    { 0x3E, 0x41, 0x49, 0x49, 0x7A },  // G
    { 0x7F, 0x08, 0x08, 0x08, 0x7F },  // H
    { 0x00, 0x41, 0x7F, 0x41, 0x00 },  // I
    { 0x20, 0x40, 0x41, 0x3F, 0x01 },  // J
    { 0x7F, 0x08, 0x14, 0x22, 0x41 },  // K
    { 0x7F, 0x40, 0x40, 0x40, 0x40 },  // L
    { 0x7F, 0x02, 0x04, 0x02, 0x7F },  // M
    { 0x7F, 0x04, 0x08, 0x10, 0x7F },  // N
    { 0x3E, 0x41, 0x41, 0x41, 0x3E },  // O
    { 0x7F, 0x09, 0x09, 0x09, 0x06 },  // P
    { 0x3E, 0x41, 0x51, 0x21, 0x5E },  // Q
    { 0x7F, 0x09, 0x19, 0x29, 0x46 },  // R
    { 0x46, 0x49, 0x49, 0x49, 0x31 },  // S
    { 0x01, 0x01, 0x7F, 0x01, 0x01 },  // T
    { 0x3F, 0x40, 0x40, 0x40, 0x3F },  // U
    { 0x1F, 0x20, 0x40, 0x20, 0x1F },  // V
    { 0x3F, 0x40, 0x38, 0x40, 0x3F },  // W
    { 0x63, 0x14, 0x08, 0x14, 0x63 },  // X
    { 0x07, 0x08, 0x70, 0x08, 0x07 },  // Y
    { 0x61, 0x51, 0x49, 0x45, 0x43 },  // Z
    { 0x00, 0x00, 0x7F, 0x41, 0x00 },  // [
    { 0x02, 0x04, 0x08, 0x10, 0x20 },  // flash
    { 0x00, 0x41, 0x7F, 0x00, 0x00 },  // ]
    { 0x00, 0x04, 0x02, 0x04, 0x00 },  // ^
    { 0x40, 0x40, 0x40, 0x40, 0x40 },  // _
    { 0x00, 0x00, 0x02, 0x04, 0x00 },  // `
    { 0x20, 0x54, 0x54, 0x54, 0x78 },  // a
    { 0x7F, 0x48, 0x44, 0x44, 0x38 },  // b
    { 0x38, 0x44, 0x44, 0x44, 0x20 },  // c
    { 0x38, 0x44, 0x44, 0x48, 0x7F },  // d
    { 0x38, 0x54, 0x54, 0x54, 0x18 },  // e
    { 0x08, 0x7E, 0x09, 0x01, 0x02 },  // f
    { 0x18, 0xA4, 0xA4, 0xA4, 0x7C },  // g
    { 0x7F, 0x08, 0x04, 0x04, 0x78 },  // h
    { 0x00, 0x44, 0x7D, 0x40, 0x00 },  // i
    { 0x40, 0x80, 0x84, 0x7D, 0x00 },  // j
    { 0x7F, 0x10, 0x28, 0x44, 0x00 },  // k
    { 0x00, 0x41, 0x7F, 0x40, 0x00 },  // l
    { 0x7C, 0x04, 0x18, 0x04, 0x78 },  // m
    { 0x7C, 0x08, 0x04, 0x04, 0x78 },  // n
    { 0x38, 0x44, 0x44, 0x44, 0x38 },  // o
    { 0xFC, 0x24, 0x24, 0x24, 0x18 },  // p
    { 0x18, 0x24, 0x24, 0x28, 0xFC },  // q
    { 0x7C, 0x08, 0x04, 0x04, 0x08 },  // r
    { 0x48, 0x54, 0x54, 0x54, 0x20 },  // s
    { 0x04, 0x3F, 0x44, 0x40, 0x20 },  // t
    { 0x3C, 0x40, 0x40, 0x20, 0x7C },  // u
    { 0x1C, 0x20, 0x40, 0x20, 0x1C },  // v
    { 0x3C, 0x40, 0x30, 0x40, 0x3C },  // w
    { 0x44, 0x28, 0x10, 0x28, 0x44 },  // x
    { 0x1C, 0xA0, 0xA0, 0xA0, 0x7C },  // y
    { 0x44, 0x64, 0x54, 0x4C, 0x44 },  // z
    { 0x00, 0x08, 0x3E, 0x41, 0x00 },  // {
    { 0x00, 0x00, 0x7F, 0x00, 0x00 },  // |
    { 0x00, 0x41, 0x3E, 0x08, 0x00 },  // }
    { 0x08, 0x04, 0x08, 0x10, 0x08 },  // ~
    // { 0x3C, 0x3C, 0x00, 0x3C, 0x3C },  // ⏸️0x7f
    // { 0x3E, 0x3E, 0x3E, 0x3E, 0x3E },  // ■0x80 0x80以降も使うのでchar->uint8_tとする(charだと0x80~が範囲判定で外になる)
    // { 0xFE, 0x7C, 0x38, 0x10, 0x00 },  // ▶️0x81
    // { 0x18, 0x3C, 0x78, 0x3C, 0x18 },  // ♥0x82
    // { 0x10, 0x38, 0x7C, 0x38, 0x10 },  //♦️ 0x83
    // { 0x18, 0x0C, 0x7E, 0x0C, 0x18 },  // スペード0x84
    // { 0x18, 0x43, 0x7F, 0x43, 0x18 },  // クラブ0x85
};

void SSD1306_print(uint8_t ox, uint8_t oy, const uint8_t* str) {
    uint8_t *p = ssd1306_canvas + 1 + oy * 128 + ox;

    while(*str) {
        uint8_t c = (*str++) - 0x20;
        // if (c < sizeof(font5x7)/sizeof(font5x7[0])) { // ちゃんと動いた後で範囲チェック外した
            for (uint8_t i=0;i<5;i++) { *p++ = font5x7[c][i]; }
            *p++ = 0;
        // }
    }
    // ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, buf, p - buf, 1000));
}

// 2x3倍した文字の描画(pageに0~2指定して、3回呼び出す)
void SSD1306_print2x3(uint8_t ox, uint8_t oy, const uint8_t* str, uint8_t page) {
    const uint8_t stretched[3][8] = {
        {0, 0b1110, 0b1110000, 0b1111110, 0b10000000, 0b10001110, 0b11110000, 0b11111110}, // 3倍にした時、上1px空けることにする
        {0, 0b11, 0b11100, 0b11111, 0b11100000, 0b11100011, 0b11111100, 0b11111111},
        {0, 0b111, 0b111000, 0b111111, 0b11000000, 0b11000111, 0b11111000, 0b11111111}, // 下2px空ける
    };
    const uint8_t shift[3] = {0, 2, 5};
    uint8_t *p = ssd1306_canvas + 1 + oy * 128 + ox;

    while(*str) {
        uint8_t c = (*str++) - 0x20;
        // if (c < sizeof(font5x7)/sizeof(font5x7[0])) {
            for (uint8_t i = 0; i < 5; i++) {
                uint8_t raw = (font5x7[c][i] >> shift[page]) & 0x07;
                uint8_t col = stretched[page][raw];
                *p++ = col; *p++ = col;
            }
            *p++ = 0; *p++ = 0;
        // }
    }
}


void SSD1306_drawRLERiceImage(uint8_t ox, uint8_t oy, const uint8_t rice[], uint8_t length, uint8_t M/*, uint8_t pattern[]*/)
{
    uint8_t *p = ssd1306_canvas + 1 + oy * 128 + ox;
    bool white = false;
    uint8_t x = 0, y = 0, raw = 0; // 描画位置、描画バッファ
    uint8_t i = 0, j = 0, buff = rice[i]; // ビット配列を読むための変数
    while (true) {
        uint8_t len = 0; // 変数lenを使いまわしているがwhileの間はq(商)、続く区間ではr(余り)を別の変数にして最後にlen = q * M + rしたほうがわかりやすい
        while (buff & 0x80) { // 1の並んだ数を数える
            len++;
            buff <<= 1; j++; if (j == 8) { j=0; i++; if (i >= length) { return; } buff = rice[i]; } // ループ終了条件
        }
        len *= M;
        for (uint8_t m = M; m ; m >>=1) {// 続くk+1ビットはそのまま2進数(区切りの0もこちらに含めk+1ビット)
            if (buff & 0x80) len += m;
            buff <<= 1; j++; if (j == 8) { j=0; i++; if (i >= length) { return; } buff = rice[i]; } // ループ終了条件
        }
        len = (len - 1) & 0x7F; // 0を127にするフィルター
        for (uint8_t _=0; _<len; _++) {
            if (white) { raw |=  1 << (x&1 ? 7-y : y); } // 一行毎に進行方向を逆にする
            y += 1; if (y == 8) { *p++ = raw /*& pattern[x&7]*/; x += 1; y = 0; raw = 0; }
        }
        white = !white;
  }
}

static void drawZundamon()
{
    const uint8_t M = 1 << 3; // k = 3の意味
    const uint8_t page0[] = { 16, 31, 38, 72, 178, 128, 255, 196, 156, 216, 201, 20, 201, 24, 201, 136, 152, 200, 208, 136, 213, 88, 136, 148, 136, 162, 102, 115, 51, 57, 153, 156, 72, 140, 204, 137, 200, 140, 204, 141, 16, 141, 12, 140, 204, 141, 16, 140, 204, 213, 136, 202, 169, 114, 1, 255, 200, 168, 165, 48, 30, 255 };
    const uint8_t page1[] = { 16, 31, 200, 172, 100, 144, 69, 70, 71, 83, 72, 194, 111, 53, 185, 221, 40, 132, 114, 40, 19, 21, 10, 68, 228, 198, 166, 197, 68, 1, 100, 255, 226, 88, 151, 242, 40, 41, 44, 99, 20, 52, 130, 42, 58, 42, 170, 58, 34, 69, 9, 40, 128, 63, 143 };
    const uint8_t page2[] = { 16, 31, 255, 228, 80, 37, 66, 83, 138, 78, 48, 162, 68, 232, 100, 114, 54, 53, 131, 32, 15, 22, 86, 85, 146, 88, 204, 189, 86, 72, 138, 135, 254, 132, 133, 18, 82, 68, 36, 52, 43, 59, 128, 255, 255, 15 };
    const uint8_t page3[] = { 16, 31, 254, 71, 53, 52, 84, 146, 254, 198, 74, 199, 52, 177, 145, 80, 141, 145, 104, 95, 255, 137, 85, 13, 77, 100, 68, 70, 74, 108, 68, 108, 104, 168, 134, 149, 47, 226, 115, 70, 95, 247, 130, 113, 41, 0, 255, 252, 63 };
    const uint8_t page4[] = { 16, 31, 248, 65, 25, 20, 204, 224, 169, 241, 72, 58, 58, 17, 65, 148, 200, 212, 209, 13, 98, 80, 47, 37, 98, 58, 38, 5, 100, 177, 145, 200, 220, 205, 42, 80, 68, 50, 53, 98, 34, 240, 38, 40, 28, 29, 206, 36, 112, 52, 58, 39, 8, 255, 137, 66, 170, 231, 137, 64, 7, 255, 203 };
    const uint8_t page5[] = { 16, 31, 242, 147, 25, 177, 85, 220, 172, 210, 147, 149, 141, 13, 92, 242, 138, 162, 34, 145, 146, 58, 25, 18, 50, 26, 79, 162, 88, 191, 196, 228, 232, 104, 106, 138, 70, 74, 168, 104, 74, 102, 140, 212, 37, 104, 166, 230, 85, 138, 64, 236, 211, 132, 100, 188, 21, 81, 142, 64, 63, 255, 127 };
    const uint8_t page6[] = { 16, 31, 242, 57, 50, 41, 33, 200, 136, 150, 42, 233, 86, 156, 86, 4, 132, 191, 255, 138, 69, 76, 224, 110, 110, 110, 110, 108, 144, 95, 255, 66, 129, 161, 26, 38, 5, 255, 248, 146, 187, 128, 135 };
    const uint8_t page7[] = { 16, 31, 255, 34, 179, 74, 49, 63, 201, 40, 102, 114, 54, 54, 72, 33, 44, 158, 111, 69, 115, 85, 68, 51, 53, 51, 98, 53, 50, 99, 51, 34, 67, 35, 82, 50, 161, 161, 76, 148, 164, 78, 81, 147, 85, 46, 92, 14, 231, 102, 156, 90, 205, 24, 81, 0, 64, 124, 191 };
    SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
    SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M); // dataだけを連続して流し込むと1行目に行ってしまう
    SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
    SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
    SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
    SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
    SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
    SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
    ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
    vTaskDelay(2500 / portTICK_PERIOD_MS);
}



void SSD1306_printBold(uint8_t ox, uint8_t oy, const uint8_t* str) {
    while(*str) {
        uint8_t c = (*str++);
        switch (c) {
            case 0x20:
                const uint8_t Lspace_0[] = { 4, 23 };
                SSD1306_drawRLERiceImage(ox, oy+0, Lspace_0, sizeof(Lspace_0), 1 << 2);
                SSD1306_drawRLERiceImage(ox, oy+1, Lspace_0, sizeof(Lspace_0), 1 << 2);
                SSD1306_drawRLERiceImage(ox, oy+2, Lspace_0, sizeof(Lspace_0), 1 << 2);
                SSD1306_drawRLERiceImage(ox, oy+3, Lspace_0, sizeof(Lspace_0), 1 << 2);
                SSD1306_drawRLERiceImage(ox, oy+4, Lspace_0, sizeof(Lspace_0), 1 << 2);
                break;
            case 0x30:
                const uint8_t L0_0[] = { 232, 35, 16, 133, 157, 103, 89, 214, 117, 157, 104, 67, 9, 209 };
                const uint8_t L0_1[] = { 210, 113, 233, 42, 22, 117, 157, 103, 90, 11, 164, 103, 211 };
                const uint8_t L0_2[] = { 211, 195, 240, 240, 233 };
                const uint8_t L0_3[] = { 215, 198, 163, 172, 235, 58, 206, 174, 61, 127 };
                const uint8_t L0_4[] = { 225, 19, 140, 165, 29, 103, 89, 214, 117, 157, 103, 82, 140, 225, 112, 255 };
                SSD1306_drawRLERiceImage(ox, oy+0, L0_0, sizeof(L0_0), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+1, L0_1, sizeof(L0_1), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+2, L0_2, sizeof(L0_2), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+3, L0_3, sizeof(L0_3), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+4, L0_4, sizeof(L0_4), 1 << 4);
                break;
            case 0x31:
                const uint8_t L1_0[] = { 253, 38, 58, 206, 179, 155, 244, 255 };
                const uint8_t L1_1[] = { 253, 60, 63, 167 };
                const uint8_t L1_2[] = { 253, 60, 63, 167 };
                const uint8_t L1_3[] = { 253, 60, 63, 167 };
                const uint8_t L1_4[] = { 253, 139, 58, 206, 191, 217 };
                SSD1306_drawRLERiceImage(ox, oy+0, L1_0, sizeof(L1_0), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+1, L1_1, sizeof(L1_1), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+2, L1_2, sizeof(L1_2), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+3, L1_3, sizeof(L1_3), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+4, L1_4, sizeof(L1_4), 1 << 4);
                break;
            case 0x32:
                const uint8_t L2_0[] = { 232, 35, 16, 133, 157, 103, 89, 214, 117, 157, 104, 67, 9, 209 };
                const uint8_t L2_1[] = { 214, 81, 156, 173, 43, 78, 133, 157, 103, 89, 214, 130, 106, 25, 244, 255 };
                const uint8_t L2_2[] = { 210, 38, 164, 206, 31, 208, 39, 145, 137, 47, 7 };
                const uint8_t L2_3[] = { 211, 198, 97, 28, 173, 43, 74, 210, 180, 173, 43, 74, 209, 233 };
                const uint8_t L2_4[] = { 216, 179, 172, 235, 58, 206, 179, 172, 235, 58, 206, 179, 172, 235, 217 };
                SSD1306_drawRLERiceImage(ox, oy+0, L2_0, sizeof(L2_0), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+1, L2_1, sizeof(L2_1), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+2, L2_2, sizeof(L2_2), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+3, L2_3, sizeof(L2_3), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+4, L2_4, sizeof(L2_4), 1 << 4);
                break;
            case 0x33:
                const uint8_t L3_0[] = { 232, 35, 16, 133, 157, 103, 89, 214, 117, 157, 104, 67, 9, 209 };
                const uint8_t L3_1[] = { 214, 81, 156, 173, 43, 78, 133, 157, 103, 89, 214, 130, 106, 25, 244, 255 };
                const uint8_t L3_2[] = { 254, 159, 144, 101, 56, 180, 255 };
                const uint8_t L3_3[] = { 214, 82, 180, 173, 42, 212, 117, 157, 103, 89, 204, 34, 113, 235 };
                const uint8_t L3_4[] = { 225, 19, 140, 165, 29, 103, 89, 214, 117, 157, 103, 82, 140, 225, 112, 255 };
                SSD1306_drawRLERiceImage(ox, oy+0, L3_0, sizeof(L3_0), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+1, L3_1, sizeof(L3_1), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+2, L3_2, sizeof(L3_2), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+3, L3_3, sizeof(L3_3), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+4, L3_4, sizeof(L3_4), 1 << 4);
                break;
            case 0x34:
                const uint8_t L4_0[] = { 210, 54, 149, 165, 104, 254, 19, 29, 103, 89, 205, 167 };
                const uint8_t L4_1[] = { 211, 197, 240, 112, 233 };
                const uint8_t L4_2[] = { 224, 42, 88, 71, 136, 1, 22, 159 };
                const uint8_t L4_3[] = { 0, 117, 112, 233 };
                const uint8_t L4_4[] = { 0, 118, 172, 235, 58, 246, 127 };
                SSD1306_drawRLERiceImage(ox, oy+0, L4_0, sizeof(L4_0), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+1, L4_1, sizeof(L4_1), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+2, L4_2, sizeof(L4_2), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+3, L4_3, sizeof(L4_3), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+4, L4_4, sizeof(L4_4), 1 << 4);
                break;
            case 0x35:
                const uint8_t L5_0[] = { 210, 99, 172, 235, 58, 206, 179, 172, 235, 58, 206, 179, 172, 235, 57, 180, 255 };
                const uint8_t L5_1[] = { 211, 194, 114, 180, 173, 43, 74, 210, 180, 173, 43, 75, 191 };
                const uint8_t L5_2[] = { 210, 0, 164, 110, 50, 90, 45, 63 };
                const uint8_t L5_3[] = { 214, 82, 180, 173, 42, 212, 117, 157, 103, 89, 204, 34, 113, 235 };
                const uint8_t L5_4[] = { 225, 19, 140, 165, 29, 103, 89, 214, 117, 157, 103, 82, 140, 225, 112, 255 };
                SSD1306_drawRLERiceImage(ox, oy+0, L5_0, sizeof(L5_0), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+1, L5_1, sizeof(L5_1), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+2, L5_2, sizeof(L5_2), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+3, L5_3, sizeof(L5_3), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+4, L5_4, sizeof(L5_4), 1 << 4);
                break;
            case 0x36:
                const uint8_t L6_0[] = { 232, 35, 16, 133, 157, 103, 89, 214, 117, 157, 104, 67, 9, 209 };
                const uint8_t L6_1[] = { 210, 113, 233, 42, 22, 117, 157, 103, 90, 14, 210, 180, 167, 25, 117, 255 };
                const uint8_t L6_2[] = { 210, 0, 164, 110, 50, 90, 45, 63 };
                const uint8_t L6_3[] = { 215, 198, 65, 24, 235, 58, 206, 179, 152, 68, 227, 215 };
                const uint8_t L6_4[] = { 225, 19, 140, 165, 29, 103, 89, 214, 117, 157, 103, 82, 140, 225, 112, 255 };
                SSD1306_drawRLERiceImage(ox, oy+0, L6_0, sizeof(L6_0), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+1, L6_1, sizeof(L6_1), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+2, L6_2, sizeof(L6_2), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+3, L6_3, sizeof(L6_3), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+4, L6_4, sizeof(L6_4), 1 << 4);
                break;
            case 0x37:
                const uint8_t L7_0[] = { 242, 44, 235, 58, 206, 179, 172, 235, 58, 208, 134, 19, 163 };
                const uint8_t L7_1[] = { 240, 141, 165, 105, 90, 86, 149, 166, 90, 11, 164, 103, 211 };
                const uint8_t L7_2[] = { 0, 117, 112, 233 };
                const uint8_t L7_3[] = { 0, 117, 112, 233 };
                const uint8_t L7_4[] = { 0, 118, 172, 235, 58, 246, 127 };
                SSD1306_drawRLERiceImage(ox, oy+0, L7_0, sizeof(L7_0), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+1, L7_1, sizeof(L7_1), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+2, L7_2, sizeof(L7_2), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+3, L7_3, sizeof(L7_3), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+4, L7_4, sizeof(L7_4), 1 << 4);
                break;
            case 0x38:
                const uint8_t L8_0[] = { 232, 35, 16, 133, 157, 103, 89, 214, 117, 157, 104, 67, 9, 209 };
                const uint8_t L8_1[] = { 210, 113, 234, 34, 22, 117, 157, 103, 90, 9, 168, 103, 211 };
                const uint8_t L8_2[] = { 210, 35, 148, 96, 13, 3, 41, 197, 167 };
                const uint8_t L8_3[] = { 215, 198, 65, 24, 235, 58, 206, 179, 152, 68, 227, 215 };
                const uint8_t L8_4[] = { 225, 19, 140, 165, 29, 103, 89, 214, 117, 157, 103, 82, 140, 225, 112, 255 };
                SSD1306_drawRLERiceImage(ox, oy+0, L8_0, sizeof(L8_0), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+1, L8_1, sizeof(L8_1), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+2, L8_2, sizeof(L8_2), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+3, L8_3, sizeof(L8_3), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+4, L8_4, sizeof(L8_4), 1 << 4);
                break;
            case 0x39:
                const uint8_t L9_0[] = { 232, 35, 16, 133, 157, 103, 89, 214, 117, 157, 104, 67, 9, 209 };
                const uint8_t L9_1[] = { 210, 113, 234, 34, 22, 117, 157, 103, 90, 9, 168, 103, 211 };
                const uint8_t L9_2[] = { 224, 42, 88, 71, 136, 1, 22, 159 };
                const uint8_t L9_3[] = { 214, 82, 180, 173, 42, 212, 117, 157, 103, 89, 213, 199, 175 };
                const uint8_t L9_4[] = { 225, 19, 140, 165, 29, 103, 89, 214, 117, 157, 103, 82, 140, 225, 112, 255 };
                SSD1306_drawRLERiceImage(ox, oy+0, L9_0, sizeof(L9_0), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+1, L9_1, sizeof(L9_1), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+2, L9_2, sizeof(L9_2), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+3, L9_3, sizeof(L9_3), 1 << 4);
                SSD1306_drawRLERiceImage(ox, oy+4, L9_4, sizeof(L9_4), 1 << 4);
                break;
            default: break;
        }
    }
}

