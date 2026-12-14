#ifndef AWEIGHTING_ALGORITHM_H
#define AWEIGHTING_ALGORITHM_H

#include <QVector>
#include <QPair>
#include <math.h>
// 算法结果结构体
struct AlgorithmResult {
    double currentDBA;                          // 当前A计权声压级
    double maxDBA;                              // 最大声压级
    double leq;                                 // 等效连续声级
    QVector<QPair<double, double>> spectrum;    // 频谱数据 (频率, dBA)
    QVector<QPair<double, double>> thirdOctave; // 1/3倍频程 (中心频率, dBA)
    double processingTimeMs;                    // 处理时间(毫秒)

    AlgorithmResult() : currentDBA(0), maxDBA(0), leq(0), processingTimeMs(0) {}
};

// 算法基类
class AWeightingAlgorithm
{
public:
    virtual ~AWeightingAlgorithm() {}

    // 处理音频数据(输入为归一化后的音频数据 -1.0~1.0)
    virtual AlgorithmResult processData(const QVector<double>& data) = 0;

    // 重置算法状态
    virtual void reset() = 0;

    // 设置采样率
    virtual void setSampleRate(int rate) { m_sampleRate = rate; }

    // 获取算法名称
    virtual QString getAlgorithmName() const = 0;

    // 获取算法描述
    virtual QString getAlgorithmDescription() const = 0;

protected:
    int m_sampleRate = 48000;
    double m_maxDBA = -INFINITY;

    // 计算RMS值
    double calculateRMS(const QVector<double>& data) {
        double sum = 0;
        for (double sample : data) {
            sum += sample * sample;
        }
        return sqrt(sum / data.size());
    }

    // 声压转dB (参考声压20μPa，假设1.0对应94dB)
    double pressureToDB(double pressure) {
        const double REF_PRESSURE = 20e-6;
        const double CALIBRATION = 1.0;
        double p = pressure * CALIBRATION;
        if (p < 1e-12) return 0;
        double db = 20 * log10(p / REF_PRESSURE);
        return qBound(0.0, db, 130.0);
    }
};
#endif
