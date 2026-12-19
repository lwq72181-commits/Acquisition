#ifndef ACQUISITIONTYPE_H
#define ACQUISITIONTYPE_H
#include <QString>
#include <QStringList>
#include <vector>
#include <QList>
#include <stdio.h>
#include <stddef.h>
#include "ring_buffer.h"

struct TriggerLimitPara//触发⻔限
{
    QList<int> Channels;//通道集合（这些通道同步触发,多设备不同参数）
    float AccLimit;//加速度⻔限值
    float VerLimit;//速度⻔限值
    float RpmLimit;//转速⻔限值
    float ShockLimit;//冲击⻔限值
};

struct TriggerPara//触发采集参数
{
    int Freq;//分析频率(HZ)
    int Length;//采集⻓度
    int TriggerGroup;//触发采集组数
    int TriggerType;//触发类型 1-加速度；2-速度；3-转速 4-加速度\转速；5-速度\转速；
    QList<TriggerLimitPara> TriggerLimitList;//触发⻔限列表
};

struct RtuChannelPara//Rtu通道参数
{
    int ChNo;//Rtu通道号
    int RTUDeviceAdd;//设备地址
    int FunCode;//功能码
    int RegAddr;//寄存器起始地址
    int DataLength;//数据⻓度
    int DevId;//设备id

};

struct SpeedChannelPara//转速通道参数
{
    int ChNo;//转速通道号
    int TriggerCount;//每圈触发数
    int DevId;//设备id
};

struct TechChannelPara//⼯艺通道参数
{
    int ChNo;//⼯艺通道号
    float SensCoef;//灵敏度系数
    float Amendment;//修正项
    int DevId;//设备id
};

struct LimitPara //报警⻔限参数
{
    int Code;//指标类型（100-温度101-低频总值107-速度总值112-⾼频总值）
    int Level;//报警等级
    int Limit;//报警⻔限
    int Dir;//⽅向（0-单轴；1-Z轴；2-X轴；3-Y轴）
};

struct VibPara //振动采集参数
{
    int Code;//采集定义编码0-⾳频波形；1-⻓波形；11-⾼频波形；12-低频波形；15-速度波形
    int LowFreq;//下限分析频率（HZ）
    int HighFreq;//上限分析频率（HZ）-该频率⽤于采集
    int Length;//采集⻓度
    int PlusLength;//附加⻓度
    QString Unit;//⼯程单位（m/s^2）
    int Dir;//⽅向（0-单轴；1-Z轴；2-X轴；3-Y轴
};

struct VibChannalPara//振动通道
{
    int ChNo;//振动通道号
    int SpeedNo;//转速通道号（振动关联转速）有线
    int SensType;//传感器类型（0-加速度； 1-位移）
    float SensCoef;//灵敏度系数（有线）
    int CnstCurSrcState;//控制恒流源状态（0-关闭；1-打开）（有线）
    QList<VibPara> VibParaList;
    //VibPara *VibParaList;//振动采集参数列表
    QList<LimitPara> LimitParaList;
    //LimitPara *LimitParaList;//报警⻔限参数（如果不涉及报警加采可传空数组）
    int DevId;//设备id（有线）
    int IsTem;//是否测温（0 --不测温 1--测温）
    float SpeedDiffRate;//转差率 （⽤于磁⼒计计算转频使⽤）
    int PolePairsNum;//极对数（⽤于磁⼒计计算转频使⽤）
};

struct CollectPara//采集参数
{
    QList<VibChannalPara> VibChannelList;
   // VibChannalPara *VibChannelList;//振动/⾳频通道列表
    QList<TechChannelPara> TechChannelList;
    //TechChannelPara *TechChannelList;//⼯艺通道列表（有线）
    QList<SpeedChannelPara> SpeedChannelList;
    //SpeedChannelPara *SpeedChannelList;//转速通道列表（有线）
    QList<RtuChannelPara> RtuChannelList;
    //RtuChannelPara *RtuChannelList;//Modbus Rtu通道列表
    QList<TriggerPara> TriggerList;
    //TriggerPara *TriggerList;//触发采集参数列表（有线）
    QString Topic;
    pthread_mutex_t mutex;//
    pthread_cond_t cond;//
    pthread_mutex_t mutexwork;//
    pthread_cond_t condwork;//
    pthread_mutex_t mutexsend;//
    pthread_cond_t condsend;//
    QList<int> reupload;
    int topicStatus;
    int waverecved;
    int condition;//
    int conditionwork;
    int conditionsend;
    int initFalg;
    int messageid;
    int sendlen;
    int loop;
    int sendflag;
    int updateflag;
    bool IsResume;
    std::atomic_bool mqttopen;
};


struct FRESysParam//策略参数
{
    int IndexPeriod;//指标间隔(s)
    int WavePeriod;//波形间隔(s)
    int LongWavePeriod;//⻓波形间隔(s)
    int ZigbeeDB;
    int CollectType;//采集类型(1-定时，2-连续) 仅⽀持有线
    int OutType485;//485输出类型（0-⾼频；1-低频；2速度）
    int TechPeriod;//⼯艺数据采集间隔（单位：s）
    int RpmPeriod; //转速数据采集间隔（单位：s）
    int RtuPeriod; //Rtu数据轮询间隔（单位：s）
    int UploadPeriod; //数据上传周期（单位：s）
};

struct FREIndexValue
{
    QList<float> HFAcceleration;
    QList<float> LFSquare;
    QList<float> speed;
    QList<float> temp;
    QList<QString> Time;
    int type;
    int chn;
    int count;
};

struct FREWaveValue
{
    int freq;
    int len;
    int maxlen;
    int code;
    QList<int > chn;
    int **data;
    QString time;
};

struct FREUser
{
    QString url;
    QString username;
    QString password;
    QString orgname;
    QString devid;
    int port;
    int ndevid;

    FREUser():
        port(),
        ndevid()
    {
    }

    FREUser(const QString& url, const QString& uname,const QString& password, const QString& orgname,const QString& devid):
        url(url),
        username(uname),
        password(password),
        orgname(orgname),
        devid(devid),
        port(),
        ndevid()
    {
    }
};

#define DMA_MEMCPY_PATH     "/dev/dma_memcpy"

/* commands codes */
#define DMA_MEMCPY_SETUP    0x01000000
#define DMA_MEMCPY_START    0x02000000
#define DMA_MEMCPY_GET_TIME 0x03000000
#define DMA_MEMCPY_SHUTDOWN 0x04000000

#define DEVICE_PATH "/dev/pulse_detector"
struct pulse_pin_count {
    int pin_idx;
    int count;
};

#define PULSE_IOC_MAGIC  'p'
#define PULSE_IOC_START   _IO(PULSE_IOC_MAGIC, 1)
#define PULSE_IOC_STOP    _IO(PULSE_IOC_MAGIC, 2)
#define PULSE_IOC_FLUSH   _IO(PULSE_IOC_MAGIC, 3)
#define PULSE_IOC_GET_PIN_COUNT _IOWR(PULSE_IOC_MAGIC, 4, struct pulse_pin_count)
#define PULSE_IOC_RESET_PIN_COUNT _IOW(PULSE_IOC_MAGIC, 5, int)

struct pulse_event {
    int pin_idx;        /* 哪个引脚触发(0-4) */
    int value;          /* 当前电平值(0或1) */
    int trigger_type;   /* 1=上升沿,2=下降沿,0=其他 */
};



typedef void* AD7606Context;
struct DmaParams {
    uint32_t    address;
    uint32_t    size;
    uint32_t    cycles;
    char        dev[64];
};

//struct DMAInfo {
//    int         dma_fd;
//    int         input_fd;

//    uint16_t    *map_base_addr;
//    void    *vir_addr;

//    DmaParams        params;
//    DMATransferInfo  dma_trans_info;
//};

struct UpdateInfo
{
    QString rkname;
    QString rkmd5code;
    int rksize;
    int rkpkgcount;
    int rkpkgindex;
};

struct HttpUpgradeInfo
{
    QString version;
    QString url;
    QString name;
    QString md5;
    char updateflag;
};

struct _Params {
    char        dev[64];
    uint32_t    speed;
    uint32_t    size;
    uint32_t    cycle;
    uint32_t    mode;
    uint8_t     bits;
    uint16_t    delay;
    uint32_t    protocol;
};

struct CmdLineParams {
    uint32_t    address;
    uint32_t    size;
    char        dev[64];
};

struct TCPParam {
    int index;
    int wave;
    int longwave;
    int condition;
    pthread_mutex_t mutex;//
    pthread_cond_t cond;//
    QList<int > sn;
    QList<QString> name;
    int count;
    int channel;
    int status;
    bool flag;
    bool changed;
};

struct DataPair {
    int name;
    QVector<int> values;
};

struct DMASetupParams {
    unsigned int dev_phy_addr;
    unsigned int dst_phy_addr;
    unsigned int transfer_direction;
    unsigned int transfer_single_size;
    unsigned int transfer_total_size;
};

struct DMATransferInfo {
    float       dma_r_rate;
    float       dma_w_rate;
    float       app_r_rate;
    float       app_w_rate;
    uint32_t    dma_r_cost_time;
    uint32_t    dma_w_cost_time;
    uint32_t    app_r_cost_time;
    uint32_t    app_w_cost_time;
    uint32_t    error_count;
};

struct TFreqDetSample{
    uint32_t type;
    uint32_t rate;
    uint32_t len;
    uint32_t interval;
    uint32_t gain;
    uint32_t offset;
    uint32_t enable;
};

struct FreqDetParams{
    uint32_t    address;
    uint32_t    size;
    TFreqDetSample index_sample;
    TFreqDetSample   low_sample;
    TFreqDetSample  high_sample;
    TFreqDetSample  long_sample;
    uint32_t    filter_mode;
    uint32_t    filter_bw;
    uint32_t    IEPE_count;
    uint32_t    digital_count;
    char        realtimeCatch;
    char        SpeedChangeFlag;
    char        accetype;
    char        blflag;
    char        dev[64];
    char        record_prefix[40];
};

struct TriggerInfo
{
    int chn;
    float threshold;
    uint8_t collectMode;
    uint8_t collectType;
    uint8_t collectDelay;
    uint8_t installationMethod;
};

struct DMAInfo {
    int         dma_fd;
    int         input_fd;
    int         sync_fd;
    char        record_prefix[40];
    FILE        *record_fd[8];
    FILE        *record_fd1;
    char        record_file_name[80];
//    FIFO        *pfifo;
    int         cap_start;
    int         b_start;
    int         record_len;
    int         cnt[4];

    int         spi_hndl;
    char        link[24];
    float       temp[24];
    float       ansig[8];
    //float       triggerAcqValue[24][20];
    float       triggerAcqValue[24];
    float       pulse[5];

    struct ad713x_dev *pAD713xDev[16];
    AD7606Context pAD7606Ctx;
    uint16_t    *map_base_addr;
    uint16_t    *vir_addr;
    uint8_t     *sync_addr;

    FreqDetParams   params;
    int         count;
    int         type;
    int         rate;
    int         mode;
    int         waveType;
    uint8_t     acq_mode;
    uint8_t     sample_already;
   // time_t      current_time;
    int         triggerperiod;
    int         triggertype;
    TriggerInfo triggerlist[24];
    qint64      checktime;
    qint64      triggertime;
    qint64      lasttriggertime[24];
    qint64      startsec[4];
    bool        changeflag;
    bool        triggerinit;
    bool        audioCapFlag;
    bool        acqstatus;
    int         ChDataType[24];
    int         condition;
    uint8_t     time_sec_cnt;
    DMATransferInfo  dma_trans_info;
    pthread_mutex_t modebus_mutex;
    data_buf *rbuffer;
    data_buf *wavebuffer;
};

struct BLindex
{
    char channel;
    char link;
    int time;
    float highacq;
    float lowacq;
    float speed;
    float temp;
};

#define MODBUS_MODE_SEND
//#define GATE_485_SERVER 1
//#define BL_CHIP_TYPE 1
#define WAVETRANS 1
//#define WAVEONLY 1

#define SAVE_FOLDER "data"
#define SAVE_485_FOLDER "uartdata"
#define SAVE_TEST "testdata"
#define FREQ_DIR "/userdata/"
#define MCAST_ADDR "239.1.1.122"
#define CMD_PORT 8888
#define CTL_PORT 10101
#define DMA_BUFFER_SIZE 524288
#define DMA_BLOCK_SIZE 4096//512*8
#define POLYNOMIAL_CRC8 0x8B  // CRC-8 polynomial: x^8 + x^2 + x + 1
#define LOG_PATH "/userdata/etc/sensor_data.json"
#define MAX_BLUETOOTH_LENGTH 150//230
#define TMD_AQUIST_LENGTH 25

enum CheckResult {
    Success,            // IP 可达，端口开放
    PortFiltered,       // IP 可达，但端口无响应（可能被防火墙过滤）
    IpUnreachable       // IP 不通（包括主机离线、网络故障）
};

#define DMA_MEMCPY_PATH     "/dev/dma_memcpy"
#define DMA_SYNC_PATH       "/dev/dma_sync"

/* commands codes */
#define DMA_MEMCPY_SETUP    0x01000000
#define DMA_MEMCPY_START    0x02000000
#define DMA_MEMCPY_GET_TIME 0x03000000
#define DMA_MEMCPY_SHUTDOWN 0x04000000

#define PORT 8123
#define BUFFER_SIZE 1024
#define BACKLOG 5
#define END_OF_FILE_MARK "END_OF_FILE"

#define FPGA_DEVICE "/dev/i2c-0"
#define FPGA_ADDR 0x2A

#define FPGA_TEST_REG       0x01
#define FPGA_SPI_DEVIDX_REG 0x03
#define FPGA_CHIP_RESET_REG 0x04
#define FPGA_SAMPLE_RATE_REG 0x05
#define FPGA_AD7606_SELECT_REG 0x0A
#define FPGA_SPI_ADDR_REG   0x10
#define FPGA_SPI_VAL_REG    0x11
#define FPGA_SPI_WR_REG     0x12
#define FPGA_SPI_RD_REG     0x13
#define FPGA_BIT_WIDTH_REG     0x0E

#define FPGA_SPI_WRITE_BIT (0x1)
#define FPGA_SPI_READ_BIT (0x1<<1)


#define NO_OS_IS_ERR_VALUE(x) (x < 0)

#define NO_OS_BIT(x)	(1 << (x))

#define NO_OS_BIT_ULL(x) ((uint64_t) 1 << (x))

#define NO_OS_ARRAY_SIZE(x) \
    (sizeof(x) / sizeof((x)[0]))

#define NO_OS_DIV_ROUND_UP(x,y) \
    (((x) + (y) - 1) / (y))
#define NO_OS_DIV_ROUND_CLOSEST(x, y) \
    (((x) + (y) / 2) / (y))
#define NO_OS_DIV_ROUND_CLOSEST_ULL(x, y) \
    NO_OS_DIV_ROUND_CLOSEST(x, y)

#define no_os_min(x, y) \
    (((x) < (y)) ? (x) : (y))
#define no_os_min_t(type, x, y) \
    (type)no_os_min((type)(x), (type)(y))

#define no_os_max(x, y) \
    (((x) > (y)) ? (x) : (y))
#define no_os_max_t(type, x, y) \
    (type)no_os_max((type)(x), (type)(y))

#define no_os_clamp(val, min_val, max_val) \
    (no_os_max(no_os_min((val), (max_val)), (min_val)))
#define no_os_clamp_t(type, val, min_val, max_val) \
    (type)no_os_clamp((type)(val), (type)(min_val), (type)(max_val))

#define no_os_swap(x, y) \
    {typeof(x) _tmp_ = (x); (x) = (y); (y) = _tmp_;}

#define no_os_round_up(x,y) \
        (((x)+(y)-1)/(y))

#define NO_OS_BITS_PER_LONG 32

#define NO_OS_GENMASK(h, l) ({ 					\
        uint32_t t = (uint32_t)(~0UL);			\
        t = t << (NO_OS_BITS_PER_LONG - (h - l + 1));		\
        t = t >> (NO_OS_BITS_PER_LONG - (h + 1));		\
        t;						\
})
#define NO_OS_GENMASK_ULL(h, l) ({						\
        unsigned long long t = (unsigned long long)(~0ULL);	\
        t = t << (64 - (h - l + 1));				\
        t = t >> (64 - (h + 1));				\
        t;							\
})

#define no_os_bswap_constant_32(x) \
    ((((x) & 0xff000000) >> 24) | (((x) & 0x00ff0000) >>  8) | \
     (((x) & 0x0000ff00) <<  8) | (((x) & 0x000000ff) << 24))

#define no_os_bswap_constant_16(x) ((((x) & (uint16_t)0xff00) >> 8) | \
                 (((x) & (uint16_t)0x00ff) << 8))

#define no_os_bit_swap_constant_8(x) \
    ((((x) & 0x80) >> 7) | \
     (((x) & 0x40) >> 5) | \
     (((x) & 0x20) >> 3) | \
     (((x) & 0x10) >> 1) | \
     (((x) & 0x08) << 1) | \
     (((x) & 0x04) << 3) | \
     (((x) & 0x02) << 5) | \
     (((x) & 0x01) << 7))

#define NO_OS_U16_MAX		((uint16_t)~0U)
#define NO_OS_S16_MAX		((int16_t)(NO_OS_U16_MAX>>1))

#define NO_OS_DIV_U64(x, y) (x / y)

#define NO_OS_UNUSED_PARAM(x) ((void)x)

#define no_os_shift_right(x, s) ((x) < 0 ? -(-(x) >> (s)) : (x) >> (s))

#define no_os_align(x, align) (((x) + ((typeof(x))(align) - 1)) & ~((typeof(x))(align) - 1))

#define no_os_bcd2bin(x)	(((x) & 0x0f) + ((x) >> 4) * 10)
#define no_os_bin2bcd(x)	((((x) / 10) << 4) + (x) % 10)

#define NO_OS_CONTAINER_OF(ptr, type, name) ((type *)((char *)(ptr) - offsetof(type, name)))

/******************************************************************************/
/********************** Macros and Constants Definitions **********************/
/******************************************************************************/
/*
 * AD713X registers definition
 */
#define AD713X_REG_INTERFACE_CONFIG_A		0x00
#define AD713X_REG_INTERFACE_CONFIG_B		0x01
#define AD713X_REG_DEVICE_CONFIG		0x02
#define AD713X_REG_CHIP_TYPE			0x03
#define AD713X_REG_PRODUCT_ID_LSB		0x04
#define AD713X_REG_PRODUCT_ID_MSB		0x05
#define AD713X_REG_CHIP_GRADE			0x06
#define AD713X_REG_CHIP_INDEX			0x07
#define AD713X_REG_SCTATCH_PAD			0x0A
#define AD713X_REG_SPI_REVISION			0x0B
#define AD713X_REG_VENDOR_ID_LSB		0x0C
#define AD713X_REG_VENDOR_ID_MSB		0x0D
#define AD713X_REG_STREAM_MODE			0x0E
#define AD713X_REG_TRANSFER_REGISTER		0x0F
#define AD713X_REG_DEVICE_CONFIG1		0x10
#define AD713X_REG_DATA_PACKET_CONFIG		0x11
#define AD713X_REG_DIGITAL_INTERFACE_CONFIG	0x12
#define AD713X_REG_POWER_DOWN_CONTROL		0x13
#define AD713X_REG_AIN_RANGE_SELECT		0x14
#define AD713X_REG_DEVICE_STATUS		0x15
#define AD713X_REG_ODR_VAL_INT_LSB		0x16
#define AD713X_REG_ODR_VAL_INT_MID		0x17
#define AD713X_REG_ODR_VAL_INT_MSB		0x18
#define AD713X_REG_ODR_VAL_FLT_LSB		0x19
#define AD713X_REG_ODR_VAL_FLT_MID0		0x1A
#define AD713X_REG_ODR_VAL_FLT_MID1		0x1B
#define AD713X_REG_ODR_VAL_FLT_MSB		0x1C
#define AD713X_REG_CHANNEL_ODR_SELECT		0x1D
#define AD713X_REG_CHAN_DIG_FILTER_SEL		0x1E
#define AD713X_REG_FIR_BW_SEL			0x1F
#define AD713X_REG_GPIO_DIR_CTRL		0x20
#define AD713X_REG_GPIO_DATA			0x21
#define AD713X_REG_ERROR_PIN_SRC_CONTROL	0x22
#define AD713X_REG_ERROR_PIN_CONTROL		0x23
#define AD713X_REG_VCMBUF_CTRL			0x24
#define AD713X_REG_DIAGNOSTIC_CONTROL		0x25
#define AD713X_REG_MPC_CONFIG			0x26
#define AD713X_REG_CH0_GAIN_LSB			0x27
#define AD713X_REG_CH0_GAIN_MID			0x28
#define AD713X_REG_CH0_GAIN_MSB			0x29
#define AD713X_REG_CH0_OFFSET_LSB		0x2A
#define AD713X_REG_CH0_OFFSET_MID		0x2B
#define AD713X_REG_CH0_OFFSET_MSB		0x2C
#define AD713X_REG_CH1_GAIN_LSB			0x2D
#define AD713X_REG_CH1_GAIN_MID			0x2E
#define AD713X_REG_CH1_GAIN_MSB			0x2F
#define AD713X_REG_CH1_OFFSET_LSB		0x30
#define AD713X_REG_CH1_OFFSET_MID		0x31
#define AD713X_REG_CH1_OFFSET_MSB		0x32
#define AD713X_REG_CH2_GAIN_LSB			0x33
#define AD713X_REG_CH2_GAIN_MID			0x34
#define AD713X_REG_CH2_GAIN_MSB			0x35
#define AD713X_REG_CH2_OFFSET_LSB		0x36
#define AD713X_REG_CH2_OFFSET_MID		0x37
#define AD713X_REG_CH2_OFFSET_MSB		0x38
#define AD713X_REG_CH3_GAIN_LSB			0x39
#define AD713X_REG_CH3_GAIN_MID			0x3A
#define AD713X_REG_CH3_GAIN_MSB			0x3B
#define AD713X_REG_CH3_OFFSET_LSB		0x3C
#define AD713X_REG_CH3_OFFSET_MID		0x3D
#define AD713X_REG_CH3_OFFSET_MSB		0x3E
#define AD713X_REG_MCLK_COUNTER			0x3F
#define AD713X_REG_DIG_FILTER_OFUF		0x40
#define AD713X_REG_DIG_FILTER_SETTLED		0x41
#define AD713X_REG_INTERNAL_ERROR		0x42
#define AD713X_REG_POWER_OV_ERROR_1		0x43
#define AD713X_REG_POWER_UV_ERROR_1		0x44
#define AD713X_REG_POWER_OV_ERROR_2		0x45
#define AD713X_REG_POWER_UV_ERROR_2		0x46
#define AD713X_REG_SPI_ERROR			0x47
#define AD713X_REG_AIN_OR_ERROR			0x48
#define AD713X_REG_AVDD5_VALUE			0x49
#define AD713X_REG_DVDD5_VALUE			0x4A
#define AD713X_REG_VREF_VALUE			0x4B
#define AD713X_REG_LDOIN_VALUE			0x4C
#define AD713X_REG_AVDD1V8_VALUE		0x4D
#define AD713X_REG_DVDD1V8_VALUE		0x4E
#define AD713X_REG_CLKVDD_VALUE			0x4F
#define AD713X_REG_IOVDD_VALUE			0x50
#define AD713X_REG_TEMPERATURE_DATA		0x51

/*
 * AD713X_REG_INTERFACE_CONFIG_A
 */
#define AD713X_INT_CONFIG_A_SOFT_RESET_MSK		NO_OS_BIT(7)
#define AD713X_INT_CONFIG_A_ADDR_ASC_BIT_MSK		NO_OS_BIT(5)
#define AD713X_INT_CONFIG_A_SDO_ACTIVE_BIT_MSK		NO_OS_BIT(4)
#define AD713X_INT_CONFIG_A_SOFT_RESET_MIRR_MSK		NO_OS_BIT(0)
#define AD713X_INT_CONFIG_A_ADDR_ASC_MIRR_MSK		NO_OS_BIT(2)
#define AD713X_INT_CONFIG_A_SDO_ACTIVE_MIRR_MSK		NO_OS_BIT(3)

/*
 * AD713X_REG_INTERFACE_CONFIG_B
 */
#define AD713X_INT_CONFIG_B_SINGLE_INSTR_MSK		NO_OS_BIT(7)
#define AD713X_INT_CONFIG_B_M_S_RD_CTRL_MSK		NO_OS_BIT(5)
#define AD713X_INT_CONFIG_B_DIG_IF_RST_MSK		NO_OS_BIT(1)

/*
 * AD713X_REG_DEVICE_CONFIG
 */
#define AD713X_DEV_CONFIG_OP_IN_PROGRESS_MSK		NO_OS_BIT(5)
#define AD713X_DEV_CONFIG_NO_CHIP_ERR_MSK		NO_OS_BIT(4)
#define AD713X_DEV_CONFIG_PWR_MODE_MSK			NO_OS_BIT(0)

/*
 * AD713X_REG_CHIP_TYPE
 */
#define AD713X_CHIP_TYPE_BITS_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_CHIP_TYPE_BITS_MODE(x)			(((x) & 0xFF) << 0)
#define AD713X_CHIP_TYPE				0x07

/*
 * AD713X_REG_PRODUCT_ID_LSB
 */
#define AD713X_PRODUCT_ID_LSB_BITS_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_PRODUCT_ID_LSB_BITS_MODE(x)		(((x) & 0xFF) << 0)

/*
 * AD713X_REG_PRODUCT_ID_MSB
 */
#define AD713X_PRODUCT_ID_MSB_BITS_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_PRODUCT_ID_MSB_BITS_MODE(x)		(((x) & 0xFF) << 0)

/*
 * AD713X_REG_CHIP_GRADE
 */
#define AD713X_CHIP_GRADE_PROD_GRADE_BITS_MSK		NO_OS_GENMASK(7, 4)
#define AD713X_CHIP_GRADE_PROD_GRADE_BITS_MODE(x) 	(((x) & 0x0F) << 4)
#define AD713X_CHIP_GRADE_DEV_VERSION_BITS_MSK		NO_OS_GENMASK(3, 0)
#define AD713X_CHIP_GRADE_DEV_VERSION_BITS_MODE(x) 	(((x) & 0x0F) << 0)

/*
 * AD713X_REG_CHIP_INDEX
 */
#define AD713X_SILICON_REV_ID_BITS_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_SILICON_REV_ID_BITS_MODE(x)		(((x) & 0xFF) << 0)

/*
 * AD713X_REG_SCRATCH_PAD
 */
#define AD713X_SCRATCH_PAD_BITS_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_SCRATCH_PAD_BITS_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_SPI_REVISION
 */
#define AD713X_SPI_REVISION_BITS_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_SPI_REVISION_BITS_MODE(x)		(((x) & 0xFF) << 0)

/*
 * AD713X_REG_VENDOR_ID_LSB
 */
#define AD713X_VENDOR_ID_LSB_BITS_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_VENDOR_ID_LSB_BITS_MODE(x)		(((x) & 0xFF) << 0)

/*
 * AD713X_REG_VENDOR_ID_MSB
 */
#define AD713X_VENDOR_ID_MSB_BITS_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_VENDOR_ID_MSB_BITS_MODE(x)		(((x) & 0xFF) << 0)

/*
 * AD713X_REG_STREAM_MODE
 */
#define AD713X_STREAM_MODE_BITS_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_STREAM_MODE_BITS_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_TRANSFER_REGISTER
 */
#define AD713X_TRANSFER_MASTER_SLAVE_TX_BIT_MSK		NO_OS_BIT(0)

/*
 * AD713X_REG_DEVICE_CONFIG1
 */
#define AD713X_DEV_CONFIG1_MPC_MAGPHA_EN_MSK		NO_OS_BIT(6)
#define AD713X_DEV_CONFIG1_MPC_MAG_EN_MSK		NO_OS_BIT(5)
#define AD713X_DEV_CONFIG1_AA_MODE_MSK			NO_OS_BIT(4)
#define AD713X_DEV_CONFIG1_SDO_PIN_SRC_SEL_MSK		NO_OS_BIT(2)
#define AD713X_DEV_CONFIG1_REF_GAIN_CORR_EN_MSK		NO_OS_BIT(1)
#define AD713X_DEV_CONFIG1_CLKOUT_EN_MSK		NO_OS_BIT(0)

/*
 * AD713X_REG_DATA_PACKET_CONFIG
 */
#define AD713X_DATA_PACKET_CONFIG_CRC_POLY_RST_MSK	NO_OS_BIT(7)
#define AD713X_DATA_PACKET_CONFIG_FRAME_MSK		NO_OS_GENMASK(6, 4)
#define AD713X_DATA_PACKET_CONFIG_FRAME_MODE(x)		(((x) & 0x7) << 4)
#define AD713X_DATA_PACKET_CONFIG_DCLK_FREQ_MSK		NO_OS_GENMASK(3, 0)
#define AD713X_DATA_PACKET_CONFIG_DCLK_FREQ_MODE(x)	(((x) & 0xF) << 0)

/*
 * AD713X_REG_DIGITAL_INTERFACE_CONFIG
 */
#define AD713X_DIG_INT_CONFIG_DAISY_CHAIN_NUM_MSK	NO_OS_GENMASK(7, 4)
#define AD713X_DIG_INT_CONFIG_DAISY_CHAIN_NUM_MODE(x)	(((x) & 0xF) << 4)
#define AD713X_DIG_INT_CONFIG_AVG_SEL_MSK		NO_OS_GENMASK(3, 2)
#define AD713X_DIG_INT_CONFIG_AVG_SEL_MODE(x)		(((x) & 0x3) << 2)
#define AD713X_DIG_INT_CONFIG_FORMAT_MSK		NO_OS_GENMASK(1, 0)
#define AD713X_DIG_INT_CONFIG_FORMAT_MODE(x)		(((x) & 0x3) << 0)

/*
 * AD713X_REG_POWER_DOWN_CONTROL
 */
#define AD713X_PWRDN_CTRL_PWRDN_CH_MSK(ch)		NO_OS_BIT(ch)
#define AD713X_PWRDN_CTRL_PWRDN_AUXADC_MSK		NO_OS_BIT(2)
#define AD713X_PWRDN_CTRL_PWRDN_LDO_MSK			NO_OS_BIT(1)
#define AD713X_PWRDN_CTRL_PWRDN_SLEEP_MODE_EN_MSK	NO_OS_BIT(0)

/*
 * AD713X_REG_AIN_RANGE_SELECT
 */
#define AD713X_AIN_RANGE_SEL_CH_MSK(ch)			NO_OS_BIT(ch)

/*
 * AD713X_REG_DEVICE_STATUS
 */
#define AD713X_DEV_STAT_DCLKMODE_MSK			NO_OS_BIT(5)
#define AD713X_DEV_STAT_DCLKIO_MSK			NO_OS_BIT(4)
#define AD713X_DEV_STAT_MODE_MSK			NO_OS_BIT(3)
#define AD713X_DEV_STAT_CLKSEL_MSK			NO_OS_BIT(2)
#define AD713X_DEV_STAT_FUSE_ECC_MSK			NO_OS_BIT(1)
#define AD713X_DEV_STAT_PLL_LOCK_MSK			NO_OS_BIT(0)

/*
 * AD713X_REG_ODR_VAL_INT_LSB
 */
#define AD713X_ODR_VAL_INT_LSB_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_INT_LSB_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_ODR_VAL_INT_MID
 */
#define AD713X_ODR_VAL_INT_MID_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_INT_MID_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_ODR_VAL_INT_MSB
 */
#define AD713X_ODR_VAL_INT_MSB_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_INT_MSB_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_ODR_VAL_FLT_LSB
 */
#define AD713X_ODR_VAL_FLT_LSB_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_FLT_LSB_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_ODR_VAL_FLT_MID0
 */
#define AD713X_ODR_VAL_FLT_MID0_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_FLT_MID0_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_ODR_VAL_FLT_MID1
 */
#define AD713X_ODR_VAL_FLT_MID1_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_FLT_MID1_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_ODR_VAL_FLT_MSB
 */
#define AD713X_ODR_VAL_FLT_MSB_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_FLT_MSB_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_CHANNEL_ODR_SELECT
 */
#define AD713X_ODR_RATE_SEL_CH_MSK(ch)			(NO_OS_GENMASK(1, 0) << (2 * ch))
#define AD713X_ODR_RATE_SEL_CH_MODE(x, ch)		(((x) & 0x3) << (2 * ch))

/*
 * AD713X_REG_CHAN_DIG_FILTER_SEL
 */
#define AD713X_DIGFILTER_SEL_CH_MSK(ch)			(NO_OS_GENMASK(1, 0) << (2 * ch))
#define AD713X_DIGFILTER_SEL_CH_MODE(x, ch)		(((x) & 0x3) << (2 * ch))

/*
 * AD713X_REG_FIR_BW_SEL
 */
#define AD713X_FIR_BW_SEL_CH_MSK(ch)			NO_OS_BIT(ch)

/*
 * AD713X_REG_GPIO_DIR_CTRL
 */
#define AD713X_GPIO_IO_CTRL_MSK				NO_OS_GENMASK(7, 0)
#define AD713X_GPIO_IO_CTRL_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_GPIO_DATA
 */
#define AD713X_GPIO_DATA_MSK				NO_OS_GENMASK(7, 0)
#define AD713X_GPIO_DATA_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_ERROR_PIN_SRC_CONTROL
 */
#define AD713X_ERR_PIN_EN_OR_AIN_MSK			NO_OS_BIT(5)
#define AD713X_ERR_PIN_EN_INTERNAL_MSK			NO_OS_BIT(4)
#define AD713X_ERR_PIN_EN_SPI_MSK			NO_OS_BIT(3)
#define AD713X_ERR_PIN_EN_LDO_XOSC_MSK			NO_OS_BIT(2)
#define AD713X_ERR_PIN_EN_TEMP_MSK			NO_OS_BIT(1)
#define AD713X_ERR_PIN_EN_PWR_MSK			NO_OS_BIT(0)

/*
 * AD713X_REG_ERROR_PIN_CONTROL
 */
#define AD713X_ERR_PIN_IN_STATUS_MSK			NO_OS_BIT(2)
#define AD713X_ERR_PIN_IN_EN_MSK			NO_OS_BIT(1)
#define AD713X_ERR_PIN_OUT_EN_MSK			NO_OS_BIT(0)

/*
 * AD713X_REG_VCMBUF_CTRL
 */
#define AD713X_VCMBUF_CTRL_PWRDN_MSK			NO_OS_BIT(6)
#define AD713X_VCMBUF_CTRL_REF_DIV_SEL_MSK		NO_OS_GENMASK(5, 1)
#define AD713X_VCMBUF_CTRL_REF_DIV_SEL_MODE(x)		(((x) & 0x1F) << 1)
#define AD713X_VCMBUF_CTRL_REF_SEL_MSK			NO_OS_BIT(0)

/*
 * AD713X_REG_DIAGNOSTIC_CONTROL
 */
#define AD713X_DIAGCTRL_ERR_OR_AIN_EN_MSK		NO_OS_BIT(5)
#define AD713X_DIAGCTRL_ERR_PWR_MON_EN_MSK		NO_OS_BIT(4)
#define AD713X_DIAGCTRL_MCLK_CNT_EN_MSK			NO_OS_BIT(3)
#define AD713X_DIAGCTRL_ERR_SPI_CRC_EN_MSK		NO_OS_BIT(2)
#define AD713X_DIAGCTRL_ERR_MM_CRC_EN_MSK		NO_OS_BIT(1)
#define AD713X_DIAGCTRL_FUSE_CRC_CHECK_MSK		NO_OS_BIT(0)

/*
 * AD713X_REG_MPC_CONFIG
 */
#define AD713X_MPC_CLKDEL_EN_CH_MSK(ch)			(NO_OS_GENMASK(1, 0) << (2 * ch))
#define AD713X_MPC_CLKDEL_EN_CH_MODE(x, ch)		(((x) & 0x3) << (2 * ch))

/*
 * AD713X_REG_CHx_GAIN_LSB
 */
#define AD713X_CH_GAIN_LSB_MSK				NO_OS_GENMASK(7, 0)
#define AD713X_CH_GAIN_LSB_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_CHx_GAIN_MID
 */
#define AD713X_CH_GAIN_MID_MSK				NO_OS_GENMASK(7, 0)
#define AD713X_CH_GAIN_MID_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_CHx_GAIN_MSB
 */
#define AD713X_CH_GAIN_CAL_SEL_MSK			NO_OS_BIT(4)
#define AD713X_CH_GAIN_MSB_MSK				NO_OS_GENMASK(3, 0)
#define AD713X_CH_GAIN_MSB_MODE(x)			(((x) & 0xF) << 0)

/*
 * AD713X_REG_CHx_OFFSET_LSB
 */
#define AD713X_CH_OFFSET_LSB_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_CH_OFFSET_LSB_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_CHx_OFFSET_MID
 */
#define AD713X_CH_OFFSET_MID_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_CH_OFFSET_MID_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_CHx_OFFSET_MSB
 */
#define AD713X_CH_OFFSET_CAL_EN_MSK			NO_OS_BIT(7)
#define AD713X_CH_OFFSET_MSB_MSK			NO_OS_GENMASK(6, 0)
#define AD713X_CH_OFFSET_MSB_MODE(x)			(((x) & 0x7F) << 0)

/*
 * AD713X_REG_MCLK_COUNTER
 */
#define AD713X_MCLK_COUNT_MSK				NO_OS_GENMASK(7, 0)
#define AD713X_MCLK_COUNT_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_DIG_FILTER_OFUF
 */
#define AD713X_DIGFILTER_ERR_OFUF_CH_MSK(ch)		NO_OS_BIT(ch)

/*
 * AD713X_REG_DIG_FILTER_SETTLED
 */
#define AD713X_DIGFILTER_CH_SETTLED_MSK(ch)		NO_OS_BIT(ch)

/*
 * AD713X_REG_INTERNAL_ERROR
 */
#define AD713X_INT_ERR_NO_CLOCK_MSK			NO_OS_BIT(5)
#define AD713X_INT_ERR_TEMP_MSK				NO_OS_BIT(4)
#define AD713X_INT_ERR_DCLK_MSK				NO_OS_BIT(3)
#define AD713X_INT_ERR_FUSE_CRC_MSK			NO_OS_BIT(2)
#define AD713X_INT_ERR_ASRC_MSK				NO_OS_BIT(1)
#define AD713X_INT_ERR_MM_CRC_MSK			NO_OS_BIT(0)

/*
 * AD713X_REG_POWER_OV_ERROR_1
 */
#define AD713X_POWER_ERR_OV_IOVDD_MSK			NO_OS_BIT(3)
#define AD713X_POWER_ERR_OV_CLKVDD_MSK			NO_OS_BIT(2)
#define AD713X_POWER_ERR_OV_DVDD1V8_MSK			NO_OS_BIT(1)
#define AD713X_POWER_ERR_OV_AVDD1V8_MSK			NO_OS_BIT(0)

/*
 * AD713X_REG_POWER_UV_ERROR_1
 */
#define AD713X_POWER_ERR_UV_IOVDD_MSK			NO_OS_BIT(3)
#define AD713X_POWER_ERR_UV_CLKVDD_MSK			NO_OS_BIT(2)
#define AD713X_POWER_ERR_UV_DVDD1V8_MSK			NO_OS_BIT(1)
#define AD713X_POWER_ERR_UV_AVDD1V8_MSK			NO_OS_BIT(0)

/*
 * AD713X_REG_POWER_OV_ERROR_2
 */
#define AD713X_POWER_ERR_OV_VREF_MSK			NO_OS_BIT(3)
#define AD713X_POWER_ERR_OV_LDOIN_MSK			NO_OS_BIT(2)
#define AD713X_POWER_ERR_OV_DVDD5_MSK			NO_OS_BIT(1)
#define AD713X_POWER_ERR_OV_AVDD5_MSK			NO_OS_BIT(0)

/*
 * AD713X_REG_POWER_UV_ERROR_2
 */
#define AD713X_POWER_ERR_UV_VREF_MSK			NO_OS_BIT(3)
#define AD713X_POWER_ERR_UV_LDOIN_MSK			NO_OS_BIT(2)
#define AD713X_POWER_ERR_UV_DVDD5_MSK			NO_OS_BIT(1)
#define AD713X_POWER_ERR_UV_AVDD5_MSK			NO_OS_BIT(0)

/*
 * AD713X_REG_SPI_ERROR
 */
#define AD713X_SPI_ERROR_CRC_MSK			NO_OS_BIT(3)
#define AD713X_SPI_ERROR_SCLK_CNT_MSK			NO_OS_BIT(2)
#define AD713X_SPI_ERROR_WRITE_MSK			NO_OS_BIT(1)
#define AD713X_SPI_ERROR_READ_MSK			NO_OS_BIT(0)

/*
 * AD713X_REG_AIN_OR_ERROR
 */
#define AD713X_ERR_OR_AIN_MSK(ch)			NO_OS_BIT(ch)

/*
 * AD713X_REG_AVDD5_VALUE
 */
#define AD713X_AVDD5_VALUE_PIN_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_AVDD5_VALUE_PIN_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_DVDD5_VALUE
 */
#define AD713X_DVDD5_VALUE_PIN_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_DVDD5_VALUE_PIN_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_VREF_VALUE
 */
#define AD713X_VREF_VALUE_PIN_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_VREF_VALUE_PIN_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_LDOIN_VALUE
 */
#define AD713X_LDOIN_VALUE_PIN_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_LDOIN_VALUE_PIN_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_AVDD1V8_VALUE
 */
#define AD713X_AVDD1V8_VALUE_PIN_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_AVDD1V8_VALUE_PIN_MODE(x)		(((x) & 0xFF) << 0)

/*
 * AD713X_REG_DVDD1V8_VALUE
 */
#define AD713X_DVDD1V8_VALUE_PIN_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_DVDD1V8_VALUE_PIN_MODE(x)		(((x) & 0xFF) << 0)

/*
 * AD713X_REG_CLKVDD_VALUE
 */
#define AD713X_CLKVDD_VALUE_PIN_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_CLKVDD_VALUE_PIN_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_IOVDD_VALUE
 */
#define AD713X_IOVDD_VALUE_PIN_MSK			NO_OS_GENMASK(7, 0)
#define AD713X_IOVDD_VALUE_PIN_MODE(x)			(((x) & 0xFF) << 0)

/*
 * AD713X_REG_TEMPERATURE_DATA
 */
#define AD713X_TEMP_DATA_MSK				NO_OS_GENMASK(7, 0)
#define AD713X_TEMP_DATA_MODE(x)			(((x) & 0xFF) << 0)

#define AD713X_REG_READ(x)				((1 << 7) | (x & 0x7F))

/******************************************************************************/
/*************************** Types Declarations *******************************/
/******************************************************************************/

/**
 * @enum ad713x_supported_dev_ids
 * @brief ID of devices supported by the driver
 */
enum ad713x_supported_dev_ids {
    ID_AD7132,
    ID_AD7134,
    ID_AD7136,
    ID_AD4134
};

/**
 * @enum ad713x_power_mode
 * @brief AD713x power modes
 */
enum ad713x_power_mode {
    /** Low power mode option */
    LOW_POWER,
    /** Full power mode option */
    HIGH_POWER
};

/**
 * @enum ad713x_adc_data_len
 * @brief AD713x possible number of bits per data sample
 */
enum ad713x_adc_data_len {
    /** 16 bit data sample */
    ADC_16_BIT_DATA,
    /** 24 bit data sample */
    ADC_24_BIT_DATA,
    /** 32 bit data sample */
    ADC_32_BIT_DATA,
    /** To know when to stop when cycling between them */
    INVALID
};

/**
 * @enum ad713x_crc_header
 * @brief AD713x possible data CRC header choices
 */
enum ad713x_crc_header {
    /** Data sample comes with no CRC attached */
    NO_CRC,
    /** Data sample comes with 6-bit CRC attached */
    CRC_6,
    /** Data sample comes with 8-bit CRC attached */
    CRC_8
};

/**
 * @enum ad713x_doutx_format
 * @brief AD713x list for possible output modes
 */
enum ad713x_doutx_format {
    /** Single channel Daisy-chain mode */
    SINGLE_CH_DC,
    /** Dual channel Daisy-chain mode */
    DUAL_CH_DC,
    /** Quad-channel parallel output mode */
    QUAD_CH_PO,
    /** Channel average mode */
    CH_AVG_MODE
};

/**
 * @enum ad713x_dig_filter_sel
 * @brief AD713x list of input filters.
 */
enum ad713x_dig_filter_sel {
    /** Wideband filter (Finite impulse response) */
    FIR,
    /** Sinc6 filter */
    SINC6,
    /** Sinc3 filter */
    SINC3,
    /** Sinc3 filter with 50Hz and 60Hz rejection */
    SINC3_50_60_REJ
};

/**
 * @enum ad713x_channels
 * @brief AD713x list of channels
 */
enum ad713x_channels {
    /** Channel 0 */
    CH0,
    /** Channel 1 */
    CH1,
    /** Channel 2 */
    CH2,
    /** Channel 3 */
    CH3,
    /** Max number of channels */
    AD713X_CH_MAX
};

/**
 * @enum ad717x_mpc_clkdel
 * @brief AD713x list of clock delays
 */
enum ad717x_mpc_clkdel {
    /** No delay */
    DELAY_NONE,
    /** One clock cycle delay */
    DELAY_1_CLOCKS,
    /** Two clock cycles delay */
    DELAY_2_CLOCKS
};

/**
 * @struct ad713x_dev
 * @brief AD713x driver handler structure
 */
struct ad713x_dev {
    /** ID of supported device. */
    enum ad713x_supported_dev_ids dev_id;
    /** Length of data in bits. */
    enum ad713x_adc_data_len	adc_data_len;
    /** CRC option. */
    enum ad713x_crc_header	crc_header;
    /** MODE GPIO starting value */
    bool mode_master_nslave;
    /**spi handle*/
    int spi_hndl;
    /**spi index*/
    int index;
};

/**
 * @struct ad713x_init_param
 * @brief AD713x driver initialization structure
 */
struct ad713x_init_param {
    /** MODE GPIO starting value */
    bool mode_master_nslave;
    /** DCLKMODE GPIO starting value */
    bool dclkmode_free_ngated;
    /** DCLKIO GPIO starting value */
    bool dclkio_out_nin;
    /** PDN GPIO starting value */
    bool pnd;
    /** ID of supported device. */
    enum ad713x_supported_dev_ids dev_id;
    /** Length of data in bits. */
    enum ad713x_adc_data_len	adc_data_len;
    /** CRC option. */
    enum ad713x_crc_header	crc_header;
    int chip_id;
    int spi_hndl;
    int avg_sel;
    enum ad713x_doutx_format	format;
    /** Clock delay state. */
    bool 			clk_delay_en;
};

struct TAD7606_Param {
    char        dev[64];
    uint32_t    speed;
    uint32_t    size;
    uint32_t    cycle;
    uint32_t    mode;
    uint8_t     bits;
    uint16_t    delay;
    char        in_dev[64];
};

struct TAD7606Ctx{
    TAD7606_Param params;
    int fd;
    uint8_t *tx;
    uint8_t *rx;
    int g_guit;
    int input_fd;
};

struct WaveParam{
    qint64 starttime;
    qint64 endtime;
    qint64 needtime;
    float realtimelong;
    int len;
    int rate;
    int count;
    QString filename;
    QString midname;
    QString wavename;
    QString wavenamenh;
    QString wavenamenl;
    QString wavenamel;
    FILE        *fd;
};

#pragma pack(push, 1)
typedef struct {
    unsigned short rotation_rate1;
    unsigned short rotation_rate2;
    unsigned short audio1;
    unsigned short audio2;
    unsigned short offvol1;
    unsigned short offvol2;
    unsigned short warflag;
    float acceleration1;
    unsigned short temp1;
    float acceleration2;
    unsigned short temp2;
    float acceleration3;
    unsigned short temp3;
    float acceleration4;
    unsigned short temp4;
    float acceleration5;
    unsigned short temp5;
    float acceleration6;
    unsigned short temp6;
    float acceleration7;
    unsigned short temp7;
    float acceleration8;
    unsigned short temp8;
    float acceleration9;
    unsigned short temp9;
    float acceleration10;
    unsigned short temp10;
    float acceleration11;
    unsigned short temp11;
    float acceleration12;
    unsigned short temp12;
    float acceleration13;
    unsigned short temp13;
    float acceleration14;
    unsigned short temp14;
    float acceleration15;
    unsigned short temp15;
    float acceleration16;
    unsigned short temp16;
    float craft1;
    float craft2;
    float craft3;
    float craft4;
    unsigned short switchvalue;
    unsigned short resv1;
    unsigned short resv2;
    unsigned short resv3;
    unsigned short resv4;
    char ver[4];
    float acceleration17;
    unsigned short temp17;
    float acceleration18;
    unsigned short temp18;
    float acceleration19;
    unsigned short temp19;
    float acceleration20;
    unsigned short temp20;
    float acceleration21;
    unsigned short temp21;
    float acceleration22;
    unsigned short temp22;
    float acceleration23;
    unsigned short temp23;
    float acceleration24;
    unsigned short temp24;
    float vol1;
    float vol2;
    float vol3;
    float vol4;
    float vol5;
    float vol6;
    float vol7;
    float vol8;
    unsigned short pulse1;//脉冲
    unsigned short pulse2;
    unsigned short pulse3;
    unsigned short pulse4;
    unsigned short pulse5;
    unsigned short pulse6;
    unsigned short pulse7;
    unsigned short pulse8;
} MyModbusData;
#pragma pack(pop)

#endif // ACQUISITIONTYPE_H
