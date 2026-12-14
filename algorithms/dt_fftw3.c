#include "comm.h"
#include "dt_fftw3.h"
#include <fftw3.h>
#include <complex.h>
#include <string.h>
#include <math.h>
#include <pthread.h>

/* ============================================================
 *  plan 缓存（实数版）
 * ============================================================ */
#define PLAN_CACHE_MAX   8

typedef struct {
    int             fft_len;
    float          *r_in;
    fftwf_complex  *r_out;
    fftwf_plan      fwd;   /* r2c */
    fftwf_plan      bwd;   /* c2r */
    int             in_use;
} rplan_cache_t;

static rplan_cache_t   g_rplan_cache[PLAN_CACHE_MAX];
static pthread_mutex_t g_cache_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t filter_mutex  = PTHREAD_MUTEX_INITIALIZER;

static int rplan_cache_get(int fft_len,
                           float *r_in, fftwf_complex *r_out,
                           fftwf_plan *fwd, fftwf_plan *bwd)
{
    int i, free_idx = -1;

    pthread_mutex_lock(&g_cache_mutex);
    for (i = 0; i < PLAN_CACHE_MAX; i++) {
        if (g_rplan_cache[i].fft_len == fft_len &&
            g_rplan_cache[i].r_in    == r_in &&
            g_rplan_cache[i].r_out   == r_out) {
            g_rplan_cache[i].in_use++;
            *fwd = g_rplan_cache[i].fwd;
            *bwd = g_rplan_cache[i].bwd;
            pthread_mutex_unlock(&g_cache_mutex);
            return i;
        }
        if (free_idx < 0 && g_rplan_cache[i].fft_len == 0)
            free_idx = i;
    }

    if (free_idx < 0) {
        pthread_mutex_unlock(&g_cache_mutex);
        FX_ERR("rplan cache full\r\n");
        return -1;
    }

    /* r2c: r_in → r_out (fft_len/2+1 个复数) */
    g_rplan_cache[free_idx].fwd =
        fftwf_plan_dft_r2c_1d(fft_len, r_in, r_out, FFTW_MEASURE);

    /* c2r: r_out → r_in，FFTW_PRESERVE_INPUT 保护频域数据 */
    g_rplan_cache[free_idx].bwd =
        fftwf_plan_dft_c2r_1d(fft_len, r_out, r_in,
                              FFTW_MEASURE | FFTW_PRESERVE_INPUT);

    if (!g_rplan_cache[free_idx].fwd || !g_rplan_cache[free_idx].bwd) {
        if (g_rplan_cache[free_idx].fwd) fftwf_destroy_plan(g_rplan_cache[free_idx].fwd);
        if (g_rplan_cache[free_idx].bwd) fftwf_destroy_plan(g_rplan_cache[free_idx].bwd);
        g_rplan_cache[free_idx].fwd = g_rplan_cache[free_idx].bwd = NULL;
        pthread_mutex_unlock(&g_cache_mutex);
        return -1;
    }

    g_rplan_cache[free_idx].fft_len = fft_len;
    g_rplan_cache[free_idx].r_in    = r_in;
    g_rplan_cache[free_idx].r_out   = r_out;
    g_rplan_cache[free_idx].in_use  = 1;

    *fwd = g_rplan_cache[free_idx].fwd;
    *bwd = g_rplan_cache[free_idx].bwd;
    pthread_mutex_unlock(&g_cache_mutex);
    return free_idx;
}

static void rplan_cache_put(int idx)
{
    if (idx < 0 || idx >= PLAN_CACHE_MAX) return;
    pthread_mutex_lock(&g_cache_mutex);
    if (g_rplan_cache[idx].in_use > 0) g_rplan_cache[idx].in_use--;
    pthread_mutex_unlock(&g_cache_mutex);
}

void dt_fftw3_deinit(void)
{
    int i;
    pthread_mutex_lock(&g_cache_mutex);
    for (i = 0; i < PLAN_CACHE_MAX; i++) {
        if (g_rplan_cache[i].fwd) fftwf_destroy_plan(g_rplan_cache[i].fwd);
        if (g_rplan_cache[i].bwd) fftwf_destroy_plan(g_rplan_cache[i].bwd);
        memset(&g_rplan_cache[i], 0, sizeof(rplan_cache_t));
    }
    pthread_mutex_unlock(&g_cache_mutex);
}

/* ============================================================
 *  2 的幂工具
 * ============================================================ */
int analysis_pow2(int power)
{
    return ((power >= 0) && (power <= 30)) ? (1 << power) : 0;
}

int analysis_nextpow2(int x)
{
    if (x <= 65536) {
        if (x <= 256) {
            if (x <= 16) {
                if (x <= 4) {
                    if (x <= 2) return (x <= 1) ? 0 : 1;
                    return 2;
                }
                if (x <= 8) return 3;
                return 4;
            }
            if (x <= 64) return (x <= 32) ? 5 : 6;
            if (x <= 128) return 7;
            return 8;
        }
        if (x <= 4096) {
            if (x <= 1024) return (x <= 512) ? 9 : 10;
            if (x <= 2048) return 11;
            return 12;
        }
        if (x <= 16384) {
            if (x <= 8192) return 13;
            return 14;
        }
        if (x <= 32768) return 15;
        return 16;
    }
    if (x <= 16777216) {
        if (x <= 1048576) {
            if (x <= 262144) return (x <= 131072) ? 17 : 18;
            if (x <= 524288) return 19;
            return 20;
        }
        if (x <= 4194304) {
            if (x <= 2097152) return 21;
            return 22;
        }
        if (x <= 8388608) return 23;
        return 24;
    }
    if (x <= 268435456) {
        if (x <= 67108864) return (x <= 33554432) ? 25 : 26;
        if (x <= 134217728) return 27;
        return 28;
    }
    if (x <= 1073741824) {
        if (x <= 536870912) return 29;
        return 30;
    }
    return 31;
}

float calc_peak_to_peak(const float *buf, int len)
{
    if (len <= 0) return 0.0f;

    float vmax = buf[0];
    float vmin = buf[0];
    for (int i = 1; i < len; i++) {
        if (buf[i] > vmax) vmax = buf[i];
        if (buf[i] < vmin) vmin = buf[i];
    }
    return vmax - vmin;
}

/* ============================================================
 *  实数带通滤波（r2c / c2r）
 *
 *  数据流：
 *    r_in (float[fft_len])  ──r2c──►  r_out (complex[fft_len/2+1])
 *                                          │
 *                                          ├─ 频域滤波
 *                                          ▼
 *    r_in (float[fft_len])  ◄──c2r──  r_out
 *
 *  归一化：c2r 不带 1/N，最后除以 fft_len。
 *  注意：半谱是完整信息，不乘 2。
 * ============================================================ */
int analysis_realtime_bandpass(fftw_filter_inof_t *pinfo)
{
    int ret = FX_ERROR;
    int fft_bits, fft_len, i;
    int ni = 0, na = 0;
    float df = 0.0f;
    float scale;
    float         *r_in  = NULL;
    fftwf_complex *r_out = NULL;
    fftwf_plan fwd = NULL, bwd = NULL;
    int cache_idx = -1;
    int half_len;

    if (!pinfo) return FX_ERROR;

    /* ---- 参数校验 ---- */
    if (pinfo->low < 0.0f) pinfo->low = 0.1f;
    if (pinfo->high >= (pinfo->fs * 0.5f))
        pinfo->high = pinfo->fs * 0.5f - 0.1f;
    if (pinfo->low >= pinfo->high) {
        FX_ERR("low=%f high=%f\r\n", pinfo->low, pinfo->high);
        return FX_ERROR;
    }

    fft_bits = analysis_nextpow2(pinfo->datalen);
    fft_len  = analysis_pow2(fft_bits);
    half_len = fft_len / 2 + 1;
    df       = pinfo->fs / (float)fft_len;

    ni = (int)(pinfo->low  / df + 0.5f);
    na = (int)(pinfo->high / df + 0.5f);
    if (ni < 1) ni = 1;
    if (na > fft_len / 2) na = fft_len / 2;
    if (ni >= na) {
        FX_ERR("ni=%d na=%d invalid\r\n", ni, na);
        return FX_ERROR;
    }

    /* ---- 获取实数缓冲 ---- */
    int index = fftw_calc_real_proc(pinfo->type, (unsigned int)fft_len);
    if (index == -1) return FX_ERROR;

    r_in  = fftw3_real_in_get(pinfo->type, index);
    r_out = fftw3_real_out_get(pinfo->type, index);
    if (!r_in || !r_out) {
        FX_ERR("real buff NULL\r\n");
        return FX_ERROR;
    }

    pthread_mutex_lock(&filter_mutex);

    /* ---- 拷贝输入 + 补零 ---- */
    if (pinfo->indata) {
        for (i = 0; i < pinfo->datalen; i++) r_in[i] = pinfo->indata[i];
    } else if (pinfo->short_indata) {
        for (i = 0; i < pinfo->datalen; i++) r_in[i] = (float)pinfo->short_indata[i];
    } else if (pinfo->int_indata) {
        for (i = 0; i < pinfo->datalen; i++) r_in[i] = (float)pinfo->int_indata[i];
    } else {
        pthread_mutex_unlock(&filter_mutex);
        FX_ERR("indata null\r\n");
        return FX_ERROR;
    }
    if (pinfo->datalen < fft_len) {
        memset(&r_in[pinfo->datalen], 0,
               (fft_len - pinfo->datalen) * sizeof(float));
    }

    /* ---- 获取缓存 plan ---- */
    cache_idx = rplan_cache_get(fft_len, r_in, r_out, &fwd, &bwd);
    if (cache_idx < 0) {
        pthread_mutex_unlock(&filter_mutex);
        return FX_ERROR;
    }

    /* ---- r2c ---- */
    fftwf_execute_dft_r2c(fwd, r_in, r_out);

    /* ---- 频域滤波 ----
     * 半谱索引 [0, fft_len/2]，保留 [ni, na)
     *   [0, ni)      置零   → 去低频
     *   [na, fft_len/2] 置零 → 去高频（含 Nyquist）
     *   [ni, na)     保持
     *
     * 归一化：c2r 不带 1/N，最后除以 fft_len。
     * 半谱是完整信息，不乘 2。
     */
    scale = 1.0f / (float)fft_len;

    /* 低阻带 [0, ni) */
    memset(&r_out[0], 0, ni * sizeof(fftwf_complex));

    /* 通带 [ni, na) 缩放（可选：如果后面不除 fft_len，这里乘 scale） */
    for (i = ni; i < na; i++) {
        r_out[i][0] *= scale;
        r_out[i][1] *= scale;
    }

    /* 高阻带 [na, half_len) */
    memset(&r_out[na], 0, (half_len - na) * sizeof(fftwf_complex));

    /* ---- c2r ---- */
    fftwf_execute_dft_c2r(bwd, r_out, r_in);

    /* ---- 输出：c2r 不带 1/N，已在频域乘 scale ---- */
    for (i = 0; i < pinfo->datalen; i++) {
        pinfo->outdata[i] = r_in[i];
    }

    rplan_cache_put(cache_idx);
    pthread_mutex_unlock(&filter_mutex);
    ret = FX_EOK;
    return ret;
}

/* ============================================================
 *  实数低通滤波
 * ============================================================ */
int fftw_high_to_low_realtime(int *orig_signal, float *dst_signal,
                              unsigned int len, float Fs, float Fc, int type)
{
    int i, ret = FX_ERROR;
    int fft_bits, fft_len;
    float df;
    float         *r_in  = NULL;
    fftwf_complex *r_out = NULL;
    fftwf_plan fwd = NULL, bwd = NULL;
    int cache_idx = -1;
    int fc_idx, half_len;
    float scale;

    if (!orig_signal || !dst_signal) return FX_ERROR;
    if (len > SAMPLE_LEN_264K) {
        FX_ERR("len %u error\r\n", len);
        return FX_ERROR;
    }

    fft_bits = analysis_nextpow2((int)len);
    fft_len  = analysis_pow2(fft_bits);
    half_len = fft_len / 2 + 1;
    df       = Fs / (float)fft_len;

    int index = fftw_calc_real_proc(type, (unsigned int)fft_len);
    if (index == -1) return FX_ERROR;

    r_in  = fftw3_real_in_get(type, index);
    r_out = fftw3_real_out_get(type, index);
    if (!r_in || !r_out) return FX_ERROR;

    pthread_mutex_lock(&filter_mutex);

    for (i = 0; i < (int)len; i++) r_in[i] = (float)orig_signal[i];
    if ((int)len < fft_len) {
        memset(&r_in[len], 0, (fft_len - len) * sizeof(float));
    }

    cache_idx = rplan_cache_get(fft_len, r_in, r_out, &fwd, &bwd);
    if (cache_idx < 0) {
        pthread_mutex_unlock(&filter_mutex);
        return FX_ERROR;
    }

    fftwf_execute_dft_r2c(fwd, r_in, r_out);

    /* 低通：|f| <= Fc 保留 */
    fc_idx = (int)(Fc / df + 0.5f);
    if (fc_idx < 0) fc_idx = 0;
    if (fc_idx > fft_len / 2) fc_idx = fft_len / 2;

    scale = 1.0f / (float)fft_len;

    /* 通带 [0, fc_idx] 乘 scale */
    for (i = 0; i <= fc_idx; i++) {
        r_out[i][0] *= scale;
        r_out[i][1] *= scale;
    }
    /* 阻带 [fc_idx+1, half_len) 置零 */
    memset(&r_out[fc_idx + 1], 0,
           (half_len - fc_idx - 1) * sizeof(fftwf_complex));

    fftwf_execute_dft_c2r(bwd, r_out, r_in);

    for (i = 0; i < (int)len; i++) dst_signal[i] = r_in[i];

    rplan_cache_put(cache_idx);
    pthread_mutex_unlock(&filter_mutex);
    ret = FX_EOK;
    return ret;
}
