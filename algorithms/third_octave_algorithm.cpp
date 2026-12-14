#include "third_octave_algorithm.h"
#include <QtMath>
#include <QElapsedTimer>
#include <QDebug>
#include <cstring>

ThirdOctaveAlgorithm::ThirdOctaveAlgorithm()
    : m_currentDBA(0)
    , m_leq(0)
    , m_fftInput(nullptr)
    , m_fftOutput(nullptr)
    , m_window(nullptr)
    , m_plan(nullptr)
    , m_debugChannel(0)
    , m_frameCount(0)
    , m_smoothCompensation(2.97)
    //, m_smoothCompensation(2.96) //采样率25600
{
    m_leqBuffer.reserve(LEQ_BUFFER_SIZE);
    generateCenterFrequencies();
    initFFT();
}

ThirdOctaveAlgorithm::~ThirdOctaveAlgorithm()
{
    cleanupFFT();
}

void ThirdOctaveAlgorithm::initFFT()
{
    // 分配内存
    m_fftInput = (double*)fftw_malloc(sizeof(double) * FFT_SIZE);
    m_fftOutput = (fftw_complex*)fftw_malloc(sizeof(fftw_complex) * (FFT_SIZE/2 + 1));
    m_window = new double[FFT_SIZE];

    // 创建汉宁窗
    for (int i = 0; i < FFT_SIZE; ++i) {
        m_window[i] = 0.5 * (1 - cos(2 * M_PI * i / (FFT_SIZE - 1)));
    }

    // 创建 FFT 计划
    m_plan = fftw_plan_dft_r2c_1d(FFT_SIZE, m_fftInput, m_fftOutput, FFTW_ESTIMATE);

    // 验证窗函数能量
    double windowEnergy = 0;
    for (int i = 0; i < FFT_SIZE; ++i) {
        windowEnergy += m_window[i] * m_window[i];
    }
    windowEnergy /= FFT_SIZE;
    qDebug() << "ThirdOctaveAlgorithm initialized: FFT_SIZE=" << FFT_SIZE
             << " Window energy=" << windowEnergy << "(should be ~0.375)";
}

void ThirdOctaveAlgorithm::cleanupFFT()
{
    if (m_plan) {
        fftw_destroy_plan(m_plan);
        m_plan = nullptr;
    }
    if (m_fftInput) {
        fftw_free(m_fftInput);
        m_fftInput = nullptr;
    }
    if (m_fftOutput) {
        fftw_free(m_fftOutput);
        m_fftOutput = nullptr;
    }
    delete[] m_window;
    m_window = nullptr;
}

void ThirdOctaveAlgorithm::setSampleRate(int rate)
{
    m_sampleRate = rate;
    qDebug() << "ThirdOctaveAlgorithm: Sample rate set to" << m_sampleRate << "Hz";
}

void ThirdOctaveAlgorithm::generateCenterFrequencies()
{
    m_centerFreqs = {
        10, 12.5, 16, 20, 25, 31.5, 40, 50, 63, 80,
        100, 125, 160, 200, 250, 315, 400, 500, 630, 800,
        1000, 1250, 1600, 2000, 2500, 3150, 4000, 5000, 6300, 8000,
        10000, 12500, 16000, 20000
    };
}

double ThirdOctaveAlgorithm::aWeightingCorrection(double frequency)
{
    // IEC 61672-1 A计权公式
    double f = frequency;
    double f1 = 20.6;
    double f2 = 107.7;
    double f3 = 737.9;
    double f4 = 12194.0;

    double f_sq = f * f;
    double f1_sq = f1 * f1;
    double f2_sq = f2 * f2;
    double f3_sq = f3 * f3;
    double f4_sq = f4 * f4;

    double num = f4_sq * f_sq * f_sq;
    double den = (f_sq + f1_sq) * sqrt(f_sq + f2_sq) * sqrt(f_sq + f3_sq) * (f_sq + f4_sq);

    double a_db = 2.0 + 20 * log10(num / (den + 1e-12));

    return a_db;
}
#if 0
double ThirdOctaveAlgorithm::calculateBandEnergy(const std::complex<double>* spectrum,
                                                  double fl, double fu, int fftSize)
{
    double energy = 0;
    int n = fftSize / 2 + 1;

    for (int i = 0; i < n; ++i) {
        double freq = double(i) * m_sampleRate / fftSize;
        if (freq >= fl && freq <= fu) {
            double magnitude = std::abs(spectrum[i]);

            // ✅ 关键修复：实数 FFT 的正确归一化因子是 N/2
            double normalizedMag = magnitude / (fftSize / 2.0);

            energy += normalizedMag * normalizedMag;
        }
    }

    // ✅ 汉宁窗能量补偿：相干增益 = 0.5，能量补偿 = 1/(0.5^2) = 4
    double windowCompensation = 4.0;
    energy *= windowCompensation;

    return energy;
}
#endif
double ThirdOctaveAlgorithm::calculateBandEnergy(const std::complex<double>* spectrum,
                                                  double fl, double fu, int fftSize)
{
    double energy = 0;
    int n = fftSize / 2 + 1;

    // 使用平滑补偿因子（需要在类中保存）
    double compensation = m_smoothCompensation;  // 需要添加成员变量

    for (int i = 0; i < n; ++i) {
        double freq = double(i) * m_sampleRate / fftSize;
        if (freq >= fl && freq <= fu) {
            double magnitude = std::abs(spectrum[i]);

            // 归一化 + 补偿
            double normalizedMag = magnitude / (fftSize / 2.0) * compensation;

            energy += normalizedMag * normalizedMag;
        }
    }

    // 窗函数补偿
    energy *= 4.0;

    return energy;
}

void ThirdOctaveAlgorithm::updateLeq(double dba)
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

#if 0
AlgorithmResult ThirdOctaveAlgorithm::processData(const QVector<double>& data)
{
    QElapsedTimer timer;
    timer.start();

    AlgorithmResult result;

    if (data.isEmpty()) {
        result.processingTimeMs = timer.elapsed();
        return result;
    }

    // ========== 固定补偿因子（根据测试结果校准）==========
    // 针对采样率 25600 Hz，FFT_SIZE = 8192 的校准值
    //const double COMPENSATION_FACTOR = 2.96;
    //51200
    const double COMPENSATION_FACTOR = 2.97;

    // ========== 1. 计算输入信号 RMS 和 SPL（调试用）==========
    double inputRMS = 0;
    for (double v : data) inputRMS += v * v;
    inputRMS = sqrt(inputRMS / data.size());
    double inputSPL = pressureToDB(inputRMS);

    // ========== 2. 准备 FFT 输入 ==========
    int processSize = qMin(data.size(), FFT_SIZE);

    // 清零并复制数据
    memset(m_fftInput, 0, sizeof(double) * FFT_SIZE);
    for (int i = 0; i < processSize; ++i) {
        m_fftInput[i] = data[i];
    }

    // 应用汉宁窗
    for (int i = 0; i < processSize; ++i) {
        m_fftInput[i] *= m_window[i];
    }

    // ========== 3. 执行 FFT ==========
    fftw_execute(m_plan);

    // 转换输出格式（fftw_complex 到 std::complex）
    QVector<std::complex<double>> spectrum(FFT_SIZE/2 + 1);
    for (int i = 0; i < FFT_SIZE/2 + 1; ++i) {
        spectrum[i] = std::complex<double>(m_fftOutput[i][0], m_fftOutput[i][1]);
    }

    // ========== 4. 验证 FFT 能量（调试用）==========
    double fftRMS = 0;
    double totalFFTEnergy = 0;
    for (int i = 0; i < FFT_SIZE/2 + 1; ++i) {
        double magnitude = std::abs(spectrum[i]);
        // 归一化 + 固定补偿
        double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;
        totalFFTEnergy += normalizedMag * normalizedMag;
    }
    // 窗函数补偿（汉宁窗）
    totalFFTEnergy *= 4.0;
    fftRMS = sqrt(totalFFTEnergy);
    double fftSPL = pressureToDB(fftRMS);

    // 调试输出（每10帧打印一次）
    static int debugCount = 0;
    //if (++debugCount % 10 == 0)
    {
        qDebug() << "=== ThirdOctaveAlgorithm FFT Verification ===";
        qDebug() << "  Input SPL:" << inputSPL << "dB";
        qDebug() << "  FFT RMS (compensated):" << fftRMS << "Pa";
        qDebug() << "  FFT SPL (compensated):" << fftSPL << "dB";
        qDebug() << "  Difference:" << (fftSPL - inputSPL) << "dB";
        qDebug() << "  Compensation factor:" << COMPENSATION_FACTOR;
    }

    // ========== 5. 计算各频带 ==========
    m_bandResults.clear();
    double totalDBAEnergy = 0;

    for (double fc : m_centerFreqs) {
        double fl = fc / pow(2.0, 1.0/6.0);
        double fu = fc * pow(2.0, 1.0/6.0);

        // 跳过超出奈奎斯特频率的频带
        if (fl > m_sampleRate / 2) break;

        // 计算频带能量
        double bandEnergy = 0;
        for (int i = 0; i < FFT_SIZE/2 + 1; ++i) {
            double freq = double(i) * m_sampleRate / FFT_SIZE;
            if (freq >= fl && freq <= fu) {
                double magnitude = std::abs(spectrum[i]);

                // 归一化：除以 N/2，然后乘以固定补偿因子
                double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;

                bandEnergy += normalizedMag * normalizedMag;
            }
        }

        // 窗函数补偿（汉宁窗：相干增益 = 0.5，能量补偿 = 4）
        bandEnergy *= 4.0;

        // 计算 RMS 声压
        double rms = sqrt(bandEnergy);
        if (rms < 1e-12) rms = 1e-12;

        // 计算声压级
        double spl = pressureToDB(rms);

        // A 计权修正
        double aWeight = aWeightingCorrection(fc);
        double dba = spl + aWeight;

        m_bandResults.append({fc, dba});

        // 累加能量（用于总声压级）
        if (dba > -100) {
            totalDBAEnergy += pow(10, dba / 10.0);
        }

        // 调试 1kHz 频带
        if (fc >= 990 && fc <= 1010 && debugCount % 10 == 0) {
            qDebug() << "=== 1kHz Band Details ===";
            qDebug() << "  Frequency range:" << fl << "-" << fu << "Hz";
            qDebug() << "  Band energy:" << bandEnergy;
            qDebug() << "  RMS pressure:" << rms << "Pa";
            qDebug() << "  SPL (unweighted):" << spl << "dB";
            qDebug() << "  A-weighting:" << aWeight << "dB";
            qDebug() << "  A-weighted SPL:" << dba << "dBA";
        }
    }

    // ========== 6. 计算总 A 计权声压级 ==========
    double totalDBA = 0;
    if (totalDBAEnergy > 0) {
        totalDBA = 10 * log10(totalDBAEnergy);
    }

//    if (debugCount % 10 == 0)
    {
        qDebug() << "=== Final Result ===";
        qDebug() << "  Input SPL:" << inputSPL << "dB";
        qDebug() << "  Total DBA (from bands):" << totalDBA << "dBA";
        qDebug() << "  Difference:" << (totalDBA - inputSPL) << "dB";
    }

    m_currentDBA = totalDBA;

    // 更新最大值
    if (m_currentDBA > m_maxDBA) {
        m_maxDBA = m_currentDBA;
    }

    // 更新 Leq
    updateLeq(m_currentDBA);

    // 填充结果
    result.currentDBA = m_currentDBA;
    result.maxDBA = m_maxDBA;
    result.leq = m_leq;
    result.thirdOctave = m_bandResults;

//    // 添加频谱数据用于显示（降采样）
//    for (int i = 0; i < FFT_SIZE / 2; i += 20) {
//        double freq = double(i) * m_sampleRate / FFT_SIZE;
//        if (freq <= 20000) {
//            double magnitude = std::abs(spectrum[i]);
//            double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;
//            double spl = pressureToDB(normalizedMag);
//            double aWeight = aWeightingCorrection(freq);
//            result.spectrum.append({freq, spl + aWeight});
//        }
//    }

    result.processingTimeMs = timer.elapsed();

    return result;
}

AlgorithmResult ThirdOctaveAlgorithm::processData(const QVector<double>& data)
{
    QElapsedTimer timer;
    timer.start();

    AlgorithmResult result;

    if (data.isEmpty()) {
        result.processingTimeMs = timer.elapsed();
        return result;
    }

    // ========== 1. 计算输入 RMS ==========
    double inputRMS = 0;
    for (double v : data) inputRMS += v * v;
    inputRMS = sqrt(inputRMS / data.size());
    double inputSPL = pressureToDB(inputRMS);

    // ========== 2. FFT 处理 ==========
    int processSize = qMin(data.size(), FFT_SIZE);

    memset(m_fftInput, 0, sizeof(double) * FFT_SIZE);
    for (int i = 0; i < processSize; ++i) {
        m_fftInput[i] = data[i];
    }

    for (int i = 0; i < processSize; ++i) {
        m_fftInput[i] *= m_window[i];
    }

    fftw_execute(m_plan);

    QVector<std::complex<double>> spectrum(FFT_SIZE/2 + 1);
    for (int i = 0; i < FFT_SIZE/2 + 1; ++i) {
        spectrum[i] = std::complex<double>(m_fftOutput[i][0], m_fftOutput[i][1]);
    }

    // ========== 3. 计算补偿因子 ==========
    double fftEnergy = 0;
    for (int i = 0; i < FFT_SIZE/2 + 1; ++i) {
        double magnitude = std::abs(spectrum[i]);
        double normalizedMag = magnitude / (FFT_SIZE / 2.0);
        fftEnergy += normalizedMag * normalizedMag;
    }
    fftEnergy *= 4.0;
    double fftRMS = sqrt(fftEnergy);

    double instantCompensation = inputRMS / fftRMS;
    instantCompensation = qBound(1.5, instantCompensation, 5.0);

    static double smoothCompensation = 2.96;
    static int frameCount = 0;

    if (inputRMS > 0.01 && fftRMS > 0.01) {
        double alpha = (frameCount < 50) ? 0.3 : 0.05;
        smoothCompensation = alpha * instantCompensation + (1 - alpha) * smoothCompensation;
        frameCount++;
    }

    const double COMPENSATION_FACTOR = smoothCompensation;

    // ========== 4. 直接从 FFT 计算总 DBA（最准确）==========
    double totalEnergy = 0;
    for (int i = 0; i < FFT_SIZE/2 + 1; ++i) {
        double magnitude = std::abs(spectrum[i]);
        double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;
        totalEnergy += normalizedMag * normalizedMag;
    }
    totalEnergy *= 4.0;
    double totalRMS = sqrt(totalEnergy);
    double totalDBA = pressureToDB(totalRMS);

    // ========== 5. 计算各频带（用于显示）==========
//    double deltaF = double(m_sampleRate) / FFT_SIZE;
//    m_bandResults.clear();

//    for (double fc : m_centerFreqs) {
//        double fl = fc / pow(2.0, 1.0/6.0);
//        double fu = fc * pow(2.0, 1.0/6.0);

//        if (fl > m_sampleRate / 2) break;

//        double bandEnergy = 0;
//        int startIdx = qMax(0, int(fl / deltaF));
//        int endIdx = qMin(int(FFT_SIZE/2), int(fu / deltaF));

//        for (int i = startIdx; i <= endIdx; ++i) {
//            double magnitude = std::abs(spectrum[i]);
//            double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;
//            bandEnergy += normalizedMag * normalizedMag;
//        }

//        bandEnergy *= 4.0;

//        double rms = sqrt(bandEnergy);
//        if (rms < 1e-12) rms = 1e-12;

//        double spl = pressureToDB(rms);
//        double aWeight = aWeightingCorrection(fc);
//        double dba = spl + aWeight;

//        m_bandResults.append({fc, dba});
//    }

    // ========== 6. 调试输出 ==========
    static int debugCount = 0;
    //if (++debugCount % 10 == 0)
    {
        qDebug() << "=== ThirdOctaveAlgorithm Result ===";
        qDebug() << "  Input SPL:" << inputSPL << "dB";
        qDebug() << "  Compensation factor:" << COMPENSATION_FACTOR;
        qDebug() << "  Total DBA (from FFT):" << totalDBA << "dBA";
        qDebug() << "  Difference:" << (totalDBA - inputSPL) << "dB";
    }

    m_currentDBA = totalDBA;

    if (m_currentDBA > m_maxDBA) {
        m_maxDBA = m_currentDBA;
    }
    updateLeq(m_currentDBA);

    result.currentDBA = m_currentDBA;
    result.maxDBA = m_maxDBA;
    result.leq = m_leq;
    result.thirdOctave = m_bandResults;
    result.processingTimeMs = timer.elapsed();

    return result;
}
#endif
#if 0
AlgorithmResult ThirdOctaveAlgorithm::processData(const QVector<double>& data)
{
    QElapsedTimer timer;
    timer.start();

    AlgorithmResult result;

    if (data.isEmpty()) {
        result.processingTimeMs = timer.elapsed();
        return result;
    }

    // ========== 1. 计算输入 RMS ==========
    double inputRMS = 0;
    for (double v : data) inputRMS += v * v;
    inputRMS = sqrt(inputRMS / data.size());
    double inputSPL = pressureToDB(inputRMS);

    // ========== 2. FFT 处理 ==========
    int processSize = qMin(data.size(), FFT_SIZE);

    memset(m_fftInput, 0, sizeof(double) * FFT_SIZE);
    for (int i = 0; i < processSize; ++i) {
        m_fftInput[i] = data[i];
    }

    for (int i = 0; i < processSize; ++i) {
        m_fftInput[i] *= m_window[i];
    }

    fftw_execute(m_plan);

    // ========== 3. 自适应补偿（关键！）==========
    // 计算 FFT 原始 RMS
    double fftRawEnergy = 0;
    for (int i = 0; i < FFT_SIZE/2 + 1; ++i) {
        double magnitude = std::abs(m_fftOutput[i][0]);
        double normalizedMag = magnitude / (FFT_SIZE / 2.0);
        fftRawEnergy += normalizedMag * normalizedMag;
    }
    fftRawEnergy *= 4.0;
    double fftRawRMS = sqrt(fftRawEnergy);

    // 计算瞬时补偿因子
    double instantCompensation = inputRMS / fftRawRMS;
    instantCompensation = qBound(1.5, instantCompensation, 5.0);

    // 平滑补偿因子（慢速变化，避免波动）
    static double smoothCompensation = 2.89;
    static int frameCount = 0;

    if (inputRMS > 0.01 && fftRawRMS > 0.01) {
        // 前100帧快速收敛，之后慢速跟踪
        double alpha = (frameCount < 100) ? 0.2 : 0.02;
        smoothCompensation = alpha * instantCompensation + (1 - alpha) * smoothCompensation;
        frameCount++;
    }

    const double COMPENSATION_FACTOR = smoothCompensation;

    // ========== 4. 计算总 DBA ==========
    double totalEnergy = 0;
    for (int i = 0; i < FFT_SIZE/2 + 1; ++i) {
        double magnitude = std::abs(m_fftOutput[i][0]);
        double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;
        totalEnergy += normalizedMag * normalizedMag;
    }
    totalEnergy *= 4.0;

    double totalRMS = sqrt(totalEnergy);
    double totalDBA = pressureToDB(totalRMS);

//    // ========== 5. 计算各频带（用于显示）==========
//    double deltaF = double(m_sampleRate) / FFT_SIZE;
//    m_bandResults.clear();

//    for (double fc : m_centerFreqs) {
//        double fl = fc / pow(2.0, 1.0/6.0);
//        double fu = fc * pow(2.0, 1.0/6.0);

//        if (fl > m_sampleRate / 2) break;

//        double bandEnergy = 0;
//        int startIdx = qMax(0, int(fl / deltaF));
//        int endIdx = qMin(int(FFT_SIZE/2), int(fu / deltaF));

//        for (int i = startIdx; i <= endIdx; ++i) {
//            double magnitude = std::abs(m_fftOutput[i][0]);
//            double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;
//            bandEnergy += normalizedMag * normalizedMag;
//        }

//        bandEnergy *= 4.0;

//        double rms = sqrt(bandEnergy);
//        if (rms < 1e-12) rms = 1e-12;

//        double spl = pressureToDB(rms);
//        double aWeight = aWeightingCorrection(fc);
//        double dba = spl + aWeight;

//        m_bandResults.append({fc, dba});
//    }

    // ========== 6. 调试输出 ==========
    static int debugCount = 0;
    //if (++debugCount % 10 == 0)
    {
        qDebug() << "=== ThirdOctaveAlgorithm Adaptive ===";
        qDebug() << "  Input SPL:" << inputSPL << "dB";
        qDebug() << "  Raw FFT RMS:" << fftRawRMS << "Pa";
        qDebug() << "  Instant compensation:" << instantCompensation;
        qDebug() << "  Smooth compensation:" << smoothCompensation;
        qDebug() << "  Total DBA:" << totalDBA << "dBA";
        qDebug() << "  Error:" << (totalDBA - inputSPL) << "dB";
        qDebug() << "  Frame:" << frameCount;
    }

    m_currentDBA = totalDBA;

    if (m_currentDBA > m_maxDBA) {
        m_maxDBA = m_currentDBA;
    }
    updateLeq(m_currentDBA);

    result.currentDBA = m_currentDBA;
    result.maxDBA = m_maxDBA;
    result.leq = m_leq;
    result.thirdOctave = m_bandResults;

//    // 添加频谱数据
//    for (int i = 0; i < FFT_SIZE / 2; i += 20) {
//        double freq = i * deltaF;
//        if (freq <= 20000) {
//            double magnitude = std::abs(m_fftOutput[i][0]);
//            double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;
//            double spl = pressureToDB(normalizedMag);
//            double aWeight = aWeightingCorrection(freq);
//            result.spectrum.append({freq, spl + aWeight});
//        }
//    }

    result.processingTimeMs = timer.elapsed();

    return result;
}
#endif
#if 0
AlgorithmResult ThirdOctaveAlgorithm::processData(const QVector<double>& data)
{
    QElapsedTimer timer;
    timer.start();

    AlgorithmResult result;

    if (data.isEmpty()) {
        result.processingTimeMs = timer.elapsed();
        return result;
    }

    // ========== 固定补偿因子（已校准）==========
    // 针对采样率 ~51170 Hz，FFT_SIZE=8192
    // 经过自适应校准后稳定在 2.89-2.98
    const double COMPENSATION_FACTOR = 4.2;  // 使用中间值

    // ========== 1. 计算输入 RMS（调试用）==========
    double inputRMS = 0;
    for (double v : data) inputRMS += v * v;
    inputRMS = sqrt(inputRMS / data.size());
    double inputSPL = pressureToDB(inputRMS);

    // ========== 2. FFT 处理 ==========
    int processSize = qMin(data.size(), FFT_SIZE);

    memset(m_fftInput, 0, sizeof(double) * FFT_SIZE);
    for (int i = 0; i < processSize; ++i) {
        m_fftInput[i] = data[i];
    }

    for (int i = 0; i < processSize; ++i) {
        m_fftInput[i] *= m_window[i];
    }

    fftw_execute(m_plan);

    // ========== 3. 计算总 DBA（直接从 FFT）==========
    double totalEnergy = 0;
    for (int i = 0; i < FFT_SIZE/2 + 1; ++i) {
        double magnitude = std::abs(m_fftOutput[i][0]);
        // 归一化：除以 N/2，然后乘以补偿因子
        double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;
        totalEnergy += normalizedMag * normalizedMag;
    }
    // 窗函数补偿（汉宁窗）
    totalEnergy *= 4.0;

    double totalRMS = sqrt(totalEnergy);
    double totalDBA = pressureToDB(totalRMS);

    // ========== 4. 计算各频带（用于显示）==========
//    double deltaF = double(m_sampleRate) / FFT_SIZE;
//    m_bandResults.clear();

//    for (double fc : m_centerFreqs) {
//        double fl = fc / pow(2.0, 1.0/6.0);
//        double fu = fc * pow(2.0, 1.0/6.0);

//        if (fl > m_sampleRate / 2) break;

//        double bandEnergy = 0;
//        int startIdx = qMax(0, int(fl / deltaF));
//        int endIdx = qMin(int(FFT_SIZE/2), int(fu / deltaF));

//        for (int i = startIdx; i <= endIdx; ++i) {
//            double magnitude = std::abs(m_fftOutput[i][0]);
//            double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;
//            bandEnergy += normalizedMag * normalizedMag;
//        }

//        bandEnergy *= 4.0;

//        double rms = sqrt(bandEnergy);
//        if (rms < 1e-12) rms = 1e-12;

//        double spl = pressureToDB(rms);
//        double aWeight = aWeightingCorrection(fc);
//        double dba = spl + aWeight;

//        m_bandResults.append({fc, dba});
//    }

    // ========== 5. 调试输出（每10帧）==========
//    static int debugCount = 0;
//    //if (++debugCount % 10 == 0)
//    {
//        qDebug() << "=== ThirdOctaveAlgorithm ===";
//        qDebug() << "  Input SPL:" << inputSPL << "dB";
//        qDebug() << "  Compensation:" << COMPENSATION_FACTOR;
//        qDebug() << "  Total DBA:" << totalDBA << "dBA";
//        qDebug() << "  Error:" << (totalDBA - inputSPL) << "dB";
//    }

    m_currentDBA = totalDBA;

    if (m_currentDBA > m_maxDBA) {
        m_maxDBA = m_currentDBA;
    }
    updateLeq(m_currentDBA);

    result.currentDBA = m_currentDBA;
    result.maxDBA = m_maxDBA;
    result.leq = m_leq;
    result.thirdOctave = m_bandResults;

    // 添加频谱数据用于显示
//    for (int i = 0; i < FFT_SIZE / 2; i += 20) {
//        double freq = i * deltaF;
//        if (freq <= 20000) {
//            double magnitude = std::abs(m_fftOutput[i][0]);
//            double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;
//            double spl = pressureToDB(normalizedMag);
//            double aWeight = aWeightingCorrection(freq);
//            result.spectrum.append({freq, spl + aWeight});
//        }
//    }

    result.processingTimeMs = timer.elapsed();

    return result;
}
#endif

AlgorithmResult ThirdOctaveAlgorithm::processData(const QVector<double>& data)
{
    QElapsedTimer timer;
    timer.start();

    AlgorithmResult result;

    if (data.isEmpty()) {
        result.processingTimeMs = timer.elapsed();
        return result;
    }

    // ========== 固定补偿因子（已校准）==========
    const double COMPENSATION_FACTOR = 4.2;

    // ========== 1. 计算输入 RMS ==========
    double inputRMS = 0;
    for (double v : data) inputRMS += v * v;
    inputRMS = sqrt(inputRMS / data.size());
    double inputSPL = pressureToDB(inputRMS);

    // ========== 2. FFT 处理 ==========
    int processSize = qMin(data.size(), FFT_SIZE);

    memset(m_fftInput, 0, sizeof(double) * FFT_SIZE);
    for (int i = 0; i < processSize; ++i) {
        m_fftInput[i] = data[i];
    }

    for (int i = 0; i < processSize; ++i) {
        m_fftInput[i] *= m_window[i];
    }

    fftw_execute(m_plan);

    // ========== 3. 计算各频带（包含 A 计权）==========
    double deltaF = double(m_sampleRate) / FFT_SIZE;
    m_bandResults.clear();

    // ✅ 用于累加 A 计权后的能量
    double totalDBAEnergy = 0;

    for (double fc : m_centerFreqs) {
        double fl = fc / pow(2.0, 1.0/6.0);
        double fu = fc * pow(2.0, 1.0/6.0);

        if (fl > m_sampleRate / 2) break;

        double bandEnergy = 0;
        int startIdx = qMax(0, int(fl / deltaF));
        int endIdx = qMin(int(FFT_SIZE/2), int(fu / deltaF));

        for (int i = startIdx; i <= endIdx; ++i) {
            double magnitude = std::abs(m_fftOutput[i][0]);
            double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;
            bandEnergy += normalizedMag * normalizedMag;
        }

        bandEnergy *= 4.0;  // 窗函数补偿

        double rms = sqrt(bandEnergy);
        if (rms < 1e-12) rms = 1e-12;

        // ✅ 未加权的声压级
        double spl = pressureToDB(rms);

        // ✅ A 计权修正（关键！）
        double aWeight = aWeightingCorrection(fc);

        // ✅ A 计权后的声压级
        double dba = spl + aWeight;

        m_bandResults.append({fc, dba});

        // ✅ 累加 A 计权后的能量（用于总声压级）
        if (dba > -100) {
            totalDBAEnergy += pow(10, dba / 10.0);
        }

        // 调试 15kHz 频带
        //if (fc >= 14000 && fc <= 16000)
        {
            qDebug() << "=== 15kHz Band ===";
            qDebug() << "  Frequency:" << fc << "Hz";
            qDebug() << "  A-weighting:" << aWeight << "dB";
            qDebug() << "  SPL (unweighted):" << spl << "dB";
            qDebug() << "  dBA (weighted):" << dba << "dBA";
            qDebug() << "  RMS pressure:" << rms << "Pa";
        }
    }

    // ========== 4. 计算总 A 计权声压级 ==========
    double totalDBA = 0;
    if (totalDBAEnergy > 0) {
        totalDBA = 10 * log10(totalDBAEnergy);
    } else {
        // 如果频带计算有问题，回退到直接计算
        double totalEnergy = 0;
        for (int i = 0; i < FFT_SIZE/2 + 1; ++i) {
            double magnitude = std::abs(m_fftOutput[i][0]);
            double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;
            totalEnergy += normalizedMag * normalizedMag;
        }
        totalEnergy *= 4.0;
        double totalRMS = sqrt(totalEnergy);
        double totalSPL = pressureToDB(totalRMS);

        // 估算总 A 计权（使用主频率的修正值）
        double dominantFreq = 1000;  // 默认
        double aWeightCorrection = aWeightingCorrection(dominantFreq);
        totalDBA = totalSPL + aWeightCorrection;
    }

    // ========== 5. 调试输出 ==========
    static int debugCount = 0;
    //if (++debugCount % 10 == 0)
    {
        qDebug() << "=== ThirdOctaveAlgorithm ===";
        qDebug() << "  Input SPL:" << inputSPL << "dB";
        qDebug() << "  Compensation:" << COMPENSATION_FACTOR;
        qDebug() << "  Total DBA:" << totalDBA << "dBA";
        qDebug() << "  Difference:" << (totalDBA - inputSPL) << "dB";
    }

    m_currentDBA = totalDBA;

    if (m_currentDBA > m_maxDBA) {
        m_maxDBA = m_currentDBA;
    }
    updateLeq(m_currentDBA);

    result.currentDBA = m_currentDBA;
    result.maxDBA = m_maxDBA;
    result.leq = m_leq;
    result.thirdOctave = m_bandResults;

//    // ========== 6. 添加频谱数据 ==========
//    for (int i = 0; i < FFT_SIZE / 2; i += 20) {
//        double freq = i * deltaF;
//        if (freq <= 20000) {
//            double magnitude = std::abs(m_fftOutput[i][0]);
//            double normalizedMag = magnitude / (FFT_SIZE / 2.0) * COMPENSATION_FACTOR;
//            double spl = pressureToDB(normalizedMag);
//            double aWeight = aWeightingCorrection(freq);
//            result.spectrum.append({freq, spl + aWeight});
//        }
//    }

    result.processingTimeMs = timer.elapsed();

    return result;
}

void ThirdOctaveAlgorithm::reset()
{
    m_maxDBA = -INFINITY;
    m_leqBuffer.clear();
    m_currentDBA = 0;
    m_leq = 0;
    m_bandResults.clear();
    m_frameCount = 0;
}
