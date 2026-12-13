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

static void drawAdore()
{
    memset(ssd1306_canvas + 1, 0, 1024);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page1[] = { 255, 254, 7, 115, 178, 213, 106, 181, 90, 173, 86, 171, 84, 185, 128, 128, 128, 254, 101, 116, 170, 209, 230, 243, 121, 188, 222, 111, 55, 155, 209, 106, 159, 255, 195 };
		const uint8_t page2[] = { 255, 138, 70, 136, 3, 255, 130, 56, 8, 8, 10, 50, 128, 255, 248, 44, 63, 247 };
		const uint8_t page3[] = { 255, 136, 15, 255, 228, 2, 2, 3, 64, 31, 255, 203, 255, 31 };
		const uint8_t page4[] = { 255, 160, 15, 255, 220, 4, 4, 6, 128, 63, 255, 8, 39, 254, 63 };
		const uint8_t page5[] = { 255, 238, 210, 147, 209, 108, 119, 59, 157, 206, 231, 115, 186, 85, 106, 211, 131, 255, 249, 34, 50, 213, 166, 242, 140, 100, 243, 121, 188, 225, 24, 194, 109, 85, 114, 101, 95, 254, 101, 88, 70, 79, 55, 155, 85, 106, 181, 90, 173, 90, 111, 56, 70, 77, 255, 247 };
		const uint8_t page6[] = { 1, 1, 1, 253, 10, 231, 101, 170, 213, 106, 181, 90, 173, 142, 228, 2, 2, 3, 254, 159 };
		const uint8_t page7[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 255, 254, 7, 116, 170, 213, 106, 181, 90, 173, 86, 171, 84, 185, 0, 128, 128, 254, 133, 116, 171, 77, 230, 243, 121, 188, 222, 111, 55, 155, 209, 108, 127, 255, 195 };
		const uint8_t page1[] = { 255, 137, 82, 104, 3, 255, 130, 176, 8, 8, 13, 64, 127, 241, 43, 58, 255, 241 };
		const uint8_t page2[] = { 255, 136, 15, 255, 228, 2, 2, 3, 64, 31, 255, 199, 255, 47 };
		const uint8_t page3[] = { 255, 136, 15, 255, 228, 2, 2, 3, 64, 31, 255, 145, 67, 255, 31 };
		const uint8_t page4[] = { 255, 188, 16, 7, 255, 203, 255, 241, 58, 153, 28, 204, 206, 102, 103, 51, 51, 153, 153, 204, 204, 230, 102, 115, 51, 57, 146, 148, 201, 74, 111, 255, 236, 3, 255, 235, 255, 219 };
		const uint8_t page5[] = { 255, 241, 58, 66, 20, 91, 29, 206, 231, 115, 185, 220, 238, 118, 90, 180, 164, 191, 255, 201, 201, 201, 192, 116, 137, 67, 255, 196, 172, 210, 147, 205, 230, 244, 90, 173, 86, 171, 71, 155, 202, 48, 162, 127, 254, 31 };
		const uint8_t page6[] = { 1, 1, 1, 255, 5, 54, 39, 91, 29, 203, 255, 3, 129, 200, 4, 4, 7, 241 };
		const uint8_t page7[] = { 1, 1, 1, 255, 205, 39, 39, 162, 92, 238, 149, 104, 209, 0, 64, 64, 127, 207 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 255, 254, 9, 85, 171, 77, 230, 243, 121, 188, 222, 109, 85, 177, 128, 128, 128, 254, 101, 101, 163, 206, 17, 140, 99, 24, 198, 49, 140, 99, 39, 155, 209, 63, 255, 135 };
		const uint8_t page1[] = { 255, 137, 78, 136, 3, 255, 130, 176, 8, 8, 13, 64, 127, 251, 186, 255, 241 };
		const uint8_t page2[] = { 255, 136, 15, 255, 228, 2, 2, 3, 64, 31, 255, 199, 255, 47 };
		const uint8_t page3[] = { 255, 136, 15, 255, 228, 2, 2, 3, 64, 31, 255, 145, 67, 255, 31 };
		const uint8_t page4[] = { 255, 188, 16, 7, 255, 203, 255, 241, 58, 153, 28, 204, 206, 102, 103, 51, 51, 153, 153, 204, 204, 230, 102, 115, 52, 41, 146, 148, 201, 74, 111, 255, 237, 2, 1, 255, 200, 229, 255, 219 };
		const uint8_t page5[] = { 255, 241, 42, 194, 20, 90, 173, 142, 231, 115, 185, 220, 236, 181, 90, 60, 164, 191, 255, 209, 84, 204, 192, 120, 34, 25, 191, 255, 224, 179, 132, 38, 243, 122, 45, 86, 171, 85, 171, 77, 229, 24, 80, 255, 255, 31 };
		const uint8_t page6[] = { 1, 1, 1, 255, 5, 73, 181, 82, 231, 115, 251, 157, 206, 4, 228, 160, 32, 32, 63, 135 };
		const uint8_t page7[] = { 1, 1, 1, 255, 205, 99, 68, 185, 120, 149, 210, 114, 96, 16, 16, 31, 242 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 255, 254, 9, 85, 171, 77, 230, 243, 121, 188, 222, 109, 85, 177, 128, 128, 128, 254, 101, 101, 163, 206, 17, 140, 99, 24, 198, 49, 140, 99, 24, 77, 232, 191, 255, 191 };
		const uint8_t page1[] = { 255, 138, 70, 136, 3, 255, 130, 176, 8, 8, 10, 64, 128, 127, 252, 85, 191, 248, 255 };
		const uint8_t page2[] = { 255, 32, 31, 255, 226, 2, 2, 3, 32, 31, 255, 207, 255, 47 };
		const uint8_t page3[] = { 255, 21, 80, 31, 255, 200, 4, 4, 6, 128, 63, 255, 35, 127, 252, 127 };
		const uint8_t page4[] = { 255, 180, 140, 7, 255, 203, 255, 241, 58, 153, 28, 204, 206, 102, 103, 51, 51, 153, 153, 204, 204, 230, 102, 115, 51, 57, 154, 20, 201, 14, 111, 255, 236, 3, 255, 200, 229, 255, 219 };
		const uint8_t page5[] = { 255, 241, 58, 66, 20, 90, 165, 206, 231, 115, 185, 220, 236, 181, 90, 60, 164, 191, 255, 209, 77, 136, 128, 120, 162, 25, 191, 255, 221, 165, 24, 77, 230, 244, 90, 173, 86, 171, 86, 155, 202, 48, 161, 255, 254, 63 };
		const uint8_t page6[] = { 1, 1, 1, 254, 236, 177, 132, 222, 139, 85, 170, 213, 106, 180, 118, 39, 36, 1, 1, 1, 252, 127 };
		const uint8_t page7[] = { 1, 1, 1, 255, 201, 225, 68, 185, 120, 149, 210, 145, 80, 16, 16, 31, 243 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page1[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page2[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page3[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page4[] = { 1, 1, 1, 1, 1, 1, 1, 252, 10, 231, 255, 15 };
		const uint8_t page5[] = { 252, 145, 156, 236, 181, 90, 60, 222, 81, 140, 99, 39, 155, 205, 230, 243, 121, 188, 222, 111, 55, 254, 38, 170, 242, 146, 128, 255, 221, 163, 55, 55, 63, 137, 34, 69, 13, 35, 24, 198, 49, 140, 97, 55, 155, 205, 230, 213, 90, 165, 206, 229, 3, 186, 85, 159, 252, 63 };
		const uint8_t page6[] = { 255, 192, 238, 149, 90, 60, 222, 111, 55, 155, 205, 230, 243, 121, 181, 86, 199, 114, 250, 147, 155, 162, 164, 35, 38, 170, 213, 106, 180, 121, 188, 222, 111, 55, 155, 205, 170, 181, 90, 173, 90, 74, 73, 20, 67, 137, 255, 230, 87, 59, 157, 206, 231, 115, 185, 220, 238, 96, 56, 255 };
		const uint8_t page7[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page1[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page2[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page3[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page4[] = { 1, 1, 1, 1, 1, 1, 1, 255, 192, 191, 135 };
		const uint8_t page5[] = { 243, 68, 117, 171, 77, 231, 8, 198, 50, 121, 188, 222, 109, 85, 170, 213, 106, 181, 90, 173, 86, 171, 83, 243, 56, 161, 44, 152, 7, 255, 192, 171, 8, 169, 163, 159, 137, 34, 70, 49, 140, 99, 24, 198, 49, 140, 99, 24, 198, 48, 155, 205, 232, 181, 91, 29, 202, 37, 116, 164, 143, 199 };
		const uint8_t page6[] = { 252, 74, 233, 85, 163, 205, 229, 24, 198, 49, 140, 99, 24, 198, 49, 147, 205, 230, 213, 91, 29, 203, 82, 115, 116, 100, 69, 132, 100, 243, 66, 57, 153, 156, 204, 206, 102, 103, 51, 51, 153, 153, 204, 204, 230, 102, 115, 51, 57, 153, 156, 20 4, 206, 102, 103, 55, 155, 202, 48, 84, 71, 69, 71, 63, 204, 238, 119, 74, 173, 86, 171, 85, 170, 213, 106, 181, 75, 157, 203, 255, 199 };
		const uint8_t page7[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 192, 236, 180, 132, 84, 149, 149, 145, 22, 8, 103, 66, 255, 252, 82, 143, 40, 194, 111, 55, 162, 209, 230, 242, 140, 38, 214, 47, 3, 178, 213, 166, 243, 121, 189, 22, 168, 2, 2, 3, 255, 207 };
		const uint8_t page1[] = { 68, 84, 116, 68, 138, 26, 72, 204, 230, 100, 148, 63, 255, 230, 3, 255, 100, 1, 240, 71, 1, 1, 1, 254, 159 };
		const uint8_t page2[] = { 1, 255, 239, 8, 84, 128, 64, 127, 50, 179, 184, 15, 255, 238, 119, 59, 144, 15, 203 };
		const uint8_t page3[] = { 1, 1, 50, 179, 189, 139, 252, 74, 231, 116, 170, 213, 104, 243, 132, 99, 25, 61, 22, 198, 2, 2, 211, 63, 241, 43, 52, 101, 39, 155, 205, 229, 38, 251, 28, 63 };
		const uint8_t page4[] = { 1, 1, 252, 86, 169, 114, 129, 220, 192, 64, 64, 126, 103, 16, 30, 231, 88, 167, 227 };
		const uint8_t page5[] = { 1, 1, 255, 70, 73, 41, 186, 89, 106, 100, 115, 52, 56, 148, 9, 138, 132, 101, 99, 1, 1, 255, 248, 179, 92, 236, 211, 121, 70, 19, 106, 167, 255, 135 };
		const uint8_t page6[] = { 1, 1, 255, 242, 89, 34, 26, 25, 156, 19, 242, 46, 5, 98, 66, 153, 41, 196, 156, 160, 81, 38, 57, 18, 148, 201, 10, 164, 101, 82, 50, 170, 213, 108, 119, 59, 157, 210, 171, 85, 169, 25, 84, 140, 230, 102, 115, 51, 57, 153, 37, 20, 7, 254, 31 };
		const uint8_t page7[] = { 1, 1, 255, 238, 74, 172, 104, 74, 106, 113, 53, 56, 154, 163, 35, 169, 44, 150, 233, 82, 50, 161, 161, 76, 148, 164, 106, 113, 39, 40, 27, 155, 148, 73, 202, 36, 229, 19, 83, 145, 41, 76, 148, 166, 74, 83, 36, 57, 153, 156, 204, 206, 102, 133, 50, 82, 145, 169, 196, 216, 160, 110, 108, 113, 66, 74, 32, 15, 248, 255 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 69, 52, 140, 38, 213, 91, 24, 15, 137, 89, 105, 8, 198, 50, 121, 188, 225, 40, 66, 111, 68, 252, 10, 233, 85, 170, 213, 106, 181, 75, 144, 8, 8, 15, 255, 79 };
		const uint8_t page1[] = { 252, 14, 233, 85, 169, 255, 254, 168, 80, 32, 31, 241, 75, 16, 9, 21, 160, 128, 32, 32, 63, 211 };
		const uint8_t page2[] = { 20, 155, 205, 230, 243, 121, 188, 204, 29, 236, 64, 32, 63, 153, 90, 10, 2, 2, 3, 254, 127 };
		const uint8_t page3[] = { 1, 1, 51, 164, 30, 197, 254, 37, 115, 185, 217, 106, 181, 105, 188, 163, 25, 60, 218, 169, 114, 1, 255, 254, 76, 183, 47, 193, 41, 7, 164, 33, 55, 156, 33, 67, 254, 63 };
		const uint8_t page4[] = { 1, 1, 252, 86, 169, 114, 1, 1, 1, 255, 189, 72, 7, 21, 143, 246 };
		const uint8_t page5[] = { 1, 1, 255, 70, 71, 35, 83, 129, 221, 42, 100, 115, 52, 56, 20, 137, 10, 164, 69, 114, 1, 1, 255, 249, 51, 92, 236, 211, 121, 70, 19, 106, 167, 255, 135 };
		const uint8_t page6[] = { 1, 1, 255, 204, 172, 211, 52, 53, 35, 56, 17, 18, 23, 250, 157, 136, 202, 132, 167, 18, 114, 129, 68, 152, 228, 74, 83, 36, 42, 145, 149, 72, 202, 171, 84, 185, 220, 238, 119, 59, 45, 86, 164, 101, 82, 51, 153, 153, 204, 204, 230, 100, 148, 91, 23, 248, 29, 150, 171, 99, 238, 118, 90, 171, 255 };
		const uint8_t page7[] = { 1, 1, 255, 238, 104, 172, 104, 104, 106, 113, 53, 56, 154, 163, 43, 41, 44, 150, 233, 82, 50, 161, 161, 76, 148, 166, 74, 113, 39, 40, 147, 155, 156, 9, 202, 36, 229, 19, 83, 145, 41, 76, 148, 166, 74, 83, 37, 41, 153, 156, 204, 206, 102, 133, 50, 82, 145, 169, 196, 216, 160, 110, 108, 113, 66, 74, 39, 226, 201, 114, 255, 254, 63 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 69, 52, 146, 220, 240, 59, 24, 15, 137, 89, 104, 243, 132, 99, 24, 198, 49, 140, 158, 109, 98, 252, 74, 233, 85, 170, 213, 106, 182, 48, 16, 16, 31, 255, 159 };
		const uint8_t page1[] = { 252, 14, 203, 86, 154, 17, 255, 254, 42, 80, 32, 31, 241, 48, 28, 18, 64, 32, 32, 63, 241 };
		const uint8_t page2[] = { 18, 1, 255, 237, 7, 177, 0, 128, 254, 73, 58, 16, 8, 8, 15, 250, 127 };
		const uint8_t page3[] = { 1, 1, 50, 179, 189, 139, 252, 74, 231, 116, 170, 213, 104, 243, 132, 99, 25, 61, 22, 198, 2, 3, 38, 91, 151, 224, 148, 132, 39, 8, 201, 229, 24, 127, 183 };
		const uint8_t page4[] = { 1, 1, 252, 86, 169, 114, 1, 1, 1, 255, 194, 132, 3, 138, 195, 251, 255 };
		const uint8_t page5[] = { 1, 1, 255, 69, 87, 35, 83, 129, 220, 236, 100, 115, 37, 61, 203, 169, 0, 128, 255, 252, 153, 174, 118, 105, 188, 163, 9, 179, 147, 34, 194, 50, 121, 188, 163, 9, 187, 127 };
		const uint8_t page6[] = { 1, 1, 255, 204, 172, 180, 37, 53, 35, 56, 19, 23, 254, 132, 100, 228, 164, 164, 166, 132, 229, 2, 137, 33, 17, 200, 136, 200, 166, 68, 68, 116, 35, 42, 145, 149, 86, 169, 115, 185, 220, 238, 118, 90, 153, 21, 72, 202, 164, 103, 51, 51, 153, 153, 204, 201, 40, 191, 254, 173, 41, 61, 22, 199, 240 };
		const uint8_t page7[] = { 1, 1, 255, 238, 74, 172, 113, 53, 56, 154, 156, 77, 81, 146, 8, 75, 37, 187, 66, 109, 99, 240, 43, 157, 153, 137, 92, 224, 78, 81, 53, 57, 18, 148, 201, 74, 100, 165, 50, 82, 153, 153, 204, 204, 230, 104, 83, 37, 41, 26, 156, 77, 138, 6, 230, 199, 20, 36, 162, 0, 255, 143 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 84, 67, 145, 153, 204, 204, 170, 68, 64, 63, 137, 89, 167, 8, 198, 19, 121, 188, 222, 112, 140, 158, 137, 248, 21, 210, 171, 85, 170, 213, 106, 151, 32, 16, 16, 31, 254, 159 };
		const uint8_t page1[] = { 255, 3, 186, 84, 191, 255, 100, 40, 16, 15, 248, 32, 14, 37, 104, 32, 8, 8, 15, 244 };
		const uint8_t page2[] = { 185, 25, 80, 201, 38, 132, 115, 51, 57, 153, 152, 13, 94, 21, 32, 16, 31, 201, 41, 21, 1, 255, 254, 37, 115, 1, 254, 63 };
		const uint8_t page3[] = { 1, 1, 50, 179, 194, 165, 254, 37, 115, 186, 85, 106, 180, 121, 194, 49, 132, 222, 139, 99, 1, 1, 147, 167, 248, 21, 158, 18, 140, 38, 243, 121, 76, 255, 143 };
		const uint8_t page4[] = { 1, 1, 252, 86, 169, 114, 1, 1, 1, 255, 194, 132, 3, 137, 127, 199 };
		const uint8_t page5[] = { 1, 1, 255, 69, 102, 35, 83, 129, 220, 236, 100, 84, 37, 61, 203, 254, 229, 56, 194, 111, 40, 198, 19, 121, 194, 0, 63, 236, 207, 99, 179, 78, 17, 140, 38, 214, 63, 186, 85, 167, 8, 175 };
		const uint8_t page6[] = { 1, 1, 255, 242, 74, 18, 153, 146, 156, 11, 254, 133, 212, 148, 164, 78, 80, 36, 67, 38, 51, 99, 37, 35, 115, 36, 51, 116, 35, 36, 101, 35, 38, 54, 90, 165, 206, 231, 115, 185, 217, 106, 100, 85, 35, 42, 145, 156, 204, 206, 102, 103, 51, 36, 162, 216, 128, 127, 151 };
		const uint8_t page7[] = { 88, 77, 170, 181, 105, 188, 163, 24, 198, 20, 64, 31, 253, 73, 85, 142, 38, 167, 19, 83, 137, 170, 50, 58, 146, 205, 46, 149, 35, 42, 26, 20, 201, 74, 100, 167, 18, 114, 137, 57, 185, 68, 156, 162, 78, 81, 53, 57, 18, 148, 201, 74, 100, 165 , 50, 82, 153, 153, 204, 204, 230, 102, 115, 37, 41, 26, 156, 77, 78, 6, 230, 199, 20, 36, 162, 0, 255, 143 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 196, 234, 180, 132, 84, 149, 209, 141, 142, 40, 103, 66, 255, 252, 82, 144, 140, 158, 109, 85, 170, 213, 166, 243, 132, 100, 214, 47, 3, 178, 209, 230, 242, 140, 158, 109, 85, 177, 0, 128, 128, 255, 211 };
		const uint8_t page1[] = { 68, 84, 129, 169, 196, 209, 36, 102, 115, 50, 74, 31, 255, 244, 1, 68, 254, 197, 35, 1, 241, 55, 36, 1, 1, 1, 254, 31 };
		const uint8_t page2[] = { 1, 255, 240, 120, 80, 253, 143, 185, 230, 95, 255, 212, 140, 204, 148, 166, 78, 127, 204, 172, 240, 1, 255, 253, 142, 231, 114, 255, 252, 18, 173, 55, 155, 183 };
		const uint8_t page3[] = { 1, 1, 50, 179, 194, 165, 192, 190, 37, 115, 186, 85, 106, 211, 121, 194, 49, 132, 222, 139, 99, 220, 238, 119, 44, 14, 231, 114, 1, 238, 70, 231, 254, 37, 103, 132, 164, 244, 90, 181, 14, 69, 85, 177, 113 };
		const uint8_t page4[] = { 1, 1, 252, 86, 169, 114, 1, 255, 51, 148, 154, 171, 99, 186, 85, 105, 5, 1, 237, 66, 250, 26, 185, 179, 49, 23, 251, 36, 230, 95, 137, 127 };
		const uint8_t page5[] = { 1, 1, 255, 69, 102, 34, 99, 129, 220, 236, 100, 84, 38, 32, 16, 16, 31, 4, 124, 10, 233, 71, 148, 97, 54, 177, 255, 248, 127 };
		const uint8_t page6[] = { 58, 180, 222, 137, 115, 192, 174, 119, 74, 65, 64, 127, 228, 86, 105, 34, 27, 164, 13, 139, 253, 74, 196, 103, 50, 83, 137, 57, 185, 192, 152, 228, 74, 83, 44, 72, 202, 164, 101, 84, 185, 220, 238, 119, 59, 157, 150, 166, 69, 82, 50, 169, 25, 204, 204, 230, 102, 115, 50, 74, 40, 15, 252, 63 };
		const uint8_t page7[] = { 31, 226, 86, 90, 180, 163, 10, 32, 15, 255, 146, 177, 196, 212, 226, 106, 113, 53, 71, 55, 82, 89, 165, 210, 164, 101, 67, 66, 153, 41, 72, 212, 226, 78, 81, 39, 55, 40, 147, 148, 73, 202, 38, 165, 50, 82, 153, 41, 76, 148, 166, 74, 83, 51, 57, 153, 156, 205, 10, 100, 165, 50, 83, 137, 177, 64, 220, 216, 226, 132, 148, 48, 31, 242 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 193, 42, 180, 132, 84, 149, 149, 85, 22, 8, 73, 67, 255, 252, 78, 173, 40, 198, 79, 55, 155, 205, 230, 242, 140, 40, 151, 47, 18, 186, 85, 104, 243, 121, 181, 86, 198, 2, 2, 3, 153, 92, 238, 119, 62, 31 };
		const uint8_t page1[] = { 68, 84, 116, 83, 138, 26, 72, 204, 230, 100, 148, 35, 47, 255, 231, 66, 255, 253, 75, 252, 10, 103, 2, 1, 221, 163, 82, 1, 1, 255, 213, 138, 5, 255, 31 };
		const uint8_t page2[] = { 1, 255, 240, 120, 80, 249, 148, 204, 206, 135, 19, 232, 95, 255, 2, 67, 115, 51, 59, 156, 16, 255, 255, 38, 84, 48, 31, 250, 157, 206, 229, 255, 241, 73, 70, 19, 122, 43, 255 };
		const uint8_t page3[] = { 1, 1, 50, 179, 194, 135, 254, 7, 115, 186, 85, 106, 200, 78, 243, 132, 99, 9, 189, 22, 199, 115, 178, 213, 108, 96, 63, 235, 52, 255, 2, 179, 74, 50, 121, 188, 222, 112, 126, 229, 115, 135 };
		const uint8_t page4[] = { 88, 198, 49, 140, 99, 24, 198, 49, 140, 152, 7, 246, 90, 165, 200, 4, 4, 7, 253, 14, 116, 47, 196, 232, 102, 145, 47, 243, 88, 208, 255, 31 };
		const uint8_t page5[] = { 31, 224, 118, 90, 66, 50, 107, 16, 15, 249, 171, 49, 26, 156, 11, 3, 177, 145, 80, 128, 64, 64, 125, 149, 236, 118, 100, 54, 132, 99, 10, 45, 143, 255, 195 };
		const uint8_t page6[] = { 192, 238, 64, 32, 63, 228, 148, 37, 56, 148, 11, 255, 226, 91, 20, 10, 36, 229, 34, 82, 153, 98, 70, 85, 35, 46, 199, 115, 185, 220, 238, 118, 90, 153, 21, 72, 202, 164, 103, 51, 51, 153, 153, 204, 201, 40, 160, 63, 240 };
		const uint8_t page7[] = { 1, 1, 255, 238, 74, 172, 113, 53, 56, 154, 156, 77, 81, 206, 8, 75, 52, 186, 84, 140, 168, 104, 83, 37, 41, 146, 156, 73, 202, 36, 230, 229, 18, 114, 137, 57, 68, 212, 166, 74, 83, 37, 41, 146, 148, 201, 74, 100, 165, 50, 82, 153, 41, 76, 148, 164, 106, 113, 54, 40, 27, 155, 28, 80, 146, 134, 3, 254, 95 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 193, 42, 180, 82, 56, 153, 18, 27, 28, 77, 14, 102, 73, 66, 255, 252, 138, 203, 71, 148, 99, 24, 198, 49, 140, 100, 243, 107, 23, 214, 77, 85, 171, 77, 170, 181, 90, 0, 128, 255, 251, 36, 164, 244, 91, 31, 248, 20, 63 };
		const uint8_t page1[] = { 68, 255, 66, 177, 0, 147, 167, 255, 236, 74, 95, 169, 49, 65, 108, 64, 147, 1, 1, 1, 247, 63, 15 };
		const uint8_t page2[] = { 129, 247, 59, 45, 90, 109, 84, 255, 253, 96, 246, 32, 16, 31, 201, 41, 20, 1, 1, 1, 255, 79 };
		const uint8_t page3[] = { 31, 255, 226, 80, 67, 255, 254, 133, 103, 133, 75, 252, 74, 231, 116, 170, 213, 140, 136, 153, 231, 8, 198, 19, 122, 45, 140, 4, 6, 76, 183, 47, 192, 235, 8, 74, 48, 155, 206, 16, 169, 127, 31 };
		const uint8_t page4[] = { 22, 121, 188, 222, 81, 132, 218, 168, 3, 255, 117, 170, 92, 128, 64, 64, 127, 240, 161, 122, 162, 34, 64, 220, 231, 254, 170, 223, 227 };
		const uint8_t page5[] = { 1, 1, 255, 69, 102, 34, 99, 129, 96, 118, 50, 42, 19, 22, 228, 2, 2, 3, 21, 107, 157, 153, 13, 161, 24, 194, 109, 99, 255, 240 };
		const uint8_t page6[] = { 1, 1, 255, 204, 172, 180, 37, 56, 28, 11, 255, 226, 87, 39, 40, 20, 73, 202, 68, 165, 50, 66, 169, 25, 84, 140, 170, 182, 59, 157, 206, 231, 115, 178, 212, 200, 170, 70, 85, 35, 57, 153, 156, 204, 206, 102, 73, 69, 1, 255, 135 };
		const uint8_t page7[] = { 1, 1, 255, 238, 74, 172, 113, 53, 56, 154, 156, 77, 81, 206, 8, 75, 52, 186, 84, 140, 168, 104, 83, 37, 41, 147, 20, 73, 202, 36, 230, 229, 18, 114, 137, 57, 68, 212, 166, 74, 83, 37, 41, 146, 148, 201, 74, 100, 165, 50, 82, 153, 41, 76, 148, 164, 106, 113, 39, 40, 27, 155, 28, 80, 146, 134, 3, 254, 95 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 73, 73, 232, 181, 75, 157, 210, 173, 54, 170, 216, 191, 241, 43, 52, 225, 24, 198, 49, 147, 206, 17, 140, 38, 213, 63, 196, 174, 149, 90, 173, 86, 171, 99, 1, 1, 1, 255, 249, 255 };
		const uint8_t page1[] = { 16, 31, 34, 129, 55, 205, 207, 255, 246, 63, 228, 117, 91, 16, 36, 192, 64, 64, 127, 225 };
		const uint8_t page2[] = { 19, 163, 202, 49, 147, 205, 168, 242, 140, 40, 181, 79, 251, 60, 42, 95, 226, 92, 137, 11, 255, 35, 82, 224, 95, 254, 41, 58, 16, 8, 8, 15, 250, 127 };
		const uint8_t page3[] = { 1, 1, 50, 179, 194, 165, 254, 37, 115, 186, 85, 106, 172, 76, 243, 132, 99, 9, 189, 22, 198, 2, 3, 38, 91, 151, 224, 148, 139, 202, 48, 155, 206, 16, 169, 127, 31 };
		const uint8_t page4[] = { 1, 1, 252, 86, 169, 114, 1, 1, 1, 255, 189, 72, 7, 21, 111, 241 };
		const uint8_t page5[] = { 1, 1, 255, 70, 86, 35, 83, 129, 96, 118, 50, 42, 19, 16, 8, 8, 15, 118, 107, 157, 154, 112, 140, 97, 54, 177, 255, 248, 127 };
		const uint8_t page6[] = { 1, 1, 255, 204, 172, 180, 37, 82, 119, 155, 185, 155, 153, 153, 35, 205, 220, 145, 204, 201, 8, 202, 229, 114, 114, 129, 68, 156, 164, 74, 83, 36, 42, 145, 149, 72, 202, 169, 115, 185, 220, 238, 119, 59, 45, 76, 138, 164, 101, 82, 51, 153, 153, 204, 204, 230, 100, 148, 80, 31, 248, 127 };
		const uint8_t page7[] = { 1, 1, 255, 238, 74, 173, 85, 170, 216, 238, 118, 105, 194, 19, 66, 42, 26, 20, 201, 74, 70, 197, 18, 114, 129, 185, 185, 68, 156, 162, 78, 81, 53, 41, 146, 148, 201, 74, 100, 165, 50, 82, 153, 153, 204, 204, 230, 102, 115, 37, 41, 146, 156, 77, 138, 6, 230, 199, 20, 36, 161, 128, 255, 151 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 84, 52, 41, 152, 14, 37, 116, 163, 202, 73, 18, 179, 74, 49, 140, 38, 243, 121, 188, 225, 25, 61, 19, 240, 43, 165, 86, 173, 54, 170, 213, 108, 64, 32, 32, 63, 253, 63 };
		const uint8_t page1[] = { 252, 74, 231, 101, 170, 213, 106, 182, 63, 243, 169, 0, 254, 69, 100, 1, 196, 173, 4, 1, 1, 1, 254, 159 };
		const uint8_t page2[] = { 35, 1, 255, 233, 8, 84, 128, 64, 127, 36, 164, 84, 7, 255, 248, 149, 204, 7, 248, 255 };
		const uint8_t page3[] = { 1, 1, 50, 179, 189, 139, 252, 74, 231, 116, 170, 213, 104, 243, 132, 99, 9, 189, 22, 198, 2, 3, 39, 79, 240, 43, 60, 37, 24, 77, 230, 242, 153, 255, 31 };
		const uint8_t page4[] = { 1, 1, 252, 86, 169, 114, 1, 1, 1, 255, 189, 72, 7, 21, 143, 246 };
		const uint8_t page5[] = { 1, 1, 255, 70, 71, 35, 83, 129, 221, 42, 100, 172, 197, 2, 137, 92, 238, 123, 156, 9, 153, 0, 64, 127, 209, 154, 231, 102, 156, 35, 24, 77, 172, 127, 254, 31 };
		const uint8_t page6[] = { 1, 1, 255, 204, 172, 211, 37, 56, 28, 11, 254, 101, 114, 185, 41, 196, 156, 160, 81, 38, 57, 18, 148, 201, 10, 164, 101, 82, 35, 170, 92, 238, 119, 59, 157, 206, 233, 85, 169, 25, 84, 140, 168, 102, 115, 51, 57, 153, 37, 20, 7, 254, 31 };
		const uint8_t page7[] = { 1, 1, 255, 244, 86, 56, 154, 156, 77, 18, 38, 168, 232, 202, 75, 37, 186, 84, 140, 168, 104, 83, 37, 41, 27, 20, 73, 205, 205, 205, 206, 6, 167, 19, 83, 137, 162, 69, 12, 230, 102, 115, 51, 57, 153, 156, 204, 206, 102, 103, 51, 51, 153, 153 , 201, 16, 226, 106, 142, 140, 138, 144, 66, 89, 40, 15, 248, 255 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 69, 52, 146, 145, 77, 8, 170, 68, 118, 48, 31, 4, 164, 35, 39, 155, 209, 106, 181, 105, 188, 163, 9, 181, 139, 192, 236, 180, 121, 194, 48, 155, 205, 170, 128, 32, 32, 63, 252, 255 };
		const uint8_t page1[] = { 241, 43, 157, 210, 171, 83, 255, 252, 192, 127, 238, 96, 62, 38, 224, 32, 32, 63, 211 };
		const uint8_t page2[] = { 18, 34, 255, 169, 216, 191, 255, 188, 30, 196, 2, 3, 249, 149, 157, 192, 127, 255, 115, 185, 220, 128, 126, 95 };
		const uint8_t page3[] = { 1, 1, 50, 179, 189, 139, 252, 74, 231, 115, 185, 127, 248, 148, 144, 164, 96, 32, 45, 51, 255, 18, 186, 202, 50, 121, 188, 222, 82, 79, 227 };
		const uint8_t page4[] = { 1, 1, 252, 86, 169, 114, 255, 240, 59, 45, 86, 169, 114, 1, 1, 243, 41, 212, 128, 113, 89, 127, 95 };
		const uint8_t page5[] = { 1, 1, 255, 71, 40, 17, 170, 57, 221, 42, 70, 115, 38, 40, 20, 73, 138, 132, 101, 98, 1, 1, 255, 249, 68, 240, 43, 165, 30, 112, 140, 158, 137, 114, 255, 199 };
		const uint8_t page6[] = { 1, 1, 255, 204, 172, 210, 68, 56, 28, 11, 254, 103, 98, 51, 153, 49, 68, 156, 160, 81, 38, 57, 18, 148, 201, 10, 164, 101, 82, 50, 170, 89, 46, 119, 59, 157, 210, 173, 40, 198, 49, 132, 222, 81, 140, 99, 25, 53, 136, 7, 229 };
		const uint8_t page7[] = { 1, 1, 255, 244, 86, 56, 154, 156, 77, 78, 38, 168, 200, 234, 73, 68, 186, 84, 140, 168, 104, 83, 37, 41, 27, 20, 73, 202, 6, 230, 229, 18, 114, 137, 49, 196, 212, 166, 74, 83, 37, 41, 146, 148, 201, 14, 102, 102, 170, 102, 102, 115, 59, 45, 142, 231, 115, 178, 210, 17, 147, 0, 254, 31 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 84, 52, 146, 17, 205, 170, 128, 63, 137, 89, 167, 8, 198, 50, 121, 188, 225, 24, 194, 109, 98, 252, 74, 233, 85, 170, 213, 106, 181, 75, 144, 8, 8, 15, 255, 79 };
		const uint8_t page1[] = { 252, 14, 231, 101, 169, 127, 254, 181, 32, 31, 200, 172, 151, 32, 18, 42, 128, 128, 128, 255, 191 };
		const uint8_t page2[] = { 20, 155, 205, 230, 132, 115, 51, 57, 153, 152, 13, 32, 246, 32, 16, 31, 201, 41, 20, 1, 1, 145, 128, 255, 31 };
		const uint8_t page3[] = { 1, 1, 51, 164, 31, 255, 185, 92, 238, 149, 90, 180, 225, 24, 194, 111, 69, 177, 128, 128, 180, 211, 252, 10, 207, 9, 73, 230, 243, 121, 80, 191, 143 };
		const uint8_t page4[] = { 1, 1, 252, 30, 139, 99, 185, 0, 128, 255, 242, 59, 157, 203, 196, 174, 112, 39, 51, 1, 236, 176, 254, 255 };
		const uint8_t page5[] = { 1, 1, 255, 70, 71, 35, 83, 129, 221, 42, 70, 115, 38, 32, 16, 28, 21, 172, 95, 254, 37, 101, 162, 220, 236, 211, 132, 99, 9, 181, 139, 255, 199 };
		const uint8_t page6[] = { 226, 87, 59, 159, 129, 92, 238, 119, 32, 31, 249, 21, 140, 142, 70, 167, 3, 129, 127, 246, 41, 147, 20, 73, 202, 5, 18, 99, 145, 41, 76, 144, 170, 70, 85, 35, 42, 165, 206, 231, 115, 185, 220, 236, 172, 108, 170, 170, 70, 74, 170, 70, 74, 138, 102, 106, 76, 102, 115, 50, 74, 40, 15, 252, 63 };
		const uint8_t page7[] = { 52, 102, 40, 31, 255, 221, 28, 153, 200, 7, 252, 73, 85, 142, 38, 167, 19, 83, 137, 170, 57, 186, 146, 81, 46, 149, 35, 42, 26, 20, 201, 74, 70, 197, 18, 114, 129, 185, 185, 68, 156, 162, 78, 81, 53, 41, 146, 148, 201, 74, 100, 165, 50, 82, 153, 153, 204, 204, 230, 102, 115, 37, 41, 146, 156, 77, 138, 6, 232, 167, 20, 36, 161, 128, 255, 151 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 84, 52, 147, 209, 106, 151, 32, 31, 197, 40, 243, 132, 99, 24, 198, 49, 140, 158, 137, 114, 252, 89, 170, 181, 90, 173, 86, 171, 86, 80, 16, 16, 31, 254, 191 };
		const uint8_t page1[] = { 252, 74, 231, 101, 169, 127, 254, 242, 64, 31, 196, 234, 182, 47, 255, 238, 210, 1, 1, 1, 255, 135 };
		const uint8_t page2[] = { 21, 140, 99, 24, 198, 49, 147, 204, 255, 255, 188, 30, 196, 2, 3, 249, 36, 230, 96, 32, 32, 63, 233 };
		const uint8_t page3[] = { 1, 1, 51, 164, 30, 197, 254, 37, 115, 185, 217, 106, 180, 121, 194, 49, 132, 222, 139, 99, 1, 117, 163, 205, 232, 181, 90, 60, 222, 109, 72, 173, 203, 240, 74, 69, 231, 8, 198, 18, 140, 63, 219 };
		const uint8_t page4[] = { 1, 1, 252, 86, 169, 114, 1, 1, 255, 8, 66, 139, 99, 251, 157, 150, 143, 40, 84, 128, 113, 86, 255, 31 };
		const uint8_t page5[] = { 103, 156, 35, 9, 181, 90, 81, 140, 100, 213, 48, 31, 230, 202, 196, 76, 112, 59, 165, 72, 206, 100, 196, 2, 2, 3, 221, 154, 231, 102, 155, 202, 48, 155, 85, 63, 252, 63 };
		const uint8_t page6[] = { 21, 133, 22, 199, 114, 196, 174, 149, 105, 70, 0, 63, 253, 76, 142, 70, 197, 3, 129, 127, 252, 73, 138, 36, 229, 2, 137, 49, 76, 148, 166, 72, 85, 35, 42, 145, 149, 82, 231, 115, 185, 220, 238, 118, 90, 153, 21, 72, 202, 164, 101, 82, 51, 153, 153, 204, 201, 40, 160, 63, 240 };
		const uint8_t page7[] = { 1, 1, 255, 238, 74, 172, 113, 53, 56, 154, 156, 77, 81, 205, 212, 150, 105, 116, 169, 25, 80, 208, 166, 74, 82, 54, 40, 147, 148, 13, 205, 202, 36, 229, 18, 99, 137, 169, 76, 148, 166, 74, 83, 37, 41, 146, 148, 205, 10, 102, 103, 51, 66, 153, 41, 76, 148, 226, 108, 80, 55, 54, 56, 161, 37, 12, 7, 252, 191 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 186, 209, 229, 24, 41, 178, 170, 177, 172, 33, 66, 255, 252, 138, 205, 40, 198, 79, 55, 155, 205, 231, 8, 201, 170, 159, 129, 93, 42, 181, 90, 173, 86, 169, 114, 1, 1, 1, 255, 233 };
		const uint8_t page1[] = { 245, 44, 136, 206, 165, 115, 255, 254, 180, 32, 31, 200, 172, 128, 56, 149, 128, 64, 64, 127, 219 };
		const uint8_t page2[] = { 1, 255, 239, 7, 177, 0, 128, 254, 73, 72, 167, 255, 180, 33, 54, 170, 210, 17, 140, 158, 139, 86, 148, 144, 7, 254, 95 };
		const uint8_t page3[] = { 1, 1, 51, 164, 30, 197, 254, 37, 115, 185, 217, 106, 180, 121, 194, 49, 132, 222, 139, 99, 1, 238, 180, 121, 70, 19, 121, 188, 225, 34, 255, 153, 90, 15, 40, 194, 111, 56, 70, 103, 252, 127 };
		const uint8_t page4[] = { 58, 173, 30, 111, 69, 170, 213, 166, 3, 254, 107, 84, 185, 0, 128, 128, 255, 161, 78, 164, 3, 138, 195, 251, 255 };
		const uint8_t page5[] = { 20, 148, 97, 55, 155, 202, 79, 68, 185, 0, 255, 230, 202, 196, 106, 112, 59, 165, 72, 206, 100, 196, 2, 2, 3, 221, 154, 231, 102, 155, 202, 48, 155, 85, 63, 252, 63 };
		const uint8_t page6[] = { 1, 1, 255, 204, 172, 100, 114, 53, 56, 28, 11, 255, 226, 76, 81, 39, 40, 20, 73, 142, 68, 165, 50, 66, 169, 25, 85, 106, 151, 59, 157, 206, 231, 115, 178, 213, 106, 70, 85, 35, 42, 145, 156, 204, 206, 102, 71, 85, 1, 255, 135 };
		const uint8_t page7[] = { 1, 1, 255, 238, 74, 172, 113, 53, 56, 154, 156, 77, 81, 145, 212, 150, 105, 116, 169, 25, 80, 208, 166, 74, 82, 54, 40, 147, 148, 13, 205, 202, 36, 229, 18, 99, 137, 169, 76, 148, 166, 74, 83, 51, 57, 153, 156, 204, 206, 102, 103, 51, 51, 153, 161, 76, 148, 226, 108, 81, 39, 54, 56, 161, 37, 12, 7, 252, 191 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 192, 236, 211, 132, 80, 213, 209, 145, 78, 70, 101, 82, 255, 252, 82, 144, 140, 158, 111, 55, 155, 205, 230, 242, 140, 38, 223, 114, 178, 213, 166, 243, 121, 189, 22, 168, 2, 3, 226, 96, 63, 199 };
		const uint8_t page1[] = { 68, 69, 130, 26, 69, 12, 230, 102, 115, 51, 42, 159, 255, 243, 1, 255, 185, 128, 248, 155, 128, 232, 168, 229, 252, 15, 247, 56, 26, 128, 244 };
		const uint8_t page2[] = { 254, 7, 114, 1, 222, 15, 98, 1, 1, 252, 202, 207, 0, 31, 238, 86, 90, 173, 85, 141, 202, 7, 114, 1, 249, 127 };
		const uint8_t page3[] = { 28, 74, 229, 241, 40, 19, 162, 128, 250, 29, 32, 246, 47, 241, 43, 157, 206, 203, 85, 163, 206, 17, 140, 38, 243, 107, 24, 8, 11, 200, 255, 196, 172, 240, 148, 158, 111, 55, 148, 155, 247 };
		const uint8_t page4[] = { 19, 171, 77, 170, 151, 32, 31, 255, 193, 106, 151, 32, 16, 16, 31, 244, 42, 80, 128, 113, 73, 127, 111 };
		const uint8_t page5[] = { 1, 1, 255, 70, 86, 35, 83, 129, 220, 136, 170, 70, 115, 38, 32, 16, 16, 30, 236, 215, 59, 52, 222, 81, 132, 218, 169, 255, 225 };
		const uint8_t page6[] = { 1, 1, 255, 204, 172, 100, 114, 53, 56, 28, 11, 255, 226, 76, 81, 39, 40, 20, 73, 138, 100, 165, 51, 50, 170, 213, 106, 181, 75, 157, 206, 231, 116, 170, 213, 106, 181, 105, 188, 222, 111, 69, 177, 0, 255, 47 };
		const uint8_t page7[] = { 1, 1, 255, 236, 166, 202, 144, 53, 56, 154, 156, 77, 81, 149, 148, 154, 45, 85, 169, 25, 204, 204, 230, 74, 113, 53, 56, 27, 155, 155, 155, 156, 9, 202, 36, 199, 34, 82, 153, 41, 76, 144, 212, 212, 204, 212, 212, 204, 212, 212, 204, 230, 102, 115, 51, 57, 154, 20, 201, 78, 38, 197, 18, 115, 99, 140, 38, 160, 63, 227 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 193, 42, 211, 132, 81, 17, 209, 145, 18, 79, 67, 255, 252, 78, 173, 40, 198, 79, 55, 155, 205, 231, 8, 201, 232, 159, 129, 89, 106, 180, 121, 189, 22, 171, 98, 1, 1, 153, 89, 104, 242, 140, 97, 55, 162, 92, 191, 252, 127 };
		const uint8_t page1[] = { 73, 181, 90, 111, 40, 201, 232, 181, 105, 73, 63, 233, 82, 1, 255, 19, 1, 240, 86, 1, 1, 1, 254, 159 };
		const uint8_t page2[] = { 20, 36, 63, 251, 157, 148, 141, 170, 159, 253, 96, 246, 32, 16, 31, 204, 171, 7, 1, 255, 254, 5, 115, 1, 254, 63 };
		const uint8_t page3[] = { 252, 14, 228, 3, 254, 71, 72, 61, 139, 252, 74, 231, 115, 178, 213, 104, 243, 132, 99, 9, 188, 218, 198, 2, 2, 211, 79, 240, 43, 60, 37, 39, 155, 205, 229, 37, 254, 31 };
		const uint8_t page4[] = { 1, 1, 252, 86, 169, 114, 1, 1, 1, 255, 66, 144, 15, 129, 86, 71, 248, 255 };
		const uint8_t page5[] = { 1, 1, 255, 71, 55, 35, 83, 129, 217, 104, 102, 114, 53, 56, 28, 9, 136, 4, 4, 5, 221, 174, 118, 105, 188, 163, 9, 181, 82, 229, 255, 143 };
		const uint8_t page6[] = { 1, 1, 255, 204, 172, 100, 114, 54, 40, 28, 11, 255, 177, 76, 152, 162, 78, 110, 81, 38, 41, 146, 148, 201, 10, 164, 101, 84, 185, 220, 238, 119, 59, 157, 206, 233, 83, 34, 169, 25, 84, 140, 170, 70, 115, 51, 57, 153, 29, 84, 7, 254, 31 };
		const uint8_t page7[] = { 1, 1, 255, 238, 74, 172, 113, 53, 56, 154, 156, 77, 81, 205, 212, 150, 75, 99, 34, 169, 25, 80, 208, 166, 74, 82, 54, 40, 147, 148, 13, 205, 202, 36, 199, 19, 83, 145, 41, 76, 148, 166, 74, 83, 36, 57, 153, 156, 204, 206, 102, 103, 51, 51, 153, 161, 76, 148, 226, 108, 81, 39, 54, 56, 161, 36, 208, 7, 252, 191 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 73, 70, 105, 115, 185, 221, 42, 182, 59, 157, 210, 174, 127, 230, 86, 90, 60, 163, 24, 198, 49, 140, 99, 39, 162, 216, 191, 18, 185, 217, 106, 181, 90, 165, 204, 4, 4, 7, 255, 231 };
		const uint8_t page1[] = { 240, 74, 173, 33, 24, 198, 49, 132, 218, 199, 254, 148, 48, 31, 196, 172, 182, 32, 73, 128, 128, 128, 255, 195 };
		const uint8_t page2[] = { 20, 155, 205, 230, 102, 115, 51, 57, 153, 152, 13, 32, 246, 32, 16, 31, 204, 233, 35, 1, 1, 1, 255, 79 };
		const uint8_t page3[] = { 1, 1, 51, 164, 91, 255, 177, 220, 238, 118, 90, 173, 30, 112, 140, 99, 38, 170, 92, 128, 127, 255, 140, 19, 252, 10, 177, 121, 194, 50, 121, 194, 21, 47, 227 };
		const uint8_t page4[] = { 1, 1, 252, 86, 169, 114, 1, 1, 1, 255, 189, 72, 7, 20, 151, 246 };
		const uint8_t page5[] = { 1, 1, 255, 70, 71, 35, 83, 129, 221, 42, 70, 115, 38, 32, 16, 16, 30, 236, 216, 21, 154, 111, 40, 194, 109, 84, 255, 240 };
		const uint8_t page6[] = { 1, 1, 255, 204, 172, 210, 53, 56, 28, 15, 255, 137, 33, 76, 152, 162, 78, 110, 81, 38, 57, 18, 148, 201, 10, 164, 101, 85, 170, 92, 238, 119, 59, 157, 206, 203, 85, 169, 25, 84, 140, 168, 102, 115, 51, 57, 153, 29, 84, 7, 254, 31 };
		const uint8_t page7[] = { 1, 1, 255, 236, 136, 202, 113, 53, 56, 154, 156, 77, 81, 149, 148, 150, 75, 101, 169, 25, 80, 208, 166, 74, 113, 54, 40, 147, 148, 13, 205, 202, 36, 229, 18, 99, 137, 169, 76, 148, 166, 74, 83, 51, 57, 153, 156, 204, 206, 102, 103, 51, 51, 153, 161, 76, 148, 226, 106, 113, 39, 54, 72, 66, 106, 3, 254, 63 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page1[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page2[] = { 1, 226, 119, 59, 144, 8, 8, 8, 8, 8, 15, 253, 255 };
		const uint8_t page3[] = { 255, 243, 84, 101, 171, 77, 63, 193, 40, 242, 147, 85, 46, 64, 32, 32, 32, 32, 63, 255, 111 };
		const uint8_t page4[] = { 4, 171, 77, 229, 24, 77, 170, 182, 59, 151, 240, 59, 45, 90, 112, 140, 97, 55, 162, 213, 46, 119, 32, 16, 16, 16, 31, 235 };
		const uint8_t page5[] = { 1, 1, 242, 59, 157, 150, 171, 85, 163, 205, 230, 243, 121, 188, 222, 110, 112, 35, 119, 1, 1, 1, 241, 43, 165, 83, 255, 135 };
		const uint8_t page6[] = { 1, 1, 255, 254, 167, 19, 83, 137, 170, 58, 42, 58, 50, 34, 188, 218, 198, 176, 140, 158, 139, 99, 185, 0, 249, 21, 153, 24, 209, 158, 72, 105, 5, 53, 117, 53, 117, 53, 117, 53, 117, 53, 117, 53, 121, 194, 49, 132, 219, 254, 255 };
		const uint8_t page7[] = { 1, 1, 1, 1, 82, 185, 217, 106, 180, 121, 161, 28, 204, 206, 102, 103, 36, 52, 138, 26, 69, 13, 34, 134, 145, 67, 57, 153, 36, 164, 206, 108, 75, 35, 50, 1, 255, 254, 31 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page1[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page2[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page3[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page4[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page5[] = { 254, 7, 115, 1, 1, 1, 1, 1, 1, 253, 78, 233, 85, 163, 205, 230, 127, 203 };
		const uint8_t page6[] = { 252, 78, 84, 75, 158, 231, 115, 186, 85, 106, 181, 105, 188, 222, 111, 55, 155, 177, 43, 169, 171, 162, 163, 159, 224, 132, 178, 122, 144, 15, 254, 71, 72, 69, 16, 253, 206, 40, 106, 234, 106, 204, 108, 172, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 110, 119, 59, 157, 150, 171, 71, 148, 97, 52, 255, 31 };
		const uint8_t page7[] = { 1, 34, 185, 220, 238, 119, 59, 157, 206, 231, 114, 255, 245, 53, 56, 34, 169, 179, 202, 72, 73, 20, 67, 137, 169, 196, 212, 226, 106, 113, 53, 56, 154, 156, 77, 78, 38, 167, 19, 83, 138, 26, 69, 13, 34, 132, 177, 140, 24, 209, 145, 209, 82, 4, 2, 3, 255, 219 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
	{
		const uint8_t M = 1 << 3; // k = 3の意味
		const uint8_t page0[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		const uint8_t page1[] = { 255, 254, 7, 115, 178, 213, 106, 181, 90, 173, 86, 171, 99, 185, 0, 128, 128, 254, 133, 116, 170, 209, 230, 243, 121, 188, 222, 111, 55, 155, 209, 108, 127, 255, 195 };
		const uint8_t page2[] = { 255, 138, 70, 136, 3, 255, 130, 176, 8, 8, 10, 57, 128, 255, 248, 171, 255, 240 };
		const uint8_t page3[] = { 255, 32, 31, 255, 226, 2, 2, 3, 32, 31, 255, 211, 255, 31 };
		const uint8_t page4[] = { 255, 18, 144, 15, 255, 224, 2, 2, 3, 64, 31, 255, 132, 139, 255, 31 };
		const uint8_t page5[] = { 255, 238, 241, 147, 85, 46, 119, 59, 157, 206, 231, 115, 185, 217, 106, 211, 131, 255, 249, 34, 50, 213, 166, 242, 140, 100, 243, 121, 188, 225, 24, 194, 109, 85, 114, 102, 79, 254, 103, 72, 70, 79, 54, 170, 213, 106, 181, 90, 173, 86, 143, 56, 70, 77, 255, 247 };
		const uint8_t page6[] = { 1, 1, 1, 253, 10, 233, 85, 170, 213, 106, 181, 90, 173, 82, 230, 2, 2, 3, 254, 127 };
		const uint8_t page7[] = { 1, 1, 1, 1, 1, 1, 1, 1, 143 };
		SSD1306_drawRLERiceImage(0, 0, page0, sizeof(page0), M);
		SSD1306_drawRLERiceImage(0, 1, page1, sizeof(page1), M);
		SSD1306_drawRLERiceImage(0, 2, page2, sizeof(page2), M);
		SSD1306_drawRLERiceImage(0, 3, page3, sizeof(page3), M);
		SSD1306_drawRLERiceImage(0, 4, page4, sizeof(page4), M);
		SSD1306_drawRLERiceImage(0, 5, page5, sizeof(page5), M);
		SSD1306_drawRLERiceImage(0, 6, page6, sizeof(page6), M);
		SSD1306_drawRLERiceImage(0, 7, page7, sizeof(page7), M);
		ESP_ERROR_CHECK(i2c_master_transmit(ssd1306_handle, ssd1306_canvas, sizeof(ssd1306_canvas), 1000));
	}
	vTaskDelay(120 / portTICK_PERIOD_MS);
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

