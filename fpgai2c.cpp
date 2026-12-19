#include "fpgai2c.h"

fpgaI2c::fpgaI2c()
{

}

int fpgaI2c::i2c_init(const char *device, int addr)
{
    int file = -1;
#ifdef FAKE_TEST
    return 1;
#else
    if ((file = open(device, O_RDWR)) < 0) {
        perror("Failed to open the i2c bus");
        return -1;
    }
    if (ioctl(file, I2C_SLAVE, addr) < 0) {
        perror("Failed to acquire bus access and/or talk to slave");
        close(file);
        return -1;
    }
#endif
    return file;
}

int fpgaI2c::i2c_write_byte(int file, uint8_t reg, uint8_t value)
{
    uint8_t buf[2] = { reg, value };
#ifdef FAKE_TEST
    qDebug("I2C W %.2x=>%.2x\n", reg, value);
    mirror_reg[reg] = value;
#else
    if (write(file, buf, 2) != 2) {
        perror("Failed to write to the i2c bus");
        return -1;
    }
#endif
    return 0;
}

int fpgaI2c::i2c_read_byte(int file, uint8_t reg, uint8_t *value)
{
#ifdef FAKE_TEST
    *value = mirror_reg[reg];
    qDebug("I2C R %.2x=>%.2x\n", reg, *value);
    return 0;
#else
    if (write(file, &reg, 1) != 1) {
        perror("Failed to write to the i2c bus");
        return -1;
    }
    if (read(file, value, 1) != 1) {
        perror("Failed to read from the i2c bus");
        return -1;
    }
#endif
    return 0;
}

int fpgaI2c::i2c_deinit(int file)
{
    close(file);
}

int fpgaI2c::fpga_spi_init()
{
    uint8_t read_value = 0;
    int file = i2c_init(FPGA_DEVICE, FPGA_ADDR);
    if (file < 0) {
        return -1;
    }
    if (i2c_write_byte(file, FPGA_TEST_REG, 0x55) < 0) {
        goto FAILED;
    }

    if (i2c_read_byte(file, FPGA_TEST_REG, &read_value) < 0) {
        goto FAILED;
    }

    if (i2c_write_byte(file, FPGA_CHIP_RESET_REG, 0x01) < 0) {
        goto FAILED;
    }

    if (i2c_write_byte(file, FPGA_AD7606_SELECT_REG, 0x04) < 0) {
            goto FAILED;
        }

    if (read_value != 0xAA)
        goto FAILED;
    else
        return file;

FAILED:
    close(file);
    return -1;
}

int fpgaI2c::fpga_set_rate(int handle, uint32_t value)
{
    int reg_val = 0;
    // write

    switch (value) {
        case 102400:reg_val = 0;break;
        case 51200: reg_val = 1;break;
        case 25600: reg_val = 2;break;
        case 12800: reg_val = 3;break;
        case 5120:  reg_val = 4;break;
        case 2560:  reg_val = 5;break;
        case 1280:  reg_val = 6;break;
        default: reg_val = 0;break;
    }

    if (i2c_write_byte(handle, FPGA_SAMPLE_RATE_REG, reg_val) < 0) {
        return -1;
    }
    return 0;
}

int fpgaI2c::fpga_set_bit_width(int handle, uint32_t value)
{
    int reg_val = 0;
    // write

    switch (value) {
        case 0:reg_val = 0;break;//16bit
        case 1: reg_val = 1;break;//24 bit
        default: reg_val = 0;break;
    }

    if (i2c_write_byte(handle, FPGA_BIT_WIDTH_REG, reg_val) < 0) {
        return -1;
    }
    return 0;
}

int fpgaI2c::fpga_spi_write(int handle, int dev_mask, uint8_t reg, uint8_t value)
{
    // write
    if (i2c_write_byte(handle, FPGA_SPI_DEVIDX_REG, dev_mask) < 0) {
        return -1;
    }
    if (i2c_write_byte(handle, FPGA_SPI_ADDR_REG, reg) < 0) {
        return -1;
    }
    if (i2c_write_byte(handle, FPGA_SPI_VAL_REG, value) < 0) {
        return -1;
    }
    if (i2c_write_byte(handle, FPGA_SPI_WR_REG, FPGA_SPI_WRITE_BIT) < 0) {
        return -1;
    }
    usleep(5000);
    return 0;
}

int fpgaI2c::fpga_spi_read(int handle, int dev_mask, uint8_t reg, uint8_t *pvalue)
{
    uint8_t read_value = 0;
    if (i2c_write_byte(handle, FPGA_SPI_DEVIDX_REG, dev_mask) < 0) {
        return -1;
    }
    if (i2c_write_byte(handle, FPGA_SPI_ADDR_REG, reg) < 0) {
        return -1;
    }
    if (i2c_write_byte(handle, FPGA_SPI_WR_REG, FPGA_SPI_READ_BIT) < 0) {
        return -1;
    }
    if (i2c_read_byte(handle, FPGA_SPI_RD_REG, &read_value) < 0) {
        return -1;
    }
    *pvalue = read_value;
    usleep(5000);
    return 0;
}

void fpgaI2c::fpga_spi_deinit(int handle)
{
    close(handle);
}


