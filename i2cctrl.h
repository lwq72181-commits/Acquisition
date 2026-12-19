#ifndef I2CCTRL_H
#define I2CCTRL_H
#include <QObject>
#include "Acquisitiontype.h"
#include "spihandle.h"
class I2cCtrl:public QObject
{
    Q_OBJECT
public:
    I2cCtrl();
    int init(DMAInfo *dmainfo);
    int I2cHandle();
protected:
    int i2c_write_bytes(int fd, uint8_t slave_addr, uint8_t reg_addr, uint8_t *values, uint8_t len);
    int i2c_read_bytes(int fd, uint8_t slave_addr, uint8_t reg_addr, uint8_t *values, uint8_t len);
private:
    DMAInfo *m_dma_info;
    SPIHandle * m_spi_handle;
    TAD7606_Param ad7606_prm;
    int16_t *pAd7606Buf;
    char m_fd;
    char m_i2c_address[6];
};

#endif // I2CCTRL_H
