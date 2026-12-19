#ifndef COMM_H
#define COMM_H
#ifdef __cplusplus
extern "C"
{
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define FX_EOK      0
#define FX_ERROR   -1

#define ArrayLength(a)  (sizeof(a)/sizeof((a)[0]))

#define FX_ERR(fmt, ...)   fprintf(stderr, "[ERR] " fmt, ##__VA_ARGS__)
#define FX_LOG(fmt, ...)   fprintf(stdout, "[LOG] " fmt, ##__VA_ARGS__)
#define FX_DBG(fmt, ...)   fprintf(stdout, "[DBG] " fmt, ##__VA_ARGS__)

#define DT_PRIVATE   static

static inline void *dt_calloc(size_t n, size_t size)
{
    return calloc(n, size);
}
uint16_t CRC16_Check(uint8_t *puchMsg, uint32_t usDataLen);

#ifdef __cplusplus
}
#endif
#endif // COMM_H
