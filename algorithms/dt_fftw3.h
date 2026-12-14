#ifndef __DT_FFTW3_H
#define __DT_FFTW3_H

#include <fftw3.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---------- 采样长度枚举 ---------- */
typedef enum _sample_len_type_def {
    SAMPLE_LEN_2K    = 2*1024,
    SAMPLE_LEN_4K    = SAMPLE_LEN_2K * 2,
    SAMPLE_LEN_8K    = SAMPLE_LEN_2K * 4,
    SAMPLE_LEN_16K   = SAMPLE_LEN_2K * 8,
    SAMPLE_LEN_24K   = SAMPLE_LEN_2K * 12,
    SAMPLE_LEN_32K   = SAMPLE_LEN_2K * 16,
    SAMPLE_LEN_40K   = SAMPLE_LEN_2K * 20,
    SAMPLE_LEN_50K   = SAMPLE_LEN_2K * 25,
    SAMPLE_LEN_64K   = SAMPLE_LEN_2K * 32,
    SAMPLE_LEN_72K   = SAMPLE_LEN_2K * 36,
    SAMPLE_LEN_128K  = SAMPLE_LEN_2K * 64,
    SAMPLE_LEN_136K  = SAMPLE_LEN_2K * 68,
    SAMPLE_LEN_256K  = SAMPLE_LEN_2K * 128,
    SAMPLE_LEN_264K  = SAMPLE_LEN_2K * 132,
    SAMPLE_LEN_512K  = SAMPLE_LEN_2K * 256,
    SAMPLE_LEN_1024K = SAMPLE_LEN_2K * 512,
    SAMPLE_LEN_2048K = SAMPLE_LEN_2K * 1024,
} sample_len_type_t;

typedef enum _sample_len_idx_type_def {
    SAMPLE_LEN_IDX_2K = 0x00,
    SAMPLE_LEN_IDX_4K,
    SAMPLE_LEN_IDX_8K,
    SAMPLE_LEN_IDX_16K,
    SAMPLE_LEN_IDX_24K,
    SAMPLE_LEN_IDX_32K,
    SAMPLE_LEN_IDX_40K,
    SAMPLE_LEN_IDX_50K,
    SAMPLE_LEN_IDX_64K,
    SAMPLE_LEN_IDX_72K,
    SAMPLE_LEN_IDX_128K,
    SAMPLE_LEN_IDX_136K,
    SAMPLE_LEN_IDX_256K,
    SAMPLE_LEN_IDX_264K,
    SAMPLE_LEN_IDX_512K,
    SAMPLE_LEN_IDX_1024K,
    SAMPLE_LEN_IDX_2048K,
    SAMPLE_LEN_IDX_MAX,
} sample_len_idx_type_t;

typedef enum _fftw_buffer_index_def {
    IDX_FFTW_FOR_EIGEN = 0x00,
    IDX_FFTW_FOR_WAVE,
    IDX_FFTW_FOR_MAX
} fftw_buffer_index_t;

/* ---------- 带通滤波结构体 ---------- */
typedef struct _fftw_filter_inof_def {
    float fs;
    float low;
    float high;
    float *indata;
    short *short_indata;
    int   *int_indata;
    float *outdata;
    int    datalen;
    int    type;
} fftw_filter_inof_t;

/* ---------- 原 API ---------- */
int   fftw_high_to_low(int *orig_signal, float *dst_signal,
                       unsigned int len, float Fs, float Fc, int type);
int   down_sample_proc(const int *orig_signal, float *dst_signal,
                       unsigned int orig_len, int downsample_rate);
int   float_down_sample_proc(const float *orig_signal, float *dst_signal,
                             unsigned int orig_len, int downsample_rate);
int   fftw_calc_complex_proc(int type, unsigned int sample_len);
fftwf_complex *fftw3_complex_in_get(int type, int index);
fftwf_complex *fftw3_complex_out_get(int type, int index);
int   analysis_frequency_domain_bandpass(fftw_filter_inof_t *pinfo);

/* ---------- 新增：实数 FFT 版本 ---------- */
/* 实数输入带通滤波（r2c/c2r），速度约为复数版本 2 倍 */
int   analysis_realtime_bandpass(fftw_filter_inof_t *pinfo);

/* 实数输入低通滤波（r2c/c2r） */
int   fftw_high_to_low_realtime(int *orig_signal, float *dst_signal,
                                unsigned int len, float Fs, float Fc, int type);
/*计算峰峰值*/
float calc_peak_to_peak(const float *buf, int len);

void  dt_fftw3_deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* __DT_FFTW3_H */
