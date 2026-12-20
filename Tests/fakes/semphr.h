typedef int StaticSemaphore_t;
typedef int *SemaphoreHandle_t;
#define xSemaphoreCreateMutexStatic(p) (p)
int xSemaphoreTake(SemaphoreHandle_t p, unsigned timeout);
int xSemaphoreGive(SemaphoreHandle_t p);
