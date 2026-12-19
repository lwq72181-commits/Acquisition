#ifndef MODBUSTYPE_H
#define MODBUSTYPE_H

#include <modbus.h>
#include <pthread.h>
#define MAX_SLAVES 20
#define POLL_INTERVAL 1000000 // 1秒
#define MODBUS_PARAM_FILE "modbusParam"
typedef struct {
    int slave_id;
    int addr_start;
    int addr_end;
    int addr_length;
    int function_code;
    int is_connected;
    pthread_mutex_t mutex;
    modbus_t *ctx;
    uint8_t buf[256];
} slave_device_t;

typedef struct {
    int count;
    int update;
    int cycletime;
} slave_param_t;


#endif // MODBUSTYPE_H
