#ifndef FPGAI2C_H
#define FPGAI2C_H
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include "Acquisitiontype.h"


class fpgaI2c
{
public:
    fpgaI2c();
    int i2c_init(const char *device, int addr);
    int i2c_write_byte(int file, uint8_t reg, uint8_t value);
    int i2c_read_byte(int file, uint8_t reg, uint8_t *value);
    int i2c_deinit(int file);

    int fpga_spi_init();
    int fpga_set_rate(int handle, uint32_t value);
    int fpga_spi_write(int handle, int dev_mask, uint8_t reg, uint8_t value);
    int fpga_spi_read(int handle, int dev_mask, uint8_t reg, uint8_t *pvalue);
    void fpga_spi_deinit(int handle);
    int fpga_set_bit_width(int handle, uint32_t value);
    uint8_t mirror_reg[255];
};

#endif // FPGAI2C_H
