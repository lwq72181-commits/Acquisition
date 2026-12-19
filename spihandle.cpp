#include "spihandle.h"

SPIHandle::SPIHandle()
{

}


void SPIHandle::transfer(int fd, uint8_t const *tx, uint8_t const *rx, TAD7606_Param *params)
{
    int ret;
    struct spi_ioc_transfer tr = {
        .tx_buf         = (unsigned long)tx,
        .rx_buf         = (unsigned long)rx,
        .len            = params->size,
        .speed_hz       = params->speed,
        .delay_usecs    = params->delay,
        .bits_per_word  = params->bits,
    };

    if (params->mode & SPI_TX_QUAD)
        tr.tx_nbits = 4;
    else if (params->mode & SPI_TX_DUAL)
        tr.tx_nbits = 2;
    if (params->mode & SPI_RX_QUAD)
        tr.rx_nbits = 4;
    else if (params->mode & SPI_RX_DUAL)
        tr.rx_nbits = 2;

    if (!(params->mode & SPI_LOOP)) {
        if (params->mode & (SPI_TX_QUAD | SPI_TX_DUAL))
            tr.rx_buf = 0;
        else if (params->mode & (SPI_RX_QUAD | SPI_RX_DUAL))
            tr.tx_buf = 0;
    }

    ret = ioctl(fd, SPI_IOC_MESSAGE(1), &tr);
    if (ret < 1) {
        perror("can't send spi message");
    }
}

int SPIHandle::spi_rw_quad_test(int fd, uint8_t *tx_buf, uint8_t *rx_buf, TAD7606_Param *params)
{
    uint32_t i = 0;
    int ret;

    /* Change to tx quad wire mode to send data */
/*
    params->mode &= ~SPI_RX_QUAD;
    params->mode |= SPI_TX_QUAD;
    ret = ioctl(fd, SPI_IOC_WR_MODE32, &params->mode);
    if (ret == -1) {
        perror("SPI_IOC_WR_MODE32");
        return -1;
    }

    transfer(fd, tx_buf, NULL, params);
*/
    /* Change to rx quad wire mode to receive data */
    params->mode &= ~SPI_TX_QUAD;
    params->mode |= SPI_RX_QUAD;
    ret = ioctl(fd, SPI_IOC_WR_MODE32, &params->mode);
    if (ret == -1) {
        perror("SPI_IOC_WR_MODE32");
        return -1;
    }

    transfer(fd, NULL, rx_buf, params);
    /* Check the last transmission of tx/rx data */
    //printf("recv: ");
    //for (i = 0; i < 80; i+=2) {
    //    printf("%.2x%.2x ", rx_buf[i], rx_buf[i+1]);
    //}
    //printf("\n");

    return 0;
}

AD7606Context SPIHandle::ad7606_init(TAD7606_Param *prm)
{
    TAD7606Ctx *pCtx = (TAD7606Ctx*)malloc(sizeof(TAD7606Ctx));
    memset(pCtx, 0, sizeof(TAD7606Ctx));
    memcpy(&pCtx->params, prm, sizeof(TAD7606_Param));

    int i = 0;
    int status = 0;
    int ret = -1;

    /*
    params.bits = 8;
    params.delay = 0;
    params.speed = 125000000;
    params.size = 16384;
    params.mode |= SPI_CPOL;
    params.mode |= SPI_CPHA;
    strcpy(params.dev, "/dev/spidev4.0");
    strcpy(params.in_dev, "/dev/input/event6");
    */

    /* Open spi device */
    pCtx->fd = open(pCtx->params.dev, O_RDWR);
    if (pCtx->fd < 0) {
        perror("open");
        exit(1);
    }

    /* Set spi mode */
    ret = ioctl(pCtx->fd, SPI_IOC_WR_MODE32, &pCtx->params.mode);
    if (ret == -1) {
        status = -1;
        perror("SPI_IOC_WR_MODE32");
        goto error;
    }

    /* Get spi mode */
    ret = ioctl(pCtx->fd, SPI_IOC_RD_MODE, &pCtx->params.mode);
    if (ret == -1) {
        status = -1;
        perror("SPI_IOC_RD_MODE");
        goto error;
    }

    /* Set bits per word */
    ret = ioctl(pCtx->fd, SPI_IOC_WR_BITS_PER_WORD, &pCtx->params.bits);
    if (ret == -1) {
        status = -1;
        perror("SPI_IOC_WR_BITS_PER_WORD");
        goto error;
    }

    /* Get bits per word */
    ret = ioctl(pCtx->fd, SPI_IOC_RD_BITS_PER_WORD, &pCtx->params.bits);
    if (ret == -1) {
        status = -1;
        perror("SPI_IOC_RD_BITS_PER_WORD");
        goto error;
    }

    /* Set max speed (hz) */
    ret = ioctl(pCtx->fd, SPI_IOC_WR_MAX_SPEED_HZ, &pCtx->params.speed);
    if (ret == -1) {
        status = -1;
        perror("SPI_IOC_WR_MAX_SPEED_HZ");
        goto error;
    }

    /* Get max speed (hz) */
    ret = ioctl(pCtx->fd, SPI_IOC_RD_MAX_SPEED_HZ, &pCtx->params.speed);
    if (ret == -1) {
        status = -1;
        perror("SPI_IOC_RD_MAX_SPEED_HZ");
        goto error;
    }

    printf("bits per word: %d\n", pCtx->params.bits);
    printf("max speed: %d Hz (%d KHz)\n", pCtx->params.speed, pCtx->params.speed / 1000);

    pCtx->input_fd = open(pCtx->params.in_dev, O_RDONLY | O_NONBLOCK);
    if(pCtx->input_fd < 0) {
        printf("can't open %d\n", pCtx->params.in_dev);
        return NULL;
    }

    return (AD7606Context)pCtx;
error:
    return NULL;
}

int SPIHandle::ad7606_get_data(AD7606Context AdCtx, int size, unsigned short *dat)
{
    int ret = 0;
    fd_set input;
    struct input_event input_buf;
    struct timeval timeout;
    int read_size = 0;
    TAD7606Ctx *pCtx = (TAD7606Ctx*)AdCtx;

    while (read_size < size) {
        while (1) {
            while (1) {
                FD_ZERO(&input);
                FD_SET(pCtx->input_fd, &input);
                timeout.tv_sec = 1;
                timeout.tv_usec = 0;
                ret = select(pCtx->input_fd + 1, &input, NULL, NULL, &timeout);
                if (ret < 0) {
                    printf("select failed\n");
                    return -1;
                } else if (ret == 0) {
                    printf("select timeout\n");
                    continue;
                } else {
                    break;
                }
            }

            ret = read(pCtx->input_fd, &input_buf, sizeof(struct input_event));
            if (ret < 0) {
                return -1;
            } else if (input_buf.type != 0) {
                break;
            } else {

            }
        }

        ret = spi_rw_quad_test(pCtx->fd, NULL, (uint8_t*)((uint8_t*)dat + read_size), &pCtx->params);
        if (ret == -1) {
            return -1;
        }
        read_size += pCtx->params.size;
    }
    return 0;
}
