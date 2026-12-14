#ifndef PSYCHOACOUSTIC_ALGORITHM_H
#define PSYCHOACOUSTIC_ALGORITHM_H

#include "aweighting_algorithm.h"
#include <complex>

/**
 * 算法5：心理声学加权法 - 使用FFTW3
 * 考虑频率掩蔽和时间掩蔽效应
 */
class PsychoacousticAlgorithm : public AWeightingAlgorithm
{
public:
    PsychoacousticAlgorithm();
    ~PsychoacousticAlgorithm();

    AlgorithmResult processData(const QVector<double>& data) override;
    void reset() override;
    void setSampleRate(int rate) override;
    QString getAlgorithmName() const override { return "Psychoacoustic Weighting (FFTW3)"; }
    QString getAlgorithmDescription() const override {
        return "Advanced psychoacoustic model with frequency and temporal masking";
    }

private:
    struct CriticalBand {
        double centerFreq;
        double lowerFreq;
        double upperFreq;
        double bandwidth;
        int barkIndex;
    };

    double m_currentDBA;
    double m_leq;
    QVector<double> m_leqBuffer;
    QVector<double> m_previousSpectrum;  // 用于时间掩蔽
    QVector<CriticalBand> m_criticalBands;

    static const int LEQ_BUFFER_SIZE = 48000;
    static const int FFT_SIZE = 16384;  // 更大的FFT用于心理声学分析

    // FFT相关
    double* m_fftInput;
    std::complex<double>* m_fftOutput;
    double* m_window;

    void initCriticalBands();
    void initFFT();
    void cleanupFFT();
    double aWeightingCorrection(double frequency);
    double barkToFreq(double bark);
    double freqToBark(double freq);
    double calculateSpreadingFunction(double barkDiff, double maskerLevel);
    void applyTemporalMasking(QVector<double>& spectrum, const QVector<double>& previousSpectrum);
    void calculateMaskingThreshold(QVector<double>& thresholds, const QVector<double>& spectrum);
    void updateLeq(double dba);
};

#endif // PSYCHOACOUSTIC_ALGORITHM_H
