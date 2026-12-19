#ifndef AD713X_H
#define AD713X_H
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include "Acquisitiontype.h"
#include "fpgai2c.h"

class ad713x
{
public:
    ad713x();
    /** Read from device. */
    int32_t ad713x_spi_reg_read(struct ad713x_dev *dev, uint8_t reg_addr,
                    uint8_t *reg_data);

    /** Write to device. */
    int32_t ad713x_spi_reg_write(struct ad713x_dev *dev, uint8_t reg_addr,
                     uint8_t reg_data);

    /** SPI write to device using a mask. */
    int32_t ad713x_spi_write_mask(struct ad713x_dev *dev, uint8_t reg_addr,
                      uint32_t mask, uint8_t data);

    int32_t ad713x_reset(struct ad713x_dev *dev, int en);
    /** Device power mode control. */
    int32_t ad713x_set_power_mode(struct ad713x_dev *dev,
                      enum ad713x_power_mode mode);

    /** ADC conversion data output frame control. */
    int32_t ad713x_set_out_data_frame(struct ad713x_dev *dev,
                      enum ad713x_adc_data_len adc_data_len,
                      enum ad713x_crc_header crc_header);

    /** DOUTx output format configuration. */
    int32_t ad713x_dout_format_config(struct ad713x_dev *dev,
                      enum ad713x_doutx_format format);

    /** Magnitude and phase matching calibration clock delay enable for all channels
     *  at 2 clock delay. */
    int32_t ad713x_mag_phase_clk_delay(struct ad713x_dev *dev, bool clk_delay_en);

    int32_t ad713x_set_gain_ch(struct ad713x_dev *dev,
                     int gain,
                     enum ad713x_channels ch);

    int32_t ad713x_set_offset_ch(struct ad713x_dev *dev,
                     int offset,
                     enum ad713x_channels ch);

    /** Digital filter type selection for each channel. */
    int32_t ad713x_dig_filter_sel_ch(struct ad713x_dev *dev,
                     enum ad713x_dig_filter_sel filter, enum ad713x_channels ch);

    /** Enable/Disable CLKOUT output. */
    int32_t ad713x_clkout_output_en(struct ad713x_dev *dev, bool enable);

    /** Enable/Disable reference gain correction. */
    int32_t ad713x_ref_gain_correction_en(struct ad713x_dev *dev, bool enable);

    /** Select the wideband filter bandwidth for a channel. */
    int32_t ad713x_wideband_bw_sel(struct ad713x_dev *dev,
                       enum ad713x_channels ch, uint8_t wb_opt);

    /** Initialize the device. */
    int32_t ad713x_init(struct ad713x_dev **device,
                struct ad713x_init_param *init_param);

    /** Free the resources allocated by ad713x_init(). */
    int32_t ad713x_remove(struct ad713x_dev *dev);

    /** Print reg dump for the specific reg map of AD4134 dev*/
    int32_t ad713x_spi_reg_dump(struct ad713x_dev *dev);

    /** Multidevice synchronization */
    int32_t ad713x_channel_sync(struct ad713x_dev *dev);
    int32_t ad713x_init_chan_bw(struct ad713x_dev *dev);
    int32_t ad713x_avg_sel_config(struct ad713x_dev *dev, int avg_sel);
    int32_t ad713x_daisy_chain_num_config(struct ad713x_dev *dev, int daisy_chain_num);
    int32_t ad713x_mag_phase_clk_delay_chan(struct ad713x_dev *dev,enum ad713x_channels chan,enum ad717x_mpc_clkdel mode);
private:
    fpgaI2c m_fpgaI2c;

};

#endif // AD713X_H
