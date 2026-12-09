/**
 * oled.c  SSD1306 128x64 OLED 驱动（I2C2，HAL 库）
 *
 * 思路：
 *   1. 单片机 RAM 里开一个 8x128 = 1024 字节的“缓冲区” g_buf，和屏幕上的点一一对应。
 *   2. 画字符只改 g_buf，不碰 I2C，很快。
 *   3. OLED_Refresh 一次性把 1024 字节通过 I2C 发给屏幕。
 *
 * SSD1306 的 I2C 规矩：每次传输 = 设备地址 + 1 个控制字节 + 若干数据。
 *   控制字节 0x00：后面跟的全是“命令”（比如开屏、设对比度）
 *   控制字节 0x40：后面跟的全是“显示数据”（每字节 = 一列 8 个点）
 * HAL_I2C_Mem_Write 的“内存地址”参数正好用来发这个控制字节。
 */
#include "oled.h"
#include "oled_font.h"
#include "i2c.h"          /* 里面声明了 CubeMX 生成的 hi2c2 */

/* 7 位地址 0x3C，HAL 要求左移 1 位传进去 = 0x78。
 * 模块背面若把电阻焊在 0x7A 档，就改成 0x7A。 */
#define OLED_ADDR        0x78
#define OLED_CTRL_CMD    0x00
#define OLED_CTRL_DATA   0x40
#define OLED_TIMEOUT_MS  100

static uint8_t g_buf[8][128];   /* g_buf[page][x]：第 page 页第 x 列的 8 个点 */

/* 发一串命令 */
static HAL_StatusTypeDef oled_cmds(const uint8_t *cmds, uint16_t n)
{
    return HAL_I2C_Mem_Write(&hi2c2, OLED_ADDR, OLED_CTRL_CMD,
                             I2C_MEMADD_SIZE_8BIT, (uint8_t *)cmds, n, OLED_TIMEOUT_MS);
}

HAL_StatusTypeDef OLED_Init(void)
{
    /* SSD1306 上电后要等电压稳定再发命令 */
    HAL_Delay(100);

    /* 先问一声“0x78 在吗”，屏幕不应答就直接返回错误，方便查接线 */
    if (HAL_I2C_IsDeviceReady(&hi2c2, OLED_ADDR, 3, OLED_TIMEOUT_MS) != HAL_OK)
        return HAL_ERROR;

    static const uint8_t init_cmds[] = {
        0xAE,       /* 关显示，配置期间不乱闪 */
        0xD5, 0x80, /* 内部时钟分频/振荡频率，用推荐值 */
        0xA8, 0x3F, /* 复用率 = 64 行（0x3F = 63） */
        0xD3, 0x00, /* 垂直偏移 0 */
        0x40,       /* 显示起始行 = 0 */
        0x8D, 0x14, /* 打开内部电荷泵：模块只给 3.3V，屏幕需要的高压靠它升出来，不开屏幕不亮 */
        0x20, 0x00, /* 水平寻址模式：写满一页自动跳下一页，Refresh 才能一口气写 1024 字节 */
        0xA1,       /* 列左右翻转（配合模块的排线方向，字才是正的） */
        0xC8,       /* 行上下翻转（同上） */
        0xDA, 0x12, /* COM 引脚配置，128x64 用 0x12 */
        0x81, 0xCF, /* 对比度（亮度）0x00~0xFF */
        0xD9, 0xF1, /* 预充电周期 */
        0xDB, 0x40, /* VCOMH 电压 */
        0xA4,       /* 按显存内容显示（0xA5 = 全屏点亮，测试用） */
        0xA6,       /* 正常显示：1 = 亮（0xA7 = 反色） */
        0xAF        /* 开显示 */
    };
    if (oled_cmds(init_cmds, sizeof(init_cmds)) != HAL_OK)
        return HAL_ERROR;

    OLED_Clear();
    return OLED_Refresh();
}

void OLED_Clear(void)
{
    for (uint8_t p = 0; p < 8; p++)
        for (uint8_t x = 0; x < 128; x++)
            g_buf[p][x] = 0x00;
}

HAL_StatusTypeDef OLED_Refresh(void)
{
    /* 写入窗口设成整屏：列 0~127，页 0~7，写指针回到左上角 */
    static const uint8_t win[] = { 0x21, 0x00, 0x7F, 0x22, 0x00, 0x07 };
    if (oled_cmds(win, sizeof(win)) != HAL_OK)
        return HAL_ERROR;

    /* 1024 字节一次发完。100kHz 下约 1024x9 位 / 100000 ≈ 92ms（估算）。
     * 二维数组在内存里是连续的，所以 &g_buf[0][0] 起的 1024 字节就是整屏。 */
    return HAL_I2C_Mem_Write(&hi2c2, OLED_ADDR, OLED_CTRL_DATA, I2C_MEMADD_SIZE_8BIT,
                             &g_buf[0][0], sizeof(g_buf), 1000);
}

void OLED_ShowChar(uint8_t x, uint8_t page, char c)
{
    if (x > 120 || page > 7)          /* 放不下一个 8 列宽的字，直接不画 */
        return;
    if (c < 0x20 || c > 0x7E)         /* 字模表只有可显示的 ASCII，其他字符画成 '?' */
        c = '?';

    const uint8_t *glyph = OLED_FONT8x8[c - 0x20];
    for (uint8_t i = 0; i < 8; i++)
        g_buf[page][x + i] = glyph[i];
}

void OLED_ShowString(uint8_t x, uint8_t page, const char *s)
{
    while (*s != '\0' && x <= 120) {  /* 到行尾就停，不自动换行 */
        OLED_ShowChar(x, page, *s);
        x += 8;
        s++;
    }
}

/* 显示整数，右对齐占 width 个字符宽，不够的左边补空格。
 * 例：OLED_ShowNum(0, 2, 25, 4) 显示 "  25"。
 * 固定宽度是为了数字变短时（比如 100 变 99）把旧的那一位盖掉。 */
void OLED_ShowNum(uint8_t x, uint8_t page, int32_t num, uint8_t width)
{
    char tmp[12];                     /* int32 最多 10 位数字 + 负号 + 结束符 */
    uint8_t len = 0;
    uint32_t u = (num < 0) ? (uint32_t)(-(num + 1)) + 1u : (uint32_t)num;

    do {                              /* 先从个位开始倒着取出每一位 */
        tmp[len++] = (char)('0' + u % 10u);
        u /= 10u;
    } while (u != 0u);
    if (num < 0)
        tmp[len++] = '-';

    for (uint8_t i = len; i < width; i++) {   /* 左边补空格 */
        OLED_ShowChar(x, page, ' ');
        x += 8;
    }
    while (len > 0) {                 /* 再倒着画出来，顺序就正了 */
        OLED_ShowChar(x, page, tmp[--len]);
        x += 8;
    }
}
