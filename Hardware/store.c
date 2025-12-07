#include "store.h"
#include "W25Q64.h"

/* 固定存储地址（在一个4KB扇区内即可） */
#define STORE_ADDR   0x000000
#define STORE_MAGIC  0xA5A55A5A

static StoreRecord_t g_cache;

/**
 * @brief  计算简单校验和
 */
static uint16_t calc_sum(const StoreRecord_t *r)
{
    return (uint16_t)(r->pot + r->ntc + r->ldr +
                      (uint16_t)(r->magic) + (uint16_t)(r->magic >> 16));
}

void Store_Init(void)
{
    /* 上电读一次，缓存到RAM（读失败也没关系） */
    Store_Read(&g_cache);
}

uint8_t Store_Read(StoreRecord_t *out)
{
    StoreRecord_t tmp;
    W25Q64_ReadData(STORE_ADDR, (uint8_t *)&tmp, sizeof(tmp));

    /* 校验magic与sum */
    if (tmp.magic != STORE_MAGIC) return 0;
    if (tmp.sum != calc_sum(&tmp)) return 0;

    if (out) *out = tmp;
    g_cache = tmp;
    return 1;
}

uint8_t Store_Write(uint16_t pot, uint16_t ntc, uint16_t ldr)
{
    StoreRecord_t rec;
    rec.magic = STORE_MAGIC;
    rec.pot   = pot;
    rec.ntc   = ntc;
    rec.ldr   = ldr;
    rec.rsv   = 0;
    rec.sum   = calc_sum(&rec);

    /* NOR Flash：写之前必须先擦除扇区 */
    W25Q64_SectorErase(STORE_ADDR);
    W25Q64_PageProgram(STORE_ADDR, (uint8_t *)&rec, sizeof(rec));

    g_cache = rec;
    return 1;
}
