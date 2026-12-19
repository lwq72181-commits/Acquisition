#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <linux/input.h>
#include <errno.h>
#include <string.h>
#include <getopt.h>
#include <stdbool.h>
#include <libgen.h>
#include <sys/select.h>
#include <signal.h>
#include <sched.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/stat.h>
#include <pthread.h>
#include <unistd.h>
#include <semaphore.h>
#include <math.h>
#include <QDebug>
#include "algorithms/dt_fftw3.h"
#include "algorithms/KeyPhaseAnalyzer.h"
#include "DmaAndadhandle.h"
#include "Acquisitiontype.h"
#include "AppConfig.h"
#include "AppService.h"
#include "SensorLogManager.h"
#include "algorithms/time_domain_algorithm.h"
#include "algorithms/third_octave_algorithm.h"
#include "algorithms/fast_algorithm.h"
#include "algorithms/realtime_algorithm.h"
#include "algorithms/psychoacoustic_algorithm.h"

float g_Num[]={-0.0019929, 0.020099, 0.009557, 0.0092881, 0.0093341, 0.0086267, 0.0070162, 0.004456, 0.0011143, -
               0.002832, -0.0070804, -0.011244, -0.014892, -0.017546, -0.018774, -0.018184, -0.015486, -0.010516, -0.0032573,
               0.006127, 0.017313, 0.029819, 0.043037, 0.056269, 0.068777, 0.079836, 0.088784, 0.095077, 0.098326, 0.098326,
               0.095077, 0.088784, 0.079836, 0.068777, 0.056269, 0.043037, 0.029819, 0.017313, 0.006127, -0.0032573, -0.010516,
               -0.015486, -0.018184, -0.018774, -0.017546, -0.014892, -0.011244, -0.0070804, -0.002832, 0.0011143, 0.004456,
               0.0070162, 0.0086267, 0.0093341, 0.0092881, 0.009557, 0.020099, -0.0019929};

DmaAndAdHandle::DmaAndAdHandle()
{
    m_start = 0;
    for(int i=0;i<2;i++)
    {
        for (int j = 0; j < 24; j++) {
            m_bufp[i][j] = new int[2048*25];
        }
    }

    m_pos = 0;
    //m_rbuffer = NULL;
}

// 解析JSON配置文件的函数
int DmaAndAdHandle::parse_json_config(const char *filename, FreqDetParams *config) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("Failed to open JSON config file");
        return -1;
    }

    // 读取整个文件内容到一个字符串中（这里假设文件不大，可以一次性读入内存）
    fseek(file, 0, SEEK_END);
    long filesize = ftell(file);
    fseek(file, 0, SEEK_SET);
    char *content = (char *)malloc(filesize + 1);
    if (!content) {
        perror("Failed to allocate memory for file content");
        fclose(file);
        return -1;
    }
    fread(content, 1, filesize, file);
    content[filesize] = '\0'; // 确保字符串以空字符结尾
    fclose(file);

    // 解析JSON字符串
    cJSON *root = cJSON_Parse(content);
    if (!root) {
        fprintf(stderr, "Failed to parse JSON string.\n");
        free(content);
        return -1;
    }

    // 从JSON对象中提取配置参数
    config->index_sample.type = 0;
    cJSON *smpRate_json = cJSON_GetObjectItem(root, "indexSampleRate");
    if (smpRate_json->type == cJSON_Number) {
        config->index_sample.rate = (int)smpRate_json->valueint;
    }

    cJSON *smpLen_json = cJSON_GetObjectItem(root, "indexSampleLength");
    if (smpLen_json->type == cJSON_Number) {
        config->index_sample.len = (int)smpLen_json->valueint;
    }

    cJSON *smpItv_json = cJSON_GetObjectItem(root, "indexSampleInterval");
    if (smpItv_json->type == cJSON_Number) {
        config->index_sample.interval = (int)smpItv_json->valueint;
    }

    cJSON *smpGain_json = cJSON_GetObjectItem(root, "indexSampleGain");
    if (smpGain_json->type == cJSON_Number) {
        config->index_sample.gain = (int)smpGain_json->valueint;
    }

    cJSON *smpOfst_json = cJSON_GetObjectItem(root, "indexSampleOffset");
    if (smpOfst_json->type == cJSON_Number) {
        config->index_sample.offset = (int)smpOfst_json->valueint;
    }

    // low
    config->low_sample.type = 1;
    smpRate_json = cJSON_GetObjectItem(root, "lowSampleRate");
    if (smpRate_json->type == cJSON_Number) {
        config->low_sample.rate = (int)smpRate_json->valueint;
    }

    smpLen_json = cJSON_GetObjectItem(root, "lowSampleLength");
    if (smpLen_json->type == cJSON_Number) {
        config->low_sample.len = (int)smpLen_json->valueint;
    }

    smpItv_json = cJSON_GetObjectItem(root, "lowSampleInterval");
    if (smpItv_json->type == cJSON_Number) {
        config->low_sample.interval = (int)smpItv_json->valueint;
    }

    smpGain_json = cJSON_GetObjectItem(root, "lowSampleGain");
    if (smpGain_json->type == cJSON_Number) {
        config->low_sample.gain = (int)smpGain_json->valueint;
    }

    smpOfst_json = cJSON_GetObjectItem(root, "lowSampleOffset");
    if (smpOfst_json->type == cJSON_Number) {
        config->low_sample.offset = (int)smpOfst_json->valueint;
    }

    // high
    config->high_sample.type = 2;
    smpRate_json = cJSON_GetObjectItem(root, "highSampleRate");
    if (smpRate_json->type == cJSON_Number) {
        config->high_sample.rate = (int)smpRate_json->valueint;
    }

    smpLen_json = cJSON_GetObjectItem(root, "highSampleLength");
    if (smpLen_json->type == cJSON_Number) {
        config->high_sample.len = (int)smpLen_json->valueint;
    }

    smpItv_json = cJSON_GetObjectItem(root, "highSampleInterval");
    if (smpItv_json->type == cJSON_Number) {
        config->high_sample.interval = (int)smpItv_json->valueint;
    }

    smpGain_json = cJSON_GetObjectItem(root, "highSampleGain");
    if (smpGain_json->type == cJSON_Number) {
        config->high_sample.gain = (int)smpGain_json->valueint;
    }

    smpOfst_json = cJSON_GetObjectItem(root, "highSampleOffset");
    if (smpOfst_json->type == cJSON_Number) {
        config->high_sample.offset = (int)smpOfst_json->valueint;
    }

    //long
    config->long_sample.type = 3;
    smpRate_json = cJSON_GetObjectItem(root, "longSampleRate");
    if (smpRate_json->type == cJSON_Number) {
        config->long_sample.rate = (int)smpRate_json->valueint;
    }

    smpLen_json = cJSON_GetObjectItem(root, "longSampleLength");
    if (smpLen_json->type == cJSON_Number) {
        config->long_sample.len = (int)smpLen_json->valueint;
    }

    smpItv_json = cJSON_GetObjectItem(root, "longSampleInterval");
    if (smpItv_json->type == cJSON_Number) {
        config->long_sample.interval = (int)smpItv_json->valueint;
    }

    smpGain_json = cJSON_GetObjectItem(root, "longSampleGain");
    if (smpGain_json->type == cJSON_Number) {
        config->long_sample.gain = (int)smpGain_json->valueint;
    }

    smpOfst_json = cJSON_GetObjectItem(root, "longSampleOffset");
    if (smpOfst_json->type == cJSON_Number) {
        config->long_sample.offset = (int)smpOfst_json->valueint;
    }

    cJSON *pcieInDev_json = cJSON_GetObjectItem(root, "pcieInDev");
    if ((pcieInDev_json->type == cJSON_String) && (pcieInDev_json->valuestring != NULL)) {
        strncpy(config->dev, pcieInDev_json->valuestring, sizeof(config->dev) - 1);
    }

    cJSON *pciePacketLen_json = cJSON_GetObjectItem(root, "pciePacketLen");
    if (pciePacketLen_json->type == cJSON_Number) {
        config->size = (int)pciePacketLen_json->valueint;
    }

    cJSON *pcieAddress_json = cJSON_GetObjectItem(root, "pcieAddress");
    if (pcieAddress_json->type == cJSON_String) {
        const char *hex_str = pcieAddress_json->valuestring;
        if (strncmp(hex_str, "0x", 2) == 0) {
            hex_str += 2; // 跳过 "0x" 前缀
        }

        // 将剩余的字符串转换为整数（基数为 16）
        char *endptr;
        config->address = strtol(hex_str, &endptr, 16);
    }

    cJSON *recordPrefix_json = cJSON_GetObjectItem(root, "recordPrefix");
    if ((recordPrefix_json->type == cJSON_String) && (recordPrefix_json->valuestring != NULL)) {
        strncpy(config->record_prefix, recordPrefix_json->valuestring, sizeof(config->record_prefix) - 1);
    }

    // 清理JSON对象
    cJSON_Delete(root);

    // 释放文件内容内存
    free(content);

    return 0; // 成功解析
}

int DmaAndAdHandle::dma_init(struct DMAInfo *dma_info)
{
    if (dma_info == NULL) {
        return -1;
    }

    qDebug("Open dma & input device node...\n");
    dma_info->dma_fd = open(DMA_MEMCPY_PATH, O_RDWR);
    if(dma_info->dma_fd < 0) {
        qDebug("can't open %s\n", DMA_MEMCPY_PATH);
        return -1;
    }

    dma_info->input_fd = open(dma_info->params.dev, O_RDONLY | O_NONBLOCK);
    if(dma_info->input_fd < 0) {
        qDebug("can't open %s\n", dma_info->params.dev);
        return -1;
    }

    dma_info->sync_fd = open(DMA_SYNC_PATH, O_RDWR);
    if(dma_info->sync_fd < 0) {
        qDebug("can't open %s\n", DMA_SYNC_PATH);
        return -1;
    }

    dma_info->sync_addr = (uint8_t*)mmap(NULL, 8, PROT_READ | PROT_WRITE, MAP_SHARED, dma_info->sync_fd, 0);
    if (dma_info->sync_addr == MAP_FAILED) {
        qDebug("mmap failed\n");
        return -1;
    }

    qDebug("Success open dma & input device node.\n\n");

    return 0;
}

void DmaAndAdHandle::dma_destroy(struct DMAInfo *dma_info)
{
    if (dma_info->map_base_addr != NULL) {
        munmap(dma_info->map_base_addr, dma_info->params.size);
        dma_info->map_base_addr = NULL;
    }

    if (dma_info->sync_addr != NULL) {
        munmap(dma_info->sync_addr, 8);
        dma_info->sync_addr = NULL;
    }

    if (dma_info->dma_fd != -1) close(dma_info->dma_fd);
    if (dma_info->input_fd != -1) close(dma_info->input_fd);
    if (dma_info->sync_fd != -1) close(dma_info->sync_fd);
}

emxArray_real_T *DmaAndAdHandle::argInit_1xUnbounded_real_T()
{
  emxArray_real_T *result;
  int idx1;

  /* Set the size of the array.
     Change this size to the value that the application requires. */
  result = emxCreate_real_T(1, 2048);

  /* Loop over the array to initialize each element. */
  for (idx1 = 0; idx1 < result->size[1U]; idx1++) {
    /* Set the value of the array element.
       Change this value to the value that the application requires. */
    result->data[idx1] = 0.0;
  }

  return result;
}

int DmaAndAdHandle::init(DMAInfo *dmainfo,MyModbusData *ModbusData)
{
    FreqDetParams params;
    m_dma_info = dmainfo;
    m_ModbusData = ModbusData;
    int ret = -1;
    memset(&params, 0, sizeof(FreqDetParams));
    parse_json_config("/userdata/config.json", &params);
    qDebug("size:%d,addr:%d,dev:%s",params.size,params.address,params.dev);
    emxInitArray_real_T(&m_FFTData, 1);
    m_ADData = argInit_1xUnbounded_real_T();
    r_buffer = (int *)malloc(params.size);
    if (r_buffer == NULL) {
        qDebug("malloc r_buffer failed!\n");
    }
    index_buffer = (int *)malloc(params.size*2);
    if (index_buffer == NULL) {
        qDebug("malloc index_buffer failed!\n");
    }

    m_algorithms.append(new TimeDomainAlgorithm());
    m_algorithms.append(new ThirdOctaveAlgorithm());
    m_algorithms.append(new FastAlgorithm());
    m_algorithms.append(new RealtimeAlgorithm());
    m_algorithms.append(new PsychoacousticAlgorithm());

    for (auto algo : m_algorithms) {
        algo->setSampleRate(25600);
    }
    m_results.resize(5);

    m_BufferManager = new FloatBufferManager();
    m_triggerRingBuffer.init_buffer(m_BufferManager);
//    if(m_rbuffer != NULL)
//    {
//        qDebug("m_rbuffer is not null\n");
//        free(m_rbuffer);
//    }
//    m_rbuffer = new data_buf(params.size);
//    if (m_rbuffer == NULL) {
//        qDebug("malloc w_buffer failed!\n");
//        return false;
//    }
    //memset(&m_dma_info, 0, sizeof(struct DMAInfo));
    memcpy(&m_dma_info->params, &params, sizeof(FreqDetParams));
    m_dma_info->params.address = params.address;
    m_dma_info->params.size    = params.size;
    strcpy(m_dma_info->params.dev, params.dev);
    m_dma_info->params.IEPE_count = 4;//24;
    m_dma_info->params.digital_count = 0;//8;
    m_dma_info->params.blflag = 0;
//    dma_info.pfifo = (FIFO*)malloc(sizeof(FIFO));
//    fifo_init(dma_info.pfifo);

    ad713x_init_param ad713x_param;

    m_dma_info->spi_hndl = m_fpgaI2c.fpga_spi_init();
    if (m_dma_info->spi_hndl < 0) {
        qDebug("fpga spi init error");
        return 1;
    }

    for (int idx = 1; idx < 7; idx++) {
        qDebug("init device: %d\n", idx);
        ad713x_param.spi_hndl = m_dma_info->spi_hndl;
        ad713x_param.adc_data_len = ADC_24_BIT_DATA;
        ad713x_param.clk_delay_en = false;
        ad713x_param.crc_header = NO_CRC;
        ad713x_param.chip_id = idx;
        ad713x_param.format = DUAL_CH_DC;//QUAD_CH_PO;//DUAL_CH_DC;
        ad713x_param.avg_sel = 0x3;
        ad713x_param.mode_master_nslave = false;
        ad713x_param.dclkmode_free_ngated = false;
        ad713x_param.dclkio_out_nin = false;
        ad713x_param.pnd = true;

        m_ad713x.ad713x_init(&m_dma_info->pAD713xDev[idx-1], &ad713x_param);
        m_ad713x.ad713x_set_power_mode(m_dma_info->pAD713xDev[idx-1], HIGH_POWER);
        m_ad713x.ad713x_set_gain_ch(m_dma_info->pAD713xDev[idx-1], m_dma_info->params.index_sample.gain, CH0);
        m_ad713x.ad713x_set_gain_ch(m_dma_info->pAD713xDev[idx-1], m_dma_info->params.index_sample.gain, CH1);
        m_ad713x.ad713x_set_gain_ch(m_dma_info->pAD713xDev[idx-1], m_dma_info->params.index_sample.gain, CH2);
        m_ad713x.ad713x_set_gain_ch(m_dma_info->pAD713xDev[idx-1], m_dma_info->params.index_sample.gain, CH3);
        m_ad713x.ad713x_set_offset_ch(m_dma_info->pAD713xDev[idx-1], m_dma_info->params.index_sample.offset, CH0);
        m_ad713x.ad713x_set_offset_ch(m_dma_info->pAD713xDev[idx-1], m_dma_info->params.index_sample.offset, CH1);
        m_ad713x.ad713x_set_offset_ch(m_dma_info->pAD713xDev[idx-1], m_dma_info->params.index_sample.offset, CH2);
        m_ad713x.ad713x_set_offset_ch(m_dma_info->pAD713xDev[idx-1], m_dma_info->params.index_sample.offset, CH3);
        //if (idx == 1)
        //    ad713x_reset(pdev, 1);
        //ad713x_spi_reg_dump(pdev);
    }

    ret = dma_init(m_dma_info);
    if (ret < 0) {
        qDebug("dma init error!!!");
        dma_destroy(m_dma_info);
        return -1;
    }
    return 0;
}

int DmaAndAdHandle::set_sche()
{
    pid_t pid = getpid();
    int policy;
    struct sched_param param;

    // 获取当前的调度策略和参数
    if (sched_getparam(pid, &param) == -1) {
        perror("sched_getparam");
        return -1;
    }
    if (sched_getscheduler(pid) == -1) {
        perror("sched_getscheduler");
        return -1;
    }

    // 设置新的调度策略和优先级
    policy = SCHED_RR; // 可选的策略有：SCHED_OTHER, SCHED_RR, SCHED_FIFO
    param.sched_priority = 99; // 范围通常是1到99，数值越高，优先级越高

    // 应用新的调度策略和优先级
    if (sched_setscheduler(pid, policy, &param) == -1) {
        perror("sched_setscheduler");
        return -1;
    }

    // 再次获取并打印调度信息以确认设置
    if (sched_getparam(pid, &param) == -1) {
        perror("sched_getparam");
        return -1;
    }
    qDebug("Scheduling policy: %s\n", (policy == SCHED_RR) ? "SCHED_RR" :
                                     (policy == SCHED_FIFO) ? "SCHED_FIFO" :
                                     "SCHED_OTHER");
    qDebug("Scheduling priority: %d\n", param.sched_priority);
    return 0;
}

int DmaAndAdHandle::flush_frame(struct DMAInfo *dma_info){
    fd_set input;
    int ret = -1;
    struct input_event input_buf;
    struct timeval timeout;
    dma_info->sync_addr[0] = 1;
    while (1) {
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;
        while (1) {
            timeout.tv_sec = 1;
            timeout.tv_usec = 0;
            FD_ZERO(&input);
            FD_SET(dma_info->input_fd, &input);
            ret = select(dma_info->input_fd + 1, &input, NULL, NULL, &timeout);
            if (ret < 0) {
                qDebug("select failed\n");
                return -1;
            } else if (ret == 0) {
                qDebug("select timeout\n");
                continue;
            } else {
                break;
            }
        }

        ret = read(dma_info->input_fd, &input_buf, sizeof(struct input_event));
        if (ret < 0) {
            return -1;
        } else if (input_buf.type != 0) {
            break;
        } else {
        }
    }
    dma_info->sync_addr[0] = 1;
    return 0;
}

void DmaAndAdHandle::neon_copy(volatile void *dst, volatile void *src, int sz)
{
#if 1
    /* align for 64 bytes */
    if (sz & 63) {
        sz = (sz & -64) + 64;
    }

    asm volatile (
        "sub %[dst], %[dst], #64 \n"
        "1: \n"
        "ldnp q0, q1, [%[src]] \n"
        "ldnp q2, q3, [%[src], #32] \n"
        "add %[dst], %[dst], #64 \n"
        "subs %[sz], %[sz], #64 \n"
        "add %[src], %[src], #64 \n"
        "stnp q0, q1, [%[dst]] \n"
        "stnp q2, q3, [%[dst], #32] \n"
        "b.gt 1b \n"
        : [dst]"+r"(dst), [src]"+r"(src), [sz]"+r"(sz) : : "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "cc", "memory");
#else
    memcpy(dst, src, sz);
#endif
}
#if 0
int DmaAndAdHandle::getWaveData(struct DMAInfo *dma_info,int length)
{
    int ret = 0;
    fd_set input;
    struct input_event input_buf;
    struct timeval timeout;
    while (dma_info->record_len < length) {
        while (1) {
            while (1) {
                timeout.tv_sec = 15;
                timeout.tv_usec = 0;
                FD_ZERO(&input);
                FD_SET(dma_info->input_fd, &input);
                ret = select(dma_info->input_fd + 1, &input, NULL, NULL, &timeout);
                if (ret < 0) {
                    qDebug("pcie select failed\n");
                    return -1;
                } else if (ret == 0) {
                    qDebug("pcie select timeout\n");
                    continue;
                } else {
                    break;
                }
            }

            ret = read(dma_info->input_fd, &input_buf, sizeof(struct input_event));
            if (ret < 0) {
                return -1;
            } else if (input_buf.type != 0) {
                break;
            } else {
            }
        }

        data_buf::s_data *p_buf = m_rbuffer->get_buffer();
        if(p_buf==NULL)
        {
            p_buf = m_rbuffer->get_buffer();
            qDebug("dma get buffer error!!!");
            return -1;
        }
        neon_copy((int *)p_buf->pdata, (int *)dma_info->vir_addr, dma_info->params.size);
        dma_info->sync_addr[0] = 1;
        p_buf->data_len = dma_info->params.size;
        m_rbuffer->put_data(p_buf);
        dma_info->record_len += dma_info->params.size/32;
        qDebug("read_index:%d,write_index:%d,buf_r_index:%d,buf_w_index:%d,count:%d",m_rbuffer->read_index\
               ,m_rbuffer->write_index,m_rbuffer->buf_r_index\
               ,m_rbuffer->buf_w_index,m_rbuffer->date_cnt);
    }
    return 0;
}
#endif
int DmaAndAdHandle::getWaveData(struct DMAInfo *dma_info,int length,int rate, int flag)
{
    int ret = 0;
    fd_set input;
    int index =0;
    QString midtime;
    data_buf::s_data *p_buf;
   // char record_name[60];
    int count = length/8192;
    struct input_event input_buf;
    struct timeval timeout;
    int IEPECOUNT = 8;
    int mode=0;
    AppConfig::get("Device/zipType", mode);
    if(dma_info->params.IEPE_count>0&&dma_info->params.IEPE_count<25)
        IEPECOUNT = dma_info->params.IEPE_count;
    dma_info->count = count;
    dma_info->rate = rate;
    dma_info->mode = mode;
    qDebug("======================IEPECOUNT=========:%d",IEPECOUNT);
    int type = 1;
    if(flag == 1)
        type = 11;
    if(flag == 2)
        type = 12;
    dma_info->type = type;
//    memset(record_name, 0, sizeof(record_name));
//    sprintf(record_name, "%s_%d_%d_%d.dat", dma_info->params.record_prefix, flag, length, rate);
//    dma_info->record_fd = fopen(record_name, "wb+");
//m_dma_info->startsec[0]
    //QString fileName1  = m_JSONHandle.GetSaveFileNameTestPTime(flag,sn,timeFormat);
    m_waveinfo.wavename = m_JSONHandle.GetSaveFileNameP(m_dma_info->waveType, 0, m_dma_info->checktime);
    QDateTime currentDateTime = QDateTime::currentDateTime();
    midtime = currentDateTime.toString("yyyyMMdd_hhmmsszzz");
    m_waveinfo.midname = QString("%1%2/%3").arg(FREQ_DIR).arg(SAVE_FOLDER).arg(midtime);
#ifdef WAVETRANS
    while(m_JSONHandle.get_partation_percent(FREQ_DIR)<0.1)
        m_JSONHandle.rm_oldest_day_file();
    m_waveinfo.filename  = m_JSONHandle.GetSaveFileNameTestP(flag, 0, m_dma_info->checktime/*m_dma_info->startsec[flag]*/);
#endif
    QDateTime dateTimeFromSec = QDateTime::fromSecsSinceEpoch(m_dma_info->checktime);
    //QDateTime dateTimeFromSec = QDateTime::currentDateTime();
    m_time = dateTimeFromSec.toString("yyyy-MM-dd'T'hh:mm:ss");
    dma_info->acqstatus = false;
    while (dma_info->record_len < length) {
        while (1) {
            while (1) {
                timeout.tv_sec = 15;
                timeout.tv_usec = 0;
                FD_ZERO(&input);
                FD_SET(dma_info->input_fd, &input);
                ret = select(dma_info->input_fd + 1, &input, NULL, NULL, &timeout);
                if (ret < 0) {
                    qDebug("pcie select failed errno:%d",errno);
                    if(EINTR == errno)
                    {
                        qDebug("select was interrupted by a signal. Retrying...");
                        continue;
                    }
                    qDebug("pcie select failed\n");
                    return -1;
                } else if (ret == 0) {
                    qDebug("pcie select timeout\n");
                    continue;
                } else {
                    break;
                }
            }

            ret = read(dma_info->input_fd, &input_buf, sizeof(struct input_event));
            if (ret < 0) {
                return -1;
            } else if (input_buf.type != 0) {
                break;
            } else {
            }
        }
        p_buf = dma_info->wavebuffer->get_buffer();
        if(p_buf==NULL)
        {
            while(1)
            {
                qDebug("!!!!!!!!!!!!!!!wave rbuffer is full\n");
                usleep(50);
                p_buf = dma_info->wavebuffer->get_buffer();
                if(p_buf!=NULL)
                    break;
            }

        }
        neon_copy((unsigned char *)p_buf->pdata, (unsigned char *)dma_info->vir_addr, dma_info->params.size);
        //neon_copy((unsigned char *)r_buffer, (unsigned char *)dma_info->vir_addr, dma_info->params.size);
        dma_info->sync_addr[0] = 1;
        dma_info->record_len += dma_info->params.size/32;
//        fwrite(r_buffer, 1, dma_info->params.size, dma_info->record_fd);
//        fflush(dma_info->record_fd);
        p_buf->data_len = dma_info->params.size;
        dma_info->wavebuffer->put_data(p_buf);
        m_storemutex.lock();
        m_storecond.wakeOne();
        m_storemutex.unlock();
#if 0
#ifdef WAVETRANS
#ifndef WAVEONLY
        m_JSONHandle.saveToFileAcq((unsigned char *)r_buffer,dma_info->params.size, m_waveinfo.filename);
#else
        m_JSONHandle.saveToFileAcq((unsigned char *)r_buffer,8192*IEPECOUNT, m_waveinfo.filename);
#endif
#endif
#ifndef WAVEONLY
        for(int j=0;j<IEPECOUNT*2;j++)
        {
            QJsonObject obj;
            obj.insert("Id", 0);
            //qDebug("get len:%d,length:%d,count:%d,all:%d,index:%d",dma_info->record_len,length,count,count*IEPECOUNT*2,index);
            obj.insert("PackCount", count*IEPECOUNT*2);
            obj.insert("PackIndex", index);
            obj.insert("ChNo", 0);
            obj.insert("Dir", 1);
            obj.insert("Code", type);
            obj.insert("Time", m_time);
            obj.insert("PlusLength", 0);
            obj.insert("Freq", rate);
            obj.insert("RPM", 0);//TODO :need to judge
            obj.insert("TimeMark", 0);//TODO :need to judge
            obj.insert("Coef", 0.000192175);//TODO :need to judge//
            obj.insert("Src", 0);
            obj.insert("IsSensor", 1);//TODO :need to judge
            obj.insert("zipType", mode);//0就是32位，1就是16位
            if(m_dma_info->acq_mode==3)
            obj.insert("TriggerChNo",m_triggerArray);
            QByteArray byteArray(reinterpret_cast<char*>(&r_buffer[1024*j]),4096);
            //qDebug("m_length:%d,len:%d,count:%d",m_length,len,m_count);
            QString content = byteArray.toBase64();
            obj.insert("Content",content);
            m_baseArray.append(obj);
            index++;
        }
#endif
#endif
    }
    dma_info->acqstatus = true;
    qDebug("get date over need to store");
    int waitcount =0;
    while(dma_info->acqstatus == true)
    {
        m_storemutex.lock();
        m_storecond.wakeOne();
        m_storemutex.unlock();
        usleep(50);
//        if(waitcount++>200000)
//        {
//            qDebug("waite wave stored time out");
//            break;
//        }
    }
    qDebug("store wave file over!!");
    return 0;
}

int DmaAndAdHandle::getTriggerWaveData(struct DMAInfo *dma_info,int length,int rate, int flag)
{
    int ret = 0;
    fd_set input;
    int index =0;
   // char record_name[60];
    int count = length/8192;
    struct input_event input_buf;
    struct timeval timeout;
    int IEPECOUNT = 8;
    int mode=0;
    AppConfig::get("Device/zipType", mode);
    if(dma_info->params.IEPE_count>0&&dma_info->params.IEPE_count<25)
        IEPECOUNT = dma_info->params.IEPE_count;
    qDebug("======================IEPECOUNT=========:%d",IEPECOUNT);
    int type = 1;
    if(flag == 1)
        type = 11;
    if(flag == 2)
        type = 12;
    QDateTime dateTimeFromSec = QDateTime::fromSecsSinceEpoch(m_dma_info->checktime);
    //QDateTime dateTimeFromSec = QDateTime::currentDateTime();
    m_time = dateTimeFromSec.toString("yyyy-MM-dd'T'hh:mm:ss");

    while (dma_info->record_len < length) {
        while (1) {
            while (1) {
                timeout.tv_sec = 15;
                timeout.tv_usec = 0;
                FD_ZERO(&input);
                FD_SET(dma_info->input_fd, &input);
                ret = select(dma_info->input_fd + 1, &input, NULL, NULL, &timeout);
                if (ret < 0) {
                    qDebug("pcie select failed errno:%d",errno);
                    if(EINTR == errno)
                    {
                        qDebug("select was interrupted by a signal. Retrying...");
                        continue;
                    }
                    qDebug("pcie select failed\n");
                    return -1;
                } else if (ret == 0) {
                    qDebug("pcie select timeout\n");
                    continue;
                } else {
                    break;
                }
            }

            ret = read(dma_info->input_fd, &input_buf, sizeof(struct input_event));
            if (ret < 0) {
                return -1;
            } else if (input_buf.type != 0) {
                break;
            } else {
            }
        }
        neon_copy((unsigned char *)r_buffer, (unsigned char *)dma_info->vir_addr, dma_info->params.size);
        dma_info->sync_addr[0] = 1;
        dma_info->record_len += dma_info->params.size/32;

        for(int j=0;j<IEPECOUNT*2;j++)
        {
            QJsonObject obj;
            obj.insert("Id", 0);
            //qDebug("get len:%d,length:%d,count:%d,all:%d,index:%d",dma_info->record_len,length,count,count*IEPECOUNT*2,index);
            obj.insert("PackCount", count*IEPECOUNT*2);
            obj.insert("PackIndex", index);
            obj.insert("ChNo", 0);
            obj.insert("Dir", 1);
            obj.insert("Code", type);
            obj.insert("Time", m_time);
            obj.insert("PlusLength", 0);
            obj.insert("Freq", rate);
            obj.insert("RPM", 0);//TODO :need to judge
            obj.insert("TimeMark", 0);//TODO :need to judge
            obj.insert("Coef", 0.000192175);//TODO :need to judge//
            obj.insert("Src", 0);
            obj.insert("IsSensor", 1);//TODO :need to judge
            obj.insert("zipType", mode);//0就是32位，1就是16位
            if(m_dma_info->acq_mode==3)
            obj.insert("TriggerChNo",m_triggerArray);
            QByteArray byteArray(reinterpret_cast<char*>(&r_buffer[1024*j]),4096);
            //qDebug("m_length:%d,len:%d,count:%d",m_length,len,m_count);
            QString content = byteArray.toBase64();
            obj.insert("Content",content);
            m_baseArray.append(obj);
            index++;
        }
    }
    return 0;
}

int DmaAndAdHandle::getIndexData(struct DMAInfo *dma_info,int length,int rate)
{//TODO index date len is one bar need to be set
    int ret = 0;
    fd_set input;
    int count = length/8192;
    int IEPECOUNT=0;
    int digitalCount=0;
    char blflag=dma_info->params.blflag;
    data_buf::s_data *p_buf;
    BLindex l_blindex[dma_info->params.IEPE_count>0&&dma_info->params.IEPE_count<25?dma_info->params.IEPE_count:8] = {0};
    struct input_event input_buf;
    struct timeval timeout;
    if(dma_info->params.IEPE_count>=0&&dma_info->params.IEPE_count<25)
        IEPECOUNT = dma_info->params.IEPE_count;
    if(dma_info->params.digital_count>=0&&dma_info->params.digital_count<=8)
        digitalCount = dma_info->params.digital_count;
    //qDebug("======================IEPECOUNT=========:%d",IEPECOUNT);
    int mode;
    AppConfig::get("Device/mtype", mode);
    m_dma_info->params.accetype = mode;
    if(blflag)
    {
        p_buf = dma_info->rbuffer->get_buffer();
        if(p_buf==NULL)
        {
            //qDebug("m_rbuffer is full:%d\n",i);
        }
    }

    while (dma_info->record_len < length) {
        while (1) {
            while (1) {
                timeout.tv_sec = 15;
                timeout.tv_usec = 0;
                FD_ZERO(&input);
                FD_SET(dma_info->input_fd, &input);
                ret = select(dma_info->input_fd + 1, &input, NULL, NULL, &timeout);
                if (ret < 0) {
                    qDebug("pcie select failed errno:%d",errno);
                    if(EINTR == errno)
                    {
                        qDebug("select was interrupted by a signal. Retrying...");
                        continue;
                    }
                    qDebug("pcie select failed\n");
                    return -1;
                } else if (ret == 0) {
                    qDebug("pcie select timeout\n");
                    continue;
                } else {
                    break;
                }
            }

            ret = read(dma_info->input_fd, &input_buf, sizeof(struct input_event));
            if (ret < 0) {
                return -1;
            } else if (input_buf.type != 0) {
                break;
            } else {
            }
        }
        neon_copy((unsigned char *)r_buffer, (unsigned char *)dma_info->vir_addr, dma_info->params.size);
        dma_info->sync_addr[0] = 1;
        dma_info->record_len += dma_info->params.size/32;
    }

    int i,j;
    double sum,suma;
    double speed;
    double acceleration;
    double cut;
    int flag=0;
    sum=0;
    suma=0;
//    pthread_mutex_lock(&dma_info->modebus_mutex);
//    memset(m_ModbusData,0,sizeof(MyModbusData));
    for(i=0;i<IEPECOUNT;i++)
    {
        QJsonObject obj;
        obj.insert("ChNo", i);
        obj.insert("ChType", 0);

        obj.insert("LinkStatus", m_dma_info->link[i]);
        //obj.insert("LinkStatus", 1);
        QJsonArray timearray;
        QDateTime dateTimeFromSec = QDateTime::fromSecsSinceEpoch(m_dma_info->checktime);
        QString isoFormat = dateTimeFromSec.toString("yyyy-MM-dd'T'hh:mm:ss");
        timearray.append(isoFormat);
        obj.insert("Time", timearray);

        QJsonArray array;
        cut = 0;
        for(j=0;j<2048;j++)
        {
            cut += r_buffer[2048*i+j];//index_buffer[2048*i+j];
            //cut += index_buffer[2048*i+j+65536];
        }
        cut = cut / 2048;
        //qDebug("pos:%d,cut:%f\n",j,cut*0.00000048828125/0.249*4);
        for(j=0;j<2048;j++)
        {
            m_ADData->data[j] = (double)(r_buffer[2048*i+j]-cut)*0.00000048828125/0.1/0.249*9.8;
        }
        double shift = displacement(m_ADData, rate, 2, 10, 1000, 1000000, 10);
        IntegralC(m_ADData, rate, 1/**/, 10, 1000, m_FFTData);
        //qDebug("==========pos:%d,displacement:%f",i,shift);
        //qDebug("allsize:%d,size:%d,alloc size:%d,n:%d\n",m_FFTData->size[0],m_FFTData->allocatedSize,m_FFTData->numDimensions);
        for(int k=0;k<2048;k++)
        {
            sum += m_FFTData->data[k] * m_FFTData->data[k];
        }
        sum/=(2048);
        speed = sqrt(sum);
        suma =0;
        for(int k=0;k<2048;k++)
        {
            suma += m_ADData->data[k] * m_ADData->data[k];
        }
        suma/=2048;
        acceleration= sqrt(suma);

        QJsonObject LFSContent;
        LFSContent.insert("Dir", 1);
        LFSContent.insert("Code", 101);
        QJsonArray LFAarray;
        LFAarray.append(acceleration);
        LFSContent.insert("Values", LFAarray);
        array.append(LFSContent);

        QJsonObject TempContent;
        TempContent.insert("Dir", 1);
        TempContent.insert("Code", 100);
        QJsonArray Temparray;
        Temparray.append(m_dma_info->temp[i]);
        TempContent.insert("Values", Temparray);
        array.append(TempContent);

        QJsonObject speedContent;
        speedContent.insert("Dir", 1);
        speedContent.insert("Code", 107);
        QJsonArray speedAarray;
        speedAarray.append(speed*1000);
        speedContent.insert("Values", speedAarray);
        array.append(speedContent);

        QJsonObject shiftContent;
        shiftContent.insert("Dir", 1);
        shiftContent.insert("Code", 308);
        QJsonArray shiftAarray;
        shiftAarray.append(shift);
        shiftContent.insert("Values", shiftAarray);
        array.append(shiftContent);

        obj.insert("Content", array);
        m_baseArray.append(obj);
        //qDebug("================channel:%d,samplerate:%d,acceleration:%f speed value:%f\n",i,rate,sqrt(suma), speed);
        if(blflag)
        {
            l_blindex[i].lowacq = acceleration;
            l_blindex[i].speed = speed*1000;
            l_blindex[i].temp = m_dma_info->temp[i];
            l_blindex[i].link = m_dma_info->link[i];
            l_blindex[i].channel = i;
        }
        if(m_dma_info->params.accetype == 0)
        {
            float accemid = acceleration;
            if(i<16)
            {   //unsigned char mid[5] ={0};
                memcpy((unsigned short*)&m_ModbusData->acceleration1+3*i,&accemid,4);
                //memcpy(mid,&accemid,4);
                //qDebug("i:%d,b:%f,a:%f",i,accemid,*(float*)((unsigned short*)&m_ModbusData->acceleration1+3*i));
                //qDebug("mid:%x,%x,%x,%x",mid[0],mid[1],mid[2],mid[3]);
            }
            else if(i<24)
            {
                memcpy((unsigned short*)&m_ModbusData->acceleration17+3*(i-16),&accemid,4);
                //qDebug("i:%d,b:%f,a:%f",i,accemid,*(float*)((unsigned short*)&m_ModbusData->acceleration17+3*(i-16)));
            }
        }
        else if(m_dma_info->params.accetype == 2)
        {
            float lspeed = speed*1000;
            if(i<16)
            {
                memcpy((unsigned short*)&m_ModbusData->acceleration1+3*i,&lspeed,4);
            }
            else if(i<24)
            {
                memcpy((unsigned short*)&m_ModbusData->acceleration17+3*(i-16),&lspeed,4);
            }
        }
        if(i<16)
        {
            unsigned short temp = m_dma_info->temp[i];
            memcpy((unsigned short*)&m_ModbusData->temp1+3*i,&temp,2);
            //qDebug("i:%d,b:%f,a:%f",i,temp,*((unsigned short*)&m_ModbusData->temp1+3*i));
        }
        else if(i<24)
        {
            unsigned short temp = m_dma_info->temp[i];
            memcpy((unsigned short*)&m_ModbusData->temp17+3*(i-16),&temp,2);
        }
    }

    dma_info->record_len = 0;
    dma_info->sync_addr[0] = 1;
    m_fpgaI2c.fpga_set_rate(dma_info->spi_hndl, 25600);
    usleep((double)2048/25600*1000000);
    int clean = 2;
    for(clean;clean>0;clean--)
    {
        flush_frame(dma_info);
    }
    dma_info->record_len = 0;
    dma_info->sync_addr[0] = 1;
    while (dma_info->record_len < length) {
        while (1) {
            while (1) {
                timeout.tv_sec = 15;
                timeout.tv_usec = 0;
                FD_ZERO(&input);
                FD_SET(dma_info->input_fd, &input);
                ret = select(dma_info->input_fd + 1, &input, NULL, NULL, &timeout);
                if (ret < 0) {
                    qDebug("pcie select failed errno:%d",errno);
                    if(EINTR == errno)
                    {
                        qDebug("select was interrupted by a signal. Retrying...");
                        continue;
                    }
                    qDebug("pcie select failed\n");
//                    pthread_mutex_unlock(&dma_info->modebus_mutex);
                    return -1;
                } else if (ret == 0) {
                    qDebug("pcie select timeout\n");
                    continue;
                } else {
                    break;
                }
            }

            ret = read(dma_info->input_fd, &input_buf, sizeof(struct input_event));
            if (ret < 0) {
//                pthread_mutex_unlock(&dma_info->modebus_mutex);
                return -1;
            } else if (input_buf.type != 0) {
                break;
            } else {
            }
        }

        neon_copy((unsigned char *)r_buffer, (unsigned char *)dma_info->vir_addr, dma_info->params.size);
        dma_info->sync_addr[0] = 1;
        dma_info->record_len += dma_info->params.size/32;
    }
    flag=0;
    sum=0;
    suma=0;
    for(i=0;i<IEPECOUNT;i++)
    {
        cut =0;
        for(j=0;j<2048;j++)
        {
            cut += r_buffer[2048*i+j];//index_buffer[2048*i+j];
            //cut += index_buffer[2048*i+j+65536];
        }
        cut = cut / 2048;
       // qDebug("pos:%d,cut:%f\n",j,cut);
        //qDebug("hpos:%d,cut:%f\n",j,cut*0.00000048828125/0.24*4);
        for(j=0;j<2048;j++)
        {
            //qDebug("i:%d,j:%d,pos:%d\n",i,j,8192*i+j);
            //m_ADData->data[j] = (double)(r_buffer[2048*i+j]) * 2 / pow(2, 24) / 0.1 / 0.249;//r_buffer[4096*i+j]*2/2^24/0.1/0.249;
            m_ADData->data[j] = (double)(r_buffer[2048*i+j]-cut)*0.00000048828125/0.1/0.249*9.8;
        }
///////////////////////////audio////////////////////////////////////
        //if(m_dma_info->audioCapFlag&&(AppService::mqttService().localParam().VibChannelList[i].SensType==4))
        if(m_dma_info->audioCapFlag)
        {
            QVector<double> audioData;//(m_ADData->data, m_ADData->data + 2048);
            for(j=0;j<2048;j++)
            {
                double mid = (double)(r_buffer[2048*i+j]-cut)*0.00000048828125/0.249*18.58736;
                //mid = 20.0 * log10(mid / 20e-6);
                audioData.append(mid);
            }
            m_results[2] = m_algorithms[2]->processData(audioData);
            //acceleration = m_results[2].currentDBA;
    //        qDebug() << "Algorithm:" << m_algorithms[2]->getAlgorithmName()
    //                 << "| DBA:" << m_results[2].currentDBA
    //                 << "| Max:" << m_results[2].maxDBA
    //                 << "| Leq:" << m_results[2].leq
    //                 << "| Time:" << m_results[2].processingTimeMs << "ms";

        }

        suma =0;
        for(int k=0;k<2048;k++)
        {
            suma += m_ADData->data[k] * m_ADData->data[k];
        }
        suma/=2048;
        acceleration= sqrt(suma);

        QJsonObject midOBJ = m_baseArray[i].toObject();
        if (midOBJ.contains("Content") && midOBJ["Content"].isArray()) {
            QJsonArray contentArray = midOBJ["Content"].toArray();
            QJsonObject HIContent;
            HIContent.insert("Dir", 1);
            HIContent.insert("Code", 112);
            QJsonArray HIAarray;
            HIAarray.append(acceleration);
            HIContent.insert("Values", HIAarray);
            contentArray.append(HIContent);
            //if(m_dma_info->audioCapFlag&&(AppService::mqttService().localParam().VibChannelList[i].SensType==4))
            if(m_dma_info->audioCapFlag)
            {
                QJsonObject AudioContent;
                AudioContent.insert("Dir", 1);
                AudioContent.insert("Code", 124);
                QJsonArray AudioAarray;
                AudioAarray.append(m_results[2].currentDBA);
                AudioContent.insert("Values", AudioAarray);
                contentArray.append(AudioContent);
            }
            midOBJ["Content"] = contentArray;
            m_baseArray[i] = midOBJ;
            //qDebug("================channel:%d,acceleration:%f \n",i,sqrt(suma));
        }
        //qDebug("================channel:%d,acceleration:%f \n",i,sqrt(suma));
        if(blflag)
        {
            l_blindex[i].highacq = acceleration;
            l_blindex[i].time = m_dma_info->checktime;
        }
        if(m_dma_info->params.accetype == 1)
        {
            float accemid = acceleration;
            if(i<16)
            {
                memcpy((unsigned short*)&m_ModbusData->acceleration1+3*i,&accemid,4);
                //qDebug("i:%d,b:%f,a:%f",i,accemid,*((unsigned short*)&m_ModbusData->acceleration1+3*i));
            }
            else if(i<24)
            {
                memcpy((unsigned short*)&m_ModbusData->acceleration17+3*(i-16),&accemid,4);
                //qDebug("i:%d,b:%f,a:%f",i,accemid,*((unsigned short*)&m_ModbusData->acceleration17+3*(i-16)));
            }
        }

    }


    for(i=0;i<digitalCount;i++)
    {
        QJsonObject obj;
        obj.insert("ChNo", i);
        obj.insert("ChType", 2);
        QJsonArray timearray;
        QDateTime dateTimeFromSec = QDateTime::fromSecsSinceEpoch(m_dma_info->checktime);
        QString isoFormat = dateTimeFromSec.toString("yyyy-MM-dd'T'hh:mm:ss");
        timearray.append(isoFormat);
        obj.insert("Time", timearray);

        QJsonArray array;
        QJsonObject ANContent;
        ANContent.insert("Dir", 1);
        if(i<4)
        ANContent.insert("Code", 300);
        else
        ANContent.insert("Code", 306);
        QJsonArray LFAarray;
        LFAarray.append(m_dma_info->ansig[i]);
        ANContent.insert("Values", LFAarray);
        array.append(ANContent);

        obj.insert("Content", array);
        m_baseArray.append(obj);
        memcpy((float*)&m_ModbusData->vol1+i,&m_dma_info->ansig[i],4);
    }

    for(i=0;i<5;i++)
    {
        QJsonObject obj;
        obj.insert("ChNo", i);
        obj.insert("ChType", 6);
        QJsonArray timearray;
        QDateTime dateTimeFromSec = QDateTime::fromSecsSinceEpoch(m_dma_info->checktime);
        QString isoFormat = dateTimeFromSec.toString("yyyy-MM-dd'T'hh:mm:ss");
        timearray.append(isoFormat);
        obj.insert("Time", timearray);

        QJsonArray array;
        QJsonObject PulseContent;
        PulseContent.insert("Dir", 1);
        PulseContent.insert("Code", 125);
        QJsonArray Pulsearray;
        Pulsearray.append(m_dma_info->pulse[i]);
        PulseContent.insert("Values", Pulsearray);
        array.append(PulseContent);

        obj.insert("Content", array);
        m_baseArray.append(obj);
    }

    if(blflag)
    {
        memcpy(p_buf->pdata, (int *)l_blindex, sizeof(l_blindex));
        p_buf->data_len = sizeof(l_blindex);
        dma_info->rbuffer->put_data(p_buf);
    }
//    pthread_mutex_unlock(&dma_info->modebus_mutex);
    return 0;
}

int DmaAndAdHandle::getTriggerData(struct DMAInfo *dma_info)
{//TODO index date len is one bar need to be set
    int ret = 0;
    fd_set input;
    int IEPECOUNT=0;
    int digitalCount=0;
    struct input_event input_buf;
    struct timeval timeout;
    if(dma_info->params.IEPE_count>=0&&dma_info->params.IEPE_count<25)
        IEPECOUNT = dma_info->params.IEPE_count;
    if(dma_info->params.digital_count>=0&&dma_info->params.digital_count<=8)
        digitalCount = dma_info->params.digital_count;
    int mode;
    AppConfig::get("Device/mtype", mode);
    m_dma_info->params.accetype = mode;
    m_triggerArray = QJsonArray();
    while (1) {
        while (1) {
            timeout.tv_sec = 15;
            timeout.tv_usec = 0;
            FD_ZERO(&input);
            FD_SET(dma_info->input_fd, &input);
            ret = select(dma_info->input_fd + 1, &input, NULL, NULL, &timeout);
            if (ret < 0) {
                qDebug("pcie select failed errno:%d",errno);
                if(EINTR == errno)
                {
                    qDebug("select was interrupted by a signal. Retrying...");
                    continue;
                }
                qDebug("pcie select failed\n");
                return -1;
            } else if (ret == 0) {
                qDebug("pcie select timeout\n");
                continue;
            } else {
                break;
            }
        }
        ret = read(dma_info->input_fd, &input_buf, sizeof(struct input_event));
        if (ret < 0) {
            return -1;
        } else if (input_buf.type != 0) {
            break;
        } else {
        }
    }
    neon_copy((unsigned char *)r_buffer, (unsigned char *)dma_info->vir_addr, dma_info->params.size);
    dma_info->sync_addr[0] = 1;
    dma_info->record_len += dma_info->params.size/32;

    int i,j;
    double sum,suma;
    double acceleration;
    double cut;
    int flag=0;
    sum=0;
    suma=0;
    for(i=0;i<IEPECOUNT;i++)
    {
        QJsonObject obj;
        obj.insert("ChNo", i);
        obj.insert("ChType", 0);

        obj.insert("LinkStatus", m_dma_info->link[i]);
        QJsonArray timearray;
        QDateTime dateTimeFromSec = QDateTime::fromSecsSinceEpoch(m_dma_info->checktime);
        QString isoFormat = dateTimeFromSec.toString("yyyy-MM-dd'T'hh:mm:ss");
        timearray.append(isoFormat);
        obj.insert("Time", timearray);

        QJsonArray array;
        cut = 0;
        for(j=0;j<2048;j++)
        {
            cut += r_buffer[2048*i+j];//index_buffer[2048*i+j];
            //cut += index_buffer[2048*i+j+65536];
        }
        cut = cut / 2048;
        //qDebug("pos:%d,cut:%f\n",j,cut*0.00000048828125/0.249*4);
        for(j=0;j<2048;j++)
        {
            m_ADData->data[j] = (double)(r_buffer[2048*i+j]-cut)*0.00000048828125/0.1/0.249*9.8;
        }
        suma =0;
        for(int k=0;k<2048;k++)
        {
            suma += m_ADData->data[k] * m_ADData->data[k];
        }
        suma/=2048;
        acceleration= sqrt(suma);
        TriggerDateGroup middata;
        middata.time = m_dma_info->checktime;
        middata.data = acceleration;
        m_triggerRingBuffer.add_to_group(m_BufferManager, i, middata);

        QJsonObject LFSContent;
        LFSContent.insert("Dir", 1);
        if(m_dma_info->triggertype==1)
        LFSContent.insert("Code", 112);
        else if(m_dma_info->triggertype==2)
        LFSContent.insert("Code", 101);
        QJsonArray LFAarray;
        LFAarray.append(acceleration);
        LFSContent.insert("Values", LFAarray);
        array.append(LFSContent);
        obj.insert("Content", array);
        m_baseArray.append(obj);

        for(int z=0;z<IEPECOUNT;z++)
        {
            if(m_dma_info->triggerlist[z].chn==i)
            {
                //qDebug("z:%d,ch:%d",z,i);
                if(m_dma_info->triggerlist[z].threshold<acceleration)
                {
                    qDebug("chn:%d,threshold:%f,acceleration:%f",i,m_dma_info->triggerlist[z].threshold\
                           ,acceleration);
                    m_triggerArray.append(i);
                    int diff = m_dma_info->checktime - m_dma_info->lasttriggertime[i];
                    qDebug("check:%lld,lasttri:%lld,diff:%d,period:%d",m_dma_info->checktime,\
                           m_dma_info->lasttriggertime[i],diff,m_dma_info->triggerperiod);
                    if(diff >= m_dma_info->triggerperiod)
                    {
                        m_dma_info->lasttriggertime[i] = m_dma_info->checktime;
                        flag = 1;
                    }
                }
                break;
            }
        }
    }
    int modeupdate;
    AppConfig::get("Device/update", modeupdate);
    if((modeupdate>>1)&0x01 == 0x01)
    {
        while(m_JSONHandle.get_partation_percent(FREQ_DIR)<0.1)
            m_JSONHandle.rm_oldest_day_file();
        qint64 checktime = m_dma_info->checktime;//m_dma_info->startsec[select];
        QString fileName = m_JSONHandle.GetSaveFileNameP(0, 0, checktime);
        qDebug("save index file1 :%s",qPrintable(fileName));
        m_JSONHandle.saveToJsonFile(m_baseArray, fileName);
    }
    m_baseArray = QJsonArray();
    //qDebug("get trigger flag:%d",flag);
    return flag;
}

int DmaAndAdHandle::pcie_cap_one_frame(struct DMAInfo *dma_info, TFreqDetSample *psample, int select)
{
    int length = psample->len;
    int samplerate = psample->rate;
    int ret = -1;
    struct input_event input_buf;
    fd_set input;
    struct timeval timeout;
    qint64      start,end;
    char record_name[60];
    int type=0;
    type = select;
    dma_info->waveType = type;
//    if(select == 1||select ==2)
//        type=1;
//    if(select==3)
//        type=2;
    /* set sample rate */
    m_fpgaI2c.fpga_set_rate(dma_info->spi_hndl, samplerate);
    /* sleep 256KB/32/4/sampleRate*/
    //sleep((int)((4000 + samplerate - 1)/samplerate));

#ifndef WAVEONLY
    //usleep(500000);
//    if(samplerate<=5120)
//    usleep(2048/samplerate*1000000);
//    else
     // usleep(200000);
//    if(samplerate==2560)
//        usleep(200000);
//    else
//        usleep((double)2048/samplerate*2000000);
    int clean =0;
    if(samplerate<=5120)
    {
        usleep(200000);
        clean = (samplerate+2047)/2048*0.5;
    }
    else
    {
        usleep(400000);
        clean = samplerate/2048;
    }
    qDebug("pcie get clean :%d",clean);
    //int clean = (float)samplerate/2048/2;
//    if(clean<2)
//        clean = 2;
//    if(samplerate>=25600)
//    clean = 10;
//    else
//    clean = 1;
    for(clean;clean>0;clean--)
    {
        flush_frame(dma_info);
    }
    //flush_frame(dma_info);
#endif
//    flush_frame(dma_info);
//    flush_frame(dma_info);
//    flush_frame(dma_info);
//    flush_frame(dma_info);
//    memset(record_name, 0, sizeof(record_name));
//    sprintf(record_name, "/userdata/data/%s_%d_%d_%d.dat", dma_info->params.record_prefix, psample->type, length, dma_info->cnt[psample->type]++);
////    if (dma_info->cnt[psample->type] > 800)
////        dma_info->cnt[psample->type] = 0;
//    dma_info->record_fd = fopen(record_name, "wb+");
////    sprintf(record_name, "%s_%d_%d_%dnew.dat", dma_info->params.record_prefix, psample->type, length, dma_info->cnt[psample->type]);
////    dma_info->record_fd1 = fopen(record_name, "wb+");
//    fseek(dma_info->record_fd, 0, SEEK_SET);
//    //fseek(dma_info->record_fd1, 0, SEEK_SET);
//    qDebug("new record file: %s\n", record_name);

    dma_info->record_len = 0;
    dma_info->sync_addr[0] = 1;
    int count = length/8192;//one channel 8k size  2k point
    qDebug("dma len:%d,count:%d,fd:%d,samplerate:%d,select:%d",length,count,dma_info->input_fd,samplerate,select);

    //qDebug("dddd====");
    /* Waiting for input event */
//    while (dma_info->record_len < length) {
//        while (1) {
//            while (1) {
//                timeout.tv_sec = 15;
//                timeout.tv_usec = 0;
//                FD_ZERO(&input);
//                FD_SET(dma_info->input_fd, &input);
//                ret = select(dma_info->input_fd + 1, &input, NULL, NULL, &timeout);
//                if (ret < 0) {
//                    qDebug("pcie select failed\n");
//                    return -1;
//                } else if (ret == 0) {
//                    qDebug("pcie select timeout\n");
//                    continue;
//                } else {
//                    break;
//                }
//            }

//            ret = read(dma_info->input_fd, &input_buf, sizeof(struct input_event));
//            if (ret < 0) {
//                return -1;
//            } else if (input_buf.type != 0) {
//                break;
//            } else {
//                qDebug("read dma input io failed");
//            }
//        }

//        data_buf::s_data *p_buf = m_rbuffer->get_buffer();
//        if(p_buf==NULL)
//        {
//            data_buf::s_data *p_buf = m_rbuffer->get_buffer();
//            qDebug("dma get buffer error!!!");
//            return -1;
//        }
//        neon_copy((int *)p_buf->pdata, (int *)dma_info->vir_addr, dma_info->params.size);
//        p_buf->data_len = dma_info->params.size;
//        m_rbuffer->put_data(p_buf);
//    }
    if(select == 0)
    {
//        data_buf::s_data *p_data = m_rbuffer->get_data();
//        if(p_data == NULL)
//        {
//            m_baseArray = QJsonArray();
//            qDebug("dma get data error!!!");
//            return -1;
//        }
        //QJsonArray indexArry;

        ret = getIndexData(dma_info,length,samplerate);
        if(ret <0)
        {
            m_baseArray = QJsonArray();
            return -1;
        }
#if 0
        int i,j;
        double sum,suma;
        double speed;
        double acceleration;
        double cut;
        int flag=0;
        sum=0;
        suma=0;
        for(i=0;i<24;i++)
        {
            QJsonObject obj;
            obj.insert("ChNo", i);
            obj.insert("ChType", 0);
            QJsonArray timearray;
            QDateTime dateTimeFromSec = QDateTime::fromSecsSinceEpoch(m_dma_info->checktime);
            QString isoFormat = dateTimeFromSec.toString("yyyy-MM-dd'T'hh:mm:ss");
            timearray.append(isoFormat);
            obj.insert("Time", timearray);

            QJsonArray array;

            for(j=0;j<2048;j++)
            {
                cut += p_data->pdata[2048*i+j];//index_buffer[2048*i+j];
                //cut += index_buffer[2048*i+j+65536];
            }
            cut = cut / 2048;
           // qDebug("pos:%d,cut:%f\n",j,cut);
            for(j=0;j<2048;j++)
            {
                //qDebug("i:%d,j:%d,pos:%d\n",i,j,8192*i+j);
                //m_ADData->data[j] = (double)(r_buffer[2048*i+j]) * 2 / pow(2, 24) / 0.1 / 0.249;//r_buffer[4096*i+j]*2/2^24/0.1/0.249;
                m_ADData->data[j] = (double)(p_data->pdata[2048*i+j]-cut)*0.00000048828125/0.1/0.249*9.8;
                //m_ADData->data[j+2048] = (double)(index_buffer[2048*i+j+65536]-cut)*0.00000048828125/0.1/0.249*9.8;
                //m_ADData->data[j+4096] = (double)(index_buffer[2048*i+j+65536+65536]-cut)*0.00000048828125/0.1/0.249*9.8;
                //qDebug("before:%d,pos:%f\n",index_buffer[2048*i+j],m_ADData->data[j]);
            }

            IntegralC(m_ADData, samplerate, 1/**/, 10, 1000, m_FFTData);
            //qDebug("allsize:%d,size:%d,alloc size:%d,n:%d\n",m_FFTData->size[0],m_FFTData->allocatedSize,m_FFTData->numDimensions);
            for(int k=0;k<2048;k++)
            {
                sum += m_FFTData->data[k] * m_FFTData->data[k];
            }
            sum/=(2048);
            speed = sqrt(sum);
            suma =0;
            for(int k=0;k<2048;k++)
            {
                suma += m_ADData->data[k] * m_ADData->data[k];
            }
            suma/=2048;
            acceleration= sqrt(suma);

            QJsonObject LFSContent;
            LFSContent.insert("Dir", 1);
            LFSContent.insert("Code", 101);
            QJsonArray LFAarray;
            LFAarray.append(acceleration);
            LFSContent.insert("Values", LFAarray);
            array.append(LFSContent);
            QJsonObject speedContent;
            speedContent.insert("Dir", 1);
            speedContent.insert("Code", 107);
            QJsonArray speedAarray;
            speedAarray.append(speed);
            speedContent.insert("Values", speedAarray);
            array.append(speedContent);

            obj.insert("Content", array);
            m_baseArray.append(obj);
            qDebug("================channel:%d,samplerate:%d,acceleration:%f speed value:%f\n",i,samplerate,sqrt(suma), speed);
        }
        m_rbuffer->put_buffer(p_data);
        qDebug("read_index:%d,write_index:%d,buf_r_index:%d,buf_w_index:%d,count:%d",m_rbuffer->read_index\
               ,m_rbuffer->write_index,m_rbuffer->buf_r_index\
               ,m_rbuffer->buf_w_index,m_rbuffer->date_cnt);
        for(int i=0;i<count-1;i++)
        {
            p_data = m_rbuffer->get_data();
            m_rbuffer->put_buffer(p_data);
            qDebug("read_index:%d,write_index:%d,buf_r_index:%d,buf_w_index:%d,count:%d",m_rbuffer->read_index\
                   ,m_rbuffer->write_index,m_rbuffer->buf_r_index\
                   ,m_rbuffer->buf_w_index,m_rbuffer->date_cnt);
        }
        dma_info->record_len = 0;
        dma_info->sync_addr[0] = 1;
        m_fpgaI2c.fpga_set_rate(dma_info->spi_hndl, 25600);
        usleep((double)2048/samplerate*1000000);
        getWaveData(dma_info,length);

        p_data = m_rbuffer->get_data();
        if(p_data == NULL)
        {
            m_baseArray = QJsonArray();
            qDebug("dma get data error!!!");
            return -1;
        }
        flag=0;
        sum=0;
        suma=0;
        for(i=0;i<24;i++)
        {
            for(j=0;j<2048;j++)
            {
                cut += p_data->pdata[2048*i+j];//index_buffer[2048*i+j];
                //cut += index_buffer[2048*i+j+65536];
            }
            cut = cut / 2048;
           // qDebug("pos:%d,cut:%f\n",j,cut);
            for(j=0;j<2048;j++)
            {
                //qDebug("i:%d,j:%d,pos:%d\n",i,j,8192*i+j);
                //m_ADData->data[j] = (double)(r_buffer[2048*i+j]) * 2 / pow(2, 24) / 0.1 / 0.249;//r_buffer[4096*i+j]*2/2^24/0.1/0.249;
                m_ADData->data[j] = (double)(p_data->pdata[2048*i+j]-cut)*0.00000048828125/0.1/0.249*9.8;
            }
            suma =0;

            for(int k=0;k<2048;k++)
            {
                suma += m_ADData->data[k] * m_ADData->data[k];
            }
            suma/=2048;
            acceleration= sqrt(suma);
            QJsonObject midOBJ = m_baseArray[i].toObject();

            if (midOBJ.contains("Content") && midOBJ["Content"].isArray()) {
                QJsonArray contentArray = midOBJ["Content"].toArray();
                QJsonObject HIContent;
                HIContent.insert("Dir", 1);
                HIContent.insert("Code", 112);
                QJsonArray HIAarray;
                HIAarray.append(acceleration);
                HIContent.insert("Values", HIAarray);
                contentArray.append(HIContent);
            }
            qDebug("================channel:%d,acceleration:%f \n",i,sqrt(suma));
        }
        m_rbuffer->put_buffer(p_data);
        qDebug("read_index:%d,write_index:%d,buf_r_index:%d,buf_w_index:%d,count:%d",m_rbuffer->read_index\
               ,m_rbuffer->write_index,m_rbuffer->buf_r_index\
               ,m_rbuffer->buf_w_index,m_rbuffer->date_cnt);
//        int mode =0;
//        AppConfig::get("Device/update", mode);
//        if((mode>>1)&0x01 == 0x01)
//        {
//            while(m_JSONHandle.get_partation_percent(FREQ_DIR)<0.1)
//                m_JSONHandle.rm_oldest_day_file();
//            QString fileName = m_JSONHandle.GetSaveFileNameP(0,0,m_dma_info->checktime);
//            qDebug("save index file :%s",qPrintable(fileName));
//            m_JSONHandle.saveToJsonFile(m_baseArray, fileName);
//        }
        for(int i=0;i<count-1;i++)
        {
            data_buf::s_data *p_data = m_rbuffer->get_data();
            m_rbuffer->put_buffer(p_data);
            qDebug("read_index:%d,write_index:%d,buf_r_index:%d,buf_w_index:%d,count:%d",m_rbuffer->read_index\
                   ,m_rbuffer->write_index,m_rbuffer->buf_r_index\
                   ,m_rbuffer->buf_w_index,m_rbuffer->date_cnt);
        }
#endif
    }
    else
    {
        ret = getWaveData(dma_info,length,samplerate, select);
        if(ret <0)
        {
            m_baseArray = QJsonArray();
            return -1;
        }
#if 0
        uint16_t index = 0;
        data_buf::s_data *p_data;
//        fseek(dma_info->record_fd, 0, SEEK_END); // 移动到文件末尾
//        int size = ftell(dma_info->record_fd); // 获取文件大小
//        fseek(dma_info->record_fd, 0, SEEK_SET);
        for(int i=0;i<count;i++)
        {
            p_data = m_rbuffer->get_data();
            if(p_data == NULL)
            {
                m_baseArray = QJsonArray();
                qDebug("dma get data error!!!");
                return -1;
            }
            for(int j=0;j<48;j++)
            {
                QJsonObject obj;
                obj.insert("Id", 0);
                obj.insert("PackCount", count*48);
                obj.insert("PackIndex", index);
                obj.insert("ChNo", 0);
                obj.insert("Dir", 1);
                obj.insert("Code", 1);
                if(index == 0)
                {
                    QDateTime dateTimeFromSec = QDateTime::fromSecsSinceEpoch(m_dma_info->checktime);
                    m_time = dateTimeFromSec.toString("yyyy-MM-dd'T'hh:mm:ss");
                }
                obj.insert("Time", m_time);
                obj.insert("PlusLength", 0);
                obj.insert("Freq", (int)psample->rate);
                obj.insert("RPM", 0);//TODO :need to judge
                obj.insert("TimeMark", 0);//TODO :need to judge
                obj.insert("Coef", 0.000149200001033023);//TODO :need to judge
                obj.insert("Src", 0);
                obj.insert("IsSensor", 1);//TODO :need to judge
                QByteArray byteArray(reinterpret_cast<char*>(&p_data->pdata[1024*j]),4096);
                //qDebug("m_length:%d,len:%d,count:%d",m_length,len,m_count);
                QString content = byteArray.toBase64();
                obj.insert("Content",content);
                m_baseArray.append(obj);
                index++;
            }
            m_rbuffer->put_buffer(p_data);
        }
#endif
    }
    if(select == 0)
    {
        SensorLogManager * l_logManager  = AppService::logManager();
        start = QDateTime::currentDateTime().toSecsSinceEpoch();
        int mode;
        AppConfig::get("Device/update", mode);
        if((mode>>1)&0x01 == 0x01)
        {
            while(m_JSONHandle.get_partation_percent(FREQ_DIR)<0.1)
                m_JSONHandle.rm_oldest_day_file();
            qint64 checktime = m_dma_info->checktime;//m_dma_info->startsec[select];
            //qint64 checktime = QDateTime::currentDateTime().toSecsSinceEpoch();
            //QString fileName = m_JSONHandle.GetSaveFileNameP(type, 0,m_dma_info->checktime);
            QString fileName = m_JSONHandle.GetSaveFileNameP(type, 0, checktime);
            qDebug("save wave file :%s",qPrintable(fileName));
            m_JSONHandle.saveToJsonFile(m_baseArray, fileName);
            QString result = fileName.section('/', -1);  // -1 表示从右边开始取第一段
            if (!l_logManager->containsIndexInfo(0)) {
                qDebug() << "SN" << 0 << "not exists in IndexInfo, adding...";
                if (l_logManager->addIndexInfo(0)) {
                    qDebug() << "IndexInfo for SN" << 0 << "added successfully";
                } else {
                    qWarning() << "Failed to add IndexInfo for SN" << 0;
                }
                l_logManager->setMaxIndexRecvCount(0, 2);
            }
            l_logManager->addIndexRecv(0,result);
        }
        m_baseArray = QJsonArray();
        end = QDateTime::currentDateTime().toSecsSinceEpoch();
        qDebug("save file time cost:%d",end-start);
    }

    return 0;
}

void *DmaAndAdHandle::WavetoIndex_thread_entry_wrapper(void* obj) {
    return static_cast<DmaAndAdHandle*>(obj)->WavetoIndex_thread_entry(nullptr);
}

void *DmaAndAdHandle::WaveStore_thread_entry_wrapper(void* obj) {
    return static_cast<DmaAndAdHandle*>(obj)->WaveStore_thread_entry(nullptr);
}

void *DmaAndAdHandle::RealStore_thread_entry_wrapper(void* obj) {
    return static_cast<DmaAndAdHandle*>(obj)->RealStore_thread_entry(nullptr);
}

void *DmaAndAdHandle::TDMHandle_thread_entry_wrapper(void* obj) {
    return static_cast<DmaAndAdHandle*>(obj)->TDMHandle_thread_entry(nullptr);
}

/**
 * @brief 将高频率采样数据降采样到指定频率
 *
 * @param input 输入数据数组(高频率采样)
 * @param inputSize 输入数据长度
 * @param inputFreq 输入数据采样频率(Hz)
 * @param output 输出数据数组(降采样后)
 * @param outputSize 输出数据长度
 * @param outputFreq 输出数据采样频率(Hz)
 * @param mode 降采样模式: 0-取第一个值, 1-取平均值, 2-取最大值, 3-取最小值
 * @return int 成功返回实际输出数据点数，失败返回-1
 */
int DmaAndAdHandle::downsample_by_freq(
    const float* input, int inputSize, float inputFreq,
    float* output, float outputFreq,
    int mode)
{
    // 参数检查
    if (input == NULL || output == NULL ||
        inputSize <= 0 ||
        inputFreq <= 0 || outputFreq <= 0 ||
        outputFreq >= inputFreq) {
        return -1;
    }

    // 计算降采样因子
    float factor_f = inputFreq / outputFreq;
    int factor = (int)roundf(factor_f);
    // 计算预期的输出大小
    int outputSize = (inputSize + factor - 1) / factor;
    int outputIndex = 0;

    switch (mode) {
        case 0: // 取第一个值
            for (int i = 0; i < inputSize && outputIndex < outputSize; i += factor) {
                output[outputIndex++] = input[i];
            }
            break;

        case 1: { // 取平均值
            // 使用浮点步长实现精确频率转换
            float step = factor_f;
            float pos = 0.0f;

            while ((int)pos < inputSize && outputIndex < outputSize) {
                float sum = 0.0f;
                int count = 0;
                int start = (int)pos;
                int end = (int)(pos + step);

                if (end > inputSize) end = inputSize;

                for (int j = start; j < end; j++) {
                    sum += input[j];
                    count++;
                }

                if (count > 0) {
                    output[outputIndex++] = sum / count;
                }

                pos += step;
            }
            break;
        }

        case 2: // 取最大值
            for (int i = 0; i < inputSize && outputIndex < outputSize; i += factor) {
                float maxVal = input[i];
                for (int j = 1; j < factor && (i + j) < inputSize; j++) {
                    if (input[i + j] > maxVal) {
                        maxVal = input[i + j];
                    }
                }
                output[outputIndex++] = maxVal;
            }
            break;

        case 3: // 取最小值
            for (int i = 0; i < inputSize && outputIndex < outputSize; i += factor) {
                float minVal = input[i];
                for (int j = 1; j < factor && (i + j) < inputSize; j++) {
                    if (input[i + j] < minVal) {
                        minVal = input[i + j];
                    }
                }
                output[outputIndex++] = minVal;
            }
            break;

        default:
            return -1;
    }

    return outputIndex;
}

int DmaAndAdHandle::downsample_by_freq(
    const int* input, int inputSize, int inputFreq,
    int* output, int outputFreq,
    int mode)
{
    // 参数检查
    if (input == NULL || output == NULL ||
        inputSize <= 0 ||
        inputFreq <= 0 || outputFreq <= 0 ||
        outputFreq >= inputFreq) {
        return -1;
    }

    // 计算降采样因子
    float factor_f = inputFreq / outputFreq;
    int factor = (int)roundf(factor_f);
    // 计算预期的输出大小
    int outputSize = (inputSize + factor - 1) / factor;
    int outputIndex = 0;

    switch (mode) {
        case 0: // 取第一个值
            for (int i = 0; i < inputSize && outputIndex < outputSize; i += factor) {
                output[outputIndex++] = input[i];
            }
            break;

        case 1: { // 取平均值
            // 使用浮点步长实现精确频率转换
            float step = factor_f;
            float pos = 0.0f;

            while ((int)pos < inputSize && outputIndex < outputSize) {
                float sum = 0.0f;
                int count = 0;
                int start = (int)pos;
                int end = (int)(pos + step);

                if (end > inputSize) end = inputSize;

                for (int j = start; j < end; j++) {
                    sum += input[j];
                    count++;
                }

                if (count > 0) {
                    output[outputIndex++] = sum / count;
                }

                pos += step;
            }
            break;
        }

        case 2: // 取最大值
            for (int i = 0; i < inputSize && outputIndex < outputSize; i += factor) {
                float maxVal = input[i];
                for (int j = 1; j < factor && (i + j) < inputSize; j++) {
                    if (input[i + j] > maxVal) {
                        maxVal = input[i + j];
                    }
                }
                output[outputIndex++] = maxVal;
            }
            break;

        case 3: // 取最小值
            for (int i = 0; i < inputSize && outputIndex < outputSize; i += factor) {
                float minVal = input[i];
                for (int j = 1; j < factor && (i + j) < inputSize; j++) {
                    if (input[i + j] < minVal) {
                        minVal = input[i + j];
                    }
                }
                output[outputIndex++] = minVal;
            }
            break;

        default:
            return -1;
    }

    return outputIndex;
}

int DmaAndAdHandle::sliding_window_filter(const int *sig_s, int *sig_flt, int sig_length) {
    int window_size = 58;
    int output_length = sig_length - window_size;

    for (int i = 0; i < output_length; i++) {
        double temp = 0.0;
        for (int j = 0; j < window_size; j++) {
            temp += sig_s[i + j] * g_Num[j];
        }
        sig_flt[i] = temp;
        if(i==output_length-1)
        {
            for(int j=output_length;j<sig_length;j++)
                sig_flt[j] = 0;
        }
    }
    return sig_length;//output_length;
}

/**
 * FIR 滤波器函数（支持补零或补最后一个值）
 * @param sig_s    输入信号数组
 * @param sig_flt  输出滤波后的信号数组
 * @param len      输入信号长度
 * @param pad_mode 补值模式：0=补零，1=补最后一个值
 */
void DmaAndAdHandle::fir_filter(const double *sig_s, double *sig_flt, int len, int pad_mode) {
    if (len < 58) {
        printf("Warning: 输入信号长度不足 58，直接返回空数组\n");
        return;
    }
    for (int i = 0; i <= len - 58; i++) {
        double temp = 0.0;
        for (int j = 0; j < 58; j++) {
            int idx = i + j;
            double sample;

            // 处理边界：超出部分补零或补最后一个值
            if (idx >= len) {
                sample = (pad_mode == 1) ? sig_s[len - 1] : 0.0;
            } else {
                sample = sig_s[idx];
            }
            temp += sample * g_Num[j];
        }
        sig_flt[i] = temp;
    }
}

void DmaAndAdHandle::CleanBufferData()
{
    data_buf::s_data *p_data;
    p_data = m_dma_info->wavebuffer->get_data();
    while (1) {
        if(p_data == NULL)
            break;
        else
        {
            m_dma_info->wavebuffer->put_buffer(p_data);
        }
        p_data = m_dma_info->wavebuffer->get_data();
    }
}

void *DmaAndAdHandle::TDMHandle_thread_entry(void * arg)
{
    int index =0;
    int mode;
    int pos = 0;
    int count = 0;
    char storemode = 0;
    int IEPECOUNT = 0;
    int triggerflag = 0;
    unsigned int catchlen[3] = {0};
    char storeflag[3]={0};
    qint64 savetime = 0;
    QString midtime;
    AppConfig::get("Device/update", mode);
    if((mode>>1)&0x01 == 0x01)
        storemode = 1;
    data_buf::s_data *p_data;
    int blocklen = 2048*TMD_AQUIST_LENGTH;
    p_data = m_dma_info->wavebuffer->get_data();
    SensorLogManager * l_logManager  = AppService::logManager();
    m_baseArray = QJsonArray();
    m_triggerArray = QJsonArray();
    m_dma_info->checktime = QDateTime::currentDateTime().toSecsSinceEpoch();
    m_dma_info->startsec[0]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.index_sample.interval) + m_dma_info->params.index_sample.interval;
    m_dma_info->startsec[1]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.low_sample.interval) + m_dma_info->params.low_sample.interval;
    m_dma_info->startsec[2]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.high_sample.interval) + m_dma_info->params.high_sample.interval;
    m_dma_info->startsec[3]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.long_sample.interval) + m_dma_info->params.long_sample.interval;
    while(1)
    {
        //qDebug("TDMHandle_thread_entry:%d",storemode);
        pos = m_pos%2;
        m_pos++;
        //int *cur = m_bufp[pos];
        if(m_dma_info->params.IEPE_count>=0&&m_dma_info->params.IEPE_count<TMD_AQUIST_LENGTH)
            IEPECOUNT = m_dma_info->params.IEPE_count;
        m_storemutex.lock();
        while (p_data == NULL && count<TMD_AQUIST_LENGTH) {
            //qDebug("TDMHandle_thread_entry");
            m_storecond.wait(&m_storemutex);
            p_data = m_dma_info->wavebuffer->get_data();
            if(p_data!=NULL)
            {
                for(int i=0;i<IEPECOUNT;i++)
                {
                    memcpy(m_bufp[pos][i]+count*2048,p_data->pdata+2048*i,8192);
                }
                if(count == 0)
                {
                    savetime = p_data->time_stamp;
                    qint64 diff = abs(savetime-m_dma_info->checktime);
                    if(diff>200)
                    {
                        qDebug("=======time change too large need to change!!!!");
                        m_dma_info->checktime = QDateTime::currentSecsSinceEpoch();
                        m_dma_info->triggertime = m_dma_info->checktime+1;
                        for(int i=0;i<24;i++)
                            m_dma_info->lasttriggertime[i] = 0;
                        m_dma_info->startsec[0]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.index_sample.interval) + m_dma_info->params.index_sample.interval;
                        m_dma_info->startsec[1]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.low_sample.interval) + m_dma_info->params.low_sample.interval;
                        m_dma_info->startsec[2]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.high_sample.interval) + m_dma_info->params.high_sample.interval;
                        m_dma_info->startsec[3]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.long_sample.interval) + m_dma_info->params.long_sample.interval;
                        qDebug("index perid:%lld,%lld,%lld,%lld",m_dma_info->startsec[0],m_dma_info->startsec[1],m_dma_info->startsec[2],m_dma_info->startsec[3]);
                        qDebug("interval:%d,%d,%d,%d",m_dma_info->params.index_sample.interval,m_dma_info->params.low_sample.interval\
                               ,m_dma_info->params.high_sample.interval,m_dma_info->params.long_sample.interval);
                    }
                }
                count++;
            }
        }
        m_storemutex.unlock();
        if(m_dma_info->startsec[0]<=savetime)
        {
            storeflag[0] = 1;
            m_dma_info->startsec[0]+=m_dma_info->params.index_sample.interval;
        }
        if(m_dma_info->startsec[1]<=savetime)
        {
            storeflag[1] = 1;
            m_dma_info->checktime = savetime;
            m_waveinfo.wavenamenh = m_JSONHandle.GetSaveFileNameP(1, 0, savetime);
            m_waveinfo.wavenamenl = m_JSONHandle.GetSaveFileNameP(2, 0, savetime);
            m_dma_info->startsec[1]+=m_dma_info->params.high_sample.interval;
        }
        if(m_dma_info->startsec[3]<=savetime)
        {
            storeflag[3] = 1;
            m_dma_info->checktime = savetime;
            m_waveinfo.wavenamel = m_JSONHandle.GetSaveFileNameP(3, 0, savetime);
            m_dma_info->startsec[3]+=m_dma_info->params.long_sample.interval;
        }
        for(int i=0;i<IEPECOUNT;i++)
        {
            int all = TMD_AQUIST_LENGTH*2048;
            if(m_dma_info->ChDataType[i]==0 && storeflag[0])
            {

            }
            if(m_dma_info->ChDataType[i]==1)
            {
                double dc = 0;
                for(int j=0;j<all;j++)
                {
                    dc+=m_bufp[pos][i][j];
                }
                dc = dc / all;
                QVector<float> out(SAMPLE_LEN_50K);
                QVector<float> in(SAMPLE_LEN_50K);
                for(int j=0;j<all;j++)
                {
                    in[j] = (double)(m_bufp[pos][i][j]-dc)*0.00000048828125/0.1/0.249*9.8;
                }
                fftw_filter_inof_t info;
                memset(&info, 0, sizeof(info));
                info.type    = IDX_FFTW_FOR_WAVE;
                info.fs      = 25600;
                info.low     = 10.0f;
                info.high    = 1000.0f;
                info.datalen = IEPECOUNT*2048;
                info.indata  = in.data();
                info.outdata = out.data();
                analysis_realtime_bandpass(&info);
                float peakvalue = calc_peak_to_peak(info.outdata,info.datalen);

                KeyPhaseResult r = KeyPhaseAnalyzer::analyze(in, 25600, 0.3f);
                qDebug() << "转速(r/min):" << r.rpm;
                if(r.rpm>m_dma_info->triggerAcqValue[i]&&(triggerflag == 0))
                {
                    if(m_dma_info->lasttriggertime[i]<=savetime)
                    {
                        triggerflag = 1;
                        m_dma_info->lasttriggertime[i] = savetime;
                        catchlen[0] = m_dma_info->params.high_sample.len;
                        while(m_JSONHandle.get_partation_percent(FREQ_DIR)<0.1)
                            m_JSONHandle.rm_oldest_day_file();
                        QDateTime currentDateTime = QDateTime::currentDateTime();
                        midtime = currentDateTime.toString("yyyyMMdd_hhmmsszzz");
                        m_waveinfo.midname = QString("%1%2/%3").arg(FREQ_DIR).arg(SAVE_FOLDER).arg(midtime);
                        QString fileName = currentDateTime.toString("yyyyMMdd_hhmmsszzz'BH'");
                        m_waveinfo.wavename = QString("%1%2/%3%4").arg(FREQ_DIR).arg(SAVE_FOLDER).arg(fileName).arg(0);
                    }
                }
            }
        }
        if(triggerflag == 1)
        {
            while(catchlen[0]>0)
            {
                int copylen = 0;
                int k = 0;
                if(catchlen[0]<blocklen)
                {
                    copylen = catchlen[0];
                    k = (catchlen[0]+2047)/2048;
                }
                else
                {
                    k = TMD_AQUIST_LENGTH;
                    copylen = blocklen;
                }
                for(int i=0;i<k;i++)
                {
                    for(int j=0;j<IEPECOUNT;j++)
                    {
                        QJsonObject obj;
                        obj.insert("Id", 0);
                        //qDebug("get len:%d,length:%d,count:%d,all:%d,index:%d",dma_info->record_len,length,count,count*IEPECOUNT*2,index);
                        obj.insert("PackCount", count*IEPECOUNT);
                        obj.insert("PackIndex", index);
                        obj.insert("ChNo", 0);
                        obj.insert("Dir", 1);
                        obj.insert("Code", 11);
                        obj.insert("Time", m_time);
                        obj.insert("PlusLength", 0);
                        obj.insert("Freq", static_cast<int>(m_dma_info->params.high_sample.rate));
                        obj.insert("RPM", 0);//TODO :need to judge
                        obj.insert("TimeMark", 0);//TODO :need to judge
                        obj.insert("Coef", 0.000192175);//TODO :need to judge//
                        obj.insert("Src", 0);
                        obj.insert("IsSensor", 1);//TODO :need to judge
                        obj.insert("zipType", mode);//0就是32位，1就是16位
                        if(m_dma_info->acq_mode==3)
                        obj.insert("TriggerChNo",m_triggerArray);
                        //QByteArray byteArray(reinterpret_cast<char*>(&p_data->pdata[1024*j]),4096);
                        QByteArray byteArray(reinterpret_cast<char*>(&m_bufp[j][2048*i]),8192);
                        //memcpy(m_bufp[pos][i]+count*2048,p_data->pdata+2048*i,8192);
                        //qDebug("m_length:%d,len:%d,count:%d",m_length,len,m_count);
                        QString content = byteArray.toBase64();
                        obj.insert("Content",content);
                        m_baseArray.append(obj);
                        index++;
                    }
                }
                catchlen[0] = catchlen[0] - 2048*k;


//                if(catchlen > 8192*TMD_AQUIST_LENGTH)
//                {
//                    if(count == 1)
//                    {
//                        m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,0);
//                        m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,2);
//                    }
//                    else
//                    {
//                        if(type == 2)
//                            m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,1);
//                        m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,type);
//                    }
//                }
            }
            m_baseArray = QJsonArray();
        }
    }
    return NULL;
}


void *DmaAndAdHandle::WaveStore_thread_entry(void * arg)
{
    int index =0;
    char type = 0;
    int mode;
    char storemode = 0;
    AppConfig::get("Device/update", mode);
    if((mode>>1)&0x01 == 0x01)
        storemode = 1;
    data_buf::s_data *p_data;
    p_data = m_dma_info->wavebuffer->get_data();
    SensorLogManager * l_logManager  = AppService::logManager();
    while(1)
    {
        //qDebug("WaveStore_thread_entry:%d",storemode);
        m_storemutex.lock();
        while (p_data == NULL) {
            //qDebug("WaveStore_thread_entry1");
            m_storecond.wait(&m_storemutex);
            p_data = m_dma_info->wavebuffer->get_data();
        }
        m_storemutex.unlock();
        while(1)
        {
            if(index == 0)
                type = 0;
            else {
                type = 1;
            }
            if(p_data == NULL)
            {
                //qDebug("get BL index empty error!!!\n");
                break;
            }
            else
            {
                //qDebug("WaveStore_thread_entry5");
                m_JSONHandle.saveToFileAcqbuf((unsigned char *)p_data->pdata,m_dma_info->params.size, m_waveinfo.filename,type);
                int pkgcount = m_dma_info->count*m_dma_info->params.IEPE_count*2;
                for(int j=0;j<m_dma_info->params.IEPE_count*2;j++)
                {
                    QJsonObject obj;
                    obj.insert("Id", 0);
                    //qDebug("get len:%d,length:%d,count:%d,all:%d,index:%d",dma_info->record_len,length,count,count*IEPECOUNT*2,index);
                    obj.insert("PackCount", pkgcount);
                    obj.insert("PackIndex", index);
                    obj.insert("ChNo", 0);
                    obj.insert("Dir", 1);
                    obj.insert("Code", m_dma_info->type);
                    obj.insert("Time", m_time);
                    obj.insert("PlusLength", 0);
                    obj.insert("Freq", m_dma_info->rate);
                    obj.insert("RPM", 0);//TODO :need to judge
                    obj.insert("TimeMark", 0);//TODO :need to judge
                    obj.insert("Coef", 0.000192175);//TODO :need to judge//
                    obj.insert("Src", 0);
                    obj.insert("IsSensor", 1);//TODO :need to judge
                    obj.insert("zipType", m_dma_info->mode);//0就是32位，1就是16位
                    if(m_dma_info->acq_mode==3)
                    obj.insert("TriggerChNo",m_triggerArray);
                    QByteArray byteArray(reinterpret_cast<char*>(&p_data->pdata[1024*j]),4096);
                    //qDebug("m_length:%d,len:%d,count:%d",m_length,len,m_count);
                    QString content = byteArray.toBase64();
                    obj.insert("Content",content);
                    m_baseArray.append(obj);
                    index++;
                }
                //qDebug("WaveStore_thread_entry6");
                if(storemode)
                m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,type);
                m_dma_info->wavebuffer->put_buffer(p_data);
                m_baseArray = QJsonArray();
            }
            //qDebug("WaveStore_thread_entry7");
            p_data = m_dma_info->wavebuffer->get_data();
        }
        //qDebug("WaveStore_thread_entry3");
        if(m_dma_info->acqstatus == true)
        {
            type = 2;
            index = 0;
            //qDebug("WaveStore_thread_entry4");
            m_JSONHandle.saveToFileAcqbuf((uint8_t *)&type,1, m_waveinfo.filename,type);
            if(storemode)
            m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,type);
            QString result = m_waveinfo.wavename.section('/', -1);  // -1 表示从右边开始取第一段
            if (!l_logManager->containsWaveInfo(0)) {
                qDebug() << "SN" << 0 << "not exists in IndexInfo, adding...";
                if (l_logManager->addWaveInfo(0)) {
                    qDebug() << "IndexInfo for SN" << 0 << "added successfully";
                } else {
                    qWarning() << "Failed to add IndexInfo for SN" << 0;
                }
                l_logManager->setMaxWaveRecvCount(0, 2);
            }
            l_logManager->addWaveRecv(0,result);
            m_dma_info->acqstatus = false;
        }
    }
    return NULL;
}

void *DmaAndAdHandle::RealStore_thread_entry(void * arg)
{
    int index =0;
    char type = 0;
    int mode;
    char storemode = 0;
    int IEPECOUNT = 8;
    int clean = 0;
    QString midtime;
    int count = (m_dma_info->params.high_sample.len+8191)/8192;
    if(m_dma_info->params.IEPE_count>0&&m_dma_info->params.IEPE_count<25)
        IEPECOUNT = m_dma_info->params.IEPE_count;

    AppConfig::get("Device/update", mode);
    if((mode>>1)&0x01 == 0x01)
        storemode = 1;
    data_buf::s_data *p_data;
    p_data = m_dma_info->wavebuffer->get_data();
    SensorLogManager * l_logManager  = AppService::logManager();
    while(1)
    {
        //qDebug("WaveStore_thread_entry:%d",storemode);
        m_realstoremutex.lock();
        while (p_data == NULL) {
            //qDebug("WaveStore_thread_entry1");
            m_realstorecond.wait(&m_realstoremutex);
            p_data = m_dma_info->wavebuffer->get_data();
            if(!m_dma_info->params.realtimeCatch)
            {
                m_JSONHandle.deleteFile(m_waveinfo.midname);
                m_JSONHandle.deleteFile(m_waveinfo.wavename);
            }
        }
        m_realstoremutex.unlock();
        //qDebug("WaveStore_thread_entry2");
        count = (m_dma_info->params.high_sample.len+8191)/8192;
        clean = count;
        if(index == 0)
        {
            if(m_dma_info->params.IEPE_count>0&&m_dma_info->params.IEPE_count<25)
                IEPECOUNT = m_dma_info->params.IEPE_count;
            QDateTime currentDateTime = QDateTime::currentDateTime();
            midtime = currentDateTime.toString("yyyyMMdd_hhmmsszzz");
            m_dma_info->checktime = currentDateTime.toSecsSinceEpoch();
            m_time = currentDateTime.toString("yyyy-MM-dd'T'hh:mm:ss.zzz");
            m_waveinfo.midname = QString("%1%2/%3").arg(FREQ_DIR).arg(SAVE_FOLDER).arg(midtime);
            QString fileName = currentDateTime.toString("yyyyMMdd_hhmmsszzz'BH'");
            m_waveinfo.wavename = QString("%1%2/%3%4").arg(FREQ_DIR).arg(SAVE_FOLDER).arg(fileName).arg(0);
            m_dma_info->record_len = 0;
            m_dma_info->sync_addr[0] = 1;
        }
        while(1)
        {
            if(index == 0)
                type = 0;
            else {
                type = 1;
            }
            if(p_data == NULL)
            {
                break;
            }
            else
            {
                //qDebug("WaveStore_thread_entry5");
                m_JSONHandle.saveToFileAcqbuf((unsigned char *)p_data->pdata,m_dma_info->params.size, m_waveinfo.filename,type);
                int pkgcount = m_dma_info->count*m_dma_info->params.IEPE_count*2;
                for(int j=0;j<m_dma_info->params.IEPE_count*2;j++)
                {
                    QJsonObject obj;
                    obj.insert("Id", 0);
                    //qDebug("get len:%d,length:%d,count:%d,all:%d,index:%d",dma_info->record_len,length,count,count*IEPECOUNT*2,index);
                    obj.insert("PackCount", pkgcount);
                    obj.insert("PackIndex", index);
                    obj.insert("ChNo", 0);
                    obj.insert("Dir", 1);
                    obj.insert("Code", m_dma_info->type);
                    obj.insert("Time", m_time);
                    obj.insert("PlusLength", 0);
                    obj.insert("Freq", m_dma_info->rate);
                    obj.insert("RPM", 0);//TODO :need to judge
                    obj.insert("TimeMark", 0);//TODO :need to judge
                    obj.insert("Coef", 0.000192175);//TODO :need to judge//
                    obj.insert("Src", 0);
                    obj.insert("IsSensor", 1);//TODO :need to judge
                    obj.insert("zipType", m_dma_info->mode);//0就是32位，1就是16位
                    if(m_dma_info->acq_mode==3)
                    obj.insert("TriggerChNo",m_triggerArray);
                    QByteArray byteArray(reinterpret_cast<char*>(&p_data->pdata[1024*j]),4096);
                    //qDebug("m_length:%d,len:%d,count:%d",m_length,len,m_count);
                    QString content = byteArray.toBase64();
                    obj.insert("Content",content);
                    m_baseArray.append(obj);
                    index++;
                }

                for(int j=0;j<IEPECOUNT*2;j++)
                {
                    QJsonObject obj;
                    obj.insert("Id", 0);
                    //qDebug("get len:%d,length:%d,count:%d,all:%d,index:%d",dma_info->record_len,length,count,count*IEPECOUNT*2,index);
                    obj.insert("PackCount", count*IEPECOUNT*2);
                    obj.insert("PackIndex", index);
                    obj.insert("ChNo", 0);
                    obj.insert("Dir", 1);
                    obj.insert("Code", type);
                    obj.insert("Time", m_time);
                    obj.insert("PlusLength", 0);
                    obj.insert("Freq", static_cast<int>(m_dma_info->params.high_sample.rate));
                    obj.insert("RPM", 0);//TODO :need to judge
                    obj.insert("TimeMark", 0);//TODO :need to judge
                    obj.insert("Coef", 0.000192175);//TODO :need to judge//
                    obj.insert("Src", 0);
                    obj.insert("IsSensor", 1);//TODO :need to judge
                    obj.insert("zipType", mode);//0就是32位，1就是16位
                    QByteArray byteArray(reinterpret_cast<char*>(&p_data->pdata[1024*j]),4096);
                    //qDebug("m_length:%d,len:%d,count:%d",m_length,len,m_count);
                    QString content = byteArray.toBase64();
                    obj.insert("Content",content);
                    m_baseArray.append(obj);
                    index++;
                }
                //qDebug("WaveStore_thread_entry6");
                if(storemode)
                m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,type);
                m_dma_info->wavebuffer->put_buffer(p_data);
                m_baseArray = QJsonArray();
            }
            //qDebug("WaveStore_thread_entry7");
            p_data = m_dma_info->wavebuffer->get_data();
        }
        //qDebug("WaveStore_thread_entry3");
        if(m_dma_info->acqstatus == true)
        {
            type = 2;
            index = 0;
            //qDebug("WaveStore_thread_entry4");
            m_JSONHandle.saveToFileAcqbuf((uint8_t *)&type,1, m_waveinfo.filename,type);
            if(storemode)
            m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,type);
            QString result = m_waveinfo.wavename.section('/', -1);  // -1 表示从右边开始取第一段
            if (!l_logManager->containsWaveInfo(0)) {
                qDebug() << "SN" << 0 << "not exists in IndexInfo, adding...";
                if (l_logManager->addWaveInfo(0)) {
                    qDebug() << "IndexInfo for SN" << 0 << "added successfully";
                } else {
                    qWarning() << "Failed to add IndexInfo for SN" << 0;
                }
                l_logManager->setMaxWaveRecvCount(0, 2);
            }
            l_logManager->addWaveRecv(0,result);
            m_dma_info->acqstatus = false;
        }
    }
    return NULL;
}

void *DmaAndAdHandle::WavetoIndex_thread_entry(void * arg)
{
#if 1
    emxInitArray_real_T(&m_FFTDataT, 1);
    m_ADDataT = argInit_1xUnbounded_real_T();
    double pos=0;
    int realpos=0;
    int count=0;
    int transcount = 0;
    int IEPECOUNT = 0;
    int digitalCount = 0;
    int filesize;
    int filterlen = 0;
    int downsamplelen = 0;
    double cut = 0;
    double sum,suma;
    double speed[24];
    double acceleration[24];
    double accelerationh[24];
    int midlen = m_dma_info->params.size/4;
    char fileEnd = 0;
    int *content = (int *)malloc(m_dma_info->params.size*40);
    if (!content) {
        perror("Failed to allocate memory for file content");
        return NULL;
    }

    int *contentchn = (int *)malloc(m_dma_info->params.size*40/32);
    if (!contentchn) {
        perror("Failed to allocate memory for file content");
        free(content);
        return NULL;
    }
    int *contentchnf = (int *)malloc(m_dma_info->params.size*40/32);
    if (!contentchnf) {
        perror("Failed to allocate memory for file content");
        free(content);
        free(contentchn);
        return NULL;
    }
    //memset(contentchnf,0,m_dma_info->params.size*40/32);

    int *downsampledata = (int *)malloc(2048*4);
    if (!downsampledata) {
        perror("Failed to allocate memory for file content");
        free(content);
        free(contentchn);
        free(contentchnf);
        return NULL;
    }

    SensorLogManager * l_logManager  = AppService::logManager();
    while(1)
    {
        if(m_dma_info->params.IEPE_count>=0&&m_dma_info->params.IEPE_count<25)
            IEPECOUNT = m_dma_info->params.IEPE_count;
        if(m_dma_info->params.digital_count>=0&&m_dma_info->params.digital_count<8)
            digitalCount = m_dma_info->params.digital_count;

        if (!m_wavegroupQueue.isEmpty()) {
            WaveParam waveinfo = m_wavegroupQueue.dequeue();
            if (0 != access(waveinfo.filename.toUtf8().data(), F_OK)) {
                usleep(500000);
                continue;
            }
            /* 根据文件名获取文件大小 */
            struct stat info;
//            std::string s = waveinfo.filename.toStdString();
//            const char *c_filestr = s.c_str();

            stat(waveinfo.filename.toUtf8().data(), &info);
            filesize = info.st_size;
            qDebug("file name:%s,size:%d,need size:%d",waveinfo.filename.toUtf8().data(),filesize,waveinfo.len*32);
            waveinfo.fd = fopen(waveinfo.filename.toUtf8().data(), "rb");
//            int fd = fileno(waveinfo.fd);  // 获取文件描述符
//            fsync(fd);
//            stat(waveinfo.filename.toUtf8().data(), &info);
//            filesize = info.st_size;
//            qDebug("after file name:%s,size:%d,need size:%d",waveinfo.filename.toUtf8().data(),filesize,waveinfo.len*32);
            transcount = (waveinfo.rate+2559)/2560;
            int size = m_dma_info->params.size*transcount;
            int midchnlen = 2048*transcount;
            qDebug("filesize:%d,transcount:%d,size:%d,midchnlen:%d",filesize,transcount,size,midchnlen);

            for(int k=0;k<waveinfo.count;k++)
            {
                //qDebug("start:%d,end:%d,need:%d,real:%f",waveinfo.starttime,waveinfo.endtime,\
                       waveinfo.needtime,waveinfo.realtimelong);
                if(waveinfo.needtime<waveinfo.endtime)
                {
                    if(fileEnd == 0)
                    {
                        if(waveinfo.needtime<waveinfo.starttime)
                        {
                            pos = 0;
                            realpos = 0;
                        }
                        else
                        {
                            pos = ((double)waveinfo.needtime-waveinfo.starttime)/waveinfo.realtimelong;
                            if(filesize*(1-pos)<size)
                            {
                                fileEnd++;
                                if(filesize<size)
                                    realpos = 0;
                                else
                                    realpos=filesize-size;
                            }
                            else
                                realpos = (int)(filesize*pos/m_dma_info->params.size)*m_dma_info->params.size;
                        }
                        if(fileEnd < 2)
                        {
                            //qDebug("===read pos:%d,len:%d",realpos,size);
                            fseek(waveinfo.fd, realpos, SEEK_SET);
                            int addr = fread(content, 1, size, waveinfo.fd);
                            //qDebug("read addr size:%d",addr);
                        }
                    }
                    //qDebug("pos:%f,realpos:%d,size:%d,rate:%d,fileEnd:%d",pos,realpos,size,waveinfo.rate,fileEnd);
                    for(int i=0;i<IEPECOUNT;i++)
                    {
                        QJsonObject obj;
                        obj.insert("ChNo", i);
                        obj.insert("ChType", 0);

                        obj.insert("LinkStatus", m_dma_info->link[i]);
                        //obj.insert("LinkStatus", 1);
                        QJsonArray timearray;
                        QDateTime dateTimeFromSec = QDateTime::fromSecsSinceEpoch(waveinfo.needtime);
                        QString isoFormat = dateTimeFromSec.toString("yyyy-MM-dd'T'hh:mm:ss");
                        timearray.append(isoFormat);
                        obj.insert("Time", timearray);
                        QJsonArray array;
                        if(fileEnd < 2)
                        {
                            for(int j=0;j<transcount;j++)
                            {
                                //qDebug("src pos:%d,dest pos:%d",midlen*j+2048*i,2048*j);
                                memcpy(contentchn+2048*j,content+midlen*j+2048*i,8192);
                            }
                            cut = 0;
                            for(int h=0;h<2048/*downsamplelen*/;h++)
                            {
                                cut += contentchnf[h];//downsampledata[h];
                            }
                            if(waveinfo.rate!=2560)
                            filterlen = sliding_window_filter(contentchn, contentchnf, midchnlen);
                            else
                                memcpy(contentchnf,contentchn,8192);
                            //downsamplelen = downsample_by_freq(contentchnf, midchnlen, waveinfo.rate, downsampledata, 2560,0);

                            //qDebug("filterlen:%d,downsamplelen:%d,cut:%d",filterlen,downsamplelen,cut / 2048);
                            cut = 0;
                            for(int h=0;h<2048/*downsamplelen*/;h++)
                            {
                                cut += contentchnf[h];//downsampledata[h];
                            }
                            cut = cut / 2048;//downsamplelen;
                            for(int h=0;h<2048/*downsamplelen*/;h++)
                            {
                                m_ADDataT->data[h] = (double)(/*downsampledata*/contentchnf[h]-cut)*0.00000048828125/0.1/0.249*9.8;
                            }
//                            double shift = displacement(m_ADData, waveinfo.rate, 2, 10, 1000, 1000000, 10);
                            IntegralC(m_ADDataT, /*2560*/waveinfo.rate, 1/**/, 10, 1000, m_FFTDataT);
                            for(int h=0;h<2048/*downsamplelen*/;h++)
                            {
                                sum += m_FFTDataT->data[h] * m_FFTDataT->data[h];
                            }
                            sum/=(2048/*downsamplelen*/);
                            speed[i] = sqrt(sum);
                            suma =0;
                            for(int k=0;k<2048/*downsamplelen*/;k++)
                            {
                                suma += m_ADDataT->data[k] * m_ADDataT->data[k];
                            }
                            suma/=2048/*downsamplelen*/;
                            acceleration[i]= sqrt(suma);
                        }
                        //qDebug("***************channel:%d,samplerate:%d,cut:%f,acceleration:%f speed value:%f\n",i,waveinfo.rate,cut,sqrt(suma), speed);
                        QJsonObject LFSContent;
                        LFSContent.insert("Dir", 1);
                        LFSContent.insert("Code", 101);
                        QJsonArray LFAarray;
                        LFAarray.append(acceleration[i]);
                        LFSContent.insert("Values", LFAarray);
                        array.append(LFSContent);

                        QJsonObject TempContent;
                        TempContent.insert("Dir", 1);
                        TempContent.insert("Code", 100);
                        QJsonArray Temparray;
                        Temparray.append(m_dma_info->temp[i]);
//                        qDebug("i:%d,temp:%f",i,m_dma_info->temp[i]);
                        TempContent.insert("Values", Temparray);
//                        qDebug() << "Raw JSON value:" << Temparray.at(0).toDouble();
                        array.append(TempContent);

                        QJsonObject speedContent;
                        speedContent.insert("Dir", 1);
                        speedContent.insert("Code", 107);
                        QJsonArray speedAarray;
                        speedAarray.append(speed[i]*1000);
                        speedContent.insert("Values", speedAarray);
                        array.append(speedContent);

                        if(m_dma_info->params.accetype == 0)
                        {
                            if(i<16)
                            {
                                memcpy((unsigned short*)&m_ModbusData->acceleration1+3*i,&acceleration[i],4);
                            }
                            else if(i<24)
                            {
                                memcpy((unsigned short*)&m_ModbusData->acceleration17+3*(i-16),&acceleration[i],4);
                            }
                        }
                        else if(m_dma_info->params.accetype == 2)
                        {
                            float lspeed = speed[i]*1000;
                            if(i<16)
                            {
                                memcpy((unsigned short*)&m_ModbusData->acceleration1+3*i,&lspeed,4);
                            }
                            else if(i<24)
                            {
                                memcpy((unsigned short*)&m_ModbusData->acceleration17+3*(i-16),&lspeed,4);
                            }
                        }
                        if(i<16)
                        {
                            unsigned short temp = m_dma_info->temp[i];
                            memcpy((unsigned short*)&m_ModbusData->temp1+3*i,&temp,2);
                        }
                        else if(i<24)
                        {
                            unsigned short temp = m_dma_info->temp[i];
                            memcpy((unsigned short*)&m_ModbusData->temp17+3*(i-16),&temp,2);
                        }

                        if(fileEnd < 2)
                        {
                            cut = 0;
                            for(int j=0;j<2048;j++)
                            {
                                cut += contentchn[j];
                            }
                            cut = cut / 2048;

                            if(m_dma_info->audioCapFlag)
                            {
                                QVector<double> audioData;//(m_ADData->data, m_ADData->data + 2048);
                                for(int h=0;h<2048;h++)
                                {
                                    double mid = (double)(contentchn[h]-cut)*0.00000048828125/0.249*18.58736;
                                    //mid = 20.0 * log10(mid / 20e-6);
                                    audioData.append(mid);
                                }
                                m_results[1] = m_algorithms[2]->processData(audioData);
                            }

    //                        for(int j=0;j<2048;j++)
    //                        {
    //                            m_ADDataT->data[j] = (double)(contentchn[j]-cut)*0.00000048828125/0.1/0.249*9.8;
    //                        }
                            suma =0;
                            double mid = 0;
                            for(int k=0;k<2048;k++)
                            {
                                mid = (double)(contentchn[k]-cut)*0.00000048828125/0.1/0.249*9.8;
                                suma += mid * mid;
                            }
                            suma/=2048;
                            accelerationh[i]= sqrt(suma);
                        }
                        QJsonObject HIContent;
                        HIContent.insert("Dir", 1);
                        HIContent.insert("Code", 112);
                        QJsonArray HIAarray;
                        HIAarray.append(accelerationh[i]);
                        HIContent.insert("Values", HIAarray);
                        array.append(HIContent);

                        if(m_dma_info->audioCapFlag)
                        {
                            QJsonObject AudioContent;
                            AudioContent.insert("Dir", 1);
                            AudioContent.insert("Code", 124);
                            QJsonArray AudioAarray;
                            AudioAarray.append(m_results[1].currentDBA);
                            AudioContent.insert("Values", AudioAarray);
                            array.append(AudioContent);
                        }

                        obj.insert("Content", array);
                        m_baseArrayT.append(obj);
//                        QJsonDocument doc(obj);
//                        qDebug() << "====JSON content:" << doc.toJson();
                        if(m_dma_info->params.accetype == 1)
                        {
                            if(i<16)
                            {
                                memcpy((unsigned short*)&m_ModbusData->acceleration1+3*i,&accelerationh[i],4);
                            }
                            else if(i<24)
                            {
                                memcpy((unsigned short*)&m_ModbusData->acceleration17+3*(i-16),&accelerationh[i],4);
                            }
                        }
                    }

                    for(int i=0;i<digitalCount;i++)
                    {
                        QJsonObject obj;
                        obj.insert("ChNo", i);
                        obj.insert("ChType", 2);
                        QJsonArray timearray;
                        QDateTime dateTimeFromSec = QDateTime::fromSecsSinceEpoch(waveinfo.needtime);
                        QString isoFormat = dateTimeFromSec.toString("yyyy-MM-dd'T'hh:mm:ss");
                        timearray.append(isoFormat);
                        obj.insert("Time", timearray);

                        QJsonArray array;
                        QJsonObject ANContent;
                        ANContent.insert("Dir", 1);
                        if(i<4)
                        ANContent.insert("Code", 300);
                        else
                        ANContent.insert("Code", 306);
                        QJsonArray LFAarray;
                        LFAarray.append(m_dma_info->ansig[i]);
                        ANContent.insert("Values", LFAarray);
                        array.append(ANContent);

                        obj.insert("Content", array);
                        m_baseArrayT.append(obj);
                        memcpy((float*)&m_ModbusData->vol1+i,&m_dma_info->ansig[i],4);
                    }

                    for(int i=0;i<5;i++)
                    {
                        QJsonObject obj;
                        obj.insert("ChNo", i);
                        obj.insert("ChType", 6);
                        QJsonArray timearray;
                        QDateTime dateTimeFromSec = QDateTime::fromSecsSinceEpoch(m_dma_info->checktime);
                        QString isoFormat = dateTimeFromSec.toString("yyyy-MM-dd'T'hh:mm:ss");
                        timearray.append(isoFormat);
                        obj.insert("Time", timearray);

                        QJsonArray array;
                        QJsonObject PulseContent;
                        PulseContent.insert("Dir", 1);
                        PulseContent.insert("Code", 125);
                        QJsonArray Pulsearray;
                        Pulsearray.append(m_dma_info->pulse[i]);
                        PulseContent.insert("Values", Pulsearray);
                        array.append(PulseContent);

                        obj.insert("Content", array);
                        m_baseArrayT.append(obj);
                    }

//                    start = QDateTime::currentDateTime().toSecsSinceEpoch();
                    int mode;
                    AppConfig::get("Device/update", mode);
                    if((mode>>1)&0x01 == 0x01)
                    {
                        while(m_JSONHandle.get_partation_percent(FREQ_DIR)<0.1)
                            m_JSONHandle.rm_oldest_day_file();
                        //qint64 checktime = QDateTime::currentDateTime().toSecsSinceEpoch();
                        //QString fileName = m_JSONHandle.GetSaveFileNameP(type, 0,m_dma_info->checktime);
                        QString fileName = m_JSONHandle.GetSaveFileNameP(0, 0, waveinfo.needtime);
                        qDebug("save wave file :%s",qPrintable(fileName));
                        m_JSONHandle.saveToJsonFile(m_baseArrayT, fileName);

                        QString result = fileName.section('/', -1);  // -1 表示从右边开始取第一段
                        if (!l_logManager->containsIndexInfo(0)) {
                            qDebug() << "SN" << 0 << "not exists in IndexInfo, adding...";
                            if (l_logManager->addIndexInfo(0)) {
                                qDebug() << "IndexInfo for SN" << 0 << "added successfully";
                            } else {
                                qWarning() << "Failed to add IndexInfo for SN" << 0;
                            }
                            l_logManager->setMaxIndexRecvCount(0, 2);
                        }
                        l_logManager->addIndexRecv(0,result);
                    }
                    m_baseArrayT = QJsonArray();
                    waveinfo.needtime+=m_dma_info->params.index_sample.interval;
//                    end = QDateTime::currentDateTime().toSecsSinceEpoch();
//                    qDebug("save file time cost:%d",end-start);
                }

            }
            fileEnd = 0;
            fclose(waveinfo.fd);
            m_JSONHandle.deleteFile(waveinfo.filename);
        } else {
            fileEnd = 0;
            usleep(500000);
            //qDebug() << "队列为空，无法dequeue";
        }
    }
    free(content);
    free(contentchn);
    free(contentchnf);
    free(downsampledata);
#endif
    return NULL;
}

#if 0
int DmaAndAdHandle::RealtimeHandle(DMAInfo *dma_info)
{
    int IEPECOUNT = 8;
    int mode=0;
    int clean = 0;
    fd_set input;
    int ret = 0;
    data_buf::s_data *p_buf;
    struct input_event input_buf;
    struct timeval timeout;
    QString midtime;
    char type = 0;
    int count = (dma_info->params.high_sample.len+8191)/8192;
    if(dma_info->params.IEPE_count>0&&dma_info->params.IEPE_count<25)
        IEPECOUNT = dma_info->params.IEPE_count;
//    m_dma_info->params.high_sample.rate;
//    m_dma_info->params.IEPE_count;
//    usleep(400000);
//    clean = dma_info->params.high_sample.rate/2048;
//    for(clean;clean>0;clean--)
//    {
//        flush_frame(dma_info);
//    }
    m_baseArray = QJsonArray();
    CleanBufferData();
    while(dma_info->params.realtimeCatch)
    {
        if(dma_info->params.SpeedChangeFlag)
        {

            dma_info->sync_addr[0] = 1;
            m_fpgaI2c.fpga_set_rate(dma_info->spi_hndl, dma_info->params.high_sample.rate);
            dma_info->params.SpeedChangeFlag = 0;
//            clean = (dma_info->params.high_sample.rate+2047)/2048;
            qDebug("pcie speed change :%d,clean:%d",dma_info->params.high_sample.rate,clean);
//            for(clean;clean>0;clean--)
//            {
//                flush_frame(dma_info);
//            }

            if(dma_info->params.high_sample.rate<=5120)
            {
                usleep(200000);
                clean = (dma_info->params.high_sample.rate+2047)/2048*0.5;
            }
            else
            {
                usleep(400000);
                clean = dma_info->params.high_sample.rate/2048;
            }

            for(clean;clean>0;clean--)
            {
                flush_frame(dma_info);
            }

        }
        count = (dma_info->params.high_sample.len+8191)/8192;
        //clean = (dma_info->params.high_sample.rate+2047)/2048;
        //clean = dma_info->params.high_sample.rate/2048;
        //count = clean;
        //qDebug("clean:%d,count:%d,IEPECOUNT:%d",clean,count,IEPECOUNT);
        clean = count;
        QDateTime currentDateTime = QDateTime::currentDateTime();
        midtime = currentDateTime.toString("yyyyMMdd_hhmmsszzz");
        m_dma_info->checktime = currentDateTime.toSecsSinceEpoch();
        m_time = currentDateTime.toString("yyyy-MM-dd'T'hh:mm:ss.zzz");
        int index = 0;
        m_waveinfo.midname = QString("%1%2/%3").arg(FREQ_DIR).arg(SAVE_FOLDER).arg(midtime);
        QString fileName = currentDateTime.toString("yyyyMMdd_hhmmsszzz'BH'");
        m_waveinfo.wavename = QString("%1%2/%3%4").arg(FREQ_DIR).arg(SAVE_FOLDER).arg(fileName).arg(0);
//        m_waveinfo.wavename = m_JSONHandle.GetSaveFileNameP(m_dma_info->waveType, 0, m_dma_info->checktime);
        dma_info->record_len = 0;
        dma_info->sync_addr[0] = 1;

        //while (dma_info->record_len < dma_info->params.high_sample.len)
        while(dma_info->params.realtimeCatch)
        {
            while (1) {
                while (1) {
                    timeout.tv_sec = 15;
                    timeout.tv_usec = 0;
                    FD_ZERO(&input);
                    FD_SET(dma_info->input_fd, &input);
                    ret = select(dma_info->input_fd + 1, &input, NULL, NULL, &timeout);
                    if (ret < 0) {
                        qDebug("pcie select failed errno:%d",errno);
                        if(EINTR == errno)
                        {
                            qDebug("select was interrupted by a signal. Retrying...");
                            continue;
                        }
                        qDebug("pcie select failed\n");
                        return -1;
                    } else if (ret == 0) {
                        qDebug("pcie select timeout\n");
                        continue;
                    } else {
                        break;
                    }
                }

                ret = read(dma_info->input_fd, &input_buf, sizeof(struct input_event));
                if (ret < 0) {
                    return -1;
                } else if (input_buf.type != 0) {
                    break;
                } else {
                }
            }

            p_buf = dma_info->wavebuffer->get_buffer();
            if(p_buf==NULL)
            {
                while(1)
                {
                    qDebug("!!!!!!!!!!!!!!!wave rbuffer is full\n");
                    usleep(50);
                    p_buf = dma_info->wavebuffer->get_buffer();
                    if(p_buf!=NULL)
                        break;
                }

            }
            neon_copy((unsigned char *)p_buf->pdata, (unsigned char *)dma_info->vir_addr, dma_info->params.size);
            dma_info->sync_addr[0] = 1;
            //dma_info->record_len += 8192;
            p_buf->data_len = dma_info->params.size;
            dma_info->wavebuffer->put_data(p_buf);
            m_realstoremutex.lock();
            m_realstorecond.wakeOne();
            m_realstoremutex.unlock();


            for(int j=0;j<IEPECOUNT*2;j++)
            {
                QJsonObject obj;
                obj.insert("Id", 0);
                //qDebug("get len:%d,length:%d,count:%d,all:%d,index:%d",dma_info->record_len,length,count,count*IEPECOUNT*2,index);
                obj.insert("PackCount", count*IEPECOUNT*2);
                obj.insert("PackIndex", index);
                obj.insert("ChNo", 0);
                obj.insert("Dir", 1);
                obj.insert("Code", type);
                obj.insert("Time", m_time);
                obj.insert("PlusLength", 0);
                obj.insert("Freq", static_cast<int>(dma_info->params.high_sample.rate));
                obj.insert("RPM", 0);//TODO :need to judge
                obj.insert("TimeMark", 0);//TODO :need to judge
                obj.insert("Coef", 0.000192175);//TODO :need to judge//
                obj.insert("Src", 0);
                obj.insert("IsSensor", 1);//TODO :need to judge
                obj.insert("zipType", mode);//0就是32位，1就是16位
                QByteArray byteArray(reinterpret_cast<char*>(&r_buffer[1024*j]),4096);
                //qDebug("m_length:%d,len:%d,count:%d",m_length,len,m_count);
                QString content = byteArray.toBase64();
                obj.insert("Content",content);
                m_baseArray.append(obj);
                index++;
            }
            clean--;
            //qDebug("clean:%d,index:%d",clean,index);
            if(clean == 0)
                type = 2;
            else if(clean == count-1)
                type = 0;
            else
                type = 1;
            if(count == 1)
            {
                m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,0);
                m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,2);
            }
            else
            {
                if(type == 2)
                    m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,1);
                m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,type);
            }
            m_baseArray = QJsonArray();
        }
    }
    return 0;
}
#endif

#if 1
int DmaAndAdHandle::RealtimeHandle(DMAInfo *dma_info)
{
    int IEPECOUNT = 8;
    int mode=0;
    int clean = 0;
    fd_set input;
    int ret = 0;
    struct input_event input_buf;
    struct timeval timeout;
    QString midtime;
    char type = 0;
    int count = (dma_info->params.high_sample.len+8191)/8192;
    if(dma_info->params.IEPE_count>0&&dma_info->params.IEPE_count<25)
        IEPECOUNT = dma_info->params.IEPE_count;
//    m_dma_info->params.high_sample.rate;
//    m_dma_info->params.IEPE_count;
//    usleep(400000);
//    clean = dma_info->params.high_sample.rate/2048;
//    for(clean;clean>0;clean--)
//    {
//        flush_frame(dma_info);
//    }
    while(dma_info->params.realtimeCatch)
    {
        if(dma_info->params.SpeedChangeFlag)
        {
            dma_info->sync_addr[0] = 1;
            qDebug("pcie speed change :%d,clean:%d",dma_info->params.high_sample.rate,clean);
            m_fpgaI2c.fpga_set_rate(dma_info->spi_hndl, dma_info->params.high_sample.rate);
            dma_info->params.SpeedChangeFlag = 0;
            if(dma_info->params.high_sample.rate<=5120)
            {
                usleep(200000);
                clean = (dma_info->params.high_sample.rate+2047)/2048*0.5;
            }
            else
            {
                usleep(400000);
                clean = dma_info->params.high_sample.rate/2048;
            }
            for(clean;clean>0;clean--)
            {
                flush_frame(dma_info);
            }
        }
        //clean = dma_info->params.high_sample.rate/2048;
        //clean = (dma_info->params.high_sample.rate+2047)/2048;
        count = (dma_info->params.high_sample.len+8191)/8192;
        clean = count;
        //qDebug("clean:%d,count:%d,IEPECOUNT:%d",clean,count,IEPECOUNT);
        QDateTime currentDateTime = QDateTime::currentDateTime();
        midtime = currentDateTime.toString("yyyyMMdd_hhmmsszzz");
        m_dma_info->checktime = currentDateTime.toSecsSinceEpoch();
        m_time = currentDateTime.toString("yyyy-MM-dd'T'hh:mm:ss.zzz");
        int index = 0;
        while(m_JSONHandle.get_partation_percent(FREQ_DIR)<0.1)
            m_JSONHandle.rm_oldest_day_file();
        m_waveinfo.midname = QString("%1%2/%3").arg(FREQ_DIR).arg(SAVE_FOLDER).arg(midtime);
        QString fileName = currentDateTime.toString("yyyyMMdd_hhmmsszzz'BH'");
        m_waveinfo.wavename = QString("%1%2/%3%4").arg(FREQ_DIR).arg(SAVE_FOLDER).arg(fileName).arg(0);
//        m_waveinfo.wavename = m_JSONHandle.GetSaveFileNameP(m_dma_info->waveType, 0, m_dma_info->checktime);
        dma_info->record_len = 0;
        dma_info->sync_addr[0] = 1;
        //while(clean>0)
        while (dma_info->record_len < dma_info->params.high_sample.len)
        {
            while (1) {
                while (1) {
                    timeout.tv_sec = 15;
                    timeout.tv_usec = 0;
                    FD_ZERO(&input);
                    FD_SET(dma_info->input_fd, &input);
                    ret = select(dma_info->input_fd + 1, &input, NULL, NULL, &timeout);
                    if (ret < 0) {
                        qDebug("pcie select failed errno:%d",errno);
                        if(EINTR == errno)
                        {
                            qDebug("select was interrupted by a signal. Retrying...");
                            continue;
                        }
                        qDebug("pcie select failed\n");
                        return -1;
                    } else if (ret == 0) {
                        qDebug("pcie select timeout\n");
                        continue;
                    } else {
                        break;
                    }
                }

                ret = read(dma_info->input_fd, &input_buf, sizeof(struct input_event));
                if (ret < 0) {
                    return -1;
                } else if (input_buf.type != 0) {
                    break;
                } else {
                }
            }
            neon_copy((unsigned char *)r_buffer, (unsigned char *)dma_info->vir_addr, dma_info->params.size);
            dma_info->sync_addr[0] = 1;
            dma_info->record_len += 8192;
            //dma_info->record_len += dma_info->params.size/32;
            for(int j=0;j<IEPECOUNT*2;j++)
            {
                QJsonObject obj;
                obj.insert("Id", 0);
                //qDebug("get len:%d,length:%d,count:%d,all:%d,index:%d",dma_info->record_len,length,count,count*IEPECOUNT*2,index);
                obj.insert("PackCount", count*IEPECOUNT*2);
                obj.insert("PackIndex", index);
                obj.insert("ChNo", 0);
                obj.insert("Dir", 1);
                obj.insert("Code", type);
                obj.insert("Time", m_time);
                obj.insert("PlusLength", 0);
                obj.insert("Freq", static_cast<int>(dma_info->params.high_sample.rate));
                obj.insert("RPM", 0);//TODO :need to judge
                obj.insert("TimeMark", 0);//TODO :need to judge
                obj.insert("Coef", 0.000192175);//TODO :need to judge//
                obj.insert("Src", 0);
                obj.insert("IsSensor", 1);//TODO :need to judge
                obj.insert("zipType", mode);//0就是32位，1就是16位
                QByteArray byteArray(reinterpret_cast<char*>(&r_buffer[1024*j]),4096);
                //qDebug("m_length:%d,len:%d,count:%d",m_length,len,m_count);
                QString content = byteArray.toBase64();
                obj.insert("Content",content);
                m_baseArray.append(obj);
                index++;
            }
            clean--;
           // qDebug("clean:%d,index:%d",clean,index);
            if(clean == 0)
                type = 2;
            else if(clean == count-1)
                type = 0;
            else
                type = 1;
            if(count == 1)
            {
                m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,0);
                m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,2);
            }
            else
            {
                if(type == 2)
                    m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,1);
                m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,type);
            }
//            if(type == 2)
//                m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,1);
//            m_JSONHandle.saveToJsonFileSplit(m_baseArray, m_waveinfo.wavename,m_waveinfo.midname,type);
            m_baseArray = QJsonArray();
        }
    }
    return 0;
}
#endif

int DmaAndAdHandle::TriaggerHandle(DMAInfo *dma_info, int *triggerflag)
{
    int samplerate;
    int ret = -1;
    qint64      start,end;
    int type=0;
    int length;
    int flag;
    if(!(*triggerflag))
    {
        qDebug("we need to init first data triggertype:%d,collectMode:%d!!!!",dma_info->triggertype,dma_info->triggerlist[0].collectMode);
        if(dma_info->triggertype==1)//high
        {
            if(dma_info->triggerlist[0].collectMode==2)
            {
                m_samplerate=dma_info->params.long_sample.rate;
                m_length = dma_info->params.long_sample.len;
                m_type = 3;
            }
            else
            {
                m_samplerate=dma_info->params.high_sample.rate;
                m_length = dma_info->params.high_sample.len;
                m_type = 1;
            }
        }
        else if(dma_info->triggertype==2)//low
        {
            m_samplerate=dma_info->params.low_sample.rate;
            m_length = dma_info->params.low_sample.len;
            m_type = 2;
        }
        m_fpgaI2c.fpga_set_rate(dma_info->spi_hndl, m_samplerate);

//        if(m_samplerate==2560)
//            usleep(200000);
//        else
//            usleep((double)2048/m_samplerate*1000000);
        usleep(200000);
        int clean =0;

        if(m_samplerate<=5120)
        {
            usleep(200000);
            clean = (m_samplerate+2047)/2048*0.5;
        }
        else
        {
            usleep(400000);
            clean = m_samplerate/2048;
        }
//        usleep(2048/m_samplerate*1000000);
//        int clean = (m_samplerate+2047)/2048/2;
//        if(clean<2)
//            clean = 2;
        for(clean;clean>0;clean--)
        {
            flush_frame(dma_info);
        }
        *triggerflag = 1;
    }
    dma_info->record_len = 0;
    dma_info->sync_addr[0] = 1;
    if(getTriggerData(dma_info))
    {
        dma_info->record_len = 0;
        dma_info->sync_addr[0] = 1;
        ret = getTriggerWaveData(dma_info, m_length, m_samplerate, m_type);
        if(ret <0)
        {
            m_baseArray = QJsonArray();
            return -1;
        }
        else
        {
            start = QDateTime::currentDateTime().toSecsSinceEpoch();
            int mode;
            AppConfig::get("Device/update", mode);
            if((mode>>1)&0x01 == 0x01)
            {
                while(m_JSONHandle.get_partation_percent(FREQ_DIR)<0.1)
                    m_JSONHandle.rm_oldest_day_file();
                qint64 checktime = m_dma_info->checktime;//m_dma_info->startsec[select];
                //qint64 checktime = QDateTime::currentDateTime().toSecsSinceEpoch();
                //QString fileName = m_JSONHandle.GetSaveFileNameP(type, 0,m_dma_info->checktime);
                QString fileName = m_JSONHandle.GetSaveFileNameP(m_type, 0, checktime);
                qDebug("save wave file :%s",qPrintable(fileName));
                m_JSONHandle.saveToJsonFile(m_baseArray, fileName);
            }
            m_baseArray = QJsonArray();
            end = QDateTime::currentDateTime().toSecsSinceEpoch();
            qDebug("save file time cost:%d",end-start);
        }

        if(dma_info->triggerlist[0].collectMode!=2)
        {
            if(dma_info->triggertype==1)
            {
                samplerate=dma_info->params.low_sample.rate;
                length = dma_info->params.low_sample.len;
                type = 2;
            }
            else if(dma_info->triggertype==2)
            {
                samplerate=dma_info->params.high_sample.rate;
                length = dma_info->params.high_sample.len;
                type = 1;
            }
            m_fpgaI2c.fpga_set_rate(dma_info->spi_hndl, samplerate);

//            usleep(200000);
//            int clean =0;
//            if(m_samplerate<=5120)
//                clean = (m_samplerate+2047)/2048*0.5;
//            else
//                clean = m_samplerate/2048;
            int clean =0;
            if(m_samplerate<=5120)
            {
                usleep(200000);
                clean = (m_samplerate+2047)/2048*0.5;
            }
            else
            {
                usleep(400000);
                clean = m_samplerate/2048;
            }

            for(clean;clean>0;clean--)
            {
                flush_frame(dma_info);
            }
            dma_info->record_len = 0;
            dma_info->sync_addr[0] = 1;
            ret = getTriggerWaveData(dma_info, length, samplerate, type);
            m_fpgaI2c.fpga_set_rate(dma_info->spi_hndl, m_samplerate);
            usleep(2048/m_samplerate*1000000);
            clean = (m_samplerate+2047)/2048/2;
            if(clean<2)
                clean = 2;
            for(clean;clean>0;clean--)
            {
                flush_frame(dma_info);
            }
            if(ret <0)
            {
                m_baseArray = QJsonArray();
                return -1;
            }
            else
            {
                start = QDateTime::currentDateTime().toSecsSinceEpoch();
                int mode;
                AppConfig::get("Device/update", mode);
                if((mode>>1)&0x01 == 0x01)
                {
                    while(m_JSONHandle.get_partation_percent(FREQ_DIR)<0.1)
                        m_JSONHandle.rm_oldest_day_file();
                    qint64 checktime = m_dma_info->checktime;//m_dma_info->startsec[select];
                    //qint64 checktime = QDateTime::currentDateTime().toSecsSinceEpoch();
                    //QString fileName = m_JSONHandle.GetSaveFileNameP(type, 0,m_dma_info->checktime);
                    QString fileName = m_JSONHandle.GetSaveFileNameP(type, 0, checktime);
                    qDebug("save wave file :%s",qPrintable(fileName));
                    m_JSONHandle.saveToJsonFile(m_baseArray, fileName);
                }
                m_baseArray = QJsonArray();
                end = QDateTime::currentDateTime().toSecsSinceEpoch();
                qDebug("save file time cost:%d",end-start);
            }
        }
        //saveTriggerIndex();
        //m_dma_info->lasttriggertime = m_dma_info->checktime;
    }
    return 0;
}

int DmaAndAdHandle::TDMHandle(DMAInfo *dma_info, int *triggerflag)
{
    int ret = 0;
    fd_set input;
    int index =0;
    QString midtime;
    data_buf::s_data *p_buf;
   // char record_name[60];
    //int count = length/8192;
    struct input_event input_buf;
    struct timeval timeout;
    int IEPECOUNT = 8;
    int mode=0;
    int samplerate;
    //int ret = -1;
    qint64      start,end;
    int type=0;
    int length;
    int flag;
    if(!(*triggerflag))
    {
        qDebug("we need to init first data triggertype:%d,collectMode:%d!!!!",dma_info->triggertype,dma_info->triggerlist[0].collectMode);
        m_samplerate=25600;
        m_length = 2*25600*4;
        m_fpgaI2c.fpga_set_rate(dma_info->spi_hndl, m_samplerate);
        usleep(200000);
        int clean =0;
        CleanBufferData();
        if(m_samplerate<=5120)
        {
            usleep(200000);
            clean = (m_samplerate+2047)/2048*0.5;
        }
        else
        {
            usleep(400000);
            clean = m_samplerate/2048;
        }
        for(clean;clean>0;clean--)
        {
            flush_frame(dma_info);
        }
        *triggerflag = 1;
    }
    while(1)
    {
        dma_info->record_len = 0;
        dma_info->sync_addr[0] = 1;
        while (dma_info->record_len < length) {
            while (1) {
                while (1) {
                    timeout.tv_sec = 15;
                    timeout.tv_usec = 0;
                    FD_ZERO(&input);
                    FD_SET(dma_info->input_fd, &input);
                    ret = select(dma_info->input_fd + 1, &input, NULL, NULL, &timeout);
                    if (ret < 0) {
                        qDebug("pcie select failed errno:%d",errno);
                        if(EINTR == errno)
                        {
                            qDebug("select was interrupted by a signal. Retrying...");
                            continue;
                        }
                        qDebug("pcie select failed\n");
                        return -1;
                    } else if (ret == 0) {
                        qDebug("pcie select timeout\n");
                        continue;
                    } else {
                        break;
                    }
                }
                ret = read(dma_info->input_fd, &input_buf, sizeof(struct input_event));
                if (ret < 0) {
                    return -1;
                } else if (input_buf.type != 0) {
                    break;
                } else {
                }
            }
            p_buf = dma_info->wavebuffer->get_buffer();
            qint64 time_catch = QDateTime::currentSecsSinceEpoch();
            //p_buf->time_stamp = QDateTime::currentSecsSinceEpoch();//QDateTime::currentDateTime().toSecsSinceEpoch();
            if(p_buf==NULL)
            {
                while(1)
                {
                    qDebug("!!!!!!!!!!!!!!!wave rbuffer is full\n");
                    usleep(50);
                    p_buf = dma_info->wavebuffer->get_buffer();
                    if(p_buf!=NULL)
                        break;
                }

            }
            neon_copy((unsigned char *)p_buf->pdata, (unsigned char *)dma_info->vir_addr, dma_info->params.size);
            dma_info->sync_addr[0] = 1;
            dma_info->record_len += dma_info->params.size/32;
            p_buf->data_len = dma_info->params.size;
            dma_info->wavebuffer->put_data(p_buf,&time_catch);
            m_storemutex.lock();
            m_storecond.wakeOne();
            m_storemutex.unlock();
        }
    }
    return 0;
}


int DmaAndAdHandle::saveTriggerIndex()
{
    int IEPECOUNT = 8;
    if(m_dma_info->params.IEPE_count>0&&m_dma_info->params.IEPE_count<25)
        IEPECOUNT = m_dma_info->params.IEPE_count;
    qDebug("===saveTriggerIndex");
    //for(int j = 0; j < m_triggerArray.count(); j++)
    for(int i = 0; i < IEPECOUNT; i++)
    {
        QJsonArray array;
        //int i = m_triggerArray.at(j).toInt();
        QJsonObject obj;
        obj.insert("ChNo", i);
        obj.insert("ChType", 0);

        obj.insert("LinkStatus", m_dma_info->link[i]);
        TriggerDateGroup middata[20];
        int size;
        m_triggerRingBuffer.get_group_data(m_BufferManager, i, middata, &size);

        QJsonArray timearray;
        QJsonArray LFAarray;
        for(int k =0; k < size; k++)
        {
            QDateTime dateTimeFromSec = QDateTime::fromSecsSinceEpoch(middata[k].time);
            QString isoFormat = dateTimeFromSec.toString("yyyy-MM-dd'T'hh:mm:ss");
            timearray.append(isoFormat);
            LFAarray.append(middata[k].data);
        }
        obj.insert("Time", timearray);

        QJsonObject LFSContent;
        LFSContent.insert("Dir", 1);
        if(m_dma_info->triggertype==1)
        LFSContent.insert("Code", 112);
        else if(m_dma_info->triggertype==2)
        LFSContent.insert("Code", 101);

        LFSContent.insert("Values", LFAarray);
        array.append(LFSContent);
        obj.insert("Content", array);
        m_baseArray.append(obj);
    }
    int mode;
    AppConfig::get("Device/update", mode);
    if((mode>>1)&0x01 == 0x01)
    {
        while(m_JSONHandle.get_partation_percent(FREQ_DIR)<0.1)
            m_JSONHandle.rm_oldest_day_file();
        qint64 checktime = m_dma_info->checktime;//m_dma_info->startsec[select];
        QString fileName = m_JSONHandle.GetSaveFileNameP(0, 0, checktime);
        qDebug("save index file2 :%s",qPrintable(fileName));
        m_JSONHandle.saveToJsonFile(m_baseArray, fileName);
    }
    m_baseArray = QJsonArray();
    return 0;
}

int DmaAndAdHandle::DmaHandle()
{
    // 初始化PCIE设备
//    qint64 startsec[4]= {0};
    DMASetupParams dma_setup_params;
    unsigned int dev_addr = 0;
    int status = 0;
    int catchflag = 0;
    int triggerflag = 0;
    int ret = -1, i = 0;
    //struct input_event input_buf;
    //struct timeval start, end, time_diff;
    //fd_set input;
    //struct timeval timeout;
    qint64      midtime;
    qint64      start,end;

    set_sche();
    /* Setup DMA */
    dma_setup_params.dev_phy_addr           = m_dma_info->params.address;
    dma_setup_params.transfer_total_size    = m_dma_info->params.size;
    dma_setup_params.transfer_single_size   = m_dma_info->params.size;
    /* 0: write, 1: read */
    dma_setup_params.transfer_direction     = 1;
    dev_addr = ioctl(m_dma_info->dma_fd, DMA_MEMCPY_SETUP, &dma_setup_params);
    if (dev_addr == 0) {
        qDebug("can't get device addr: 0x%x\n", dev_addr);
        return -1;
    }

    /* Start DMA */
    ret = ioctl(m_dma_info->dma_fd, DMA_MEMCPY_START, 0);
    if (ret != 0) {
        return -1;
    }

    m_dma_info->vir_addr = (uint16_t*)mmap(NULL, m_dma_info->params.size, PROT_READ | PROT_WRITE, MAP_SHARED, m_dma_info->dma_fd, 0);
    if (m_dma_info->vir_addr == MAP_FAILED) {
        qDebug("mmap failed\n");
        return -1;
    }
    m_dma_info->checktime = QDateTime::currentDateTime().toSecsSinceEpoch();
//    m_dma_info->startsec[0]=m_dma_info->params.index_sample.interval+m_dma_info->checktime;
//    m_dma_info->startsec[1]=m_dma_info->params.low_sample.interval+m_dma_info->checktime;
//    m_dma_info->startsec[2]=m_dma_info->params.high_sample.interval+m_dma_info->checktime;
//    m_dma_info->startsec[3]=m_dma_info->params.long_sample.interval+m_dma_info->checktime;

    m_dma_info->startsec[0]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.index_sample.interval) + m_dma_info->params.index_sample.interval;
    m_dma_info->startsec[1]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.low_sample.interval) + m_dma_info->params.low_sample.interval;
    m_dma_info->startsec[2]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.high_sample.interval) + m_dma_info->params.high_sample.interval;
    m_dma_info->startsec[3]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.long_sample.interval) + m_dma_info->params.long_sample.interval;

    m_dma_info->triggertime = m_dma_info->checktime+1;
    memset(m_dma_info->lasttriggertime,0,sizeof(m_dma_info->lasttriggertime));
    //m_dma_info->lasttriggertime = 0;
    qDebug("index perid:%lld,%lld,%lld,%lld",m_dma_info->startsec[0],m_dma_info->startsec[1],m_dma_info->startsec[2],m_dma_info->startsec[3]);
    qDebug("interval:%d,%d,%d,%d",m_dma_info->params.index_sample.interval,m_dma_info->params.low_sample.interval\
           ,m_dma_info->params.high_sample.interval,m_dma_info->params.long_sample.interval);
    m_dma_info->sync_addr[0] = 1;
    if (0 != pthread_create(&m_waveStore_thread, NULL, DmaAndAdHandle::WaveStore_thread_entry_wrapper, this)) {
        qDebug("m_blsend_thread create fail!\r\n");
    }
    while (1) {
        midtime = QDateTime::currentDateTime().toSecsSinceEpoch();
        qint64 diff = abs(midtime-m_dma_info->checktime);
        m_dma_info->checktime = midtime;
        if(diff>200)
        {
            qDebug("=======time change too large need to change!!!!"); 
            midtime = QDateTime::currentDateTime().toSecsSinceEpoch();
            m_dma_info->checktime = midtime;
            m_dma_info->triggertime = m_dma_info->checktime+1;
            for(int i=0;i<24;i++)
                m_dma_info->lasttriggertime[i] = 0;
            m_dma_info->startsec[0]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.index_sample.interval) + m_dma_info->params.index_sample.interval;
            m_dma_info->startsec[1]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.low_sample.interval) + m_dma_info->params.low_sample.interval;
            m_dma_info->startsec[2]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.high_sample.interval) + m_dma_info->params.high_sample.interval;
            m_dma_info->startsec[3]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.long_sample.interval) + m_dma_info->params.long_sample.interval;
//            m_dma_info->startsec[0]=m_dma_info->params.index_sample.interval+m_dma_info->checktime;
//            m_dma_info->startsec[1]=m_dma_info->params.low_sample.interval+m_dma_info->checktime;
//            m_dma_info->startsec[2]=m_dma_info->params.high_sample.interval+m_dma_info->checktime;
//            m_dma_info->startsec[3]=m_dma_info->params.long_sample.interval+m_dma_info->checktime;
            qDebug("index perid:%lld,%lld,%lld,%lld",m_dma_info->startsec[0],m_dma_info->startsec[1],m_dma_info->startsec[2],m_dma_info->startsec[3]);
            qDebug("interval:%d,%d,%d,%d",m_dma_info->params.index_sample.interval,m_dma_info->params.low_sample.interval\
                   ,m_dma_info->params.high_sample.interval,m_dma_info->params.long_sample.interval);
        }
        if(m_dma_info->changeflag)
        {
            qDebug("=======set web param change need to change!!!!");
            midtime = QDateTime::currentDateTime().toSecsSinceEpoch();
            m_dma_info->checktime = midtime;
            m_dma_info->triggertime = m_dma_info->checktime+1;
            for(int i=0;i<24;i++)
                m_dma_info->lasttriggertime[i] = 0;
            m_dma_info->startsec[0]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.index_sample.interval) + m_dma_info->params.index_sample.interval;
            m_dma_info->startsec[1]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.low_sample.interval) + m_dma_info->params.low_sample.interval;
            m_dma_info->startsec[2]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.high_sample.interval) + m_dma_info->params.high_sample.interval;
            m_dma_info->startsec[3]=m_dma_info->checktime - (m_dma_info->checktime % m_dma_info->params.long_sample.interval) + m_dma_info->params.long_sample.interval;
//            m_dma_info->startsec[0]=m_dma_info->params.index_sample.interval+m_dma_info->checktime;
//            m_dma_info->startsec[1]=m_dma_info->params.low_sample.interval+m_dma_info->checktime;
//            m_dma_info->startsec[2]=m_dma_info->params.high_sample.interval+m_dma_info->checktime;
//            m_dma_info->startsec[3]=m_dma_info->params.long_sample.interval+m_dma_info->checktime;
            qDebug("index perid:%lld,%lld,%lld,%lld",m_dma_info->startsec[0],m_dma_info->startsec[1],m_dma_info->startsec[2],m_dma_info->startsec[3]);
            qDebug("interval:%d,%d,%d,%d",m_dma_info->params.index_sample.interval,m_dma_info->params.low_sample.interval\
                   ,m_dma_info->params.high_sample.interval,m_dma_info->params.long_sample.interval);
            m_dma_info->changeflag = false;
            triggerflag = 0;
        }
        if(m_dma_info->acq_mode==4)
        {
            //m_dma_info->params.SpeedChangeFlag = 1;
            m_dma_info->waveType = 1;
            RealtimeHandle(m_dma_info);
        }
        else if(m_dma_info->acq_mode==3 && m_dma_info->triggerinit)
        {
            //qDebug("trigger time:%lld,check time:%lld",m_dma_info->triggertime,m_dma_info->checktime);
            if(m_dma_info->triggertime<=m_dma_info->checktime)
            {
                m_dma_info->triggertime = m_dma_info->checktime + 1;
                TriaggerHandle(m_dma_info,&triggerflag);
            }
        }
        else
        {
            for(i=0;i<4;i++)
            {
                //qDebug("i addr: %p, value: %d", (void*)&i, i);
    //            qDebug("i:%d,sec:%lld,time:%lld",i,m_dma_info->startsec[i],m_dma_info->checktime);
    #if 1
                if(m_dma_info->startsec[i]<=m_dma_info->checktime)
                {
                    uint32_t now = i==0? m_dma_info->params.index_sample.interval:\
                                 i==1? m_dma_info->params.high_sample.interval:\
                                 i==2? m_dma_info->params.low_sample.interval:\
                                 m_dma_info->params.long_sample.interval;
                    //startsec[i] = m_dma_info->checktime+now;//low_sample
                    //m_dma_info->startsec[i] = m_dma_info->startsec[i]+now;//low_sample
                    TFreqDetSample *pSample = i==0? &m_dma_info->params.index_sample:\
                                              i==1? &m_dma_info->params.high_sample:\
                                              i==2? &m_dma_info->params.low_sample:\
                                              &m_dma_info->params.long_sample;
                    qDebug("Sampling with method %d (Interval: %d) len:%d at time %lld,now:%d\n", i, pSample->interval,pSample->len, m_dma_info->checktime,now);
                    start = QDateTime::currentDateTime().toSecsSinceEpoch();
                    m_waveinfo.starttime = start;
                    pcie_cap_one_frame(m_dma_info, pSample, i);
                    m_dma_info->startsec[i] = m_dma_info->checktime + now;//m_dma_info->startsec[i]+now;//low_sample
                    end = QDateTime::currentDateTime().toSecsSinceEpoch();
                    m_waveinfo.endtime = end;
                    m_waveinfo.realtimelong = (float)pSample->len/4/pSample->rate;

                    m_waveinfo.len = pSample->len;
                    m_waveinfo.rate = pSample->rate;
                    qDebug("rate:%d,len:%d,real:%f",m_waveinfo.rate,m_waveinfo.len,m_waveinfo.realtimelong);
                    #ifdef WAVETRANS
                    qDebug("start:%d,end:%d,index:%d",start,end,m_dma_info->startsec[0]);
                    if(m_waveinfo.endtime > m_dma_info->startsec[0] && i>0)
                    {
                        m_waveinfo.count = (m_waveinfo.endtime-m_dma_info->startsec[0]+m_dma_info->params.index_sample.interval-1)/m_dma_info->params.index_sample.interval;
                        m_waveinfo.needtime = m_dma_info->startsec[0];
                        m_dma_info->startsec[0] +=m_waveinfo.count*m_dma_info->params.index_sample.interval;
                        qDebug("===add trans time:%d,count:%d,needtime:%d,newindex:%d",end,m_waveinfo.count,m_waveinfo.needtime,m_dma_info->startsec[0]);
                        m_wavegroupQueue.enqueue(m_waveinfo);
                        if(!m_start)
                        {
                            m_start = 1;
                            if (0 != pthread_create(&m_wavetoindex_thread, NULL, DmaAndAdHandle::WavetoIndex_thread_entry_wrapper, this)) {
                                qDebug("m_blsend_thread create fail!\r\n");
                            }
                        }

                    }
                    else
                    {
                        if(i>0)
                            m_JSONHandle.deleteFile(m_waveinfo.filename);
                    }
                    #endif
                    qDebug("pcie get time cost:%d",end-start);

                    catchflag = 1;
                }
    #endif
            }
        }

        if(catchflag == 0)
            usleep(100000);
        else
            catchflag = 0;
        //QThread::sleep(1);
        //struct timespec sleep_time = {.tv_sec = 1,.tv_nsec = 0};
        //nanosleep(&sleep_time, NULL);
    }

    if(m_start)
    {
        m_start = 0;
        pthread_join(m_wavetoindex_thread, NULL);
    }

    /* Shutdown DMA transfer */
    ret = ioctl(m_dma_info->dma_fd, DMA_MEMCPY_SHUTDOWN, 0);
    if (ret < 0) {
        status = -1;
    }

    munmap(m_dma_info->vir_addr, m_dma_info->params.size);

    return 0;
}
