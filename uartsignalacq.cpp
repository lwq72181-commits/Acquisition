#include "uartsignalacq.h"
#include <QDebug>
#include <QFile>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <getopt.h>
#include <termios.h>
#include <time.h>
#include <sys/select.h>
#include <libgen.h>
#include <QPath.h>
#include <sys/socket.h>
#include <QDateTime>
#include <QElapsedTimer>
#include <unistd.h>
#include <sys/ioctl.h>
#include "comm.h"
UartSignalAcq::UartSignalAcq()
{

}

int UartSignalAcq::open_serial_port(char *com)
{
    int fd;
    fd = open(com, O_RDWR | O_NOCTTY| O_NDELAY);
    if (-1 == fd) {
        return -1;
    }

    if(fcntl(fd, F_SETFL, 0) < 0) {
        qDebug("fcntl failed!\n");
        return -1;
    }
    return fd;
}

void UartSignalAcq::close_serial_port(int fd)
{
    /* Restore original terminal settings on exit */
    tcsetattr(fd, TCSANOW, &uartsave);
    close(fd);
}


int UartSignalAcq::set_serial_port(int fd, int baudrate, int nbits, char nevent, int nstop)
{
  struct termios newtio, oldtio;

    if (tcgetattr(fd, &oldtio) != 0) {
        qDebug("Get serial port attr failed\n");
        return -1;
    }

    uartsave = oldtio;

    bzero(&newtio, sizeof(newtio));
    newtio.c_cflag |= CLOCAL | CREAD;
    newtio.c_cflag &= ~CSIZE;

    /* Input setting */
    newtio.c_lflag  &= ~(ICANON | ECHO | ECHOE | ISIG);
    /* Output setting */
    newtio.c_oflag  &= ~OPOST;

    switch (nbits) {
        case 7:
            newtio.c_cflag |= CS7;
            break;
        case 8:
            newtio.c_cflag |= CS8;
            break;
    }

    switch (nevent) {
        case 'O':
            newtio.c_cflag |= PARENB;
            newtio.c_cflag |= PARODD;
            newtio.c_iflag |= (INPCK | ISTRIP);
            break;
        case 'E':
            newtio.c_iflag |= (INPCK | ISTRIP);
            newtio.c_cflag |= PARENB;
            newtio.c_cflag &= ~PARODD;
            break;
        case 'N':
            newtio.c_cflag &= ~PARENB;
            break;
    }

    switch (baudrate) {
        case 2400:
            cfsetispeed(&newtio, B2400);
            cfsetospeed(&newtio, B2400);
            break;
        case 4800:
            cfsetispeed(&newtio, B4800);
            cfsetospeed(&newtio, B4800);
            break;
        case 9600:
            cfsetispeed(&newtio, B9600);
            cfsetospeed(&newtio, B9600);
            break;
        case 19200:
            cfsetispeed(&newtio, B19200);
            cfsetospeed(&newtio, B19200);
        break;
        case 38400:
            cfsetispeed(&newtio, B38400);
            cfsetospeed(&newtio, B38400);
        break;
        case 57600:
            cfsetispeed(&newtio, B57600);
            cfsetospeed(&newtio, B57600);
        break;
        case 115200:
            cfsetispeed(&newtio, B115200);
            cfsetospeed(&newtio, B115200);
            break;
        case 230400:
            cfsetispeed(&newtio, B230400);
            cfsetospeed(&newtio, B230400);
            break;
        default:
            cfsetispeed(&newtio, B9600);
            cfsetospeed(&newtio, B9600);
            break;
    }

    if(nstop == 1)
        newtio.c_cflag &= ~CSTOPB;
    else if (nstop == 2)
        newtio.c_cflag |= CSTOPB;

    newtio.c_cc[VTIME] = 0;
    newtio.c_cc[VMIN] = 0;
    tcflush(fd,TCIFLUSH);

    if((tcsetattr(fd, TCSANOW, &newtio)) != 0) {
        qDebug("Set serial port failed\n");
        return -1;
    }

    return 0;
}

int UartSignalAcq::packsetupADC(char *buf)
{
//    FF AA 22 00 08 00 E8 03 02 0C 00 00 00 00 [CRC16]
//    (采样率1000Hz，2通道，12位分辨率，连续模式)
    uint16_t crc;
//    char buf[20] ={0};
    buf[0] = 0XAA;
    buf[1] = 0x55;
    buf[2] = 0x22;
    buf[3] = 0x00;
    buf[4] = 0x08;
    buf[5] = 0x00;
    buf[6] = 0xe8;
    buf[7] = 0x03;
    buf[8] = 0x08;
    buf[9] = 0x0c;
    buf[10] = 0x00;
    buf[11] = 0x00;
    buf[12] = 0x00;
    buf[13] = 0x00;
    crc = CRC16_Check((uint8_t*)buf, 14);
    buf[14] = crc&0xff;
    buf[15] = (crc>>8)&0xff;
    return 16;
}

int UartSignalAcq::packStartADC(char *buf)
{
//开始采集:
//FF AA 20 00 00 00 [CRC16]
//ADC数据包:
//FF AA 23 00 0C 00 00 00 00 00 12 34 56 78 [CRC16]
//(时间戳0，通道1数据0x3412，通道2数据0x7856)
    uint16_t crc;
//    char buf[20] ={0};
    buf[0] = 0XAA;
    buf[1] = 0x55;
    buf[2] = 0x14;
    buf[3] = 0x00;
    buf[4] = 0x00;
    buf[5] = 0x00;
    crc = CRC16_Check((uint8_t*)buf, 6);
    buf[6] = crc&0xff;
    buf[7] = (crc>>8)&0xff;
    return 8;
}

int UartSignalAcq::init(DMAInfo *dmainfo)
{
    int ret = 0;
    FreqDetParams params;
    m_dma_info = dmainfo;
    char buf[20] ={0};
    qDebug("setupUartSignalAcq init");
    char address[3][20]={"/dev/ttyS4","/dev/ttyS5","/dev/ttyS0"};
    for(int i=0;i<3;i++)
    {
        m_fd[i] = open_serial_port(address[i]);
        if (m_fd[i] < 0) {
            qDebug("Open serial port failed\n");
            return -1;
        }
        /* Set serial port, 115200, 8N1 */
        ret = set_serial_port(m_fd[i], 115200, 8, 'N', 1);
        if (ret) {
            qDebug("Set serial port error!\n");
            return -1;
        }
//        fds[i].fd=m_fd[i];
//        fds[i].events = POLLIN;
    }
    memcpy(ad7606_prm.dev, "/dev/spidev4.0", 15);
    ad7606_prm.speed = 50000000;//24000000;//50000000;
    ad7606_prm.size = 8196;//8193;//8196;
    ad7606_prm.bits = 8;
    ad7606_prm.mode = SPI_CPOL|SPI_CPHA;
    memcpy(ad7606_prm.in_dev, "/dev/input/event7", 18);
    //system("i2cset -f -y -a 0 0x2a 0x0c 0x05");
    m_dma_info->pAD7606Ctx = m_spi_handle->ad7606_init(&ad7606_prm);
    pAd7606Buf = (int16_t*)malloc(8*1024+10);
    system("i2cset -f -y -a 0 0x2a 0x0c 0x05");
//    for(int i =0;i<3;i++)
//    {
////        ret = packsetupADC(buf);
////        write(m_fd[i], buf, ret);
////        ret = packStartADC(buf);
////        write(m_fd[i], buf, ret);
//        qDebug("============fd:%d,len:%d",m_fd[i],ret);
//    }
    return 0;
}

int UartSignalAcq::set_serial_timeout(int fd, int decisec) {
    struct termios options;
    if (tcgetattr(fd, &options) < 0) {
        perror("tcgetattr failed");
        return -1;
    }

    // 设置超时参数
    options.c_cc[VMIN] = 1;            // 最小读取字符数(0表示不等待)
    options.c_cc[VTIME] = decisec;      // 超时时间(以0.1秒为单位)

    if (tcsetattr(fd, TCSANOW, &options) < 0) {
        perror("tcsetattr failed");
        return -1;
    }
    return 0;
}

int UartSignalAcq::freq_uart_read(int fd, void *buf, int len)
{
    int read_len = 0;
    int recv_len = len;
    bool find = false;
    char mid[40] = {0};
    //FX_DBG("=============freq_uart_read:%d\r\n",len);
    if (buf == NULL) {
        qDebug("缓冲区指针为NULL\r\n");
    }

    // 或者更安全的检查方式
    if (buf == NULL || (uintptr_t)buf < sysconf(_SC_PAGESIZE)) {
        qDebug("无效的缓冲区地址\r\n");
    }
    while (recv_len > 0) {
        int len = read(fd, (char *)buf+read_len, recv_len);
        //FX_DBG("=============recv_len:%d, len:%d\r\n",recv_len,len);
        if (len <= 0)
        {
            switch(errno) {
                case EAGAIN:
                //case EWOULDBLOCK:
                    qDebug("暂时无数据可读\n");
                    break;
                case EBADF:
                    qDebug("无效的文件描述符\n");
                    break;
                case EINTR:
                    qDebug("读取被信号中断\n");
                    break;
                case EINVAL:
                    qDebug("无效参数\n");
                    break;
                default:
                    //qDebug("读取: %s\n", strerror(errno));
                    continue;
            }
            return read_len;
        }
//        if(find==false)
//        {
//            for(int i=0;i<len;i++)
//            {
//                if(mid[i] == )
//            }
//        }
        read_len += len;
        recv_len -= len;
    }

    return read_len;
}

void *UartSignalAcq::ad7606_thread_entry(void * arg)
{
//    char record_name[9][50];
//    FILE * record_fd[9];
//    memset(record_name, 0, sizeof(record_name));
//    srand(time(NULL));
//    for(int i=0;i<9;i++)
//    {
//        sprintf(record_name[i], "/userdata/testdata/data_%d.dat", i);
//        record_fd[i] = fopen(record_name[i], "wb+");
//    }
    while(1)
    {
        m_spi_handle->ad7606_get_data(m_dma_info->pAD7606Ctx, 8196, (unsigned short*)pAd7606Buf);
        //fwrite(pAd7606Buf, 1, 8196, record_fd[0]);
        //fflush(record_fd[0]);
        for(int i=0;i<8;i++)
        {
            int16_t mid;
            uint8_t midbuf[1024];
            //memcpy(midbuf,((uint8_t*)pAd7606Buf)+1024*i+1,1024);
            memcpy(&mid,((uint8_t*)pAd7606Buf)+1024*i+1,2);
            m_dma_info->ansig[i]=(float)mid/32768*10;
            //fwrite(midbuf, 1, 1024, record_fd[i+1]);
            //fflush(record_fd[i+1]);
        }
        //int random_num = rand()%3;
        //sleep(1);
        //sleep(random_num);
        usleep(100000);
    }
//    for(int i=0;i<9;i++)
//    {
//        fclose(record_fd[i]);
//    }
    return NULL;
}

void *UartSignalAcq::ad7606_thread_entry_wrapper(void* obj) {
    return static_cast<UartSignalAcq*>(obj)->ad7606_thread_entry(nullptr);
}

//void UartSignalAcq::sig_handler(int signo)
//{
//    if (signo == SIGINT)
//        return;
//        //stop = 1;
//}

#if 0
void *UartSignalAcq::pulse_thread_entry(void * arg)
{
    int fd;
    struct pollfd fds;
    struct pulse_event ev[64];
    int ret;
    int pulsel[5] = {0};
    qint64 midtime;
    qint64 endtime;
    QElapsedTimer timer;
//    signal(SIGINT, sig_handler);
    fd = open(DEVICE_PATH, O_RDONLY);
    if (fd < 0) {
       perror("open");
       return NULL;
    }
    fds.fd = fd;
    fds.events = POLLIN;
    while(1)
    {
        midtime = QDateTime::currentDateTime().toSecsSinceEpoch();
        memset(pulsel,0,sizeof(pulsel));
        timer.start();
        ioctl(fd, PULSE_IOC_START);
        while (1) {
            ret = poll(&fds, 1, -1); /* 无限等待中断事件 */
            if (ret < 0) {
                if (errno == EINTR)
                    break;
                perror("poll");
                break;
            }

            if (fds.revents & POLLIN) {
                ret = read(fd, ev, sizeof(ev));
                int count = ret / sizeof(struct pulse_event);
                for (int i = 0; i < count; i++) {
                    if(ev[i].value==1)
                    {
                        //printf("index:%d,value:%d\n",ev[i].pin_idx,ev[i].value);
                        pulsel[ev[i].pin_idx]++;
                    }
                }
            }
            qint64 mid = timer.elapsed();
            //if((endtime-midtime)>=60)
            if(mid >= 5000)
            {
                for(int k=0;k<5;k++)
                {
                    //m_dma_info->pulse[k] = (float)pulsel[k]/(endtime-midtime);
                    m_dma_info->pulse[k] = (float)pulsel[k]*1000/mid;
                    qDebug("chn:%d,speed:%f",k,m_dma_info->pulse[k]);
                }
                ioctl(fd, PULSE_IOC_STOP);
                break;
            }
        }
        usleep(500000);
    }
    close(fd);

    return NULL;
}
#endif

void *UartSignalAcq::pulse_thread_entry(void * arg)
{
    int fd;
    struct pollfd fds;
    qint64 midtime;
    QElapsedTimer timer;
//    signal(SIGINT, sig_handler);
    fd = open(DEVICE_PATH, O_RDONLY);
    if (fd < 0) {
       perror("open");
       return NULL;
    }
    fds.fd = fd;
    fds.events = POLLIN;
    while(1)
    {
        timer.start();
        ioctl(fd, PULSE_IOC_START);

        while((midtime = timer.elapsed())<5000)
            usleep(200000);
        ioctl(fd, PULSE_IOC_STOP);

        struct pulse_pin_count pc;
        for (int i = 0; i < 5; i++) {
            pc.pin_idx = i;
            ioctl(fd, PULSE_IOC_GET_PIN_COUNT, &pc);
            m_dma_info->pulse[i] = (float)pc.count*1000/midtime/2;
            qDebug("chn:%d,speed:%f",i,m_dma_info->pulse[i]);
            //printf("GPIO %d interrupts: %d\n", i, pc.count);
            int ret = ioctl(fd, PULSE_IOC_RESET_PIN_COUNT, i);
            if (ret < 0) {
                perror("ioctl RESET");
                printf("errno=%d\n", errno);
            }
        }
        sleep(1);
    }
    close(fd);
    return NULL;
}

void *UartSignalAcq::pulse_thread_entry_wrapper(void* obj) {
    return static_cast<UartSignalAcq*>(obj)->pulse_thread_entry(nullptr);
}

int UartSignalAcq::UartSignalHandle()
{
    fd_set read_fds;  // 读/写FD集合
    uint16_t data[16];
    char buf[3][100]={0};
    int len[3] = {0};
    int nfds = 0;                // 当前监控的最大FD值+1
    int i, ret;
    int count=0;
    int fd_count = 3;  // 当前FD数量
//    for(int i=0;i<3;i++)
//    set_serial_timeout(m_fd[i], 5);
    qDebug("==============UartSignalHandle");

//    while(1)
//    {
//        int ret = poll(fds, 3, 1500);
//        if (ret < 0) {
//            perror("poll() error");
//            break;
//        } else if (ret == 0) {
//            // 超时，无数据到达
//            continue;
//        }
//        for(int i=0;i<3;i++)
//        {
//            if (fds[i].revents & POLLIN)
//            {
//                len[i] = freq_uart_read(fds[i].fd, buf[i], 40);
//                printf("===read len:%d\n",len[i]);
//                if (len[i] > 0) {
//                    printf("===read %zd bytes from fd=%d\n", len[i], fds[i].fd);
//                    for(int j=0;j<len[i];j++)
//                        printf("%x ",buf[i][j]);
//                    printf("\n");
//                }
//            }
//        }
//    }
    if (0 != pthread_create(&m_ad7606_thread, NULL, UartSignalAcq::ad7606_thread_entry_wrapper, this)) {
        qDebug("m_ad7606_thread create fail!\r\n");
    }
//    if (0 != pthread_create(&m_pulse_thread, NULL, UartSignalAcq::pulse_thread_entry_wrapper, this)) {
//        qDebug("m_pulse_thread create fail!\r\n");
//    }
//    test7606date();
    while (1) {
        FD_ZERO(&read_fds);  // 清空读集合
        nfds = 0;
        // 添加FD到读/写集合，并更新nfds
        for (i = 0; i < fd_count; i++) {
            FD_SET(m_fd[i], &read_fds);   // 监控其他FD的可读事件
            if (m_fd[i] >= nfds) {
                nfds = m_fd[i] + 1;  // nfds需设置为最大FD值+1
            }
        }
        // 调用select
        int timeout_ms = 3000;
        struct timeval tv;
                tv.tv_sec = timeout_ms / 1000;
                tv.tv_usec = (timeout_ms % 1000) * 1000;
        ret = select(nfds, &read_fds, NULL, NULL, NULL/*&tvNULL*/);
        if (ret < 0) {
            perror("select error");
            if (errno == EINTR) continue;  // 被信号中断则重试
            break;
        } else if (ret == 0) {
            printf("select timeout.\n");
            continue;
        }
        // 检查哪些FD就绪
        for (i = 0; i < fd_count; i++) {
            // 1. 处理可读事件
            if (FD_ISSET(m_fd[i], &read_fds)) {
                ssize_t lenmid=0;
                if(len[i]==0)
                {
                    lenmid = read(m_fd[i], buf[i], 40);
                    len[i]+=lenmid;
                }
                else
                {
                    lenmid = read(m_fd[i], &buf[i][len[i]], 40-len[i]);
                    len[i]+=lenmid;
                }
                //len[i] = freq_uart_read(m_fd[i], buf[i], 40);
               // printf("===read len:%d,mid:%d\n",len[i],lenmid);
                if (len[i] > 0) {
//                    printf("===read %zd bytes from fd=%d\n", len[i], m_fd[i]);
//                    for(int j=0;j<len[i];j++)
//                        printf("%x ",buf[i][j]);
//                    printf("\n");
                    if(len[i]==40 && buf[i][0]==0xaa && buf[i][1]==0x55 && buf[i][2]==0x20 && buf[i][3]==0x00 && buf[i][4]==0x20 && buf[i][5]==0x00)
                    {
                        uint16_t crc = CRC16_Check((uint8_t*)buf[i], len[i]-2);
                        //printf("need crc:%x,%x\n",crc&0xff,(crc>>8)&0xff);
                        if(buf[i][len[i]-2]==(crc&0xff) && buf[i][len[i]-1]==((crc>>8)&0xff))
                        {
                            int pos=0;
                            memcpy(data,&buf[i][6],32);
                            for (int j = 0; j < 16; j++) {
                                pos=8*i+j%8;
                                //printf("data:%d\n",data[j]);
                                if(j<8)
                                {
                                    m_dma_info->link[pos]= ((float)data[j]/4095.0*3.3)>1.3?0:1;
                                    //printf("pos:%d,Byte %d: %d\n",pos, j, m_dma_info->link[pos]);
                                }
                                else if(j>=8)
                                {
                                    m_dma_info->temp[pos] = ((float)data[j]/4095.0*3.3 * 1000 - 500)/10;
                                    //printf("pos:%d,Byte %d temp: %f\n",pos, j, m_dma_info->temp[pos]);
                                }
                            }
                        }
                        memset(buf[i],0,50);
                        len[i]=0;
                    }
                    else if(len[i] == 40)
                    {
                        len[i] = 0;
                        //qDebug("========len==============");
                    }
                } else if (len == 0) {
                    printf("fd=%d closed.\n", m_fd[i]);
                    close(m_fd[i]);
                    FD_CLR(m_fd[i], &read_fds);  // 从集合中移除
                }
            }
        }
//        count++;
//        if(count%3==0)
//        {
//            m_spi_handle->ad7606_get_data(m_dma_info->pAD7606Ctx, 8193, (unsigned short*)pAd7606Buf);
//            for(int i=0;i<8;i++)
//            {
//                int16_t mid;
//                memcpy(&mid,((uint8_t*)pAd7606Buf)+1024*i+1,2);
//                m_dma_info->ansig[i]=(float)mid/32768*10;
//            }
//        }
    }
    // 关闭所有FD
    for (i = 0; i < fd_count; i++) {
        close_serial_port(m_fd[i]);
    }
    return 0;
}

