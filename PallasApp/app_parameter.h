
#ifndef __APP_PARAMETER_H
#define __APP_PARAMETER_H

/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>
#include <string.h>
#include "main.h"


/* Private defines -----------------------------------------------------------*/
/* Flash ----- --------------------------------------------------- */
#define FLASH_ONEPAGE_BYTESIZE      2048 //one page size 2048 byte(8-bit)
#define FLASH_ONEPAGE_HALFWORDSIZE  1024 //one page size 1024 half-word(16-bit)
#define FLASH_ONEPAGE_WORDSIZE      512  //one page size 512 word(32-bit)

#define FLASH_MAGIC_NUMBER          0x334455AAU

//STM32F103RC Flash Base Adresses:0x8000000~0x8040000  page:0~127
/* 0x803F800 ~ 0x803FFFF, 2K */
#define PAR_LTLIST_SAVE_ADDR        0x803F800 //雷电流数据存储

/* 0x803F000 ~ 0x803F7FF, 2K */
#define PAR_SAVE_ADDR               0x803C800 //存储flash_param_t

/* 0x803E800 ~ 0x803EFFF, 2K */
#define PAR_RTU_INFO_SAVE_ADDR      0x803E800 //终端信息 (MAX_RTU_NUM * 12 * 2 + 4 bytes = 724 bytes)

/* 0x803D800 ~ 0x803E7FF, 4K */
#define PAR_CTRL_INFO_SAVE_ADDR     0x803D800 //控制点信息 (MAX_CTRLP_NUM * 10 bytes = 3600 bytes)



/* paramters ------------------------------------------------------*/
#define PARAM_HALFWORDSIZE          300  //param size 300 half-word(16-bit)

#define KEEP_ADC_SIZE               30  //峰值保持ADC_buff保存的大小
#define ADC_CONVERT_SIZE            2   /* Size of array containing ADC converted values: set to ADC sequencer number of ranks converted, to have a rank in each address */


/* Thunder current monitor ----------------------------------------*/
#define LT_MAX_NUM                  100  //Save max number of lightning(can not over 100)
#define LT_LSIT_SIZE                1002 //Size by 16bit=(LT_MAX_NUM*(sizeof(LtElem_st))+4)/2

/* Flash paramters operation --------------------------------------*/
#define GET_FLASH_WORD_PARAM_VALUE(element)               (*(uint32_t*)&gFlashParam.flash_buff[element])
#define SET_FLASH_WORD_PARAM_VALUE(element, value)        (*(uint32_t*)&gFlashParam.flash_buff[element] = value)
#define GET_FLASH_HALFWORD_PARAM_VALUE(element)           (*(uint16_t*)&gFlashParam.flash_buff[element])
#define SET_FLASH_HALFWORD_PARAM_VALUE(element, value)    (*(uint16_t*)&gFlashParam.flash_buff[element] = value)

/* Paramters operation --------------------------------------------*/
#define GET_WORD_PARAM_VALUE(element)                     (*(uint32_t*)&gParam.param_buff[element])
#define SET_WORD_PARAM_VALUE(element, value)              (*(uint32_t*)&gParam.param_buff[element] = value)
#define GET_HALFWORD_PARAM_VALUE(element)                 (*(uint16_t*)&gParam.param_buff[element])
#define SET_HALFWORD_PARAM_VALUE(element, value)          (*(uint16_t*)&gParam.param_buff[element] = value)

/* LtList operation -----------------------------------------------*/
#define GET_HALFWORD_LTLIST_VALUE(element)                (*(uint16_t*)&gLtList.lsv_buff[element])
#define SET_HALFWORD_LTLIST_VALUE(element, value)         (*(uint16_t*)&gLtList.lsv_buff[element] = value)


/* Useless parameter default -----------------------------------------------*/
#define FSS_USELESS_PARAM_DEFAULT    (0xFFFF)

#define FSS_Current_Startup          (250)    //启动电流uA


/* Exported types ------------------------------------------------------------*/
/* Thunder current monitor */
typedef struct
{
    uint8_t  Month;    //  01 06  月  //小端
    uint8_t  Year;     //  01 06  年
    uint8_t  Hour;     //  01 07  时
    uint8_t  Day;      //  01 07  日
    uint8_t  Second;   //  01 08  秒
    uint8_t  Minute;   //  01 08  分
    uint16_t Peak;     //  01 09  峰值
    uint16_t Polar;    //  01 0A  极性
    uint16_t KeepTime; //  01 0B  持续时间
    uint16_t reserved1;//  01 0C  空 预留
    uint16_t usQ;      //  01 0D  电荷量
    uint16_t usWR;     //  01 0E  单位能量
    uint16_t reserved2;//  01 0F  空 预留
} LtElem_st;  //占20byte

/* SPD monitoring terminal */
typedef union
{
    uint16_t lsv_buff[16];
    struct
    {
        uint16_t  YL;         //  01 06  遥信
        uint16_t  KL;         //  01 07  空开
        uint16_t  Pe;         //  01 08  接地
        uint16_t  LtNum;      //  01 09  计数
        uint16_t  Reserved1;  //  01 0A  预留位01
        uint16_t  VolA;       //  01 0B  A相电压
        uint16_t  VolB;       //  01 0C  B相电压
        uint16_t  VolC;       //  01 0D  C相电压
        uint16_t  CurA;       //  01 0E  A相漏电流
        uint16_t  CurB;       //  01 0F  B相漏电流
        uint16_t  CurC;       //  01 10  C相漏电流
        uint16_t  Tmp1;       //  01 11  温度1
        uint16_t  Tmp2;       //  01 12  温度2
        uint16_t  Reserved2;  //  01 13  预留位02
        uint16_t  Life;       //  01 14  寿命
    } st;
} FS_Elem_st;  //占30byte

/* smart SPD element */
typedef union
{
    uint16_t lsv_buff[17];
    struct
    {
        uint16_t  L1;         //  01 06  L1
        uint16_t  L2;         //  01 07  L2
        uint16_t  L3;         //  01 08  L3
        uint16_t  PE;         //  01 09  Pe
        uint16_t  SW[4];      //  01 0A  SW
        uint16_t  LtNum;      //  01 0E  计数
        uint16_t  Cur[3];     //  01 0F  A/B/C相漏电流
#if 0
        uint16_t  Tmp1;       //  01 12  温度1
        uint16_t  Tmp2;       //  01 13  温度2
        uint16_t  Tmp3;       //  01 14  温度3
        uint16_t  Tmp4;       //  01 15  温度4
#else
        int16_t  Tmp[4];      //  01 12  温度
#endif
        uint16_t  Life;       //  01 16  寿命
    } st;
} FSS_Elem_st;  //占40byte

/* LT List */
typedef union
{
    uint16_t lsv_buff[LT_LSIT_SIZE];
    struct
    {
        uint32_t length;
        LtElem_st LtData[LT_MAX_NUM];
    } st;
} LtList_st;


typedef union
{
    uint16_t flash_buff[FLASH_ONEPAGE_HALFWORDSIZE];  //size: 1024 half-word(16-bit)
    struct
    {
        /* 占用 200 half-word(16-bit)
        * size 100 word(32-bit)
        * mb start addr is 0x0401(D1025), end addr is 0x04C8(D1224)
        * must save 100 word, no use words set in Reserved[]
        * for example: If use two words, must set Reserved[98]
        */                                      //MdAddr
        uint32_t magicNum;                      //(D1025)04 01
        uint32_t idNum;                         //(D1027)04 03  站号
        uint32_t SecCntAll;                     //(D1029)04 05  出厂后运行的总秒数
        uint32_t SysResetCnt;                   //(D1031)04 07  系统重启次数
        uint32_t W5500ResetCnt;                 //(D1033)04 09  W5500重启次数
        uint32_t reserved01[3];                 //(D1035)04 0B
        //DES系列产品补偿系数
        uint32_t VolA_K;                        //(D1041)04 11  电压A相 K
        uint32_t VolB_K;                        //(D1043)04 13  电压B相 K
        uint32_t VolC_K;                        //(D1045)04 15  电压C相 K
        uint32_t CurA_K;                        //(D1047)04 17  电流A相 K
        uint32_t CurB_K;                        //(D1049)04 19  电流B相 K
        uint32_t CurC_K;                        //(D1051)04 1B  电流C相 K
        uint32_t Pwr_K;                         //(D1053)04 1D  功率 K
        uint32_t PhsAngle_K;                    //(D1055)04 1F  相位角 K
        //L1AI系列产品补偿系数
        uint32_t PAdc01_K;                      //(D1057)04 21  正Adc01 K  ADC<Adc_K01_K02时的系数
        uint32_t NAdc01_K;                      //(D1059)04 23  负Adc01 K
        uint32_t PAdc02_K;                      //(D1061)04 25  正Adc02 K  ADC>Adc_K01_K02时的系数
        uint32_t NAdc02_K;                      //(D1063)04 27  负Adc02 K
        uint32_t Adc_K01_K02;                   //(D1065)04 29  数字量小于该值时用K01，大于用K02
        //产品功能
        uint32_t Prod_Param;                    //(D1067)04 2B  产品参数
        uint32_t Prod_Protocol;                 //(D1069)04 2D  产品通讯协议

        uint32_t Common_Reg32_reserve[17];      //(D1071)04 2F  [18]=40-(([D1071]-[D1025])/2) 预留32位通用寄存器

        /* module reg32 (60/100, D1105) -------------------------------- */
        float N_Ib_ATT7022[3];                  //(D1105)04 51
        float N_Ib_RN8209D;                     //(D1111)04 57  N为比例系数

        float Cur_Startup;                      //(D1113)04 59  起动电流
        uint32_t Module_Reg32_reserve[55];      //(D1115)04 5B  [55]=60-(([D1115]-[D1105])/2) 预留32位模组寄存器

        /* 占用 200 half-word(16-bit)
         * size 200 half-word(16-bit)
        * mb start addr is 0x04C9(D1225), end addr is 0x0590(D1424)
        * must save 200 half-word, no use words set in Reserved[]
        * for example: If use two half-words, must set Reserved[198]
        */                                      //MdAddr
        uint16_t localUDPPort;                  //(D1225)04 C9  本机UDP端口
        uint16_t s0LocalPort;                   //(D1226)04 CA  S0本机端口
        uint16_t s0TargetPort;                  //(D1227)04 CB  S0目标端口
        uint16_t s1LocalPort;                   //(D1228)04 CC  S1本机端口
        uint16_t s1TargetPort;                  //(D1229)04 CD  S1目标端口（服务器 端口）
        uint16_t mqttPublishInterval;           //(D1230)04 CE  MQTT上传时间间隔（单位：分钟）
        uint16_t findRtuInterval;               //(D1231)04 CF  寻找RTU时，时间间隔（单位：ms）
        uint16_t getRtuInterval;                //(D1232)04 D0  获取RTU数据时，时间间隔（单位：ms）
        uint16_t getRtuCycleTime;               //(D1233)04 D1  两轮RTU数据之间的时间间隔（单位：ms）
        uint16_t reserved02[14];                //(D1234)04 D2
        uint16_t LtTimes;                       //(D1248)04 E0  DESX的雷击次数
        uint16_t GResGetTimes;                  //(D1249)04 E1  采集接地电阻的次数
        uint16_t GResGetInter;                  //(D1250)04 E2  采集接地电阻时间间隔（单位：分钟）
        uint16_t GResVal;                       //(D1251)04 E3  接地电阻阻值
        uint16_t reserved03[12];                //(D1252)04 E4
        //DES系列产品补偿系数
        int16_t  VolA_B;                        //(D1264)04 F0  电压A相 B
        int16_t  VolB_B;                        //(D1265)04 F1  电压B相 B
        int16_t  VolC_B;                        //(D1266)04 F2  电压C相 B
        int16_t  CurA_B;                        //(D1267)04 F3  电流A相 B
        int16_t  CurB_B;                        //(D1268)04 F4  电流B相 B
        int16_t  CurC_B;                        //(D1269)04 F5  电流C相 B
        int16_t  Pwr_B;                         //(D1270)04 F6  功率 B
        int16_t  PhsAngle_B;                    //(D1271)04 F7  相位角 B
        //L1AI系列产品补偿系数
        int16_t  PAdc01_B;                      //(D1272)04 F8  正Adc B   ADC<Adc_K01_K02时的系数
        int16_t  NAdc01_B;                      //(D1273)04 F9  负Adc B
        int16_t  PAdc02_B;                      //(D1274)04 FA  正Adc B   ADC>Adc_K01_K02时的系数
        int16_t  NAdc02_B;                      //(D1275)04 FB  负Adc B
        //G1A3系列产品补偿系数
        int16_t  GRes_K;                        //(D1276)04 FC  阻值矫正系数K
        int16_t  GRes_B;                        //(D1277)04 FD  阻值矫正常数B
        //SPD寿命影响计算系数
        uint16_t Life_Temp_Up;                  //(D1278)04 FE  温差门限
        uint16_t Life_Cur_Up;                   //(D1279)04 FF  漏流门限
        uint16_t Life_Temp_K;                   //(D1280)05 00  温度影响系数
        uint16_t Life_Cur_K;                    //(D1281)05 01  漏流影响系数
        uint16_t Life_LT_K;                     //(D1282)05 02  雷击次数影响系数
        //DES系列产品门限
        uint16_t SPD_YL_Up;                     //(D1283)05 03  遥信
        uint16_t SPD_KL_Up;                     //(D1284)05 04  空开
        uint16_t SPD_PE_Up;                     //(D1285)05 05  接地
        uint16_t SPD_Vol_Up;                    //(D1286)05 06  电压上限
        uint16_t SPD_Vol_Down;                  //(D1287)05 07  电压下限
        uint16_t SPD_Temp_Up;                   //(D1288)05 08  温度上限
        uint16_t SPD_Temp_Down;                 //(D1289)05 09  温度下限
        uint16_t SPD_Cur_Up;                    //(D1290)05 0A  电流上限
        uint16_t SPD_Cur_Down;                  //(D1291)05 0B  电流下限

        uint16_t usADCCh11Threshold;            //(D1292)05 0C  正雷击有效门限（ADC数字量门限）
        uint16_t usADCCh10Threshold;            //(D1293)05 0D  负雷击有效门限（ADC数字量门限）

        uint16_t SPD_L1_Up;                     //(D1294)05 0E  L1
        uint16_t SPD_L2_Up;                     //(D1295)05 0F  L2
        uint16_t SPD_L3_Up;                     //(D1296)05 10  L3
        uint16_t SPD_SW1_Up;                    //(D1297)05 11  SW1
        uint16_t SPD_SW2_Up;                    //(D1298)05 12  SW2
        uint16_t SPD_SW3_Up;                    //(D1299)05 13  SW3
        uint16_t SPD_SW4_Up;                    //(D1300)05 14  SW4

        uint16_t NTC_LowPassFilterBW;           //(D1301)05 15  Use this number to configure the Vbus first order software filter bandwidth.

        uint16_t LtTimesFilter;                 //(D1302)05 16  雷击计数滤波（响应雷击最快时间，单位ms）

        uint16_t changeGResFlag;                //(D1303)05 17  =0：关闭阻值改变    >1：启动阻值改变
        uint16_t changeGResMin;                 //(D1304)05 18  GResMin <= GRes <= GResMax时，改变阻值
        uint16_t changeGResMax;                 //(D1305)05 19
        uint16_t changeGRes;                    //(D1306)05 1A  阻值改变值
        uint16_t changeGResWidth;               //(D1307)05 1B  阻值改变宽度

        //空闲输出电平
        uint16_t output_idle;                   //(D1308)05 1C  空闲输出电平 0：低电平 1：高电平
        uint16_t output_source;                 //(D1309)05 1D  逻辑输出源 0：指令输出 1：温度异常 2：漏流异常
        uint16_t uartparam[3];                  //(D1310)05 1E  串口配置参数
        uint16_t ResetFactory;                  //(D1313)05 21  恢复出厂设置
        uint16_t TUBEEnable;                    //(D1314)05 22  数码管显示使能 1：开启数码管 0：开启OLED显示
#if PROD_TYPE == PROD_FSS || PROD_TYPE == PROD_FD
        uint16_t Reserved_HalfWord[30];         //(D1315)05 23  预留16位模组寄存器
        uint16_t meter_cali[80];                //(D1345)05 41  计量校表参数
#else
        uint16_t Reserved_HalfWord[110];        //(D1314)05 22  [111]=200-([D1314]-[D1225])
#endif

        /* 占用 624 half-word(16-bit) 624=1024-200-200
         * size 1248 byte(8-bit)
        * mb start addr is 0x0591(D1425), end addr is 0x0800(D2048)
        * must save 1248 byte, no use words set in Reserved[]
        * for example: If use two bytes, must set Reserved[1246]
        */                                      //MdAddr
        uint8_t idInfo[24];                     //(D1425)05 91  ID序列号
        uint8_t macAddr[6];                     //(D1437)05 9D  本机MAC地址
        uint8_t gatewayIP[4];                   //(D1440)05 A0  网关IP地址
        uint8_t maskIP[4];                      //(D1442)05 A2  子网掩码
        uint8_t localIP[4];                     //(D1444)05 A4  本机IP地址
        uint8_t s0TargetIP[4];                  //(D1446)05 A6  S0目标IP地址
        uint8_t s1TargetIP[4];                  //(D1448)05 A8  S1目标IP地址（服务器IP）
        uint8_t mqttUserName[20];               //(D1450)05 AA  用户名
        uint8_t mqttPassword[20];               //(D1460)05 B4  密码
        uint8_t mqttPub[100];                   //(D1470)05 BE  发布主题
        uint8_t mqttSub[100];                   //(D1520)05 F0  订阅主题
        uint8_t mqttAlarmPub[100];              //(D1570)06 22  发布报警主题
        uint8_t DnsServerIP[4];                 //(D1620)06 54  dns server ip
        uint8_t domainName[50];                 //(D1622)06 56  域名

        uint8_t Reserved_Byte[802];             //(D1647)06 6F   [802]=(1248-(([D1647]-[D1425])*2))-2

        uint8_t EndmagicNum[2];                 //(D2048)08 00  flash存储最后要保存magicNum, wirte flash时掉电可能会导致后面部分被擦除,

    } st;
} flash_param_t;


//不存入flash的变量
typedef union
{
    uint16_t param_buff[PARAM_HALFWORDSIZE];  //size: half-word(16-bit)
    struct
    {
        /* 占用 30 half-word(16-bit)
        * size 15 word(32-bit)
        * mb start addr is 0x0801(D2049), end addr is 0x081E(D2078)
        * must save 15 word, no use words set in Reserved[]
        * for example: If use two words, must set Reserved[13]
        */                                      //MdAddr
        uint32_t SecCnt;                        //(D2049)08 01  运行的秒数
        uint32_t Reserved_Word[4];              //(D2051)08 03

        float fCali_Cur;                        //(D2059)08 0B  校准电流值
        float fCali_Vol;                        //(D2061)08 0D  校准电流值
        uint32_t Module_Reg32_reserve[8];       //(D2063)08 0D  [8]=10-(([D2063]-[D2059])/2) 预留32位模组寄存器

        /* 占用 230 half-word(16-bit)
         * size 230 half-word(16-bit)
        * mb start addr is 0x081F(D2079), end addr is 0x0904(D2308)
        * must save 30 half-word, no use words set in Reserved[]
        * for example: If use two half-words, must set Reserved[28]
        */                                       //MdAddr
        uint16_t version[4];                     //(D2079)08 1F  版本号(主版本号.副版本号.日期月日.一日的临时版本号)
        uint16_t aADCCh11Buf[KEEP_ADC_SIZE];     //(D2083)08 23  峰值保持CH11_ADC的值
        uint16_t aADCCh10Buf[KEEP_ADC_SIZE];     //(D2113)08 41  峰值保持CH10_ADC的值
        uint16_t usADCCh11Average;               //(D2143)08 5F  峰值平均值
        uint16_t usADCCh10Average;               //(D2144)08 60  峰值平均值
        uint16_t aADC1Val[ADC_CONVERT_SIZE];     //(D2145)08 61  DMA存放adc值
        uint16_t NetLink_State;                  //(D2147)08 63  网络连接状态
        uint16_t HW_ID;                          //(D2148)08 64  硬件ID
        uint16_t ntcADC1Val[4];                  //(D2149)08 65  存放ntc热敏电阻的ADC
        uint16_t AlmState;                       //(D2153)08 69  报警状态
        uint16_t SysState01;                     //(D2154)08 6A  系统运行状态
        //uint16_t Reserved_HalfWord[154];         //(D2155)08 6B  [154]=230-([D2155]-[D2079])
        uint16_t State_Alarm[10];                //(D2155)08 6B  报警状态
        uint16_t State_SystemErr;                //(D2084)08 7B  系统错误状态
        uint16_t Reserved_HalfWord[143];         //(D2165)08 7C  [154]=230-([D2155]-[D2079])

        /* 占用 40 half-word(16-bit) 40=100-30-30
         * size 80 byte(8-bit)
        * mb start addr is 0x0905(D2309), end addr is 0x092C(D2348)
        * must save 80 byte, no use words set in Reserved[]
        * for example: If use two bytes, must set Reserved[78]
        */                                      //MdAddr
        uint8_t FromDnsServerIP[4];             //(D2309)09 05  IP from dns server
        uint8_t Reserved_Byte[76];              //(D2311)09 07  [76]=80-(([D2311]-[D2309])*2)

    } st;
} param_t;



/* Exported constants --------------------------------------------------------*/
extern flash_param_t gFlashParam;
extern volatile param_t gParam;

extern LtList_st gLtList;
extern uint16_t gLtElemIdx; //雷电流元素索引

extern FS_Elem_st  gFS_Elem;
extern FSS_Elem_st gFSS_Elem;


/* Private functions ---------------------------------------------------------*/
void Parameter_FlashWrite(uint32_t addr, void *pBuf, uint32_t len);
void Parameter_FlashRead(uint32_t addr, void *pBuf, uint32_t len);
void Parameter_Init(void);

/* Thunder current monitor ----------------------------------------*/
void PrintLtElem(LtElem_st LtElem);
void PrintLtList(LtList_st LtList);
void LtListFlashWrite(LtElem_st LtElem);
void LtListFlashRead(uint16_t i, LtElem_st *LtElem);
bool LtListFlashDelete(uint16_t i, LtElem_st *LtElem);
void LtListInit(void);

#endif /* __APP_PARAMETER_H */
