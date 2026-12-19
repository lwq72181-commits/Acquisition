#include "fft_manager.h"
#include <cmath>
#include <cstring>
#include <QDebug>

FFTManager& FFTManager::instance()
{
    static FFTManager manager;
    return manager;
}

FFTManager::FFTManager()
{
    // 初始化FFTW3线程支持
    int ret = fftw_init_threads();
    if (ret) {
        fftw_plan_with_nthreads(4); // 使用4个线程
        qDebug() << "FFTW3 initialized with 4 threads";
    } else {
        qDebug() << "FFTW3 threads initialization failed";
    }
}

FFTManager::~FFTManager()
{
    cleanup();
    fftw_cleanup_threads();
}

FFTManager::FFTPlan* FFTManager::getPlan(int n)
{
    QMutexLocker locker(&m_mutex);

    if (m_plans.contains(n)) {
        m_plans[n]->refCount++;
        qDebug() << "Reusing FFT plan for size:" << n << "refCount:" << m_plans[n]->refCount;
        return m_plans[n];
    }

    // 创建新计划
    FFTPlan* plan = new FFTPlan();
    plan->n = n;
    plan->in = (double*)fftw_malloc(sizeof(double) * n);
    plan->out = (fftw_complex*)fftw_malloc(sizeof(fftw_complex) * (n/2 + 1));

    if (!plan->in || !plan->out) {
        qDebug() << "Failed to allocate memory for FFT plan";
        delete plan;
        return nullptr;
    }

    // 创建FFT计划 (优化标志: FFTW_MEASURE 或 FFTW_ESTIMATE)
    // 使用FFTW_ESTIMATE更快启动，FFTW_MEASURE更优性能
    plan->forward = fftw_plan_dft_r2c_1d(n, plan->in, plan->out, FFTW_ESTIMATE);
    plan->backward = fftw_plan_dft_c2r_1d(n, plan->out, plan->in, FFTW_ESTIMATE);
    plan->refCount = 1;

    if (!plan->forward || !plan->backward) {
        qDebug() << "Failed to create FFT plan";
        fftw_free(plan->in);
        fftw_free(plan->out);
        delete plan;
        return nullptr;
    }

    m_plans[n] = plan;
    qDebug() << "Created new FFT plan for size:" << n;

    return plan;
}

void FFTManager::releasePlan(int n)
{
    QMutexLocker locker(&m_mutex);

    if (m_plans.contains(n)) {
        m_plans[n]->refCount--;
        if (m_plans[n]->refCount == 0) {
            FFTPlan* plan = m_plans[n];
            fftw_destroy_plan(plan->forward);
            fftw_destroy_plan(plan->backward);
            fftw_free(plan->in);
            fftw_free(plan->out);
            delete plan;
            m_plans.remove(n);
            qDebug() << "Released FFT plan for size:" << n;
        }
    }
}

void FFTManager::performFFT(const double* input, int n, std::complex<double>* output)
{
    FFTPlan* plan = getPlan(n);
    if (!plan) {
        qDebug() << "Failed to get FFT plan for size:" << n;
        return;
    }

    // 复制输入数据
    memcpy(plan->in, input, sizeof(double) * n);

    // 执行FFT
    fftw_execute(plan->forward);

    // 转换输出 (实数到复数)
    int outSize = n / 2 + 1;
    for (int i = 0; i < outSize; ++i) {
        output[i] = std::complex<double>(plan->out[i][0], plan->out[i][1]);
    }

    releasePlan(n);
}

void FFTManager::performIFFT(const std::complex<double>* input, int n, double* output)
{
    FFTPlan* plan = getPlan(n);
    if (!plan) {
        qDebug() << "Failed to get FFT plan for size:" << n;
        return;
    }

    // 复制输入数据
    int inSize = n / 2 + 1;
    for (int i = 0; i < inSize; ++i) {
        plan->out[i][0] = input[i].real();
        plan->out[i][1] = input[i].imag();
    }

    // 执行IFFT
    fftw_execute(plan->backward);

    // 归一化并复制输出
    for (int i = 0; i < n; ++i) {
        output[i] = plan->in[i] / n;
    }

    releasePlan(n);
}

void FFTManager::getMagnitudeSpectrum(const double* signal, int n, double* magnitudeDB)
{
    int outSize = n / 2 + 1;
    QVector<std::complex<double>> spectrum(outSize);

    performFFT(signal, n, spectrum.data());

    // 计算幅度谱 (dB)
    for (int i = 0; i < outSize; ++i) {
        double magnitude = std::abs(spectrum[i]);
        // 归一化
        magnitude = magnitude * 2.0 / n;
        magnitudeDB[i] = 20 * log10(magnitude + 1e-12);
    }
}

void FFTManager::getPowerSpectrum(const double* signal, int n, double* powerDB)
{
    int outSize = n / 2 + 1;
    QVector<std::complex<double>> spectrum(outSize);

    performFFT(signal, n, spectrum.data());

    // 计算功率谱 (dB)
    for (int i = 0; i < outSize; ++i) {
        double power = std::norm(spectrum[i]);
        // 归一化
        power = power * 4.0 / (n * n);
        powerDB[i] = 10 * log10(power + 1e-12);
    }
}

void FFTManager::cleanup()
{
    QMutexLocker locker(&m_mutex);

    for (auto it = m_plans.begin(); it != m_plans.end(); ++it) {
        FFTPlan* plan = it.value();
        if (plan) {
            fftw_destroy_plan(plan->forward);
            fftw_destroy_plan(plan->backward);
            fftw_free(plan->in);
            fftw_free(plan->out);
            delete plan;
        }
    }
    m_plans.clear();
    qDebug() << "Cleaned up all FFT plans";
}
