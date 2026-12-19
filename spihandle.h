#ifndef SPIHANDLE_H
#define SPIHANDLE_H
#include <QObject>
#include <stdio.h>
#include <stdbool.h>
#include <getopt.h>
#include <string.h>
#include <libgen.h>
#include <stdlib.h>
#include <linux/input.h>
#include <errno.h>
#include <getopt.h>
#include <libgen.h>
#include <sys/select.h>
#include <signal.h>
#include <sched.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/stat.h>
#include <pthread.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/spi/spidev.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <time.h>
#include "Acquisitiontype.h"

class SPIHandle:public QObject
{
    Q_OBJECT
public:
    SPIHandle();
    AD7606Context ad7606_init(TAD7606_Param *prm);
    void transfer(int fd, uint8_t const *tx, uint8_t const *rx, TAD7606_Param *params);
    int ad7606_get_data(AD7606Context AdCtx, int size, unsigned short *dat);
    int spi_rw_quad_test(int fd, uint8_t *tx_buf, uint8_t *rx_buf, TAD7606_Param *params);
};

#endif // SPIHANDLE_H
