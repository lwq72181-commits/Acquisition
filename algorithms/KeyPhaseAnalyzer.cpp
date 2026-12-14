#include "KeyPhaseAnalyzer.h"
#include <algorithm>
#include <cmath>

// ---------- 插值点（阈值穿越点） ----------
QVector<int> KeyPhaseAnalyzer::findCrossPoints(const QVector<float>& sig, float th)
{
    QVector<int> cross;
    if (sig.size() < 2) return cross;

    for (int i = 0; i + 1 < sig.size(); ++i) {
        bool aAbove = sig[i]     > th;
        bool bAbove = sig[i + 1] > th;
        if (aAbove != bAbove)
            cross.append(aAbove ? i : i + 1);
    }
    return cross;
}

// ---------- 有效点对 ----------
QVector<QPair<int,int>> KeyPhaseAnalyzer::findValidPairs(
        const QVector<int>& crossIndices, float ratio)
{
    QVector<QPair<int,int>> pairs;
    int n = crossIndices.size();
    if (n < 3) return pairs;

    for (int i = 1; i < n - 1; ++i) {
        if (i + 2 >= n) break;   // 没有 d_next，直接停

        int A = crossIndices[i - 1];
        int B = crossIndices[i];
        int C = crossIndices[i + 1];
        int d_prev = B - A;
        int d_curr = C - B;
        int d_next = crossIndices[i + 2] - C;

        if (d_curr < d_prev * ratio && d_curr < d_next * ratio)
            pairs.append(qMakePair(B, C));
    }
    return pairs;
}

// ---------- 键相点（区间内最小值索引） ----------
QVector<int> KeyPhaseAnalyzer::findKeyPoints(
        const QVector<float>& sig,
        const QVector<QPair<int,int>>& validPairs)
{
    QVector<int> keys;
    keys.reserve(validPairs.size());

    for (const auto& pr : validPairs) {
        int start = pr.first  + 1;
        int end   = pr.second - 1;
        if (start > end) continue;

        int   minIdx = start;
        float minVal = sig[start];
        for (int k = start + 1; k <= end; ++k) {
            if (sig[k] < minVal) {
                minVal = sig[k];
                minIdx = k;
            }
        }
        keys.append(minIdx);
    }
    return keys;
}

// ---------- 抛物线插值，返回秒 ----------
double KeyPhaseAnalyzer::refineKeyTime(const QVector<float>& sig,
                                       double fs,
                                       int idx)
{
    double tIdx = static_cast<double>(idx) / fs;
    if (idx <= 0 || idx + 1 >= sig.size())
        return tIdx;

    double y0 = sig[idx - 1];
    double y1 = sig[idx];
    double y2 = sig[idx + 1];

    double denom = y0 - 2.0 * y1 + y2;
    if (std::fabs(denom) < 1e-12)
        return tIdx;

    double delta = 0.5 * (y0 - y2) / denom;   // 相对 idx 的偏移
    if (delta < -0.5 || delta > 0.5)
        return tIdx;

    // 相邻点时间间隔 = 1/fs，所以时间偏移 = delta / fs
    return tIdx + delta / fs;
}

// ---------- 主分析函数 ----------
KeyPhaseResult KeyPhaseAnalyzer::analyze(const QVector<float>& sig,
                                         double fs,
                                         float ratio)
{
    KeyPhaseResult result;
    if (sig.isEmpty() || fs <= 0.0) return result;

    // 阈值 = 0.5 * min(sig)
    float minSig = *std::min_element(sig.begin(), sig.end());
    float threshold = 0.5f * minSig;

    // 穿越点
    QVector<int> crossIndices = findCrossPoints(sig, threshold);
    if (crossIndices.size() >= 3) {
        crossIndices.removeFirst();
        crossIndices.removeLast();
    }

    // 有效对
    auto validPairs = findValidPairs(crossIndices, ratio);

    // 键相点索引
    result.keyIndices = findKeyPoints(sig, validPairs);

    // 键相点时间（秒）—— 内部用 索引 / fs 算，再抛物线插值
    result.keyTimes.reserve(result.keyIndices.size());
    for (int idx : result.keyIndices)
        result.keyTimes.append(refineKeyTime(sig, fs, idx));

    // ---------- 转速 ----------
    int K = result.keyTimes.size();
    if (K < 2) {
        result.rpm = 0;
        return result;
    }

    QVector<double> periods;
    periods.reserve(K - 1);
    for (int i = 0; i + 1 < K; ++i)
        periods.append(result.keyTimes[i + 1] - result.keyTimes[i]);

    // 中位数
    QVector<double> sorted(periods);
    std::sort(sorted.begin(), sorted.end());
    double medT = sorted[sorted.size() / 2];
    if (medT <= 0.0) {
        result.rpm = 0;
        return result;
    }

    // 剔除离群周期
    double sum = 0.0;
    int    cnt = 0;
    for (double p : periods) {
        if (std::fabs(p - medT) < 0.2 * medT) {
            sum += p;
            ++cnt;
        }
    }
    double avgT = (cnt > 0) ? (sum / cnt) : medT;
    result.rpm = (avgT > 0.0) ? static_cast<int>(60.0 / avgT) : 0;

    // 标准差 + 置信度
//    double sq = 0.0;
//    for (double p : periods) {
//        if (std::fabs(p - medT) < 0.2 * medT)
//            sq += (p - avgT) * (p - avgT);
//    }
//    double stdT = (cnt > 0) ? std::sqrt(sq / cnt) : 0.0;
//    result.rpmStd = (avgT > 0.0) ? stdT / avgT * result.rpm : 0.0;
//    result.confidence = (avgT > 0.0)
//                      ? std::max(0.0, 1.0 - stdT / avgT)
//                      : 0.0;

    return result;
}
