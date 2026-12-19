#ifndef FFT_MANAGER_H
#define FFT_MANAGER_H
#ifdef __cplusplus
extern "C"
{
#endif
#include "fftw3.h"
#ifdef __cplusplus
}
#endif

#include <QVector>
#include <complex>
#include <QMutex>
#include <QHash>

/**
 * FFTW3管理器 - 单例模式，管理FFT计划和内存
 */
class FFTManager
{
public:
    static FFTManager& instance();

    // 执行FFT (输入实数，输出复数)
    void performFFT(const double* input, int n, std::complex<double>* output);

    // 执行IFFT (输入复数，输出实数)
    void performIFFT(const std::complex<double>* input, int n, double* output);

    // 获取频谱幅度 (dB)
    void getMagnitudeSpectrum(const double* signal, int n, double* magnitudeDB);

    // 获取功率谱 (dB)
    void getPowerSpectrum(const double* signal, int n, double* powerDB);

    // 清理所有计划
    void cleanup();

private:
    FFTManager();
    ~FFTManager();

    // FFT计划结构体
    struct FFTPlan {
        int n;
        fftw_plan forward;
        fftw_plan backward;
        double* in;
        fftw_complex* out;
        int refCount;

        FFTPlan() : n(0), forward(nullptr), backward(nullptr),
                    in(nullptr), out(nullptr), refCount(0) {}
    };

    QHash<int, FFTPlan*> m_plans;
    QMutex m_mutex;

    FFTPlan* getPlan(int n);
    void releasePlan(int n);
};

#endif // FFT_MANAGER_H
