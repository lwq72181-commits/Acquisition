#include <stdlib.h>
#include "ad713x.h"

ad713x::ad713x()
{

}
static const int ad713x_output_data_frame[7][9][2] = {
    {
        {ADC_16_BIT_DATA, NO_CRC},
        {ADC_16_BIT_DATA, CRC_6},
        {ADC_24_BIT_DATA, NO_CRC},
        {ADC_24_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_8},
        {ADC_32_BIT_DATA, CRC_8},
        {INVALID}
    },	{
        {ADC_16_BIT_DATA, NO_CRC},
        {ADC_16_BIT_DATA, CRC_6},
        {ADC_24_BIT_DATA, NO_CRC},
        {ADC_24_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_8},
        {ADC_32_BIT_DATA, CRC_8},
        {INVALID}
    },	{
        {ADC_16_BIT_DATA, NO_CRC},
        {ADC_16_BIT_DATA, CRC_6},
        {ADC_24_BIT_DATA, NO_CRC},
        {ADC_24_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_8},
        {ADC_32_BIT_DATA, CRC_8},
        {INVALID}
    },	{
        {ADC_16_BIT_DATA, NO_CRC},
        {ADC_16_BIT_DATA, CRC_6},
        {ADC_24_BIT_DATA, NO_CRC},
        {ADC_24_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_8},
        {ADC_32_BIT_DATA, CRC_8},
        {INVALID}
    },	{
        {ADC_16_BIT_DATA, NO_CRC},
        {ADC_16_BIT_DATA, CRC_6},
        {ADC_24_BIT_DATA, NO_CRC},
        {ADC_24_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_8},
        {ADC_32_BIT_DATA, CRC_8},
        {INVALID}
    },	{
        {ADC_16_BIT_DATA, NO_CRC},
        {ADC_16_BIT_DATA, CRC_6},
        {ADC_24_BIT_DATA, NO_CRC},
        {ADC_24_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_8},
        {ADC_32_BIT_DATA, CRC_8},
        {INVALID}
    },	{
        {ADC_16_BIT_DATA, NO_CRC},
        {ADC_16_BIT_DATA, CRC_6},
        {ADC_24_BIT_DATA, NO_CRC},
        {ADC_24_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_6},
        {ADC_32_BIT_DATA, CRC_8},
        {ADC_32_BIT_DATA, CRC_8},
        {INVALID}
    }
};

/******************************************************************************/
/************************** Functions Implementation **************************/
/******************************************************************************/

/**
 * @brief Read from device.
 * @param dev - The device structure.
 * @param reg_addr - The register address.
 * @param reg_data - The register data.
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_spi_reg_read(struct ad713x_dev *dev,
                uint8_t reg_addr,
                uint8_t *reg_data)
{
    uint8_t mask = dev->dev_id;
    int32_t ret = m_fpgaI2c.fpga_spi_read(dev->spi_hndl, mask, reg_addr, reg_data);
    //qDebug("spi [%d] read %.2x => %.2x\n", mask, reg_addr, *reg_data);
    return ret;
}

/**
 * @brief Write to device.
 * @param dev - The device structure.
 * @param reg_addr - The register address.
 * @param reg_data - The register data.
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_spi_reg_write(struct ad713x_dev *dev,
                 uint8_t reg_addr,
                 uint8_t reg_data)
{
    uint8_t mask = dev->dev_id;
    //qDebug("spi [%d] write %.2x => %.2x\n", mask, reg_addr, reg_data);
    return m_fpgaI2c.fpga_spi_write(dev->spi_hndl, mask, reg_addr, reg_data);
}

/**
 * @brief SPI write to device using a mask.
 * @param dev - The device structure.
 * @param reg_addr - The register address.
 * @param mask - The mask.
 * @param data - The register data.
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_spi_write_mask(struct ad713x_dev *dev,
                  uint8_t reg_addr,
                  uint32_t mask,
                  uint8_t data)
{
    uint8_t reg_data;
    int32_t ret;

    ret = ad713x_spi_reg_read(dev, reg_addr, &reg_data);
    if(NO_OS_IS_ERR_VALUE(ret))
        return -1;
    reg_data &= ~mask;
    reg_data |= data;

    return ad713x_spi_reg_write(dev, reg_addr, reg_data);
}

/**
 * @brief Device reset
 * @param dev - The device structure.
 * @param mode - Type of power mode
 * 			Accepted values: LOW_POWER
 * 					 HIGH_POWER
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_reset(struct ad713x_dev *dev, int en)
{
    if (en)
        return ad713x_spi_write_mask(dev, AD713X_REG_INTERFACE_CONFIG_A,
                         AD713X_INT_CONFIG_A_SOFT_RESET_MSK, 0x80);
    else
        return ad713x_spi_write_mask(dev, AD713X_REG_INTERFACE_CONFIG_A,
                         AD713X_INT_CONFIG_A_SOFT_RESET_MSK, 0x00);

    return -1;
}

/**
 * @brief Device power mode control.
 * @param dev - The device structure.
 * @param mode - Type of power mode
 * 			Accepted values: LOW_POWER
 * 					 HIGH_POWER
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_set_power_mode(struct ad713x_dev *dev,
                  enum ad713x_power_mode mode)
{
    if (mode == LOW_POWER)
        return ad713x_spi_write_mask(dev, AD713X_REG_DEVICE_CONFIG,
                         AD713X_DEV_CONFIG_PWR_MODE_MSK, 0);
    else if (mode == HIGH_POWER)
        return ad713x_spi_write_mask(dev, AD713X_REG_DEVICE_CONFIG,
                         AD713X_DEV_CONFIG_PWR_MODE_MSK,
                         1);

    return -1;
}

/**
 * @brief ADC conversion data output frame control.
 * @param dev - The device structure.
 * @param adc_data_len - Data conversion length
 * 				Accepted values: ADC_16_BIT_DATA
 * 						 ADC_24_BIT_DATA
 * 						 ADC_32_BIT_DATA
 * @param crc_header - CRC header
 * 				Accepted values: NO_CRC
 * 						 CRC_6
 * 						 CRC_8
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_set_out_data_frame(struct ad713x_dev *dev,
                  enum ad713x_adc_data_len adc_data_len,
                  enum ad713x_crc_header crc_header)
{
    uint8_t id;
    uint8_t i = 0;

    id = dev->dev_id;

    while (ad713x_output_data_frame[id][i][0] != INVALID) {
        if((adc_data_len == ad713x_output_data_frame[id][i][0]) &&
            (crc_header == ad713x_output_data_frame[id][i][1])) {
            return ad713x_spi_write_mask(dev,
                             AD713X_REG_DATA_PACKET_CONFIG,
                             AD713X_DATA_PACKET_CONFIG_FRAME_MSK,
                             AD713X_DATA_PACKET_CONFIG_FRAME_MODE(i));
        }
        i++;
    }

    return -1;
}

/**
 * @brief DOUTx output format configuration.
 * @param dev - The device structure.
 * @param format - Single channel daisy chain mode. Dual channel daisy chain mode.
 * 		   Quad channel parallel output mode. Channel data averaging mode.
 * 			Accepted values: SINGLE_CH_DC
 * 					 DUAL_CH_DC
 * 					 QUAD_CH_PO
 * 					 CH_AVG_MODE
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_dout_format_config(struct ad713x_dev *dev,
                  enum ad713x_doutx_format format)
{
    return ad713x_spi_write_mask(dev, AD713X_REG_DIGITAL_INTERFACE_CONFIG,
                     AD713X_DIG_INT_CONFIG_FORMAT_MSK,
                     AD713X_DIG_INT_CONFIG_FORMAT_MODE(format));
}


int32_t ad713x::ad713x_avg_sel_config(struct ad713x_dev *dev, int avg_sel)
{
    return ad713x_spi_write_mask(dev, AD713X_REG_DIGITAL_INTERFACE_CONFIG,
                     AD713X_DIG_INT_CONFIG_AVG_SEL_MSK,
                     AD713X_DIG_INT_CONFIG_AVG_SEL_MODE(avg_sel));
}

int32_t ad713x::ad713x_daisy_chain_num_config(struct ad713x_dev *dev, int daisy_chain_num)
{
    return ad713x_spi_write_mask(dev, AD713X_REG_DIGITAL_INTERFACE_CONFIG,
                     AD713X_DIG_INT_CONFIG_DAISY_CHAIN_NUM_MSK,
                     AD713X_DIG_INT_CONFIG_DAISY_CHAIN_NUM_MODE(daisy_chain_num));
}

/**
 * @brief Magnitude and phase matching calibration clock delay enable for all
 *        channels at 2 clock delay.
 *        This function is kept for backwards compatibility with the current
 *        application source, but it is deprecated. Use
 *        ad713x_mag_phase_clk_delay_chan().
 * @param dev - The device structure.
 * @param clk_delay_en - Enable or disable Mag/Phase clock delay.
 * 				Accepted values: true
 * 						         false
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_mag_phase_clk_delay(struct ad713x_dev *dev,
                   bool clk_delay_en)
{
    int32_t ret;
    int8_t i;
    int8_t temp_clk_delay;

    if (clk_delay_en)
        temp_clk_delay = DELAY_2_CLOCKS;
    else
        temp_clk_delay = DELAY_NONE;

    for (i = CH3; i >= 0; i--) {
        ret = ad713x_spi_write_mask(dev, AD713X_REG_MPC_CONFIG,
                        AD713X_MPC_CLKDEL_EN_CH_MSK(i),
                        AD713X_MPC_CLKDEL_EN_CH_MODE(temp_clk_delay, i));
        if (NO_OS_IS_ERR_VALUE(ret))
            return -1;
    }

    return 0;
}

/**
 * @brief Change magnitude and phase calibration clock delay mode for a specific
 *        channel.
 * @param dev - The device structure.
 * @param chan - ID of the channel to be changed.
 * 				Accepted values: CH0, CH1, CH2, CH3
 * @param mode - Delay in clock periods.
 * 				Accepted values: DELAY_NONE,
 * 						 DELAY_1_CLOCKS,
 *						 DELAY_2_CLOCKS
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_mag_phase_clk_delay_chan(struct ad713x_dev *dev,
                    enum ad713x_channels chan,
                    enum ad717x_mpc_clkdel mode)
{
    return ad713x_spi_write_mask(dev, AD713X_REG_MPC_CONFIG,
                     AD713X_MPC_CLKDEL_EN_CH_MSK(chan),
                     AD713X_MPC_CLKDEL_EN_CH_MODE(mode, chan));
}

/**
 * @brief Multidevice synchronization between channels on different devices.
 * @param dev - The device structure.
 * @return 0 in case of success, -1 otherwise.
 */

int32_t ad713x::ad713x_channel_sync(struct ad713x_dev *dev)
{
    int ret = 0;

    ret = ad713x_spi_write_mask(dev, AD713X_REG_INTERFACE_CONFIG_B,
                    AD713X_INT_CONFIG_B_DIG_IF_RST_MSK | AD713X_INT_CONFIG_B_SINGLE_INSTR_MSK,
                    AD713X_INT_CONFIG_B_DIG_IF_RST_MSK | AD713X_INT_CONFIG_B_SINGLE_INSTR_MSK);

    return ret;
}

/**
 * @brief set gain for each channel
 * @param dev - The device structure.
 * @param gain - gain value
 * @param ch - Channel to apply the filter to
 * 					Accepted values: CH0
 * 							 CH1
 * 							 CH2
 * 							 CH3
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_set_gain_ch(struct ad713x_dev *dev,
                 int gain,
                 enum ad713x_channels ch)
{
    int32_t ret = 0;
    ret = ad713x_spi_write_mask(dev, AD713X_REG_CH0_GAIN_LSB + 6*ch,
                     AD713X_CH_GAIN_LSB_MSK,
                     AD713X_CH_GAIN_LSB_MODE(gain&0xFF));
    ret |= ad713x_spi_write_mask(dev, AD713X_REG_CH0_GAIN_MID + 6*ch,
                     AD713X_CH_GAIN_MID_MSK,
                     AD713X_CH_GAIN_MID_MODE((gain>>8)&0xFF));
    ret |= ad713x_spi_write_mask(dev, AD713X_REG_CH0_GAIN_MSB + 6*ch,
                     AD713X_CH_GAIN_MSB_MSK,
                     AD713X_CH_GAIN_MSB_MODE((gain>>16)&0xFF));
    return ret;
}

/**
 * @brief set offset for each channel
 * @param dev - The device structure.
 * @param offset - offset value
 * @param ch - Channel to apply the filter to
 * 					Accepted values: CH0
 * 							 CH1
 * 							 CH2
 * 							 CH3
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_set_offset_ch(struct ad713x_dev *dev,
                 int offset,
                 enum ad713x_channels ch)
{
    int32_t ret = 0;
    ret = ad713x_spi_write_mask(dev, AD713X_REG_CH0_OFFSET_LSB + 6*ch,
                     AD713X_CH_OFFSET_LSB_MSK,
                     AD713X_CH_OFFSET_LSB_MODE(offset&0xFF));
    ret |= ad713x_spi_write_mask(dev, AD713X_REG_CH0_OFFSET_MID + 6*ch,
                     AD713X_CH_OFFSET_MID_MSK,
                     AD713X_CH_OFFSET_MID_MODE((offset>>8)&0xFF));
    ret |= ad713x_spi_write_mask(dev, AD713X_REG_CH0_OFFSET_MSB + 6*ch,
                     AD713X_CH_OFFSET_MSB_MSK,
                     AD713X_CH_OFFSET_MSB_MODE((offset>>16)&0xFF));
    return ret;
}

/**
 * @brief Digital filter type selection for each channel
 * @param dev - The device structure.
 * @param filter - Type of filter: Wideband, Sinc6, Sinc3,
 * 				   Sinc3 filter with simultaneous 50Hz and 60Hz rejection.
 * 				   	Accepted values: FIR
 * 							 SINC6
 * 							 SINC3
 * 							 SINC3_50_60_REJ
 * @param ch - Channel to apply the filter to
 * 					Accepted values: CH0
 * 							 CH1
 * 							 CH2
 * 							 CH3
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_dig_filter_sel_ch(struct ad713x_dev *dev,
                 enum ad713x_dig_filter_sel filter,
                 enum ad713x_channels ch)
{
    return ad713x_spi_write_mask(dev, AD713X_REG_CHAN_DIG_FILTER_SEL,
                     AD713X_DIGFILTER_SEL_CH_MSK(ch),
                     AD713X_DIGFILTER_SEL_CH_MODE(filter, ch));
}

/**
 * @brief Enable/Disable CLKOUT output.
 * @param [in] dev - The device structure.
 * @param [in] enable - true to enable the clkout output;
 *                      false to disable the clkout output.
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_clkout_output_en(struct ad713x_dev *dev, bool enable)
{
    return ad713x_spi_write_mask(dev, AD713X_REG_DEVICE_CONFIG1,
                     AD713X_DEV_CONFIG1_CLKOUT_EN_MSK,
                     enable ? AD713X_DEV_CONFIG1_CLKOUT_EN_MSK : 0);
}

/**
 * @brief Enable/Disable reference gain correction.
 * @param [in] dev - The device structure.
 * @param [in] enable - true to enable the reference gain correction;
 *                      false to disable the reference gain correction.
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_ref_gain_correction_en(struct ad713x_dev *dev, bool enable)
{
    return ad713x_spi_write_mask(dev, AD713X_REG_DEVICE_CONFIG1,
                     AD713X_DEV_CONFIG1_REF_GAIN_CORR_EN_MSK,
                     enable ? AD713X_DEV_CONFIG1_REF_GAIN_CORR_EN_MSK : 0);
}

/**
 * @brief Select the wideband filter bandwidth for a channel.
 *        The option is relative to ODR, so it's a fraction of it.
 * @param [in] dev - The device structure.
 * @param [in] ch - Number of the channel to which to set the wideband filter
 *                  option.
 * @param [in] wb_opt - Option to set the wideband filter:
 *                      Values are:
 *                          0 - bandwidth of 0.443 * ODR;
 *                          1 - bandwidth of 0.10825 * ODR.
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_wideband_bw_sel(struct ad713x_dev *dev,
                   enum ad713x_channels ch, uint8_t wb_opt)
{
    return ad713x_spi_write_mask(dev, AD713X_REG_FIR_BW_SEL,
                     AD713X_FIR_BW_SEL_CH_MSK(ch),
                     wb_opt ? AD713X_FIR_BW_SEL_CH_MSK(ch) : 0);
}

/**
 * @brief Initialize the wideband filter bandwidth for every channel.
 *        ad713x_init() helper function.
 * @param [in] dev - AD713X device handler.
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_init_chan_bw(struct ad713x_dev *dev)
{
    int8_t i;
    int32_t ret;

    for (i = CH3; i >= 0; i--) {
        ret = ad713x_wideband_bw_sel(dev, (ad713x_channels)i, 0);
        if (NO_OS_IS_ERR_VALUE(ret))
            return -1;
    }

    return 0;
}

/**
 * @brief Initialize the device.
 * @param device - The device structure.
 * @param init_param - The structure that contains the device initial
 *                     parameters.
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_init(struct ad713x_dev **device,
            struct ad713x_init_param *init_param)
{
    struct ad713x_dev *dev;
    int32_t ret;
    uint8_t data;

    dev = (struct ad713x_dev *)malloc(sizeof(*dev));
    if (!dev) {
        return -1;
    }

    dev->dev_id = (ad713x_supported_dev_ids)init_param->chip_id;
    dev->mode_master_nslave = init_param->mode_master_nslave;
    dev->spi_hndl = init_param->spi_hndl;
/*
    ret = ad713x_spi_reg_read(dev, AD713X_REG_CHIP_TYPE, &data);
    if (NO_OS_IS_ERR_VALUE(ret))
        goto error_dev;
    if (AD713X_CHIP_TYPE_BITS_MODE(data) != AD713X_CHIP_TYPE)
        goto error_dev;

    ret = ad713x_spi_reg_read(dev, AD713X_REG_DEVICE_CONFIG, &data);
    if (NO_OS_IS_ERR_VALUE(ret))
        goto error_dev;
    data |= AD713X_DEV_CONFIG_PWR_MODE_MSK;
    ret = ad713x_spi_reg_write(dev, AD713X_REG_DEVICE_CONFIG, data);
    if (NO_OS_IS_ERR_VALUE(ret))
        goto error_dev;
*/
    ret = ad713x_clkout_output_en(dev, false);
    if (NO_OS_IS_ERR_VALUE(ret))
        goto error_dev;

    ret = ad713x_ref_gain_correction_en(dev, true);
    if (NO_OS_IS_ERR_VALUE(ret))
        goto error_dev;

    ret = ad713x_set_out_data_frame(dev, init_param->adc_data_len,
                    init_param->crc_header);
    if (NO_OS_IS_ERR_VALUE(ret))
        goto error_dev;

    ret = ad713x_dout_format_config(dev, init_param->format);
    if (NO_OS_IS_ERR_VALUE(ret))
        goto error_dev;

    ret = ad713x_avg_sel_config(dev, init_param->avg_sel);
    if (NO_OS_IS_ERR_VALUE(ret))
        goto error_dev;

    ret = ad713x_daisy_chain_num_config(dev, 5);
    if (NO_OS_IS_ERR_VALUE(ret))
        goto error_dev;

    ret = ad713x_mag_phase_clk_delay(dev, init_param->clk_delay_en);
    if (NO_OS_IS_ERR_VALUE(ret))
        goto error_dev;

    ret = ad713x_init_chan_bw(dev);
    if (NO_OS_IS_ERR_VALUE(ret))
        goto error_dev;

    *device = dev;

    return 0;

error_dev:
    ad713x_remove(dev);

    return -1;
}

/**
 * @brief Free the resources allocated by ad713x_init().
 * @param dev - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
int32_t ad713x::ad713x_remove(struct ad713x_dev *dev)
{
    int32_t ret;

    if(!dev)
        return -1;

    free(dev);

    return 0;
}

/**
 * @brief Print all registers values for the AD4134 device.
 *    	  Register map has gaps, reg dump function specific for AD4134 dev.
 * @param [in] dev - AD713X device handler.
 * @return 0 in case of success, -1 otherwise.
 */
int32_t ad713x::ad713x_spi_reg_dump(struct ad713x_dev *dev)
{
    int32_t ret;
    uint8_t reg_data;
    uint8_t reg_addr;

    for (reg_addr = 0x0; reg_addr <= 0x7; reg_addr++) {
        ret = ad713x_spi_reg_read(dev, reg_addr, &reg_data);
        if (NO_OS_IS_ERR_VALUE(ret)) {
            qDebug("REG%x: error read\n", reg_addr);
            return -1;
        } else
            qDebug("REG%x: 0x%08x\n", reg_addr, reg_data);
    }
    for (reg_addr = 0xA; reg_addr <= 0x42; reg_addr++) {
        ret = ad713x_spi_reg_read(dev, reg_addr, &reg_data);
        if (NO_OS_IS_ERR_VALUE(ret)) {
            qDebug("REG%x: error read\n", reg_addr);
            return -1;
        } else
            qDebug("REG%x: 0x%08x\n", reg_addr, reg_data);
    }
    for (reg_addr = 0x47; reg_addr <= 0x48; reg_addr++) {
        ret = ad713x_spi_reg_read(dev, reg_addr, &reg_data);
        if (NO_OS_IS_ERR_VALUE(ret)) {
            qDebug("REG%x: error read\n", reg_addr);
            return -1;
        } else
            qDebug("REG%x: 0x%08x\n", reg_addr, reg_data);
    }

    return 0;
}
