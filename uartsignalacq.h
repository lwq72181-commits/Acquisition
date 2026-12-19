#ifndef UARTSIGNALACQ_H
#define UARTSIGNALACQ_H
#include <QObject>
#include "Acquisitiontype.h"
#include "spihandle.h"
#include <termios.h>
#include <poll.h>
#include <pthread.h>
class UartSignalAcq:public QObject
{
    Q_OBJECT
public:
    UartSignalAcq();
    int init(DMAInfo *dmainfo);
    int UartSignalHandle();
    int open_serial_port(char *com);
    void close_serial_port(int fd);
    int set_serial_port(int fd, int baudrate, int nbits, char nevent, int nstop);
protected:
    int packsetupADC(char *buf);
    int packStartADC(char *buf);
    int set_serial_timeout(int fd, int decisec);
    int freq_uart_read(int fd, void *buf, int len);
    int test7606date();
    void *ad7606_thread_entry(void * arg);
    void *pulse_thread_entry(void * arg);

private:
    static void *ad7606_thread_entry_wrapper(void* obj);
    static void *pulse_thread_entry_wrapper(void* obj);

private:
    DMAInfo *m_dma_info;
    SPIHandle * m_spi_handle;
    TAD7606_Param ad7606_prm;
    int16_t *pAd7606Buf;
    pthread_t m_ad7606_thread;
    pthread_t m_pulse_thread;
    struct termios uartsave;
    int m_fd[3];
    struct pollfd fds[3];
};

#endif // UARTSIGNALACQ_H
