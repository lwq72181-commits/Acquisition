// third_octave_algorithm.h
#ifndef THIRD_OCTAVE_ALGORITHM_H
#define THIRD_OCTAVE_ALGORITHM_H

#include "aweighting_algorithm.h"
#include <complex>
#include <fftw3.h>

class ThirdOctaveAlgorithm : public AWeightingAlgorithm
{
public:
    ThirdOctaveAlgorithm();
    ~ThirdOctaveAlgorithm();

    AlgorithmResult processData(const QVector<double>& data) override;
    void reset() override;
    void setSampleRate(int rate) override;
    QString getAlgorithmName() const override { return "1/3 Octave Band Analysis (FFTW3)"; }
    QString getAlgorithmDescription() const override {
        return "IEC 61672 compliant 1/3 octave band analysis using FFTW3";
    }

    // 设置调试通道（-1表示全部，0-7表示特定通道）
    void setDebugChannel(int channel) { m_debugChannel = channel; }

private:
    void generateCenterFrequencies();
    double aWeightingCorrection(double frequency);
    void initFFT();
    void cleanupFFT();
    double calculateBandEnergy(const std::complex<double>* spectrum, double fl, double fu, int fftSize);
    void updateLeq(double dba);

    QVector<double> m_centerFreqs;
    QVector<QPair<double, double>> m_bandResults;

    double m_currentDBA;
    double m_leq;
    QVector<double> m_leqBuffer;
    static constexpr int LEQ_BUFFER_SIZE = 48000;
    static constexpr int FFT_SIZE = 8192;
    double m_smoothCompensation;  // 平滑补偿因子
    // FFTW3 相关
    double* m_fftInput;
    fftw_complex* m_fftOutput;
    double* m_window;
    fftw_plan m_plan;

    // 调试相关
    int m_debugChannel;
    int m_frameCount;
};
#endif // THIRD_OCTAVE_ALGORITHM_H
