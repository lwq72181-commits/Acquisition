#include "psychoacoustic_algorithm.h"
#include "fft_manager.h"
#include <QtMath>
#include <QElapsedTimer>
#include <QDebug>

PsychoacousticAlgorithm::PsychoacousticAlgorithm()
{
    m_currentDBA = 0;
    m_leq = 0;
    m_leqBuffer.reserve(LEQ_BUFFER_SIZE);
    m_fftInput = nullptr;
    m_fftOutput = nullptr;
    m_window = nullptr;

    initCriticalBands();
    initFFT();
}

PsychoacousticAlgorithm::~PsychoacousticAlgorithm()
{
    cleanupFFT();
}

void PsychoacousticAlgorithm::initFFT()
{
    m_fftInput = (double*)fftw_malloc(sizeof(double) * FFT_SIZE);
    m_fftOutput = (std::complex<double>*)fftw_malloc(sizeof(std::complex<double>) * (FFT_SIZE/2 + 1));

    // 创建汉宁窗
    m_window = new double[FFT_SIZE];
    for (int i = 0; i < FFT_SIZE; ++i) {
        m_window[i] = 0.5 * (1 - cos(2 * M_PI * i / (FFT_SIZE - 1)));
    }
}

void PsychoacousticAlgorithm::cleanupFFT()
{
    if (m_fftInput) fftw_free(m_fftInput);
    if (m_fftOutput) fftw_free(m_fftOutput);
    delete[] m_window;
}

void PsychoacousticAlgorithm::initCriticalBands()
{
    // 定义24个临界频带 (Bark scale)
    QVector<QPair<double, double>> bandLimits = {
        {20, 100}, {100, 200}, {200, 300}, {300, 400}, {400, 510},
        {510, 630}, {630, 770}, {770, 920}, {920, 1080}, {1080, 1270},
        {1270, 1480}, {1480, 1720}, {1720, 2000}, {2000, 2320}, {2320, 2700},
        {2700, 3150}, {3150, 3700}, {3700, 4400}, {4400, 5300}, {5300, 6400},
        {6400, 7700}, {7700, 9500}, {9500, 12000}, {12000, 15500}
    };

    for (int i = 0; i < bandLimits.size(); ++i) {
        CriticalBand band;
        band.lowerFreq = bandLimits[i].first;
        band.upperFreq = bandLimits[i].second;
        band.centerFreq = sqrt(band.lowerFreq * band.upperFreq);
        band.bandwidth = band.upperFreq - band.lowerFreq;
        band.barkIndex = i;
        m_criticalBands.append(band);
    }
}

double PsychoacousticAlgorithm::freqToBark(double freq)
{
    // 频率转Bark刻度
    return 13.0 * atan(0.00076 * freq) + 3.5 * atan(pow(freq / 7500.0, 2));
}

double PsychoacousticAlgorithm::barkToFreq(double bark)
{
    // Bark刻度转频率
    return 1960.0 * (bark - 0.53) / (26.28 - bark);
}

double PsychoacousticAlgorithm::calculateSpreadingFunction(double barkDiff, double maskerLevel)
{
    // 扩展函数 (Spreading Function) - 模拟掩蔽效应的扩散
    double spread;
    if (barkDiff <= 0) {
        // 向上掩蔽
        spread = 27.0 * barkDiff;
    } else {
        // 向下掩蔽
        spread = -24.0 * barkDiff;
    }

    // 限制最大扩展
    spread = qBound(-100.0, spread, 100.0);

    return maskerLevel + spread;
}

void PsychoacousticAlgorithm::applyTemporalMasking(QVector<double>& spectrum,
                                                    const QVector<double>& previousSpectrum)
{
    if (previousSpectrum.isEmpty()) return;

    // 时间掩蔽：前一个时间帧会掩蔽当前帧
    for (int i = 0; i < qMin(spectrum.size(), previousSpectrum.size()); ++i) {
        // 前向掩蔽衰减
        double temporalDecay = 0.7; // 掩蔽衰减因子
        double maskedLevel = previousSpectrum[i] * temporalDecay;

        if (maskedLevel > spectrum[i]) {
            spectrum[i] = maskedLevel;
        }
    }
}

void PsychoacousticAlgorithm::calculateMaskingThreshold(QVector<double>& thresholds,
                                                         const QVector<double>& spectrum)
{
    int nBands = m_criticalBands.size();
    thresholds.fill(0, nBands);

    // 将频谱能量映射到临界频带
    QVector<double> bandEnergy(nBands, 0);
    int nFFTBins = FFT_SIZE / 2;

    for (int i = 0; i < nFFTBins; ++i) {
        double freq = double(i) * m_sampleRate / FFT_SIZE;
        int barkIndex = (int)freqToBark(freq);
        if (barkIndex >= 0 && barkIndex < nBands) {
            bandEnergy[barkIndex] += std::abs(m_fftOutput[i]);
        }
    }

    // 计算每个临界频带的掩蔽阈值
    for (int i = 0; i < nBands; ++i) {
        double maskerLevel = 20 * log10(bandEnergy[i] + 1e-12);

        // 绝对听觉阈值 (Absolute Threshold of Hearing)
        double absoluteThreshold = 3.64 * pow(m_criticalBands[i].centerFreq / 1000, -0.8)
                                  - 6.5 * exp(-0.6 * pow(m_criticalBands[i].centerFreq / 1000 - 3.3, 2))
                                  + 1e-3 * pow(m_criticalBands[i].centerFreq / 1000, 4);
        absoluteThreshold = qBound(0.0, absoluteThreshold, 100.0);

        // 考虑扩展函数
        double maskThreshold = absoluteThreshold;
        for (int j = 0; j < nBands; ++j) {
            double barkDiff = abs(j - i);
            double spread = calculateSpreadingFunction(barkDiff, maskerLevel);
            maskThreshold = qMax(maskThreshold, spread);
        }

        thresholds[i] = maskThreshold;
    }
}

double PsychoacousticAlgorithm::aWeightingCorrection(double frequency)
{
    double f = frequency;
    double f1 = 20.6;
    double f2 = 107.7;
    double f3 = 737.9;
    double f4 = 12194.0;

    double f_sq = f * f;
    double num = f4 * f4 * f_sq * f_sq;
    double den = (f_sq + f1 * f1) * sqrt(f_sq + f2 * f2) * sqrt(f_sq + f3 * f3) * (f_sq + f4 * f4);

    return 2.0 + 20 * log10(num / (den + 1e-12));
}

void PsychoacousticAlgorithm::updateLeq(double dba)
{
    double energy = qPow(10, dba / 10.0);
    m_leqBuffer.append(energy);

    while (m_leqBuffer.size() > LEQ_BUFFER_SIZE) {
        m_leqBuffer.removeFirst();
    }

    if (!m_leqBuffer.isEmpty()) {
        double sumEnergy = 0;
        for (double e : m_leqBuffer) {
            sumEnergy += e;
        }
        m_leq = 10 * log10(sumEnergy / m_leqBuffer.size());
    }
}

AlgorithmResult PsychoacousticAlgorithm::processData(const QVector<double>& data)
{
    QElapsedTimer timer;
    timer.start();

    AlgorithmResult result;

    if (data.isEmpty()) {
        result.processingTimeMs = timer.elapsed();
        return result;
    }
    double rms = calculateRMS(data);
    double db = pressureToDB(rms);
    //qDebug() << "Input RMS:" << rms << "Pa";
    //qDebug() << "Input SPL:" << db << "dB";
    // 准备FFT输入
    int processSize = qMin(data.size(), FFT_SIZE);
    memset(m_fftInput, 0, sizeof(double) * FFT_SIZE);
    for (int i = 0; i < processSize; ++i) {
        m_fftInput[i] = data[i] * m_window[i];
    }

    // 执行FFT
    FFTManager::instance().performFFT(m_fftInput, FFT_SIZE, m_fftOutput);

    // 计算频谱幅度 (dB)
    QVector<double> magnitudeDB(FFT_SIZE / 2);
    for (int i = 0; i < FFT_SIZE / 2; ++i) {
        magnitudeDB[i] = 20 * log10(std::abs(m_fftOutput[i]) + 1e-12);
    }

    // 应用时间掩蔽
    if (!m_previousSpectrum.isEmpty()) {
        applyTemporalMasking(magnitudeDB, m_previousSpectrum);
    }
    m_previousSpectrum = magnitudeDB;

    // 计算掩蔽阈值
    QVector<double> thresholds;
    calculateMaskingThreshold(thresholds, magnitudeDB);

    // 计算感知响度 (考虑掩蔽效应)
    double totalPerceivedLoudness = 0;
    int nBands = m_criticalBands.size();

    for (int i = 0; i < nBands; ++i) {
        double bandCenter = m_criticalBands[i].centerFreq;
        double bandSPL = 0;

        // 计算该临界频带的平均声压级
        int count = 0;
        for (int j = 0; j < FFT_SIZE / 2; ++j) {
            double freq = double(j) * m_sampleRate / FFT_SIZE;
            if (freq >= m_criticalBands[i].lowerFreq && freq <= m_criticalBands[i].upperFreq) {
                bandSPL += magnitudeDB[j];
                count++;
            }
        }
        if (count > 0) bandSPL /= count;

        // 减去掩蔽阈值 (只有高于阈值的部分才被感知)
        double perceivedSPL = bandSPL - thresholds[i];
        if (perceivedSPL > 0) {
            // 应用A计权
            double aWeight = aWeightingCorrection(bandCenter);
            double weightedSPL = perceivedSPL + aWeight;

            // 转换为响度 (Stevens定律: 响度 ∝ 声压级^0.6)
            double loudness = pow(10, weightedSPL / 10) * pow(10, 0.6);
            totalPerceivedLoudness += loudness;
        }
    }

    // 转换为声压级
    m_currentDBA = 10 * log10(totalPerceivedLoudness + 1e-12);
    m_currentDBA = qBound(0.0, m_currentDBA, 130.0);

    // 更新最大值
    if (m_currentDBA > m_maxDBA) {
        m_maxDBA = m_currentDBA;
    }

    // 更新Leq
    updateLeq(m_currentDBA);

    // 填充结果
    result.currentDBA = m_currentDBA;
    result.maxDBA = m_maxDBA;
    result.leq = m_leq;

    // 添加频谱数据用于显示
    for (int i = 0; i < FFT_SIZE / 2; i += 20) {
        double freq = double(i) * m_sampleRate / FFT_SIZE;
        if (freq <= 20000) {
            result.spectrum.append({freq, magnitudeDB[i]});
        }
    }

    result.processingTimeMs = timer.elapsed();

    return result;
}

void PsychoacousticAlgorithm::reset()
{
    m_maxDBA = -INFINITY;
    m_leqBuffer.clear();
    m_previousSpectrum.clear();
    m_currentDBA = 0;
    m_leq = 0;
}

void PsychoacousticAlgorithm::setSampleRate(int rate)
{
    m_sampleRate = rate;
}
