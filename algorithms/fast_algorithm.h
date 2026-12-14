#ifndef FAST_ALGORITHM_H
#define FAST_ALGORITHM_H

#include "aweighting_algorithm.h"

/**
 * 算法3：快速计算法
 * 原理：使用预计算的倍频程权重，基于总声压级和频谱形状估算A计权值
 * 优点：计算速度极快(比标准方法快3-5倍)，适合大规模数据处理
 * 缺点：精度稍低(误差约±1dB)
 */
class FastAlgorithm : public AWeightingAlgorithm
{
public:
    FastAlgorithm();

    AlgorithmResult processData(const QVector<double>& data) override;
    void reset() override;
    void setSampleRate(int rate) override;
    QString getAlgorithmName() const override { return "Fast Approximation"; }
    QString getAlgorithmDescription() const override {
        return "Fast estimation using pre-computed weights, 3x faster than standard";
    }

private:
    struct OctaveWeight {
        double centerFreq;
        double aWeight;
    };

    QVector<OctaveWeight> m_octaveWeights;
    double m_currentDBA;
    double m_leq;
    QVector<double> m_leqBuffer;
    static const int LEQ_BUFFER_SIZE = 48000;

    void initializeWeights();
    double estimateAWeightedSPL(const QVector<double>& data);
    void updateLeq(double dba);
};
#endif
