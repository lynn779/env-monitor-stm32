#include "env_bus.h"
#include "i2c.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#define IO_MS 30u
static StaticSemaphore_t storage;
static SemaphoreHandle_t mutex;
static BusStats stats;

void Bus_Init(void)
{
    mutex = xSemaphoreCreateMutexStatic(&storage);
    if (!mutex) Error_Handler();
}

BusStats Bus_Stats(void)
{
    BusStats copy;
    taskENTER_CRITICAL();
    copy = stats;
    taskEXIT_CRITICAL();
    return copy;
}

static bool acquire(uint32_t *start)
{
    if (xSemaphoreTake(mutex, pdMS_TO_TICKS(60)) != pdTRUE) {
        taskENTER_CRITICAL();
        ++stats.timeouts;
        taskEXIT_CRITICAL();
        return false;
    }
    *start = HAL_GetTick();
    return true;
}

static bool finish(HAL_StatusTypeDef rc, uint32_t start, bool page)
{
    if (rc != HAL_OK) {
        uint32_t error = HAL_I2C_GetError(&hi2c2);
        /* A missing device (address NACK) is not a bus fault. No unbounded
           retries, even when an external device keeps SDA or SCL low. */
        if (rc == HAL_TIMEOUT || rc == HAL_BUSY || (error & HAL_I2C_ERROR_TIMEOUT))
            ++stats.timeouts;
        if (rc != HAL_ERROR || error != HAL_I2C_ERROR_AF) {
            ++stats.resets;
            HAL_StatusTypeDef stopped = HAL_I2C_DeInit(&hi2c2);
            HAL_StatusTypeDef started = HAL_I2C_Init(&hi2c2);
            if (stopped != HAL_OK || started != HAL_OK) ++stats.reset_errors;
        }
    }
    uint32_t duration = HAL_GetTick() - start;
    if (duration > stats.max_ms) stats.max_ms = duration;
    if (page && duration > stats.page_max_ms) stats.page_max_ms = duration;
    if (xSemaphoreGive(mutex) != pdTRUE) Error_Handler();
    return rc == HAL_OK;
}

bool Bus_Send(uint8_t addr, const uint8_t *bytes, uint16_t n)
{
    uint32_t start;
    if (!acquire(&start)) return false;
    return finish(HAL_I2C_Master_Transmit(&hi2c2, addr << 1, (uint8_t *)bytes, n, IO_MS),
                  start, false);
}

bool Bus_Read(uint8_t addr, uint8_t *bytes, uint16_t n)
{
    uint32_t start;
    if (!acquire(&start)) return false;
    HAL_StatusTypeDef rc = HAL_I2C_Master_Receive(&hi2c2, addr << 1, bytes, n, IO_MS);
    if (rc == HAL_OK && hi2c2.XferCount != 0) rc = HAL_ERROR;
    return finish(rc, start, false);
}

bool Bus_Oled(uint8_t addr, const uint8_t *cmd, uint16_t n,
              const uint8_t *pixels, uint16_t width)
{
    uint32_t start;
    if (!acquire(&start)) return false;
    uint16_t address = (uint16_t)addr << 1;
    HAL_StatusTypeDef rc = HAL_I2C_Mem_Write(&hi2c2, address, 0, I2C_MEMADD_SIZE_8BIT,
                                             (uint8_t *)cmd, n, IO_MS);
    if (rc == HAL_OK && width)
        rc = HAL_I2C_Mem_Write(&hi2c2, address, 0x40, I2C_MEMADD_SIZE_8BIT,
                               (uint8_t *)pixels, width, IO_MS);
    return finish(rc, start, width != 0);
}
