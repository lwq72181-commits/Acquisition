#ifndef MODBUSRTU_H
#define MODBUSRTU_H
#include <QObject>
#include<QDebug>
#include "modbustype.h"
#include "JsonFileHandle.h"

class modbusRTU :public QObject
{
    Q_OBJECT
public:
    modbusRTU();
public:
    int init_modbus(slave_device_t *slaves,slave_param_t *param);
private:
    void attempt_reconnect(modbus_t *ctx);
    void mark_slave_connected(int slave_id);
    void mark_slave_disconnected(int slave_id);
    void main_polling_loop(modbus_t *ctx);
    void poll_coils(modbus_t *ctx, slave_device_t *slaves);
    void poll_discrete_inputs(modbus_t *ctx, slave_device_t *slaves);
    void poll_input_registers(modbus_t *ctx, slave_device_t *slaves);
    void poll_holding_registers(modbus_t *ctx, slave_device_t *slaves);
    int add_slave_device(int slave_id, modbus_t *ctx);
    modbus_t* init_modbus_master(const char *device, int baud, char parity,
                               int data_bit, int stop_bit);
    int save_modbusparam();
    int load_modbusparam();
    int refresh_modbus();
    void storeModbusIndex();
public slots:
    int modbusHandle();
protected:
    slave_device_t *m_slaves;
    //slave_device_t slaves[MAX_SLAVES];
    modbus_t *m_ctx;
    slave_param_t *m_param;
    JSONFileHandle m_JSONHandle;
    QJsonArray m_array;
    qint64 m_checktime;
    int slave_count;
};

#endif // MODBUSRTU_H
