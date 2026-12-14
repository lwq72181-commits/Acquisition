#include "realtime_algorithm.h"
#include <QtMath>
#include <QElapsedTimer>
#include <QDebug>

RealtimeAlgorithm::RealtimeAlgorithm()
{
    m_currentDBA = 0;
    m_smoothedDBA = 0;
    m_leq = 0;
    m_timeConstant = 0.125; // Fast: 125ms
    m_alpha = 0;
    m_leqBuffer.reserve(LEQ_BUFFER_SIZE);
    designAFilter();

    // ✅ 初始化状态
    m_filterState.fill(0, 10);
    m_smoothedDBA = 0;
}

void RealtimeAlgorithm::setTimeConstant(const QString& constant)
{
    if (constant == "fast") {
        m_timeConstant = 0.125;
    } else if (constant == "slow") {
        m_timeConstant = 1.0;
    }

    // 计算平滑系数 (基于块大小，这里使用近似值)
    m_alpha = exp(-1.0 / (m_sampleRate * m_timeConstant));
}

void RealtimeAlgorithm::designAFilter()
{
    // 与算法1相同的滤波器设计
    if (qFuzzyCompare(double(m_sampleRate), 48000.0)) {
        m_filterB = {0.9996, -3.9984, 5.9976, -3.9984, 0.9996};
        m_filterA = {1.0000, -3.9968, 5.9944, -3.9930, 0.9954};
    } else {
        double T = 1.0 / m_sampleRate;
        double RC = 1.0 / (2 * M_PI * 1000);
        double alpha = T / (RC + T);
        m_filterB = {alpha, -alpha};
        m_filterA = {1.0, alpha - 1.0};
    }

    m_filterState.fill(0, qMax(m_filterB.size(), m_filterA.size()));
}

QVector<double> RealtimeAlgorithm::applyFilter(const QVector<double>& data)
{
    if (m_filterB.isEmpty() || m_filterA.isEmpty()) {
        return data;
    }

    QVector<double> filtered(data.size(), 0);
    QVector<double> state = m_filterState;

    for (int n = 0; n < data.size(); ++n) {
        double y = 0;

        for (int i = 0; i < m_filterB.size(); ++i) {
            if (n - i >= 0) {
                y += m_filterB[i] * data[n - i];
            } else if (i < state.size()) {
                y += m_filterB[i] * state[state.size() - 1 - i];
            }
        }

        for (int i = 1; i < m_filterA.size(); ++i) {
            if (n - i >= 0) {
                y -= m_filterA[i] * filtered[n - i];
            } else if (i < state.size()) {
                y -= m_filterA[i] * state[state.size() - 1 - i];
            }
        }

        y /= m_filterA[0];
        filtered[n] = y;
    }

    for (int i = 0; i < qMin(state.size(), m_filterB.size()); ++i) {
        if (data.size() - 1 - i >= 0) {
            state[state.size() - 1 - i] = data[data.size() - 1 - i];
        }
    }
    m_filterState = state;

    return filtered;
}

double RealtimeAlgorithm::calculateDBA(const QVector<double>& filteredData)
{
    double rms = calculateRMS(filteredData);
    return pressureToDB(rms);
}

double RealtimeAlgorithm::applyTimeWeighting(double instantDBA)
{
    // 指数平均 (模拟声级计的时间响应)
    m_smoothedDBA = m_alpha * m_smoothedDBA + (1 - m_alpha) * instantDBA;
    return m_smoothedDBA;
}

void RealtimeAlgorithm::updateLeq(double dba)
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

AlgorithmResult RealtimeAlgorithm::processData(const QVector<double>& data)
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

    // 1. 应用A计权滤波器
    QVector<double> filteredData = applyFilter(data);

    // 2. 计算瞬时DBA
    double instantDBA = calculateDBA(filteredData);

    // 如果 instantDBA 正常但输出很小，检查平滑系数
    if (instantDBA > 100 && m_smoothedDBA < 10) {
        // 快速初始化平滑值
        m_smoothedDBA = instantDBA;
    }

    // 3. 应用时间加权
    m_currentDBA = applyTimeWeighting(instantDBA);

    // 4. 更新最大值
    if (m_currentDBA > m_maxDBA) {
        m_maxDBA = m_currentDBA;
    }

    // 5. 更新Leq
    updateLeq(m_currentDBA);

    // 6. 填充结果
    result.currentDBA = m_currentDBA;
    result.maxDBA = m_maxDBA;
    result.leq = m_leq;
    result.processingTimeMs = timer.elapsed();

    return result;
}

void RealtimeAlgorithm::reset()
{
    m_maxDBA = -INFINITY;
    m_leqBuffer.clear();
    m_currentDBA = 0;
    m_smoothedDBA = 0;
    m_leq = 0;
    m_filterState.fill(0);
}

void RealtimeAlgorithm::setSampleRate(int rate)
{
    m_sampleRate = rate;
    designAFilter();
    setTimeConstant("fast"); // 重新计算alpha
}
