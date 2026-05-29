
/* Private includes ----------------------------------------------------------*/
#include "main.h"

#include "app_main.h"
#include "app_log.h"
#include "app_uart.h"
#include "app_led.h"
#include "app_key.h"
#include "app_sspd_input.h"
#include "app_ntc.h"
#include "app_parameter.h"
#include "app_thunder.h"
#include "internet.h"
#include "app_collect.h"
#include "app_fs_input.h"
#include "ds18b20.h"
#include "app_att7022.h"
#include "app_att7022eu.h"
#include "app_etcr2900.h"
#include "app_rn8209d.h"

#include "app_oled.h"
/* Private define ------------------------------------------------------------*/

/* Private variables ---------------------------------------------------------*/

/* Private function prototypes -----------------------------------------------*/
uint16_t sspd_life_cal(int16_t *t, uint16_t *sw, uint16_t m);
uint16_t fs_life_cal(uint16_t n, uint16_t m, uint16_t Ia, uint16_t Ib, uint16_t Ic, uint16_t t1, uint16_t t2);



/* Private user code ---------------------------------------------------------*/

/**
  * @brief  外部中断回传函数
  * @param  GPIO_Pin GPIO引脚
  * @retval None
  */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    //LOGW("app_main", "!!!!!");   //better not printf log in interrupt
    switch (GPIO_Pin)
    {
#if PROD_TYPE == PROD_FSS
    case W5500_INT_Pin://GPIO_PIN_4

        break;

    case GPIO_PIN_6://PC6
        gPeCount++;
        PeTimer_Reset_FromISR();
        break;

    case GPIO_PIN_10://PC10
        gL1Count++;
        L1Timer_Reset_FromISR();
        break;

    case GPIO_PIN_11://PC11
        gL2Count++;
        L2Timer_Reset_FromISR();
        break;

    case FSS_COUNT_Pin://GPIO_PIN_13
        extiTrig_SSPD_LtTimes_FromISR();
        break;

#elif PROD_TYPE == PROD_FL
    case LT_P_EXTI2_Pin://GPIO_PIN_2
        extiTrig_Thunder_FromISR(LT_POLARITY_P);
        break;

    case LT_N_EXTI3_Pin://GPIO_PIN_3
        extiTrig_Thunder_FromISR(LT_POLARITY_N);
        break;

#elif PROD_TYPE == PROD_FS
    case FS_COUNT_Pin://GPIO_PIN_2
        extiTrig_FS_LtTimes_FromISR();
        break;

#endif

    default:
        break;
    }
}


/**
  * @brief  Open some task thread.
  * @param  None
  * @retval None
  */
void osThreadNew_Task(void)
{
    osThreadNew_uartTask();
    osThreadNew_ledTask();
    if(gFlashParam.st.TUBEEnable)
    {
        osThreadNew_keyTask();
    }
    else
    {
#if PROD_TYPE == PROD_FSS
        osThreadNew_keyOled();
#endif
    }
#if PROD_TYPE == PROD_FSS
    osThreadNew_sspd_inputTask();
    if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM4) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA4) )
    {
        osThreadNew_L3_inputTask();
    }
    osThreadNew_ntcTask();

    if((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA4)  //三相全电流
    {
        osThreadNew_att7022euTask();
    }
    else if((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2)  //单相全电流
    {
        gFSS_Elem.st.Cur[1] = FSS_USELESS_PARAM_DEFAULT;
        gFSS_Elem.st.Cur[2] = FSS_USELESS_PARAM_DEFAULT;
        osThreadNew_rn8209dTask();
    }
    else
    {
        gFSS_Elem.st.Cur[0] = FSS_USELESS_PARAM_DEFAULT;
        gFSS_Elem.st.Cur[1] = FSS_USELESS_PARAM_DEFAULT;
        gFSS_Elem.st.Cur[2] = FSS_USELESS_PARAM_DEFAULT;
    }

#elif PROD_TYPE == PROD_FL
    osThreadNew_thunderTask();


#elif PROD_TYPE == PROD_FS
    osThreadNew_fs_inputTask();
    if( (gFlashParam.st.Prod_Param & PARAM_XX) != PARAM_DES4)
    {
        osThreadNew_ds18b20Task();
        osThreadNew_att7022Task();
    }


#elif PROD_TYPE == PROD_FR
    osThreadNew_R2900Task();


#elif PROD_TYPE == PROD_FD
    osThreadNew_att7022Task();


#endif

    if(gFlashParam.st.Prod_Protocol & PROTOCOL_FLKMQTT)
    {
        osThreadNew_collectTask();
    }

    if(gFlashParam.st.Prod_Protocol > PROTOCOL_MB)
    {
        osThreadNew_internetTask();
    }
}

/**
  * @brief  Function implementing the TheDefaultTask thread.
  * @param  None
  * @retval None
  */
void TheDefaultTask(void)
{
    LOGW("app_main", "SystemCoreClock = %d", SystemCoreClock);

    for(;;)
    {
        osDelay(1000);
        HAL_IWDG_Refresh(&hiwdg);

#if PROD_TYPE == PROD_FSS
        gFSS_Elem.st.Life = sspd_life_cal(gFSS_Elem.st.Tmp, gFSS_Elem.st.SW, gFSS_Elem.st.LtNum);
#elif PROD_TYPE == PROD_FS
        gFS_Elem.st.Life = fs_life_cal(gFS_Elem.st.YL, gFS_Elem.st.LtNum, gFS_Elem.st.CurA, gFS_Elem.st.CurB, gFS_Elem.st.CurC, gFS_Elem.st.Tmp1, gFS_Elem.st.Tmp2);
#endif

        gParam.st.SecCnt++;
        gFlashParam.st.SecCntAll++;
        if(gParam.st.SecCnt % 3 == 0)  //save SecCntAll in BKP
        {
            //LOGI("app_main", "%d(%d)Free heap size is %d bytes", gParam.st.SecCnt, gFlashParam.st.SecCntAll, xPortGetFreeHeapSize());

            HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR41, gFlashParam.st.SecCntAll);
            HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR42, (gFlashParam.st.SecCntAll >> 16));
        }

    }
}

/* ---------------------------------- other function ---------------------------------------------- */
/*   |          影响参数                | 结果 |               可设门限M与影响系数K
参数 | 温度最大值 任意一路脱扣 雷击次数 | 寿命 | 温度阈值  雷击次数系数 温度系数
符号 |     th          sw         m     |   y  |    Mt          Km         Kt
单位 |     ℃           /          /     |   %  |    ℃           /          /
寿命y最大值为100.0%，温度th是每一路压敏片温度的最大值，默认：温度阈值75.0℃，雷击次数影响系数Km=0.1，温度影响系数Kt=0.1
 y = 100 - [100*sw + Km*m + Kt*(th-Mt)]
在程序中以上参数均放大10倍。例子：返回的寿命值由原来100变为1000，输入的温度1值由原来的26.5变为265，温度系数由原来的0.1变为1。
由此读出的值是实际值的10倍，通过通讯协议读出后再缩小10倍变回原有的值。
*/
/**
  * @brief  智能型电涌保护器SPD寿命计算
  * @param  t  温度
  * @param  sw 脱扣
  * @param  m  雷击次数
  * @retval life
  */
uint16_t sspd_life_cal(int16_t *t, uint16_t *sw, uint16_t m)
{
    uint16_t y = 1000;
    int16_t th;
    int16_t wMt = gFlashParam.st.Life_Temp_Up;
    float fKm = (float)gFlashParam.st.Life_LT_K / 100.0;
    float fKt = (float)gFlashParam.st.Life_Temp_K / 100.0;

    //脱扣
    if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
    {
        if( (sw[0] != 0) || (sw[1] != 0))
        {
            return 0;
        }
    }
    else
    {
        if( (sw[0] != 0) || (sw[1] != 0) || (sw[2] != 0) || (sw[3] != 0) )
        {
            return 0;
        }
    }

    //雷击计数
    y -= fKm * m;

    //温度
    if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
    {
        if((t[0] > wMt) || (t[1] > wMt))
        {
            th = t[0] > t[1] ? t[0] : t[1];
            y -= fKt * (th - wMt);
        }
    }
    else
    {
        if((t[0] > wMt) || (t[1] > wMt) || (t[2] > wMt) || (t[3] > wMt))
        {
            th = t[0] > t[1] ? t[0] : t[1];
            th = th > t[2] ? th : t[2];
            th = th > t[3] ? th : t[3];
            y -= fKt * (th - wMt);
        }
    }

    if(y > 1000)
    {
        return 0;
    }

    return y;
}

/*   |                 影响参数                    | 结果 |               可设门限M与影响系数K
参数 | 温度1 温度2 3路所测最大漏流值 遥信 雷击次数 | 寿命 | 温度差阈值 漏流阈值 雷击次数系数 温度系数 漏电流系数
符号 |  t1    t2           im         n       m    |   y  |    Mt        Mi          Km         Kt        Ki
单位 |  ℃     ℃           uA         /       /    |   %  |    ℃        uA           /          /         /
寿命最大值为100.0%，温度差Δt=|t1-t2|，默认：雷击次数影响系数Km=0.1，温度影响系数Kt=0.1，漏电流影响系数Ki=0.1
两路温度中有65535(未连接温度传感器)时，寿命不通过温度判断
1.当Δt > Mt, im > Mi时
 y = 100 - [100*n + Km*m + Kt*(Δt-Mt) + Ki*(im-Mi)]
2.当Δt > Mt时
 y = 100 - [100*n + Km*m + Kt*(Δt-Mt)]
3.当im > Mi时
 y = 100 - [100*n + Km*m + Ki*(im-Mi)]
在程序中以上参数均放大10倍。例子：返回的寿命值由原来100变为1000，输入的温度1值由原来的26.5变为265，温度系数由原来的0.1变为1。
由此读出的值是实际值的10倍，通过通讯协议读出后再缩小10倍变回原有的值。
*/
/**
  * @brief  防雷器监测模块SPD寿命计算
  * @param  n 遥信
  * @param  m 雷击次数
  * @param  I 漏流
  * @param  t 温度
  * @retval None
  */
uint16_t fs_life_cal(uint16_t n, uint16_t m, uint16_t Ia, uint16_t Ib, uint16_t Ic, uint16_t t1, uint16_t t2)
{
    uint16_t y = 1000;
    uint16_t im;
    uint16_t temp;

    uint16_t wMt = gFlashParam.st.Life_Temp_Up;
    uint16_t wMi = gFlashParam.st.Life_Cur_Up;
    float fKm = (float)gFlashParam.st.Life_LT_K / 100.0;
    float fKt = (float)gFlashParam.st.Life_Temp_K / 100.0;
    float fKi = (float)gFlashParam.st.Life_Cur_K / 100.0;

    if(0 != n)
    {
        return 0;
    }

    y -= fKm * m;

    if((Ia > wMi) || (Ib > wMi) || (Ic > wMi))
    {
        im = Ia > Ib ? Ia : Ib;
        im = im > Ic ? im : Ic;

        y -= fKi * (im - wMi);
    }

    if((t1 == 0xffff) || (t2 == 0xffff))
        temp = 0;
    else if( (t1 & 0x8000) && (t2 & 0x8000)) //温度都为负 不计算温差
        temp = 0;
    else if(t1 & 0x8000)
        temp = (t1 & 0x7fff) + t2;
    else if(t2 & 0x8000)
        temp = (t2 & 0x7fff) + t1;
    else
    {
        if(t1 > t2)
            temp = t1 - t2;
        else
            temp = t2 - t1;
    }
    if(temp > wMt)
    {
        y -= fKt * (temp - wMt);
    }

    if(y > 1000)
        return 0;

    return y;
}
