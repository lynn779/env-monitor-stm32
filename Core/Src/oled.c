/* SSD1306, horizontal addressing. Only the display task owns this buffer. */
#include "oled.h"
#include "oled_font.h"
#include "env_bus.h"
#include <string.h>

static uint8_t g_buf[8][128];
static uint8_t first[8], end_col[8], address;
static uint16_t payload;

static void invalidate(void)
{
    for (unsigned p = 0; p < 8; ++p) {
        first[p] = 0;
        end_col[p] = 128;
    }
}

HAL_StatusTypeDef OLED_Init(void)
{
    static const uint8_t init_cmds[] = {
        0xAE,       /* 关显示，配置期间不乱闪 */
        0xD5, 0x80, /* 内部时钟分频/振荡频率，用推荐值 */
        0xA8, 0x3F, /* 复用率 = 64 行（0x3F = 63） */
        0xD3, 0x00, /* 垂直偏移 0 */
        0x40,       /* 显示起始行 = 0 */
        0x8D, 0x14, /* 打开内部电荷泵：模块只给 3.3V，屏幕需要的高压靠它升出来，不开屏幕不亮 */
        0x20, 0x00, /* 水平寻址，刷新时指定单页窗口 */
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
    invalidate();
    address = 0x3c;
    if (Bus_Oled(address, init_cmds, sizeof init_cmds, NULL, 0)) return HAL_OK;
    address = 0x3d;
    return Bus_Oled(address, init_cmds, sizeof init_cmds, NULL, 0) ? HAL_OK : HAL_ERROR;
}

uint8_t OLED_Address(void)
{
    return address;
}

uint16_t OLED_Payload(void)
{
    return payload;
}

void OLED_Clear(void)
{
    memset(g_buf, 0, sizeof g_buf);
    invalidate();
}

HAL_StatusTypeDef OLED_Refresh(void)
{
    payload = 0;
    for (uint8_t p = 0; p < 8; ++p) {
        if (first[p] >= end_col[p]) continue;
        uint8_t win[] = {0x21, first[p], (uint8_t)(end_col[p] - 1), 0x22, p, p};
        uint8_t width = end_col[p] - first[p];
        if (!Bus_Oled(address, win, sizeof win, &g_buf[p][first[p]], width))
            return HAL_ERROR;
        payload += width;
        first[p] = 128;
        end_col[p] = 0;
    }
    return HAL_OK;
}

void OLED_ShowChar(uint8_t x, uint8_t page, char c)
{
    if (x > 120 || page > 7)          /* 放不下一个 8 列宽的字，直接不画 */
        return;
    if (c < 0x20 || c > 0x7E)         /* 字模表只有可显示的 ASCII，其他字符画成 '?' */
        c = '?';

    const uint8_t *glyph = OLED_FONT8x8[c - 0x20];
    if (!memcmp(&g_buf[page][x], glyph, 8)) return;
    memcpy(&g_buf[page][x], glyph, 8);
    if (x < first[page]) first[page] = x;
    if (x + 8 > end_col[page]) end_col[page] = x + 8;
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
