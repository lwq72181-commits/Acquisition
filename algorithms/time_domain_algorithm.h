#ifndef TIME_DOMAIN_ALGORITHM_H
#define TIME_DOMAIN_ALGORITHM_H

#include "aweighting_algorithm.h"

/**
 * 算法1：时域加权法
 * 原理：直接对时域信号应用A计权滤波器，然后计算RMS得到声压级
 * 优点：计算速度快，适合实时处理，适合嵌入式设备
 * 缺点：精度相对较低(误差约±0.5dB)
 */
class TimeDomainAlgorithm : public AWeightingAlgorithm
{
public:
    TimeDomainAlgorithm();
    ~TimeDomainAlgorithm();

    AlgorithmResult processData(const QVector<double>& data) override;
    void reset() override;
    void setSampleRate(int rate) override;
    QString getAlgorithmName() const override { return "Time Domain Filtering"; }
    QString getAlgorithmDescription() const override {
        return "Direct A-weighting filter in time domain, fast but less accurate";
    }

private:
    QVector<double> m_filterB;  // IIR滤波器分子系数
    QVector<double> m_filterA;  // IIR滤波器分母系数
    QVector<double> m_filterState; // 滤波器状态

    double m_currentDBA;
    double m_leq;
    QVector<double> m_leqBuffer;
    static const int LEQ_BUFFER_SIZE = 48000;

    void designAFilter();
    QVector<double> applyFilter(const QVector<double>& data);
    double calculateDBA(const QVector<double>& filteredData);
    void updateLeq(double dba);
};

#endif // TIME_DOMAIN_ALGORITHM_H
