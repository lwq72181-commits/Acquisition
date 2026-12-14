#ifndef REALTIME_ALGORITHM_H
#define REALTIME_ALGORITHM_H

#include "aweighting_algorithm.h"

/**
 * 算法4：实时流式计算
 * 原理：使用指数平均模拟声级计的时间响应(Fast/Slow)，支持连续流式处理
 * 优点：实时性好，模拟标准声级计行为，适合监听应用
 * 缺点：需要维护状态，不适合批处理
 */
class RealtimeAlgorithm : public AWeightingAlgorithm
{
public:
    RealtimeAlgorithm();

    AlgorithmResult processData(const QVector<double>& data) override;
    void reset() override;
    void setSampleRate(int rate) override;
    QString getAlgorithmName() const override { return "Real-time Streaming"; }
    QString getAlgorithmDescription() const override {
        return "Simulates sound level meter with Fast/Slow time weighting";
    }

    // 设置时间常数 ('fast' = 125ms, 'slow' = 1s)
    void setTimeConstant(const QString& constant);

private:
    QVector<double> m_filterB;
    QVector<double> m_filterA;
    QVector<double> m_filterState;

    double m_currentDBA;
    double m_smoothedDBA;
    double m_leq;

    double m_alpha;  // 指数平滑系数
    double m_timeConstant;  // 时间常数(秒)

    QVector<double> m_leqBuffer;
    static const int LEQ_BUFFER_SIZE = 48000;

    void designAFilter();
    QVector<double> applyFilter(const QVector<double>& data);
    double calculateDBA(const QVector<double>& filteredData);
    double applyTimeWeighting(double instantDBA);
    void updateLeq(double dba);
};

#endif // REALTIME_ALGORITHM_H
