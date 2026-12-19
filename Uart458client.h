#ifndef UART458CLIENT_H
#define UART458CLIENT_H
#include <QObject>
#include <termios.h>
#include "JsonFileHandle.h"
#include "Acquisitiontype.h"
class Uart458Client:public QObject
{
    Q_OBJECT
public:
    Uart458Client();
    int init(QString com);
    int open_serial_port(char *com);
    void close_serial_port();
    int set_serial_port(int fd, int baudrate, int nbits, char nevent, int nstop);
    int uart_send_data(int fd, char *data, int len);
    int uart_receive_data(int fd, char *buf, int buf_len, int timeout_s);
    int handle_recv_data(char *buf, int len, int fd);
    int send_local_index();
    int sendAddrData(int addr,int size,int Endian);
    int config_serial_port();
    void updateinfo();
    int waiting_function(TCPParam* param);
    unsigned short CRC16_MODBUS(unsigned char *buf, int len);
    bool loadDataPairs(const QString& filePath, QVector<DataPair>& dataPairs);
    uint16_t swap_uint16(uint16_t val);
    uint32_t swap_uint32(uint32_t val);
    float swap_float(float f);
    int transModebusDta();
private:
    int m_fd;
    int m_sn;
    struct termios uartsave;
    char m_revbuff[512];
    unsigned short m_registers[118];
    JSONFileHandle m_JSONHandle;
    QList<int> loadSN;
//    TCPParam *m_param;
    MyModbusData *m_ModbusData;

public slots:
    int UartHandle(MyModbusData *ModbusData);
signals:
//    void BLRestartMqtt();
};

#endif // UART458CLIENT_H
