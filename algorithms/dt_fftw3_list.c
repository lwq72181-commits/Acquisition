#include "dt_fftw3.h"
#include "comm.h"
#include <fftw3.h>
#include <complex.h>
#include <string.h>

typedef struct _sample_ffw_def {
    int index;
    unsigned int value;
} sample_ffw_t;

sample_ffw_t sample_len_list[] = {
    {SAMPLE_LEN_IDX_2K,    SAMPLE_LEN_2K},
    {SAMPLE_LEN_IDX_4K,    SAMPLE_LEN_4K},
    {SAMPLE_LEN_IDX_8K,    SAMPLE_LEN_8K},
    {SAMPLE_LEN_IDX_16K,   SAMPLE_LEN_16K},
    {SAMPLE_LEN_IDX_24K,   SAMPLE_LEN_24K},
    {SAMPLE_LEN_IDX_32K,   SAMPLE_LEN_32K},
    {SAMPLE_LEN_IDX_40K,   SAMPLE_LEN_40K},
    {SAMPLE_LEN_IDX_50K,   SAMPLE_LEN_50K},
    {SAMPLE_LEN_IDX_64K,   SAMPLE_LEN_64K},
    {SAMPLE_LEN_IDX_72K,   SAMPLE_LEN_72K},
    {SAMPLE_LEN_IDX_128K,  SAMPLE_LEN_128K},
    {SAMPLE_LEN_IDX_136K,  SAMPLE_LEN_136K},
    {SAMPLE_LEN_IDX_256K,  SAMPLE_LEN_256K},
    {SAMPLE_LEN_IDX_264K,  SAMPLE_LEN_264K},
    {SAMPLE_LEN_IDX_512K,  SAMPLE_LEN_512K},
    {SAMPLE_LEN_IDX_1024K, SAMPLE_LEN_1024K},
    {SAMPLE_LEN_IDX_2048K, SAMPLE_LEN_2048K},
};

/* ---------- 复数缓冲池（原版） ---------- */
static fftwf_complex *in_array_eigen[SAMPLE_LEN_IDX_MAX]  = {NULL};
static fftwf_complex *in_array_wave[SAMPLE_LEN_IDX_MAX]   = {NULL};
static fftwf_complex *out_array_eigen[SAMPLE_LEN_IDX_MAX] = {NULL};
static fftwf_complex *out_array_wave[SAMPLE_LEN_IDX_MAX]  = {NULL};

/* ---------- 实数缓冲池（新增） ----------
 * r_in:  时域实数输入 / c2r 输出，长度 = fft_len
 * r_out: r2c 输出，长度 = fft_len/2 + 1
 */
static float          *r_in_eigen[SAMPLE_LEN_IDX_MAX]  = {NULL};
static float          *r_in_wave[SAMPLE_LEN_IDX_MAX]   = {NULL};
static fftwf_complex  *r_out_eigen[SAMPLE_LEN_IDX_MAX] = {NULL};
static fftwf_complex  *r_out_wave[SAMPLE_LEN_IDX_MAX]  = {NULL};

/* ============================================================
 *  复数缓冲 getter
 * ============================================================ */
fftwf_complex *fftw3_complex_in_get(int type, int index)
{
    if (index < 0 || index >= SAMPLE_LEN_IDX_MAX) return NULL;
    if (IDX_FFTW_FOR_EIGEN == type) return in_array_eigen[index];
    if (IDX_FFTW_FOR_WAVE  == type) return in_array_wave[index];
    return NULL;
}

fftwf_complex *fftw3_complex_out_get(int type, int index)
{
    if (index < 0 || index >= SAMPLE_LEN_IDX_MAX) return NULL;
    if (IDX_FFTW_FOR_EIGEN == type) return out_array_eigen[index];
    if (IDX_FFTW_FOR_WAVE  == type) return out_array_wave[index];
    return NULL;
}

/* ============================================================
 *  实数缓冲 getter（新增）
 * ============================================================ */
float *fftw3_real_in_get(int type, int index)
{
    if (index < 0 || index >= SAMPLE_LEN_IDX_MAX) return NULL;
    if (IDX_FFTW_FOR_EIGEN == type) return r_in_eigen[index];
    if (IDX_FFTW_FOR_WAVE  == type) return r_in_wave[index];
    return NULL;
}

fftwf_complex *fftw3_real_out_get(int type, int index)
{
    if (index < 0 || index >= SAMPLE_LEN_IDX_MAX) return NULL;
    if (IDX_FFTW_FOR_EIGEN == type) return r_out_eigen[index];
    if (IDX_FFTW_FOR_WAVE  == type) return r_out_wave[index];
    return NULL;
}

/* ============================================================
 *  复数缓冲分配（原版，顺手修 _malloc_fail bug）
 * ============================================================ */
int fftw3_complex_len(int type, int index, int sample_len)
{
    if (index < SAMPLE_LEN_IDX_2K || index >= SAMPLE_LEN_IDX_MAX) {
        FX_ERR("index out of range %d\r\n", index);
        return FX_ERROR;
    }

    fftwf_complex **in  = NULL;
    fftwf_complex **out = NULL;

    if (IDX_FFTW_FOR_EIGEN == type) {
        in  = &in_array_eigen[index];
        out = &out_array_eigen[index];
    } else if (IDX_FFTW_FOR_WAVE == type) {
        in  = &in_array_wave[index];
        out = &out_array_wave[index];
    } else {
        return FX_ERROR;
    }

    if (NULL == *in) {
        *in = (fftwf_complex *)fftwf_malloc(sizeof(fftwf_complex) * sample_len);
        if (NULL == *in) { FX_ERR("malloc in fail\r\n"); return FX_ERROR; }
    }
    if (NULL == *out) {
        *out = (fftwf_complex *)fftwf_malloc(sizeof(fftwf_complex) * sample_len);
        if (NULL == *out) {
            fftwf_free(*in); *in = NULL;
            FX_ERR("malloc out fail\r\n");
            return FX_ERROR;
        }
    }

    memset(*in,  0, sizeof(fftwf_complex) * sample_len);
    memset(*out, 0, sizeof(fftwf_complex) * sample_len);
    return FX_EOK;
}

/* ============================================================
 *  实数缓冲分配（新增）
 *  r_in  : fft_len 个 float
 *  r_out : fft_len/2 + 1 个 complex
 * ============================================================ */
int fftw3_real_len(int type, int index, int fft_len)
{
    if (index < SAMPLE_LEN_IDX_2K || index >= SAMPLE_LEN_IDX_MAX) {
        FX_ERR("index out of range %d\r\n", index);
        return FX_ERROR;
    }

    float         **r_in  = NULL;
    fftwf_complex **r_out = NULL;

    if (IDX_FFTW_FOR_EIGEN == type) {
        r_in  = &r_in_eigen[index];
        r_out = &r_out_eigen[index];
    } else if (IDX_FFTW_FOR_WAVE == type) {
        r_in  = &r_in_wave[index];
        r_out = &r_out_wave[index];
    } else {
        return FX_ERROR;
    }

    int half_len = fft_len / 2 + 1;

    if (NULL == *r_in) {
        /* fftwf_malloc 保证 16 字节对齐，SIMD 友好 */
        *r_in = (float *)fftwf_malloc(sizeof(float) * fft_len);
        if (NULL == *r_in) { FX_ERR("malloc r_in fail\r\n"); return FX_ERROR; }
    }
    if (NULL == *r_out) {
        *r_out = (fftwf_complex *)fftwf_malloc(sizeof(fftwf_complex) * half_len);
        if (NULL == *r_out) {
            fftwf_free(*r_in); *r_in = NULL;
            FX_ERR("malloc r_out fail\r\n");
            return FX_ERROR;
        }
    }

    memset(*r_in,  0, sizeof(float) * fft_len);
    memset(*r_out, 0, sizeof(fftwf_complex) * half_len);
    return FX_EOK;
}

/* ============================================================
 *  查找
 * ============================================================ */
int binary_search(sample_ffw_t arr[], int left, int right, unsigned int target)
{
    while (left <= right) {
        int mid = left + (right - left) / 2;
        if (arr[mid].value == target) return mid;
        if (arr[mid].value < target)  left  = mid + 1;
        else                          right = mid - 1;
    }
    return -1;
}

int fftw_calc_complex_proc(int type, unsigned int sample_len)
{
    int idx = binary_search(sample_len_list, 0,
                            (int)(sizeof(sample_len_list) / sizeof(sample_len_list[0])) - 1,
                            sample_len);
    if (-1 == idx) {
        FX_ERR("not found target, sample_len=%u\r\n", sample_len);
        return -1;
    }
    if (FX_EOK != fftw3_complex_len(type, idx, (int)sample_len)) {
        FX_ERR("fftw3_complex_len failed, index=%d\r\n", idx);
        return -1;
    }
    return idx;
}

/* 新增：实数版本查找 + 分配 */
int fftw_calc_real_proc(int type, unsigned int fft_len)
{
    int idx = binary_search(sample_len_list, 0,
                            (int)(sizeof(sample_len_list) / sizeof(sample_len_list[0])) - 1,
                            fft_len);
    if (-1 == idx) {
        FX_ERR("not found target, fft_len=%u\r\n", fft_len);
        return -1;
    }
    if (FX_EOK != fftw3_real_len(type, idx, (int)fft_len)) {
        FX_ERR("fftw3_real_len failed, index=%d\r\n", idx);
        return -1;
    }
    return idx;
}
