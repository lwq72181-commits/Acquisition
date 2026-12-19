#ifndef DMAANDADHANDLE_H
#define DMAANDADHANDLE_H
#include <QObject>
#include <QQueue>
#include <QWaitCondition>
#include <QMutex>
#include "Acquisitiontype.h"
#include "cJSON.h"
#include "fpgai2c.h"
#include "ad713x.h"
#include "JsonFileHandle.h"
#include "ring_buffer.h"
#include "triggerringbuffer.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "rtwtypes.h"
#include "IntegralC_types.h"
#include "IntegralC.h"
#include "IntegralC_emxAPI.h"
#include "IntegralC_terminate.h"
#include "rt_nonfinite.h"
#include "displacement.h"
#include "triggerringbuffer.h"
#ifdef __cplusplus
}
#endif
#include "algorithms/aweighting_algorithm.h"

class DmaAndAdHandle:public QObject
{
    Q_OBJECT
public:
    DmaAndAdHandle();
public:
    int init(DMAInfo *dmainfo,MyModbusData *ModbusData);
    int set_sche();
    int parse_json_config(const char *filename, FreqDetParams *config);
    int dma_init(struct DMAInfo *dma_info);
    void dma_destroy(struct DMAInfo *dma_info);
    int DmaHandle();
    int TriaggerHandle(DMAInfo *dma_info, int *triggerflag);
    int TDMHandle(DMAInfo *dma_info, int *triggerflag);
    int RealtimeHandle(DMAInfo *dma_info);
    int pcie_cap_one_frame(struct DMAInfo *dma_info, TFreqDetSample *psample, int select);
    int flush_frame(struct DMAInfo *dma_info);
    void neon_copy(volatile void *dst, volatile void *src, int sz);
    int getWaveData(struct DMAInfo *dma_info,int length, int rate, int flag);
    int getTriggerWaveData(struct DMAInfo *dma_info,int length,int rate, int flag);
    int getIndexData(struct DMAInfo *dma_info,int length, int rate);
    int getTriggerData(struct DMAInfo *dma_info);
    int saveTriggerIndex();
    emxArray_real_T *argInit_1xUnbounded_real_T();
    void *WavetoIndex_thread_entry(void * arg);
    void *WaveStore_thread_entry(void * arg);
    void *RealStore_thread_entry(void * arg);
    void *TDMHandle_thread_entry(void * arg);
    int downsample_by_freq(const float* input, int inputSize, float inputFreq,
        float* output, float outputFreq,int mode);
    int sliding_window_filter(const int *sig_s, int *sig_flt, int sig_length);
    void fir_filter(const double *sig_s, double *sig_flt, int len, int pad_mode);
    int downsample_by_freq(const int* input, int inputSize, int inputFreq,\
                           int* output, int outputFreq,int mode);
    void CleanBufferData();
private:
    static void *WavetoIndex_thread_entry_wrapper(void* obj);
    static void *WaveStore_thread_entry_wrapper(void* obj);
    static void *RealStore_thread_entry_wrapper(void* obj);
    static void *TDMHandle_thread_entry_wrapper(void* obj);
public:
    //data_buf *m_rbuffer;
    QString m_time;
private:
    emxArray_real_T *m_FFTData;
    emxArray_real_T *m_ADData;
    emxArray_real_T *m_FFTDataT;
    emxArray_real_T *m_ADDataT;
    struct DMAInfo dma_info;
    int *r_buffer;
    int *index_buffer;
    fpgaI2c m_fpgaI2c;
    ad713x m_ad713x;
    DMAInfo *m_dma_info;
    JSONFileHandle m_JSONHandle;
    QJsonArray m_baseArray;
    QJsonArray m_baseArrayT;
    QJsonArray m_triggerArray;
    pthread_t m_wavetoindex_thread;
    pthread_t m_waveStore_thread;
    pthread_t m_realStore_thread;
    QMutex m_storemutex;
    QWaitCondition m_storecond;
    QMutex m_realstoremutex;
    QWaitCondition m_realstorecond;
    int *m_bufp[2][24];
    int m_start;
    int m_samplerate;
    int m_length;
    int m_type;
    unsigned int m_pos;
    WaveParam m_waveinfo;
    QQueue<WaveParam> m_wavegroupQueue;
    MyModbusData *m_ModbusData;
    triggerRingBuffer m_triggerRingBuffer;
    FloatBufferManager *m_BufferManager;
    AWeightingAlgorithm* m_currentAlgorithm;
    QVector<AWeightingAlgorithm*> m_algorithms;
    QVector<AlgorithmResult> m_results;
};

#endif // DMAANDADHANDLE_H
