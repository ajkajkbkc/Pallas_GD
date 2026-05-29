
/* Private includes ----------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"
#include <math.h>
#include "app_oled.h"
#include "app_ntc.h"
#include "app_log.h"
#include "app_parameter.h"

/* Private define ------------------------------------------------------------*/
#define R_REF      10000.0  // Balance resistor(Pull-up resistor)
#define T_ROOM     298.15   // Room temp(uint: Kelvin) 273.15 Kelvin = 0 Celsius
#define	R_ROOM     10000.0  // Resistance at room temp
#define B          3455.0   // B coefficient
#define MAX_ADC    4095.0   // Maximum ADC value (10-bit ADC)
#define U_MCU      3300.0   // MCU standard voltage (uint : mV)
#define e          2.7183   // Natural number
/*
  T_ROOM : 298.15K (25°C)
        |
   GND.||_______| |_______
       ||       | |       |
        |                 |     R_ROOM : 10000 Ω
               _____      |         ___ /        |
  U_MCU |_____|     |_____|________|   / |_______||. GND
        |     |_____|   PA4,PA5    |_ /__|       ||
               R_REF              ___/           |
*/



/* Private variables ---------------------------------------------------------*/
/* Definitions for ntcTask */
osThreadId_t ntcTaskHandle;
const osThreadAttr_t ntcTask_attributes =
{
    .name = "ntcTask",
    .priority = (osPriority_t) ntcTaskPriority,
    .stack_size = 1024
};


/* Private function prototypes -----------------------------------------------*/
void NtcTask(void *argument);

void SSPD_Tmp2Cur(void);


/* Private user code ---------------------------------------------------------*/
/**
  * @brief  通过采样的AD值计算出电压值
  * @param  adcVal：ad采样值
  * @retval 计算出的电压值(uint: mV)
  */
static uint16_t Calculate_Voltage(uint16_t adcVal)
{
    uint16_t voltage;

    if(adcVal > MAX_ADC)
    {
        adcVal = MAX_ADC;
    }
    voltage = adcVal * U_MCU / MAX_ADC;
    //LOGI("app_ntc", "voltage = %4d mV", voltage);

    return voltage;
}

/**
  * @brief  通过电压计算热敏电阻阻值
  * @param  voltage：电压(uint: mV)
  * @retval 阻值(uint: Ω)
  */
static uint32_t Calculate_Res(uint16_t voltage)
{
    uint32_t Res = 0;

    if(voltage >= U_MCU)
    {
        voltage = U_MCU - 1;
    }
    else if(voltage == 0)
    {
        voltage = 1;
    }
    Res = R_REF / (U_MCU - voltage) * voltage;
    //LOGI("app_ntc", "ntc Res = %8d", Res);

    return Res;
}

/**
  * @brief  通过热敏电阻阻值计算温度
  * @param  Res: 阻值
  * @retval 温度(放大10倍的温度，如返回250，则是25.0℃)
  */
static int16_t Calculate_NTCTemperature(uint32_t Res)
{
    double temperature = 0;
    int16_t temp;

    /*
    *               B
    *   T = ______________________
    *
    *         /                   \
    *         |      R_THERM      |
    *         | _________________ |
    *      ln |             -B    |
    *         |            ------ |
    *         |            T_ROOM |
    *         | R_ROOM * e        |
    *         \                   /
    */

    temperature = B / log(Res / (R_ROOM * pow(e, (-B / T_ROOM))));
    temperature -= 273.15;
    //LOGI("app_ntc", "ntc temperature = %3.1f", temperature);

    temp = (int16_t)(temperature * 10);

    return temp;
}

/**
  * @brief  adc init
  * @param  None
  * @retval None
  */
static void ntc_adc_init(void)
{
    /* Run the ADC calibration */
    if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK)
    {
        /* Calibration Error */
        Error_Handler();
    }

    /* Start ADC conversion on regular group with transfer by DMA */
    if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)gParam.st.ntcADC1Val, USER_NTC_MAX) != HAL_OK)
    {
        /* Start Error */
        Error_Handler();
    }
}

/**
  * @brief  一阶滤波
  * @param  usOld: old value
  * @param  usNew: new value
  * @param  usBw: Filter Band width
  * @retval It contains latest available average
  */
static uint16_t CalcAvTemp(uint16_t usOld, uint16_t usNew, uint16_t usBW)
{
    uint32_t wtemp;

    wtemp =  (uint32_t)usBW - 1u;
    wtemp *= (uint32_t)usOld;
    wtemp += usNew;
    wtemp /= (uint32_t)usBW;

    return (uint16_t)wtemp;
}

void first_get_temp(void)
{
    uint8_t i;
    uint32_t usTemp;

    for(i = USER_NTC_1; i < USER_NTC_MAX; i++)
    {
        usTemp = Calculate_Voltage(gParam.st.ntcADC1Val[i]);
        usTemp = Calculate_Res(usTemp);
        gFSS_Elem.st.Tmp[i] = Calculate_NTCTemperature(usTemp);
        //LOGI("app_ntc", "gFSS_Elem.st.Tmp[%d] = %6d", i, gFSS_Elem.st.Tmp[i]);
    }
}

/**
  * @brief  获取温度进程
  * @param  None
  * @retval None
  */
static void Get_Temperature_Process(void)
{
    uint8_t i;
    uint32_t usTemp;

    for(i = USER_NTC_1; i < USER_NTC_MAX; i++)
    {
        usTemp = Calculate_Voltage(gParam.st.ntcADC1Val[i]);
        usTemp = Calculate_Res(usTemp);
        usTemp = Calculate_NTCTemperature(usTemp);

        if(i > 1)  //4路温度的后面2路
        {
            if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
            {
                gFSS_Elem.st.Tmp[i] = FSS_USELESS_PARAM_DEFAULT;  //默认
                continue;
            }
        }
        gFSS_Elem.st.Tmp[i] = CalcAvTemp(gFSS_Elem.st.Tmp[i], usTemp, gFlashParam.st.NTC_LowPassFilterBW);
        
        if(gFSS_Elem.st.Tmp[0] >= gFlashParam.st.SPD_Temp_Up)
        {
            SET_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_T1_Msk);   
        }
        else
        {
            CLEAR_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_T1_Msk);   
        }
        if(gFSS_Elem.st.Tmp[1] >= gFlashParam.st.SPD_Temp_Up)
        {
            SET_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_T2_Msk);   
        }
        else
        {
            CLEAR_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_T2_Msk);   
        }
        if(gFSS_Elem.st.Tmp[2] >= gFlashParam.st.SPD_Temp_Up)
        {
            SET_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_T3_Msk);   
        }
        else
        {
            CLEAR_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_T3_Msk);   
        }
        if(gFSS_Elem.st.Tmp[3] >= gFlashParam.st.SPD_Temp_Up)
        {
            SET_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_TN_Msk);   
        }
        else
        {
            CLEAR_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_TN_Msk);   
        }
        //LOGI("app_ntc", "gFSS_Elem.st.Tmp[%d] = %6d", i, gFSS_Elem.st.Tmp[i]);
    }
}

/**
  * @brief  新建线程（任务）
  * @param  None
  * @retval None
  */
void osThreadNew_ntcTask(void)
{
    ntcTaskHandle = osThreadNew(NtcTask, NULL, &ntcTask_attributes);
}

/**
  * @brief  Function implementing the ntcTask thread.
  * @param  argument: Not used
  * @retval None
  */
void NtcTask(void *argument)
{
    LOGD("app_ntc", "%s RUN. Free heap size is %d bytes", __func__, xPortGetFreeHeapSize());

    ntc_adc_init();
    osDelay(1000);
    first_get_temp();

    for(;;)
    {
        osDelay(1000);

        Get_Temperature_Process();
        //SSPD_Tmp2Cur();
    }
}
#if  PARAM_TYPE == PARAM_DEA4 || PARAM_TYPE == PARAM_DEM4
#define TEMP2CUR_TEMPMIN    250  //最小温度-25.0
#define TEMP2CUR_MULTIPLE   3
/**
  * @brief  计算电流
  * @param  None
  * @retval None
  */
void SSPD_Tmp2Cur(void)
{
    if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM4) )
    {
        gFSS_Elem.st.Cur[0] = FSS_USELESS_PARAM_DEFAULT;
        gFSS_Elem.st.Cur[1] = FSS_USELESS_PARAM_DEFAULT;
        gFSS_Elem.st.Cur[2] = FSS_USELESS_PARAM_DEFAULT;
    }
    else if(((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA4))
    {
        //CurA
        if(gFSS_Elem.st.L1 || gFSS_Elem.st.SW[0] || gFSS_Elem.st.PE)
        {
            gFSS_Elem.st.Cur[0] = 0;
        }
        else
        {
            gFSS_Elem.st.Cur[0] = (gFSS_Elem.st.Tmp[0] + TEMP2CUR_TEMPMIN) * TEMP2CUR_MULTIPLE;
        }

        //CurB and CurC
        if((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2)
        {
            gFSS_Elem.st.Cur[1] = FSS_USELESS_PARAM_DEFAULT;
            gFSS_Elem.st.Cur[2] = FSS_USELESS_PARAM_DEFAULT;
        }
        else if((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA4)
        {
            if(gFSS_Elem.st.L2 || gFSS_Elem.st.SW[1] || gFSS_Elem.st.PE)
            {
                gFSS_Elem.st.Cur[1] = 0;
            }
            else
            {
                gFSS_Elem.st.Cur[1] = (gFSS_Elem.st.Tmp[1] + TEMP2CUR_TEMPMIN) * TEMP2CUR_MULTIPLE;
            }

            if(gFSS_Elem.st.L3 || gFSS_Elem.st.SW[2] || gFSS_Elem.st.PE)
            {
                gFSS_Elem.st.Cur[2] = 0;
            }
            else
            {
                gFSS_Elem.st.Cur[2] = (gFSS_Elem.st.Tmp[2] + TEMP2CUR_TEMPMIN) * TEMP2CUR_MULTIPLE;
            }
        }
    }
}


#endif
