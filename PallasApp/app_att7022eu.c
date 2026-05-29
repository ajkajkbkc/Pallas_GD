
/* Private includes ----------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"
#include <stdbool.h>
#include "app_log.h"
#include "app_att7022eu.h"
#include "app_parameter.h"
#include "app_main.h"
#include "app_tool.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "app_key.h"
#include "app_tm1650.h"

#if  PROD_TYPE == PROD_FSS
/* Private define ------------------------------------------------------------*/
#define ATT7022_CSSet()    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET)
#define ATT7022_CSClr()    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET)

#define  _10_bit    0x400
#define  _12_bit    0x1000
#define  _13_bit    0x2000
#define  _15_bit    0x8000
#define  _16_bit    0x10000
#define  _20_bit    0x100000
#define  _23_bit    0x800000
#define  _24_bit    0x1000000
#define  SYS_STATE_01_ATT7022_Msk       0x0001

/* Private variables ---------------------------------------------------------*/
/* Definitions for att7022Task */
osThreadId_t att7022TaskHandle;
const osThreadAttr_t att7022Task_attributes =
{
    .name = "att7022Task",
    .priority = (osPriority_t) att7022TaskPriority,
    .stack_size = 2048
};


SemaphoreHandle_t gAtt7022Mutex; //队列函数句柄

meter_param_t       gMeterParam;
meter_run_info_t    gMeterRunInfo;
meter_flag_param_t  gFlagMeterParam;

/* Private function prototypes -----------------------------------------------*/
void Att7022euTask(void *argument);
void meter_cali_param_init(void);

/* Private user code ---------------------------------------------------------*/
HAL_StatusTypeDef spi_write_and_read(uint8_t *data, uint16_t bytes_number)
{
    HAL_StatusTypeDef ret;

    if(gAtt7022Mutex == NULL)
    {
        ATT7022_CSClr();  //0
        ret = HAL_SPI_TransmitReceive( &hspi2, data, data, bytes_number, HAL_MAX_DELAY );
        ATT7022_CSSet();  //1
    }
    else
    {
        xSemaphoreTake(gAtt7022Mutex, portMAX_DELAY);
        ATT7022_CSClr();
        ret = HAL_SPI_TransmitReceive( &hspi2, data, data, bytes_number, HAL_MAX_DELAY );
        ATT7022_CSSet();
        xSemaphoreGive(gAtt7022Mutex);
    }
    return ret;
}

uint32_t att7022_read_register(uint8_t addr)
{
    uint32_t regVal;
    uint8_t data[4] = {0};

    data[0] = addr;
    spi_write_and_read(data, 4);
    regVal = data[1] << 16 | data[2] << 8 | (data[3] & 0xFF);

    return regVal;
}

void att7022_write_register(uint8_t addr, uint32_t regVal)
{
    uint8_t data[4];

    data[0] = addr | ATT7022_WRITE_REG;
    data[1] = regVal >> 16;
    data[2] = regVal >> 8;
    data[3] = regVal & 0xFFU;
    spi_write_and_read(data, 4);
}

static bool att7022_spi_is_ok(void)
{
    uint32_t regVal;
    uint8_t errtimes;

    errtimes = 0;
    while(errtimes++ < 10)
    {
        vTaskDelay(10);
        regVal = att7022_read_register(r_DeviceID);
        LOGI("Att7022", "regVal = 0x%04X", regVal);
        if (0x7122A0 == regVal)
        {
            return true;
        }
    }

    return false;
}

/**
  * @brief  读取计量参数
  * @param  None
  * @retval 读取值
  */
unsigned int ATT7022_Get_MeterPara(unsigned char addr)
{
    uint32_t value = 0;

    if(PAR_READ_BIT(gParam.st.SysState01, SYS_STATE_01_ATT7022_Msk))
    {
        return 0;
    }

    if(addr & 0x80)  //读校表寄存器
    {
        att7022_write_register(w_EnRdCali, 0x00005A);
        value = att7022_read_register(addr & 0x7F);
        att7022_write_register(w_EnRdCali, ~0x00005A);
    }
    else
    {
        value = att7022_read_register(addr);
    }

    return value;
}

/**
  * @brief  修复计量模块
  * @param  None
  * @retval None
  */
void Repair_Metering(void)
{
    uint16_t param;
    uint8_t i, addr, first_run;

    gMeterRunInfo.EmuWork = 0;
    att7022_write_register(w_SoftRst, 0x000000); //软复位
    vTaskDelay(50);
    att7022_write_register(w_EnRdCali, 0x00005A);
    first_run = gFlashParam.st.meter_cali[offset_StartSig] == 0xFFFF ? 1 : 0; //第一次启动?
    gMeterRunInfo.CheckSum0 = 0;
    gMeterRunInfo.CheckSum1 = 0;
    for(i = 0; i <= offset_OILevel; i++)
    {
        if(first_run) //读取计量芯片校表参数
        {
            gFlashParam.st.meter_cali[i] = att7022_read_register(ParamOffset_to_RegAddr(i));
        }
        else
        {
            addr = ParamOffset_to_RegAddr(i);
            param = att7022_read_register(addr);
            if(param != gFlashParam.st.meter_cali[i])
            {
                att7022_write_register(addr, gFlashParam.st.meter_cali[i]);
            }
        }
        if(i >= offset_ModeCfg && i <= offset_SAGLevel)
        {
            gMeterRunInfo.CheckSum0 += gFlashParam.st.meter_cali[i];
        }
        else if(i >= offset_Iregion1 && i <= offset_OILevel)
        {
            gMeterRunInfo.CheckSum1 += gFlashParam.st.meter_cali[i];
        }
    }
    att7022_write_register(w_EnRdCali, ~0x00005A);
    if(first_run)
    {
        LOGV("Att7022", "first run init gFlashParam.st.meter_cali.");
        meter_cali_param_init();
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
    }
    else
    {
        gMeterRunInfo.EmuWork = 1;
    }
}

/**
  * @brief  读取电压
  * @param  phase 0/1/2 => A/B/C
  * @retval None
  */
float Read_Voltage(uint8_t phase)
{
    uint32_t itemp;
    float ftemp;

    itemp = att7022_read_register(r_UaRms + phase);  //A,B,C相电流
    ftemp = (float)itemp / _13_bit;

    return ftemp;
}

/**
  * @brief  校准电压偏移
  * @param  None
  * @retval None
  */
void Cali_Offset_Voltage(void)
{
    uint8_t i, j;
    uint16_t times;
    uint32_t Vol[3];

    times = 6;

    for(i = 0; i < 3; i++)
    {
        Vol[i] = 0;
        att7022_write_register(w_UgainA + i, 0x0000);
        att7022_write_register(w_UoffsetA + i, 0x0000);
    }
    vTaskDelay(2000);  //清零增益后需等待

    //分相
    for(i = 0; i < times; i++)
    {
        for(j = 0; j < 3; j++)
        {
            Vol[j] += att7022_read_register(r_UaRms + j);
        }
        vTaskDelay(100);
    }
    for(i = 0; i < 3; i++)
    {
        Vol[i] /= times;  //取平均值
        //UrmsOffset=(Urms^2)/(2^15)
        Vol[i] *= Vol[i];
        Vol[i] >>= 15;
        gFlashParam.st.meter_cali[offset_UoffsetA + i] = (uint16_t)Vol[i];
    }
    Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));

    gMeterRunInfo.EmuWork = EMU_INIT;
}

/**
  * @brief  校准电压增益
  * @param  fCali_Vol 标准源输出电压值
  * @retval None
  */
void Cali_Gain_Voltage(float fCali_Vol)
{
    uint8_t i, j;
    uint16_t times;
    float fVol[3];

    times = 6;

    //复位增益和偏移寄存器
    for(i = 0; i < 3; i++)
    {
        att7022_write_register(w_UgainA + i, 0x0000);
        fVol[i] = 0;
    }
    vTaskDelay(2000);  //清零增益后需等待

    //多次采
    for(i = 0; i < times; i++)
    {
        for(j = 0; j < 3; j++)
        {
            fVol[j] += Read_Voltage(j);
        }
        vTaskDelay(100);
    }

    //计算
    for(i = 0; i < 3; i++)
    {
        fVol[i] /= (float)times;  //取平均值
        /* 被测量示值Ut   被测量真值U0
           Ugain = U0/Ut - 1
           Ugain >= 0, GU1 = INT[Ugain*2^15]
           Ugain <  0, GU1 = INT[2^16+Ugain*2^15] */
        fVol[i] = fCali_Vol / fVol[i];
        fVol[i] -= 1;
        if(fVol[i] < 0)
        {
            fVol[i] *= _15_bit;
            fVol[i] += _16_bit;
        }
        else
        {
            fVol[i] *= _15_bit;
        }
        gFlashParam.st.meter_cali[offset_UgainA + i] = (uint16_t)fVol[i];
    }
    Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));

    gMeterRunInfo.EmuWork = EMU_INIT;
}

/**
  * @brief  读取电流
  * @param  phase 0/1/2 => A/B/C
  * @retval None
  */
float Read_Current(uint8_t phase)
{
    uint32_t itemp;
    float ftemp;

    itemp = att7022_read_register(r_IaRms + phase);  //A,B,C相电流
    ftemp = (float)itemp / _13_bit;
    ftemp /= gFlashParam.st.N_Ib_ATT7022[phase];

    return ftemp;
}

/**
  * @brief  校准电流偏移
  * @param  None
  * @retval None
  */
void Cali_Offset_Current(void)
{
    uint8_t i, j;
    uint16_t times;
    uint32_t Cur[3], Curt;

    times = 6;

    Curt = 0;
    att7022_write_register(w_IRmsoffsetT, 0x0000);
    for(i = 0; i < 3; i++)
    {
        Cur[i] = 0;
        att7022_write_register(w_IgainA + i, 0x0000);
        att7022_write_register(w_IoffsetA + i, 0x0000);
    }
    vTaskDelay(2000);  //清零增益后需等待

    //在分相有效值增益校正之前，进行ItRmsoffset校正(校表参数0x6A)。
    for(i = 0; i < times; i++)
    {
        Curt += att7022_read_register(r_ItRms);
        vTaskDelay(100);
    }
    Curt /= times;  //取平均值
    Curt *= Curt;
    Curt >>= 15;
    gFlashParam.st.meter_cali[offset_IRmsoffsetT] = (uint16_t)Curt;

    //分相
    for(i = 0; i < times; i++)
    {
        for(j = 0; j < 3; j++)
        {
            Cur[j] += att7022_read_register(r_IaRms + j);
        }
        vTaskDelay(100);
    }
    for(i = 0; i < 3; i++)
    {
        Cur[i] /= times;  //取平均值
        //IrmsOffset=(Irms^2)/(2^15)
        Cur[i] *= Cur[i];
        Cur[i] >>= 15;
        gFlashParam.st.meter_cali[offset_IoffsetA + i] = (uint16_t)Cur[i];
    }
    Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));

    gMeterRunInfo.EmuWork = EMU_INIT;
}

/**
  * @brief  校准电流增益
  * @param  fCali_Cur 标准源输出电流值
  * @retval None
  */
void Cali_Gain_Current(float fCali_Cur)
{
    uint8_t i, j;
    uint16_t times;
    float fCur[3];

    times = 6;

    //复位增益和偏移寄存器
    for(i = 0; i < 3; i++)
    {
        att7022_write_register(w_IgainA + i, 0x0000);
        fCur[i] = 0;
    }
    vTaskDelay(2000);  //清零增益后需等待

    //多次采电流
    for(i = 0; i < times; i++)
    {
        for(j = 0; j < 3; j++)
        {
            fCur[j] += Read_Current(j);
        }
        vTaskDelay(100);
    }

    //计算
    for(i = 0; i < 3; i++)
    {
        fCur[i] /= (float)times;  //取平均值
        /* 被测量示值It   被测量真值I0
           Igain = I0/It - 1
           Igain >= 0, GI1 = INT[Igain*2^15]
           Igain <  0, GI1 = INT[2^16+Igain*2^15] */
        fCur[i] = fCali_Cur / fCur[i];
        fCur[i] -= 1;
        if(fCur[i] < 0)
        {
            fCur[i] *= _15_bit;
            fCur[i] += _16_bit;
        }
        else
        {
            fCur[i] *= _15_bit;
        }
        gFlashParam.st.meter_cali[offset_IgainA + i] = (uint16_t)fCur[i];
    }
    Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));

    gMeterRunInfo.EmuWork = EMU_INIT;
}

/**
  * @brief  校准电流比例系数N
  * @param  fCali_Cur 标准源输出电流值
  * @retval None
  */
void Cali_N_Current(float fCali_Cur)
{
    uint8_t i, j;
    uint16_t times;
    uint32_t utemp;
    float fCur[3];

    times = 6;

    for(i = 0; i < 3; i++)
    {
        fCur[i] = 0;
    }
    //多次采电流
    for(i = 0; i < times; i++)
    {
        for(j = 0; j < 3; j++)
        {
            utemp = att7022_read_register(r_IaRms + j);
            fCur[j] += (float)utemp / _13_bit;
        }
        vTaskDelay(100);
    }

    //计算
    for(i = 0; i < 3; i++)
    {
        fCur[i] /= times;  //取平均值
        gFlashParam.st.N_Ib_ATT7022[i] = fCur[i] / fCali_Cur;
    }
    Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));

    gMeterRunInfo.EmuWork = EMU_INIT;
}

/**
  * @brief  读取计量参数
  * @param  None
  * @retval None
  */

void Read_MeterPara(void)
{
    uint8_t i;
    float ftemp, fstartup;

    fstartup = (float)FSS_Current_Startup / 10;
    //读取A,B,C相电流-----------------------------------------------------------
    for (i = 0; i < 3; i++)
    {
        ftemp = Read_Current(i);
        ftemp = ftemp < fstartup ? 0 : ftemp;
        gFSS_Elem.st.Cur[i] = (uint16_t)(ftemp * 10);
    }
}
/**
  * @brief  初始化计量校表参数
  * @param  None
  * @retval None
  */

void meter_cali_param_init(void)
{
    gFlashParam.st.meter_cali[offset_ModeCfg] = 0xB92A;
    gFlashParam.st.meter_cali[offset_PGACtrl] = 0x0000;
    gFlashParam.st.meter_cali[offset_EMUCfg] = 0x0804;
    gFlashParam.st.meter_cali[offset_ModuleCfg] = 0x3427;

    gFlashParam.st.meter_cali[offset_IRmsoffsetT] = 0x0670;
    gFlashParam.st.meter_cali[offset_IoffsetA] = 0x0C00;
    gFlashParam.st.meter_cali[offset_IoffsetB] = 0x0C00;
    gFlashParam.st.meter_cali[offset_IoffsetC] = 0x0C00;

    gFlashParam.st.meter_cali[w_IgainA] = 0x0931;
    gFlashParam.st.meter_cali[w_IgainB] = 0x0931;
    gFlashParam.st.meter_cali[w_IgainC] = 0x0931;
}

/**
  * @brief  初始化计量任务
  * @param  None
  * @retval None
  */
void Init_TaskMetering(void)
{
    gMeterRunInfo.EmuWork = 0;
    gMeterRunInfo.CheckSum0 += 0x55555555;
    gMeterRunInfo.CheckSum1 += 0x55555555;
}

/**
  * @brief  新建串口线程（任务）
  * @param  None
  * @retval None
  */
void osThreadNew_att7022euTask(void)
{
    gAtt7022Mutex = xSemaphoreCreateMutex();
    att7022TaskHandle = osThreadNew(Att7022euTask, NULL, &att7022Task_attributes);
}

void Att7022euTask(void *argument)
{
    LOGD("Att7022", "%s RUN. Free heap size is %d bytes", __func__, xPortGetFreeHeapSize());

    Init_TaskMetering();

    att7022_write_register(w_SoftRst, 0x000000); //软复位

    vTaskDelay(50);
    if(!att7022_spi_is_ok())
    {
        LOGE("Att7022", "Delete ATT7022Task");
        PAR_SET_BIT(gParam.st.SysState01, SYS_STATE_01_ATT7022_Msk);
        vTaskDelete(NULL); //删除任务
    }
    PAR_CLEAR_BIT(gParam.st.SysState01, SYS_STATE_01_ATT7022_Msk);

    for(;;)
    {
        switch(gMeterRunInfo.EmuWork)
        {
        case EMU_INIT:
            Repair_Metering();
            break;

        case EMU_RUNNING:
            Read_MeterPara();
            break;

        case EMU_CALI_OFFSET_CUR:
            Cali_Offset_Current();
            break;

        case EMU_CALI_GAIN_CUR:
            Cali_Gain_Current(gParam.st.fCali_Cur);
            break;

        case EMU_CALI_N_CUR:
            Cali_N_Current(gParam.st.fCali_Cur);
            break;

        default:
            gMeterRunInfo.EmuWork = EMU_INIT;
            break;
        }
        osDelay(500);
    }
}

#endif
