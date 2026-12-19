#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <linux/input.h>
#include <errno.h>
#include <string.h>
#include <getopt.h>
#include <stdbool.h>
#include <libgen.h>
#include <sys/select.h>
#include <signal.h>
#include <sched.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <unistd.h>
#include <QDateTime>
#include "AppConst.h"
#include "i2cctrl.h"

I2cCtrl::I2cCtrl()
{
    m_spi_handle = new SPIHandle();
}

int I2cCtrl::init(DMAInfo *dmainfo)
{
    FreqDetParams params;
    m_dma_info = dmainfo;
    char address[6]={0x10,0x12,0x14,0x16,0x18,0x1a};
    memcpy(m_i2c_address,address,sizeof(address));
    //char *device_file = "/dev/i2c-5";
    char *device_file = "/dev/i2c_gpio_driver";
    if ((m_fd = open(device_file, O_RDWR)) < 0) {
        qDebug("Failed to open the i2c bus");
        return 1;
    }
    memcpy(ad7606_prm.dev, "/dev/spidev4.0", 15);
    ad7606_prm.speed = 50000000;
    ad7606_prm.size = 8196;
    ad7606_prm.bits = 8;
    ad7606_prm.mode = SPI_CPOL|SPI_CPHA;
    memcpy(ad7606_prm.in_dev, "/dev/input/event7", 18);

    m_dma_info->pAD7606Ctx = m_spi_handle->ad7606_init(&ad7606_prm);
    pAd7606Buf = (int16_t*)malloc(8*1024);

    return 0;
}

int I2cCtrl::i2c_write_bytes(int fd, uint8_t slave_addr, uint8_t reg_addr, uint8_t *values, uint8_t len)
{
    uint8_t *outbuf = NULL;
    struct i2c_rdwr_ioctl_data packets;
    struct i2c_msg messages[1];

    outbuf = (uint8_t *)malloc(len + 1);
    if (!outbuf) {
        qDebug("Error: No memory for buffer\n");
        return -1;
    }

    outbuf[0] = reg_addr;
    memcpy(outbuf + 1, values, len);

    messages[0].addr = slave_addr;
    messages[0].flags = 0;
    messages[0].len = len + 1;
    messages[0].buf = outbuf;

    /* Transfer the i2c packets to the kernel and verify it worked */
    packets.msgs = messages;
    packets.nmsgs = 1;
    if(ioctl(fd, I2C_RDWR, &packets) < 0)
    {
        qDebug("Error: Unable to send data");
        free(outbuf);
        return -1;
    }

    free(outbuf);

    return 0;
}

int I2cCtrl::i2c_read_bytes(int fd, uint8_t slave_addr, uint8_t reg_addr, uint8_t *values, uint8_t len)
{
    uint8_t outbuf[1];
    struct i2c_rdwr_ioctl_data packets;
    struct i2c_msg messages[2];

    outbuf[0] = reg_addr;
    messages[0].addr = slave_addr;
    messages[0].flags = 0;
    messages[0].len = sizeof(outbuf);
    messages[0].buf = outbuf;

    /* The data will get returned in this structure */
    messages[1].addr = slave_addr;
    messages[1].flags = I2C_M_RD/* | I2C_M_NOSTART*/;
    messages[1].len = len;
    messages[1].buf = values;

    /* Send the request to the kernel and get the result back */
    packets.msgs = messages;
    packets.nmsgs = 2;
    if(ioctl(fd, I2C_RDWR, &packets) < 0)
    {
        //printf("Error: Unable to send data\n");
        return -1;
    }

    return 0;
}

int I2cCtrl::I2cHandle()
{
    unsigned char buf[10]={0};
    uint16_t data[9];
    ssize_t bytes_read;
    int ret=0;
    int pos=0;
    while (1) {
        for(int i=0;i<6;i++)
        {
            qDebug("pos:%d",i);
//            for(unsigned char j =0;j<8;j++)
//            {
//                pos=4*i+j%4;
//                ret = i2c_read_bytes(m_fd, m_i2c_address[i], j, buf, 1);
//                if(ret == 0)
//                {
//                    if(j<4)
//                    {
//                        m_dma_info->link[pos] = (((double)buf[0]/0xFF)*3.3)>1.3?0:1;
//                        qDebug("value:%d, vol:%d ",buf[0],(((double)buf[0]/0xFF)*3.3)>1.3?0:1);
//                        //m_dma_info->link[pos] = 1;
//                    }
//                    else
//                    {
//                        m_dma_info->temp[pos] = (((double)buf[0]/0xFF)*3.3 * 1000 - 500)/10;
//                        qDebug("value:%d,temp:%f ",buf[0],(((double)buf[0]/0xFF)*3.3 * 1000 - 500)/10);
//                    }
//                }
//                else
//                    break;
//            }

            if (write(m_fd, &m_i2c_address[i], sizeof(m_i2c_address[i])) != sizeof(m_i2c_address[i])) {
                perror("Failed to write to device");
            } else {
                printf("I2C device address set to 0x%02X\n", m_i2c_address[i]);
            }

            // 从设备读取数据
            bytes_read = read(m_fd, data, sizeof(data));
            if (bytes_read == -1) {
                perror("Failed to read from device");
            } else {
                printf("Read %zd bytes from device:\n", bytes_read);
                for (int j = 0; j < bytes_read/2; j++) {
                    pos=4*i+j%4;
                    if(j<4)
                    {
                        m_dma_info->link[pos]= ((float)data[j]/4095.0*3.3)>1.3?0:1;
                        printf("pos:%d,Byte %d: %d\n",pos, j, m_dma_info->link[pos]);
                    }
                    else if(j<8)
                    {
                        m_dma_info->temp[pos] = ((float)data[j]/4095.0*3.3 * 1000 - 500)/10;
                        printf("pos:%d,Byte %d: %f\n",pos, j, m_dma_info->temp[pos]);
                    }


                }
            }
            usleep(100000);
        }
//        char record_name[60];
//        for(int i=0;i<8;i++)
//        {
//            QString fileName;
//            //QDateTime currentTime = QDateTime::currentDateTimeUtc();
//            QDateTime currentDateTime = QDateTime::currentDateTime();
//            fileName = currentDateTime.toString("yyyyMMdd_hhmmsszzz'D'");
//            QString fullname = QString("%1%2/%3%4").arg(FREQ_DIR).arg(SAVE_FOLDER).arg(fileName).arg(i);
//            m_dma_info->record_fd[i] = fopen(fullname.toUtf8().data(), "wb+");
//        }
        //for(int j=0;j<256;j++)
        {
            m_spi_handle->ad7606_get_data(m_dma_info->pAD7606Ctx, 8196, (unsigned short*)pAd7606Buf);
            for(int i=0;i<8;i++)
            {
                int16_t mid;
                //uint8_t *p = (uint8_t*)pAd7606Buf;
                //memcpy(&mid,&p[1024*i+1],2);
                //memcpy(&mid,p+1024*i+1,2);
                memcpy(&mid,((uint8_t*)pAd7606Buf)+1024*i+1,2);
                m_dma_info->ansig[i]=(float)mid/32768*10;

                //fwrite(((uint8_t*)pAd7606Buf)+1024*i+1, 1, 1024*2, m_dma_info->record_fd[i]);
                qDebug("===ad7606 pos:%d,value:%f, orig:%d",i,m_dma_info->ansig[i],mid);
                //qDebug("===ad7606 pos:%d,value:%f, orig:%d",i,m_dma_info->ansig[i],mid);
    //            for(int j=0;j<40;j++)
    //                qDebug("%.4x",pAd7606Buf[512*i+j]);
            }
        }
//        for(int i=0;i<8;i++)
//        {
//            fclose(m_dma_info->record_fd[i]);
//        }
        sleep(3);
    }
    return 0;
}
