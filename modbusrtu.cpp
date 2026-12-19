#include "modbusrtu.h"
#include <modbus.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <QJsonObject>
#include <QByteArray>
#include <QFile>
#include "AppConfig.h"
#include "Acquisitiontype.h"


modbusRTU::modbusRTU()
{
    slave_count = 0;
    m_checktime = 0;
}

modbus_t* modbusRTU::init_modbus_master(const char *device, int baud, char parity,
                           int data_bit, int stop_bit) {
    m_ctx = modbus_new_rtu(device, baud, parity, data_bit, stop_bit);
    if (m_ctx == NULL) {
        fprintf(stderr, "Unable to create RTU context\n");
        return NULL;
    }

    // 设置调试模式（可选）
    modbus_set_debug(m_ctx, TRUE);

    // 设置响应超时
    modbus_set_response_timeout(m_ctx, 2, 0);

    // 设置字节超时
    modbus_set_byte_timeout(m_ctx, 0, 500000); // 500ms

    if (modbus_connect(m_ctx) == -1) {
        fprintf(stderr, "Connection failed: %s\n", modbus_strerror(errno));
        modbus_free(m_ctx);
        return NULL;
    }
    printf("init modbus rtu over!!!\n");
    return m_ctx;
}

int modbusRTU::add_slave_device(int slave_id, modbus_t *ctx) {
    if (slave_count >= MAX_SLAVES) {
        fprintf(stderr, "Max slaves reached\n");
        return -1;
    }
    m_slaves[slave_count].slave_id = slave_id;
    m_slaves[slave_count].ctx = ctx;
    m_slaves[slave_count].is_connected = 1;
    slave_count++;
    return 0;
}

void modbusRTU::poll_holding_registers(modbus_t *ctx, slave_device_t *slaves) {
    // 设置从站地址
    modbus_set_slave(ctx, slaves->slave_id);
    pthread_mutex_lock(&slaves->mutex);
    int rc = modbus_read_registers(ctx, slaves->addr_start, slaves->addr_length, (uint16_t*)slaves->buf);
    pthread_mutex_unlock(&slaves->mutex);
    if (rc == -1) {
        fprintf(stderr, "Failed to read holding registers from slave %d: %s\n",
                slaves->slave_id, modbus_strerror(errno));
        // 标记从站断开连接
        //mark_slave_disconnected(slave_id);
        return;
    }
    printf("Slave %d - Holding registers [%d-%d]: ", slaves->slave_id, slaves->addr_start, slaves->addr_start+slaves->addr_length-1);
    for (int i = 0; i < rc; i++) {
        printf("[%d]=%d ", slaves->addr_start + i, ((uint16_t*)slaves->buf)[i]);
    }
    printf("\n");
    // 标记从站连接正常
    //mark_slave_connected(slaves->slave_id);
}

void modbusRTU::poll_input_registers(modbus_t *ctx, slave_device_t *slaves) {
    modbus_set_slave(ctx, slaves->slave_id);
    pthread_mutex_lock(&slaves->mutex);
    int rc = modbus_read_input_registers(ctx, slaves->addr_start, slaves->addr_length, (uint16_t*)slaves->buf);
    pthread_mutex_unlock(&slaves->mutex);
    if (rc == -1) {
        fprintf(stderr, "Failed to read input registers from slave %d: %s\n",
                slaves->slave_id, modbus_strerror(errno));
        //mark_slave_disconnected(slave_id);
        return;
    }
    printf("Slave %d - Input registers [%d-%d]: ", slaves->slave_id, slaves->addr_start, slaves->addr_start+slaves->addr_length-1);
    for (int i = 0; i < rc; i++) {
        printf("[%d]=%d ", slaves->addr_start + i, ((uint16_t*)slaves->buf)[i]);
    }
    printf("\n");
    //mark_slave_connected(slaves->slave_id);
}

void modbusRTU::poll_coils(modbus_t *ctx, slave_device_t *slaves) {

    modbus_set_slave(ctx, slaves->slave_id);
    pthread_mutex_lock(&slaves->mutex);
    qDebug("m_length:%d,id:%d,addr_start:%d",slaves->addr_length,slaves->slave_id,slaves->addr_start);
    int rc = modbus_read_bits(ctx, slaves->addr_start, slaves->addr_length, (uint8_t*)slaves->buf);
    pthread_mutex_unlock(&slaves->mutex);
    if (rc == -1) {
        fprintf(stderr, "Failed to read coils from slave %d: %s\n",
                slaves->slave_id, modbus_strerror(errno));
        //mark_slave_disconnected(slave_id);
        return;
    }

//    printf("Slave %d - Coils [%d-%d]: ", slaves->slave_id, slaves->addr_start, slaves->addr_start+slaves->addr_length-1);
//    for (int i = 0; i < rc; i++) {
//        printf("[%d]=%d ", slaves->addr_start + i, ((uint8_t*)slaves->buf)[i]);
//    }
//    printf("\n");
    //mark_slave_connected(slaves->slave_id);
}

void modbusRTU::poll_discrete_inputs(modbus_t *ctx, slave_device_t *slaves) {
    modbus_set_slave(ctx, slaves->slave_id);
    pthread_mutex_lock(&slaves->mutex);
    int rc = modbus_read_input_bits(ctx, slaves->addr_start, slaves->addr_length, (uint8_t*)slaves->buf);
    pthread_mutex_unlock(&slaves->mutex);
    if (rc == -1) {
        fprintf(stderr, "Failed to read discrete_inputs from slave %d: %s\n",
                slaves->slave_id, modbus_strerror(errno));
        //mark_slave_disconnected(slave_id);
        return;
    }

//    printf("Slave %d - Coils [%d-%d]: ", slaves->slave_id, slaves->addr_start, slaves->addr_start+slaves->addr_length-1);
//    for (int i = 0; i < rc; i++) {
//        printf("[%d]=%d ", slaves->addr_start + i, ((uint8_t*)slaves->buf)[i]);
//    }
//    printf("\n");
   // mark_slave_connected(slaves->slave_id);
}

void modbusRTU::storeModbusIndex()
{
    qint64 checktime;
    QDateTime currentTime;
    //QJsonArray baseArray;
    //qDebug("storeModbusIndex");
    checktime = QDateTime::currentDateTime().toSecsSinceEpoch();
    for (int i = 0; i < m_param->count; i++)
    {
        QJsonObject obj;
        obj.insert("ChNo", i);
        currentTime = QDateTime::currentDateTime();
        QString isoFormat = currentTime.toString("yyyy-MM-dd'T'hh:mm:ss.zzz");
        obj.insert("Time", isoFormat);
        //qDebug("m_length:%d,id:%d",m_slaves[i].addr_length,m_slaves[i].slave_id);
//        for(int j=0;j<6;j++)
//        {
//            printf("%x ",m_slaves[i].buf[j]);
//        }
//        printf("\n");
        QByteArray byteArray(reinterpret_cast<char*>(m_slaves[i].buf),m_slaves[i].addr_length*2);
//        qDebug() << "QByteArray 内容:" << byteArray;
//        qDebug() << "Base64:" << byteArray.toBase64();
        QString content = byteArray.toBase64();
        obj.insert("Values",content);
        m_array.append(obj);
    }
    if(m_checktime==0)
    {
        m_checktime = QDateTime::currentDateTime().toSecsSinceEpoch();
    }

    qint64 diff = abs(currentTime.toSecsSinceEpoch()-m_checktime);
    if(diff<5)
    {
        return;
    }
    int mode;
    AppConfig::get("Device/update", mode);
    if(((mode>>1)&0x01) == 0x01)
    {
        while(m_JSONHandle.get_partation_percent(FREQ_DIR)<0.1)
            m_JSONHandle.rm_oldest_day_file();
        //qint64 checktime = QDateTime::currentDateTime().toSecsSinceEpoch();
        //QString fileName = m_JSONHandle.GetSaveFileNameP(type, 0,m_dma_info->checktime);
        QString fileName = m_JSONHandle.GetSaveFileNameP(4, 0, checktime);
        qDebug("save ModbusIndex file1 :%s",qPrintable(fileName));
        QFile file(fileName);
        if (!file.exists()) {
            m_JSONHandle.saveToJsonFile(m_array, fileName);
            m_array = QJsonArray();
            m_checktime = QDateTime::currentDateTime().toSecsSinceEpoch();
        }
    }
}

void modbusRTU::main_polling_loop(modbus_t *ctx) {
    while (1) {
        printf("\n=== Starting polling cycle ===\n");
        if(0 == m_param->cycletime)
        {
            sleep(60);
            continue;
        }
        if(m_param->update == 1)
        {
            save_modbusparam();
            m_param->update = 0;
        }
        for (int i = 0; i < m_param->count; i++) {
            if (!m_slaves[i].is_connected) {
                printf("Skipping disconnected slave %d\n", m_slaves[i].slave_id);
                continue;
            }

    //        printf("Polling slave %d...\n", m_slaves[i].slave_id);
            switch (m_slaves[i].function_code) {
            case 1:// 读取线圈寄存器 (Coils) - 功能码 01
                poll_coils(ctx, &m_slaves[i]);
                break;
            case 2:// 读取离散输入寄存器 (Discrete Inputs) - 功能码 02
                poll_discrete_inputs(ctx, &m_slaves[i]);
                break;
            case 3:// 读取保持寄存器 (Holding Registers) - 功能码 03
                poll_holding_registers(ctx, &m_slaves[i]);
                break;
            case 4:// 读取输入寄存器 (Input Registers) - 功能码 04
                poll_input_registers(ctx, &m_slaves[i]);
                break;
            default:
                break;
            }
            //usleep(100000);
            // 可以添加写入操作
            // write_single_register(slaves[i].slave_id, 0, value);
        }
        if(m_param->count>0)
            storeModbusIndex();
        printf("=== Polling cycle completed cycletime:%d,count:%d===\n",m_param->cycletime,m_param->count);
        usleep(m_param->cycletime*1000);
//        if(0 == m_param->cycletime)
//            sleep(60);
//        else
//            usleep(m_param->cycletime*1000);
    }
}

void modbusRTU::mark_slave_disconnected(int slave_id) {
    for (int i = 0; i < m_param->count; i++) {
        if (m_slaves[i].slave_id == slave_id) {
            m_slaves[i].is_connected = 0;
            printf("Slave %d marked as disconnected\n", slave_id);
            break;
        }
    }
}

void modbusRTU::mark_slave_connected(int slave_id) {
    for (int i = 0; i < m_param->count; i++) {
        if (m_slaves[i].slave_id == slave_id) {
            m_slaves[i].is_connected = 1;
            break;
        }
    }
}

void modbusRTU::attempt_reconnect(modbus_t *ctx) {
    for (int i = 0; i < m_param->count; i++) {
        if (!m_slaves[i].is_connected) {
            printf("Attempting to reconnect slave %d...\n", m_slaves[i].slave_id);
            // 简单的重连尝试：发送测试请求
            modbus_set_slave(ctx, m_slaves[i].slave_id);
            uint16_t test_reg;
            if (modbus_read_registers(ctx, 0, 1, &test_reg) != -1) {
                printf("Slave %d reconnected successfully\n", m_slaves[i].slave_id);
                m_slaves[i].is_connected = 1;
            }
        }
    }
}

int modbusRTU::load_modbusparam()
{
    int file_fd = -1;
    int ret = 0;
    char param_path[128] = {0};
    int file_size = 0;
    snprintf(param_path, sizeof(param_path), "/userdata/etc/%s", MODBUS_PARAM_FILE);
    if (access(param_path, F_OK) != 0) {
        printf("wless param file not found.\r\n");
        return -1;
    }
    printf("modbus param:%s\n",param_path);
    file_fd = open(param_path, O_RDONLY);
    if(file_fd < 0) {
        printf("open file: %s error!\r\n", param_path);
        return -1;
    }

    if ((ret=read(file_fd, m_slaves, 20*sizeof(slave_device_t)))<=0) {
        printf("read failed.ret:%d errno:%d\r\n",ret,errno);
        return -1;
    }

    if (file_fd > 0) {
        close(file_fd);
        file_fd = -1;
    }
    for(int i=0;i<20;i++)
    {
        if(m_slaves[i].slave_id>0)
        {
            m_slaves[i].mutex = PTHREAD_MUTEX_INITIALIZER;
            //m_slaves[i].buf = new char[m_slaves[i].addr_length];
            printf("slave id:%d,addrstar:%d,addrend:%d,length:%d,code:%d\n",m_slaves[i].slave_id,m_slaves[i].addr_start,\
                   m_slaves[i].addr_end,m_slaves[i].addr_length,m_slaves[i].function_code);
        }
        else
        {
            m_param->count = i;
            printf("load_modbusparam count :%d!!!\n",m_param->count);
            break;
        }
    }

    return 0;
}

int modbusRTU::save_modbusparam()
{
    int file_fd = -1;
    int ret = 0;
    char param_path[128] = {0};
    int file_size = 0;
    snprintf(param_path, sizeof(param_path), "/userdata/etc/%s", MODBUS_PARAM_FILE);
//    if (access(param_path, F_OK) != 0) {
//        printf("wless param file not found.\r\n");
//        //return -1;
//    }

    file_fd = open(param_path, O_RDWR | O_CREAT);
    if(file_fd < 0) {
        printf("open file: %s error!\r\n", param_path);
        return -1;
    }

    if (write(file_fd, m_slaves, 20*sizeof(slave_device_t))<=0) {
        printf("write failed.\r\n");
        close(file_fd);
        return -1;
    }
    qDebug("slave_device_t size:%d, m_slaves size:%d", sizeof(slave_device_t), sizeof(m_slaves));
    if (file_fd > 0) {
        close(file_fd);
        file_fd = -1;
    }
    for(int i=0;i<20;i++)
    {
        if(m_slaves[i].slave_id>0)
        {
            printf("slave id:%d,addrstar:%d,addrend:%d,length:%d,code:%d\n",m_slaves[i].slave_id,m_slaves[i].addr_start,\
                   m_slaves[i].addr_end,m_slaves[i].addr_length,m_slaves[i].function_code);
        }
        else
        {
            break;
        }
    }
    return 0;
}

int modbusRTU::refresh_modbus()
{
    int count = 0;
    for(int i=0;i<20;i++)
    {
        if(m_slaves[i].slave_id>0)
        {
            count++;
            printf("slave id:%d,addrstar:%d,addrend:%d,length:%d,code:%d\n",m_slaves[i].slave_id,m_slaves[i].addr_start,\
                   m_slaves[i].addr_end,m_slaves[i].addr_length,m_slaves[i].function_code);
        }
        else
        {
            break;
        }
    }
    slave_count = count;
    return 0;
}

int modbusRTU::init_modbus(slave_device_t *slaves,slave_param_t *param) {
    m_slaves = slaves;
    m_param = param;
    // 初始化Modbus RTU上下文
    init_modbus_master("/dev/ttyS8", 9600, 'N', 8, 1);
//    if (m_ctx == NULL) {
//        return -1;
//    }
    load_modbusparam();
//    // 添加从站设备
//    add_slave_device(1, m_ctx);
//    add_slave_device(2, m_ctx);
//    add_slave_device(3, m_ctx);

//    printf("Starting Modbus RTU master with %d slaves\n", slave_count);

//    // 启动主轮询循环
//    main_polling_loop(m_ctx);

//    // 清理资源
//    modbus_close(m_ctx);
//    modbus_free(m_ctx);

    return 0;
}

int modbusRTU::modbusHandle()
{
    int rev_cmd_len;
    int datalen = 0;
    int midlen = 0;
    main_polling_loop(m_ctx);
    return 0;
}

