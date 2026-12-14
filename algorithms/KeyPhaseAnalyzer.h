#ifndef KEYPHASEANALYZER_H
#define KEYPHASEANALYZER_H

#include <QVector>
#include <QPair>

struct KeyPhaseResult {
    QVector<int>    keyIndices;    // 键相触发点索引
    QVector<double> keyTimes;      // 键相触发点时间（秒）
    int    rpm        = 0;         // 转速 (r/min)
    double rpmStd     = 0.0;       // 转速标准差
    double confidence = 0.0;       // 0~1，越高越可信
};

class KeyPhaseAnalyzer
{
public:
    // fs: 采样率，单位 Hz（每秒采样点数）
    // ratio: 间隔判断比例，默认 0.3
    static KeyPhaseResult analyze(const QVector<float>& sig,
                                  double fs,
                                  float ratio = 0.3f);

private:
    static QVector<int> findCrossPoints(const QVector<float>& sig, float th);
    static QVector<QPair<int,int>> findValidPairs(const QVector<int>& crossIndices,
                                                  float ratio);
    static QVector<int> findKeyPoints(const QVector<float>& sig,
                                      const QVector<QPair<int,int>>& validPairs);
    // 抛物线插值，返回亚采样点时间（秒）
    static double refineKeyTime(const QVector<float>& sig,
                                double fs,
                                int idx);
};

#endif // KEYPHASEANALYZER_H
