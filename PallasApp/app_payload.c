
/* Private includes ----------------------------------------------------------*/
#include <string.h>
#include "cmsis_os.h"
#include "app_payload.h"
#include "app_log.h"
#include "app_rtc.h"
#include "app_parameter.h"
#include "app_collect.h"
#include "app_tool.h"
#include "CJSON.h"
#include "app_uart.h"
/* Private define ------------------------------------------------------------*/
#include "mqtt.h"


/* Private variables ---------------------------------------------------------*/
__IO uint8_t gPyldRtu_Idx = 0;
__IO uint8_t gPyldP_Idx = 0;
__IO uint8_t gPyldOneP_Idx = 0;


/* Private function prototypes -----------------------------------------------*/



/* Private user code ---------------------------------------------------------*/



/**
  * @brief  判断控制点payload类型
  * @param  Rtu_Type: 产品类型
  * @param  OneRtuCtrlP_Idx: 各产品的第几个数据
  * @retval
  */
uint8_t Handle_RtuCtrlP_PyldType(uint8_t Rtu_Type, uint8_t OneRtuCtrlP_Idx)
{
    uint8_t ret;

    if( (Rtu_Type == TYPE_DES3) || (Rtu_Type == TYPE_DES4) || (Rtu_Type == TYPE_DES9) || (Rtu_Type == TYPE_DESA) )
    {
        if(OneRtuCtrlP_Idx < 3) //遥信 空开 接地
        {
            ret = PYLD_IO_TYPE;
        }
        else if(OneRtuCtrlP_Idx == 3) //雷击计数
        {
            ret = PYLD_X1_ANALOG_TYPE;
        }
        else if( (OneRtuCtrlP_Idx == 7) || (OneRtuCtrlP_Idx == 8) ) //温度
        {
            ret = PYLD_X10_N_ANALOG_TYPE;
        }
        else  //电压 电流 寿命
        {
            ret = PYLD_X10_ANALOG_TYPE;
        }
    }
		else if(Rtu_Type == TYPE_ESM3)
    {
        if(OneRtuCtrlP_Idx < 3) //遥信 空开 接地
        {
            ret = PYLD_IO_TYPE;
        }
        else if(OneRtuCtrlP_Idx == 3) //雷击计数
        {
            ret = PYLD_X1_ANALOG_TYPE;
        }
				else  if(OneRtuCtrlP_Idx <= 10 && OneRtuCtrlP_Idx >= 5)//电压
        {
            ret = PYLD_X10_ANALOG_TYPE;
        }
        else if(OneRtuCtrlP_Idx <= 12 && OneRtuCtrlP_Idx >= 11) //温度
        {
            ret = PYLD_X10_N_ANALOG_TYPE;
        }
				else  if(OneRtuCtrlP_Idx == 14)//寿命
        {
            ret = PYLD_X10_ANALOG_TYPE;
        }
    }
    else if((Rtu_Type == TYPE_DEP4) || (Rtu_Type == TYPE_ESM0))
    {
        if(OneRtuCtrlP_Idx < 3) //遥信 空开 接地
        {
            ret = PYLD_IO_TYPE;
        }
        else if(OneRtuCtrlP_Idx == 3) //雷击计数
        {
            ret = PYLD_X1_ANALOG_TYPE;
        }
        else if(OneRtuCtrlP_Idx == 4) //温度
        {
            ret = PYLD_X10_N_ANALOG_TYPE;
        }
    }
    else if(Rtu_Type == TYPE_G1A3)
    {
        if( (OneRtuCtrlP_Idx == 0) || (OneRtuCtrlP_Idx == 1) ) //采集次数 采集频率
        {
            ret = PYLD_X1_ANALOG_TYPE;
        }
        else  //主地网 辅助地网1 辅助地网2
        {
            ret = PYLD_X100_ANALOG_TYPE;
        }
    }
		else if(Rtu_Type == TYPE_G2A3)
    {
        if(OneRtuCtrlP_Idx == 3)//主地网
        {
            ret = PYLD_X100_ANALOG_TYPE;
        }
        else
        {
            ret = PYLD_X1_ANALOG_TYPE;
        }
    }
    else if( (Rtu_Type == TYPE_M1AI) || (Rtu_Type == TYPE_L2AI) )
    {
        if((OneRtuCtrlP_Idx == 1) || (OneRtuCtrlP_Idx >= 4) ) //峰值 电荷量 单位能量
        {
            ret = PYLD_X10_ANALOG_TYPE;
        }
        else if(OneRtuCtrlP_Idx == 2)  //极性
        {
            ret = PYLD_IO_TYPE;
        }
        else //雷击次数 持续时间
        {
            ret = PYLD_X1_ANALOG_TYPE;
        }
    }
    else if( Rtu_Type == TYPE_LDA1 )
    {
        ret = PYLD_X10_ANALOG_TYPE;
    }
    else if( (Rtu_Type == TYPE_DEM2) || (Rtu_Type == TYPE_DEM4) )
    {
        if(OneRtuCtrlP_Idx < 4) //电压状态1 接地 脱扣1 脱扣2
        {
            ret = PYLD_IO_TYPE;
        }
        else if(OneRtuCtrlP_Idx < 5) //计数
        {
            ret = PYLD_X1_ANALOG_TYPE;
        }
        else if(OneRtuCtrlP_Idx < 6) //电流1
        {
            ret = PYLD_X10_ANALOG_TYPE;
        }
        else if(OneRtuCtrlP_Idx < 8) //温度1 温度2
        {
            ret = PYLD_X10_N_ANALOG_TYPE;
        }
        else if(OneRtuCtrlP_Idx < 9) //寿命
        {
            ret = PYLD_X10_ANALOG_TYPE;
        }
        else if(OneRtuCtrlP_Idx < 13)  //电压状态2 电压状态3 脱扣3 脱扣4
        {
            ret = PYLD_IO_TYPE;
        }
        else if(OneRtuCtrlP_Idx < 15)  //电流2 电流3
        {
            ret = PYLD_X10_ANALOG_TYPE;
        }
        else  //温度3 温度4
        {
            ret = PYLD_X10_N_ANALOG_TYPE;
        }
    }
    else
    {
        ret = 0xFF;
    }

    return ret;
}

/**
  * @brief  根据产品型号定义控制点数据类型
  * @param  Rtu_Type: 产品类型
  * @param  OneRtuCtrlP_Idx: 各产品的第几个数据
  * @param  *pCtrlPTypeStr: 返回的字符串
  * @retval None
  */
void Handle_RtuCtrlP_CtrlPTypeStr(uint8_t Rtu_Type, uint8_t OneRtuCtrlP_Idx, uint8_t *pCtrlPTypeStr)
{
    if( (Rtu_Type == TYPE_DES3) || (Rtu_Type == TYPE_DES4) || (Rtu_Type == TYPE_DES9) || (Rtu_Type == TYPE_DESA) )
    {
        if(0 == OneRtuCtrlP_Idx) //遥信
        {
            *pCtrlPTypeStr = 'Y';
        }
        else if(1 == OneRtuCtrlP_Idx) //空开
        {
            *pCtrlPTypeStr = 'K';
        }
        else if(2 == OneRtuCtrlP_Idx) //接地
        {
            *pCtrlPTypeStr = 'G';
        }
        else if(3 == OneRtuCtrlP_Idx) //雷击次数
        {
            *pCtrlPTypeStr = 'J';
        }
        else if(7 > OneRtuCtrlP_Idx) //电流
        {
            *pCtrlPTypeStr = 'A';
        }
        else if(9 > OneRtuCtrlP_Idx) //温度
        {
            *pCtrlPTypeStr = 'T';
        }
        else if(12 > OneRtuCtrlP_Idx)//电压
        {
            *pCtrlPTypeStr = 'V';
        }
        else //寿命
        {
            *pCtrlPTypeStr = 'P';
        }
    }
		else if(Rtu_Type == TYPE_ESM3)
    {
        if(0 == OneRtuCtrlP_Idx) //遥信
        {
            *pCtrlPTypeStr = 'Y';
        }
        else if(1 == OneRtuCtrlP_Idx) //空开
        {
            *pCtrlPTypeStr = 'K';
        }
        else if(2 == OneRtuCtrlP_Idx) //接地
        {
            *pCtrlPTypeStr = 'G';
        }
        else if(3 == OneRtuCtrlP_Idx) //雷击次数
        {
            *pCtrlPTypeStr = 'J';
        }
				else if(5 == OneRtuCtrlP_Idx) //A相电压
        {
            *pCtrlPTypeStr = 'V';
        }
				else if(6 == OneRtuCtrlP_Idx) //B相电压
        {
            *pCtrlPTypeStr = 'V';
        }
				else if(7 == OneRtuCtrlP_Idx) //C相电压
        {
            *pCtrlPTypeStr = 'V';
        }
				else if(8 == OneRtuCtrlP_Idx) //A相电流
        {
            *pCtrlPTypeStr = 'A';
        }
				else if(9 == OneRtuCtrlP_Idx) //B相电流
        {
            *pCtrlPTypeStr = 'A';
        }
				else if(10 == OneRtuCtrlP_Idx) //C相电流
        {
            *pCtrlPTypeStr = 'A';
        }
				else if(11 == OneRtuCtrlP_Idx) //温度
        {
            *pCtrlPTypeStr = 'T';
        }
        else if(12 == OneRtuCtrlP_Idx) //温度
        {
            *pCtrlPTypeStr = 'T';
        }
				else if(14 == OneRtuCtrlP_Idx)//寿命
        {
            *pCtrlPTypeStr = 'P';
        }
    }
    else if((Rtu_Type == TYPE_DEP4) || (Rtu_Type == TYPE_ESM0) )
    {
        if(0 == OneRtuCtrlP_Idx) //遥信
        {
            *pCtrlPTypeStr = 'Y';
        }
        else if(1 == OneRtuCtrlP_Idx) //空开
        {
            *pCtrlPTypeStr = 'K';
        }
        else if(2 == OneRtuCtrlP_Idx) //接地
        {
            *pCtrlPTypeStr = 'G';
        }
        else if(3 == OneRtuCtrlP_Idx) //雷击次数
        {
            *pCtrlPTypeStr = 'J';
        }
        else if(4 == OneRtuCtrlP_Idx) //温度
        {
            *pCtrlPTypeStr = 'T';
        }
    }
    else if(Rtu_Type == TYPE_G1A3)
    {
        if(0 == OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "DJ", 2); //采集次数
        }
        else if(1 == OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "MIN", 3); //采集频率
        }
        else if(2 == OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "DR", 2); //主地网
        }
        else if(3 == OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "ZR1", 3); //辅助地网1
        }
        else
        {
            memcpy(pCtrlPTypeStr, "ZR2", 3); //辅助地网2
        }
    }
		else if(Rtu_Type == TYPE_G2A3)
    {
        if(0 == OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "MIN", 3); //采集频率
        }
        else if(1 == OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "DJ", 2); //采集次数
        }
        else if(2 == OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "DV", 2); //主地网电压
        }
        else if(3 == OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "DR", 2); //主地网阻值
        }
        else
        {
            memcpy(pCtrlPTypeStr, "DP", 2); //小数位
        }
    }
    else if( (Rtu_Type == TYPE_M1AI) || (Rtu_Type == TYPE_L2AI) )
    {
        if(0 == OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "LJ", 2); //次数
        }
        else if(1 == OneRtuCtrlP_Idx)
        {
            if(Rtu_Type == TYPE_L2AI)
            {
                memcpy(pCtrlPTypeStr, "F", 2); //峰值
            }
            else
            {
                memcpy(pCtrlPTypeStr, "LF", 2); //峰值
            }
        }
        else if(2 == OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "JX", 2); //极性
        }
        else if(3 == OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "LT", 2); //持续时间
        }
        else if(4 == OneRtuCtrlP_Idx)
        {
            *pCtrlPTypeStr = 'Q';           //电荷量
        }
        else
        {
            memcpy(pCtrlPTypeStr, "WR", 2); //单位能量
        }
    }
    else if(Rtu_Type == TYPE_LDA1)
    {
        memcpy(pCtrlPTypeStr, "LA", 2);     //漏电流
    }
    else if( (Rtu_Type == TYPE_DEM2) || (Rtu_Type == TYPE_DEM4) )
    {
        if(1 > OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "VS", 2); //电压状态1
        }
        else if(2 > OneRtuCtrlP_Idx)
        {
            *pCtrlPTypeStr = 'G';           //接地
        }
        else if(4 > OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "SW", 2); //脱扣1 脱扣2
        }
        else if(5 > OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "J", 1); //计数
        }
        else if(6 > OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "A", 1); //电流1
        }
        else if(8 > OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "T", 1); //温度1 温度2
        }
        else if(9 > OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "P", 1); //寿命
        }
        else if(11 > OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "VS", 2); //电压状态2 电压状态3
        }
        else if(13 > OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "SW", 2); //脱扣3 脱扣4
        }
        else if(15 > OneRtuCtrlP_Idx)
        {
            memcpy(pCtrlPTypeStr, "A", 1); //电流2 电流3
        }
        else
        {
            memcpy(pCtrlPTypeStr, "T", 1); //温度3 温度4
        }
    }
    else
    {
        *pCtrlPTypeStr = 'X';
        LOGE("payload", "unkown Rtu type in %s()", __func__);
    }
}

/**
  * @brief  获取控制点值字符串
  * @param  Rtu_Type: 产品类型
  * @param  OneRtuCtrlP_Idx: 各产品的第几个数据
  * @param  CtrlP_Idx: 输入总控制点中的第几个控制点
  * @param  *pMonitorTypeStr: 返回该控制点的模拟类型字符串
  * @param  *pValueStr: 返回该控制点的值字符串
  * @retval None
  */
void Handle_RtuCtrlP_CtrlPValStr(uint8_t Rtu_Type, uint8_t OneRtuCtrlP_Idx, uint16_t CtrlP_Idx, uint8_t *pMonitorTypeStr, uint8_t *pValueStr)
{
    uint8_t tempStr[12];
    uint8_t len;
    uint16_t temp;

    if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_IO_TYPE)
    {
        pMonitorTypeStr[0] = 'D';
        len = Val_To_String(0, gCtrlP_Info[CtrlP_Idx].NewValue, tempStr);
        memcpy(pValueStr, tempStr, len);
    }
    else if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_X1_ANALOG_TYPE)
    {
        pMonitorTypeStr[0] = 'A';
        len = Val_To_String(0, gCtrlP_Info[CtrlP_Idx].NewValue, tempStr);
        memcpy(pValueStr, tempStr, len);
    }
    else if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_X10_ANALOG_TYPE)
    {
        pMonitorTypeStr[0] = 'A';
        len = ValDivideBy10_To_String(0, gCtrlP_Info[CtrlP_Idx].NewValue, tempStr);
        memcpy(pValueStr, tempStr, len);
    }
    else if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_X10_N_ANALOG_TYPE)
    {
        pMonitorTypeStr[0] = 'A';
        if(gCtrlP_Info[CtrlP_Idx].NewValue < 0) //采样值为负值
        {
            temp = -gCtrlP_Info[CtrlP_Idx].NewValue;
            len = ValDivideBy10_To_String(0, temp, tempStr);
            pValueStr[0] = '-';
            memcpy(&pValueStr[1], tempStr, len);
        }
        else
        {
            len = ValDivideBy10_To_String(0, gCtrlP_Info[CtrlP_Idx].NewValue, tempStr);
            memcpy(pValueStr, tempStr, len);
        }
    }
    else if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_X100_ANALOG_TYPE)
    {
        pMonitorTypeStr[0] = 'A';
        len = ValDivideBy100_To_String(gCtrlP_Info[CtrlP_Idx].NewValue, tempStr);
        memcpy(pValueStr, tempStr, len);
    }
    else
    {
        pMonitorTypeStr[0] = 'X';
        len = Val_To_String(0, gCtrlP_Info[CtrlP_Idx].NewValue, tempStr);
        memcpy(pValueStr, tempStr, len);
        LOGE("payload", "unkown payload type in %s()", __func__);
    }
}

/**
  * @brief  获取控制点报警信息字符串
  * @param  Rtu_Type: 产品类型
  * @param  OneRtuCtrlP_Idx: 各产品的第几个数据
  * @param  CtrlP_Idx: 输入总控制点中的第几个控制点
  * @param  Alarm1Str: 返回该控制点的报警信息(level 1)
  * @param  Alarm1UpStr: 返回该控制点的报警上限(level 1)
  * @param  Alarm1DownStr: 返回该控制点的报警下限(level 1)
  * @param  Alarm2Str: 返回该控制点的报警信息(level 2)
  * @param  Alarm2UpStr: 返回该控制点的报警上限(level 2)
  * @param  Alarm2DownStr: 返回该控制点的报警下限(level 2)
  * @retval None
  */
void Handle_RtuCtrlP_CtrlPAlmStr(uint8_t Rtu_Type, uint8_t OneRtuCtrlP_Idx, uint16_t CtrlP_Idx,
                                 uint8_t *Alarm1Str, uint8_t *Alarm1UpStr, uint8_t *Alarm1DownStr,
                                 uint8_t *Alarm2Str, uint8_t *Alarm2UpStr, uint8_t *Alarm2DownStr)
{
    uint8_t tempStr[12];
    uint8_t len;
    uint16_t temp;

    //"D"
    if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_IO_TYPE)
    {
        //alarm 1
        if(PAR_READ_BIT(gCtrlP_AlmLim[CtrlP_Idx].ValidAlmType, ALARM_1_VALID))
        {
            if(gCtrlP_AlmLim[CtrlP_Idx].Alm1_Up == 0)
            {
                memcpy(Alarm1Str, "0", 1);
            }
            else
            {
                memcpy(Alarm1Str, "1", 1);
            }
        }
        else
        {
            memcpy(Alarm1Str, "N/A", 3);
        }
        //alarm 2
        if(PAR_READ_BIT(gCtrlP_AlmLim[CtrlP_Idx].ValidAlmType, ALARM_2_VALID))
        {
            if(gCtrlP_AlmLim[CtrlP_Idx].Alm2_Up == 0)
            {
                memcpy(Alarm2Str, "0", 1);
            }
            else
            {
                memcpy(Alarm2Str, "1", 1);
            }
        }
        else
        {
            memcpy(Alarm2Str, "N/A", 3);
        }
    }
    //"A"
    else
    {
        //alarm 1
        if(PAR_READ_BIT(gCtrlP_AlmLim[CtrlP_Idx].ValidAlmType, ALARM_1_VALID))
        {
            if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_X100_ANALOG_TYPE)
            {
                len = ValDivideBy100_To_String(gCtrlP_AlmLim[CtrlP_Idx].Alm1_Up, tempStr);
                memcpy(Alarm1UpStr, tempStr, len);
                len = ValDivideBy100_To_String(gCtrlP_AlmLim[CtrlP_Idx].Alm1_Down, tempStr);
                memcpy(Alarm1DownStr, tempStr, len);
            }
            else if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_X10_N_ANALOG_TYPE)
            {
                if(gCtrlP_AlmLim[CtrlP_Idx].Alm1_Up < 0) //值为负值
                {
                    temp = - gCtrlP_AlmLim[CtrlP_Idx].Alm1_Up;
                    len = ValDivideBy10_To_String(0, temp, tempStr);
                    Alarm1UpStr[0] = '-';
                    memcpy(&Alarm1UpStr[1], tempStr, len);
                }
                else
                {
                    len = ValDivideBy10_To_String(0, gCtrlP_AlmLim[CtrlP_Idx].Alm1_Up, tempStr);
                    memcpy(Alarm1UpStr, tempStr, len);
                }

                if(gCtrlP_AlmLim[CtrlP_Idx].Alm1_Down < 0) //值为负值
                {
                    temp = - gCtrlP_AlmLim[CtrlP_Idx].Alm1_Down;
                    len = ValDivideBy10_To_String(0, temp, tempStr);
                    Alarm1DownStr[0] = '-';
                    memcpy(&Alarm1DownStr[1], tempStr, len);
                }
                else
                {
                    len = ValDivideBy10_To_String(0, gCtrlP_AlmLim[CtrlP_Idx].Alm1_Down, tempStr);
                    memcpy(Alarm1DownStr, tempStr, len);
                }
            }
            else if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_X10_ANALOG_TYPE)
            {
                len = ValDivideBy10_To_String(0, gCtrlP_AlmLim[CtrlP_Idx].Alm1_Up, tempStr);
                memcpy(Alarm1UpStr, tempStr, len);
                len = ValDivideBy10_To_String(0, gCtrlP_AlmLim[CtrlP_Idx].Alm1_Down, tempStr);
                memcpy(Alarm1DownStr, tempStr, len);
            }
            else if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_X1_ANALOG_TYPE)
            {
                len = Val_To_String(0, gCtrlP_AlmLim[CtrlP_Idx].Alm1_Up, tempStr);
                memcpy(Alarm1UpStr, tempStr, len);
                len = Val_To_String(0, gCtrlP_AlmLim[CtrlP_Idx].Alm1_Down, tempStr);
                memcpy(Alarm1DownStr, tempStr, len);
            }
        }
        else
        {
            memcpy(Alarm1UpStr, "N/A", 3);
            memcpy(Alarm1DownStr, "N/A", 3);
        }

        //alarm 2
        if(PAR_READ_BIT(gCtrlP_AlmLim[CtrlP_Idx].ValidAlmType, ALARM_2_VALID))
        {
            if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_X100_ANALOG_TYPE)
            {
                len = ValDivideBy100_To_String(gCtrlP_AlmLim[CtrlP_Idx].Alm2_Up, tempStr);
                memcpy(Alarm2UpStr, tempStr, len);
                len = ValDivideBy100_To_String(gCtrlP_AlmLim[CtrlP_Idx].Alm2_Down, tempStr);
                memcpy(Alarm2DownStr, tempStr, len);
            }
            else if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_X10_N_ANALOG_TYPE)
            {
                if(gCtrlP_AlmLim[CtrlP_Idx].Alm2_Up < 0) //值为负值
                {
                    temp = - gCtrlP_AlmLim[CtrlP_Idx].Alm2_Up;
                    len = ValDivideBy10_To_String(0, temp, tempStr);
                    Alarm2UpStr[0] = '-';
                    memcpy(&Alarm2UpStr[1], tempStr, len);
                }
                else
                {
                    len = ValDivideBy10_To_String(0, gCtrlP_AlmLim[CtrlP_Idx].Alm2_Up, tempStr);
                    memcpy(Alarm2UpStr, tempStr, len);
                }

                if(gCtrlP_AlmLim[CtrlP_Idx].Alm2_Down < 0) //值为负值
                {
                    temp = - gCtrlP_AlmLim[CtrlP_Idx].Alm2_Down;
                    len = ValDivideBy10_To_String(0, temp, tempStr);
                    Alarm2DownStr[0] = '-';
                    memcpy(&Alarm2DownStr[1], tempStr, len);
                }
                else
                {
                    len = ValDivideBy10_To_String(0, gCtrlP_AlmLim[CtrlP_Idx].Alm2_Down, tempStr);
                    memcpy(Alarm2DownStr, tempStr, len);
                }
            }
            else if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_X10_ANALOG_TYPE)
            {
                len = ValDivideBy10_To_String(0, gCtrlP_AlmLim[CtrlP_Idx].Alm2_Up, tempStr);
                memcpy(Alarm2UpStr, tempStr, len);
                len = ValDivideBy10_To_String(0, gCtrlP_AlmLim[CtrlP_Idx].Alm2_Down, tempStr);
                memcpy(Alarm2DownStr, tempStr, len);
            }
            else if(Handle_RtuCtrlP_PyldType(Rtu_Type, OneRtuCtrlP_Idx) == PYLD_X1_ANALOG_TYPE)
            {
                len = Val_To_String(0, gCtrlP_AlmLim[CtrlP_Idx].Alm2_Up, tempStr);
                memcpy(Alarm2UpStr, tempStr, len);
                len = Val_To_String(0, gCtrlP_AlmLim[CtrlP_Idx].Alm2_Down, tempStr);
                memcpy(Alarm2DownStr, tempStr, len);
            }
        }
        else
        {
            memcpy(Alarm2UpStr, "N/A", 3);
            memcpy(Alarm2DownStr, "N/A", 3);
        }
    }
}

/**
  * @brief  获取报警状态字符串
  * @param  Rtu_Idx: 终端查询计数Index
  * @param  CtrlP_Idx: 输入总控制点中的第几个控制点
  * @param  AlertStr: 报警状态信息
  * @retval None
  */
void Handle_RtuCtrlP_CtrlPAltStr(uint8_t Rtu_Idx, uint16_t CtrlP_Idx, uint8_t *AlertStr)
{
    uint8_t len = 0;

    if(gRtu_WorkState[Rtu_Idx].RtuWorkState == RTU_STATE_LOSE) //掉线
    {
        memcpy(AlertStr, "ERROR", 5);
        return ;
    }

    if( (gCtrlP_Info[CtrlP_Idx].AlmState[ALARM_LEVEL_1] == STATE_NORMAL) || (gCtrlP_Info[CtrlP_Idx].AlmState[ALARM_LEVEL_1] == STATE_ALARM_RELEASE) )
    {
        if( (gCtrlP_Info[CtrlP_Idx].AlmState[ALARM_LEVEL_2] == STATE_NORMAL) || (gCtrlP_Info[CtrlP_Idx].AlmState[ALARM_LEVEL_2] == STATE_ALARM_RELEASE) )
        {
            memcpy(AlertStr, "NORMAL", 6);
            return ;
        }
    }

    if( (gCtrlP_Info[CtrlP_Idx].AlmState[ALARM_LEVEL_1] == STATE_ALARM_RUNING) || (gCtrlP_Info[CtrlP_Idx].AlmState[ALARM_LEVEL_1] == STATE_ALARM_START) )
    {
        memcpy(&AlertStr[len], "ALARM1", 6);
        len += 6;
    }
    if( (gCtrlP_Info[CtrlP_Idx].AlmState[ALARM_LEVEL_2] == STATE_ALARM_RUNING) || (gCtrlP_Info[CtrlP_Idx].AlmState[ALARM_LEVEL_2] == STATE_ALARM_START) )
    {
        if (0 != len)
        {
            AlertStr[len] = ',';
            len++;
        }
        memcpy(&AlertStr[len], "ALARM2", 6);
        len += 6;
    }
}


/**
  * @brief  装载一个值
  * @param  输入数值
  * @retval None
  */
void GetOnePayload(char *payload)
{
    LOGV("payload", "Enter %s()", __func__);
    payload_string_t pyldStr;
    rtc_datetime_t datetime;
    uint8_t cyBuf[12];

    memset(&pyldStr, '\0', sizeof(pyldStr));

    //KSDC120200630001
    memcpy(pyldStr.IdStr, gFlashParam.st.idInfo, 16);

    //KSDDES4200630001_01
    memcpy(pyldStr.RtuIdStr, (uint8_t *)&gRtu_InfoPacket.Rtu_Info[gPyldRtu_Idx].RtuIdInfo, 16);
    pyldStr.RtuIdStr[16] = '_';
    sprintf((char *)cyBuf, "%02u", gPyldOneP_Idx + 1);
    memcpy(&pyldStr.RtuIdStr[17], cyBuf, 2);

    //DES4
    memcpy(pyldStr.TerminalTypeStr, (uint8_t *)&gRtu_InfoPacket.Rtu_Info[gPyldRtu_Idx].RtuIdInfo[18], 4);

    //K
    Handle_RtuCtrlP_CtrlPTypeStr(gRtu_InfoPacket.Rtu_Info[gPyldRtu_Idx].RtuType, gPyldOneP_Idx, pyldStr.DataTypeStr);

    //D 0
    Handle_RtuCtrlP_CtrlPValStr(gRtu_InfoPacket.Rtu_Info[gPyldRtu_Idx].RtuType, gPyldOneP_Idx, gPyldP_Idx, pyldStr.MonitorTypeStr, pyldStr.ValueStr);

    //N/A
    Handle_RtuCtrlP_CtrlPAlmStr(gRtu_InfoPacket.Rtu_Info[gPyldRtu_Idx].RtuType, gPyldOneP_Idx, gPyldP_Idx,
                                pyldStr.Alarm1Str, pyldStr.Alarm1UpStr, pyldStr.Alarm1DownStr,
                                pyldStr.Alarm2Str, pyldStr.Alarm2UpStr, pyldStr.Alarm2DownStr);

    //NORMAL
    Handle_RtuCtrlP_CtrlPAltStr(gPyldRtu_Idx, gPyldP_Idx, pyldStr.AlertStr);

    RTC_GetDatetime(&datetime);

    if(Handle_RtuCtrlP_PyldType(gRtu_InfoPacket.Rtu_Info[gPyldRtu_Idx].RtuType, gPyldOneP_Idx) == PYLD_IO_TYPE)
    {
        sprintf(payload, "{\"header\":{\"client\":\"%s\",\"time\":\"%d/%d/%d %d:%d:%d\"},\
\"data\":{\"id\":\"%s\",\
\"terminal_type\":\"%s\",\
\"data_type\":\"%s\",\
\"value\":\"%s\"}}",
                (unsigned char *)pyldStr.IdStr, datetime.year, datetime.month, datetime.day, datetime.hour, datetime.minute, datetime.second, \
                (unsigned char *)pyldStr.RtuIdStr, \
                (unsigned char *)pyldStr.TerminalTypeStr, \
                (unsigned char *)pyldStr.DataTypeStr, \
                (unsigned char *)pyldStr.ValueStr);
    }
    else
    {
        sprintf(payload, "{\"header\":{\"client\":\"%s\",\"time\":\"%d/%d/%d %d:%d:%d\"},\
\"data\":{\"id\":\"%s\",\
\"terminal_type\":\"%s\",\
\"data_type\":\"%s\",\
\"value\":\"%s\"}}",
                (unsigned char *)pyldStr.IdStr, datetime.year, datetime.month, datetime.day, datetime.hour, datetime.minute, datetime.second, \
                (unsigned char *)pyldStr.RtuIdStr, \
                (unsigned char *)pyldStr.TerminalTypeStr, \
                (unsigned char *)pyldStr.DataTypeStr, \
                (unsigned char *)pyldStr.ValueStr);
    }
}
/**
  * @brief  解析数据包
  * @param  输入数值
  * @retval None
  */
/*{
  "header" : {
    "client" : "KSDCOM1250701001",
    "command":"PUB",
    "time":"2023-12-29 09:55:50",
    "rate":"1"
  },
  "data" : {
    "id" : "KSDG1A3210701001_02",
    "value" : "1"
  }
}*/
void UnpackPayLoad(char *payload)
{
    uint8_t cyBuf[20];
    uint8_t cyRtuIdStr[20];
    uint8_t cyTempBuf[20];

    cJSON *root;
    cJSON *cChild;
    cJSON *cTemp;

    unsigned int year;
    unsigned int month;
    unsigned int day;
    unsigned int hour;
    unsigned int minute;
    unsigned int second;
    rtc_datetime_t datetime;

    char *strValue;
    float fTemp;

    uint8_t rtu_idx = 0;
    uint8_t onertu_ctrlP_idx = 0;
		uint8_t PyldP_Idx = 0;
    uint16_t i;
		uint8_t commondtype = 0;

    LOGW("payload", "Handle data, Parse Json Object   -----------------------------------------------------------------\r\n");
    root = cJSON_Parse(payload);
    if(root == NULL)
    {
        LOGE("payload", "cJSON_Parse(payload) return NULL");
        cJSON_Delete(root);
        return;
    }
    LOGW("payload", "receive data.");

    /* header ----------------------------------------------------------------------------------------- */
    cChild = cJSON_GetObjectItem(root, "header");
    if(cChild == NULL)
    {
        LOGE("payload", "cJSON_GetObjectItem(root, \"header\") return NULL");
        cJSON_Delete(root);
        return;
    }

    /* client ------------------------------------------ */
    strValue = cJSON_GetObjectItem(cChild, "client")->valuestring;
    memset(cyRtuIdStr, '\0', sizeof(cyRtuIdStr) );
    memset(cyBuf, '\0', sizeof(cyBuf) );
    memcpy(cyRtuIdStr, gFlashParam.st.idInfo, 16);
    memcpy(cyBuf, strValue, 16);
    LOGV("payload", "client = %s, this = %s", strValue, cyRtuIdStr);
    if(0 != memcmp(cyBuf, cyRtuIdStr, 16))
    {
        LOGE("payload", "client ID mismatch.");
        cJSON_Delete(root);
        return;
    }
    LOGW("payload", "client ID mismatch.");

    /* command ------------------------------------------ */
    strValue = cJSON_GetObjectItem(cChild, "command")->valuestring;
    memset(cyBuf, '\0', sizeof(cyBuf) );
    memcpy(cyBuf, strValue, 3);
    LOGV("payload", "command = %s", cyBuf);
    if(0 == memcmp(cyBuf, "SUB", 3))
    {
				commondtype = 1;
    }
		else if(0 == memcmp(cyBuf, "PUB", 3))
    {
				commondtype = 2;
    }
		else
    {
        cJSON_Delete(root);
        return;
    }
    LOGW("payload", "command right, is SET.");

    /* time  -------------------------------------------- */
    cTemp = cJSON_GetObjectItem(cChild, "time");
    if(cTemp == NULL)
    {
        LOGE("payload", "cJSON_GetObjectItem(root, \"time\") return NULL");
    }
    else
    {
        strValue = cTemp->valuestring;
        LOGV("payload", "time = %s", strValue);

        sscanf(strValue, "%u-%u-%u %u:%u:%u", &year, &month, &day, &hour, &minute, &second);
        datetime.year   = year;
        datetime.month  = month;
        datetime.day    = day;
        datetime.hour   = hour;
        datetime.minute = minute;
        datetime.second = second;
        LOGW("payload", "%u-%u-%u %u:%u:%u", datetime.year, datetime.month, datetime.day, datetime.hour, datetime.minute, datetime.second);
        RTC_SetDatetime(&datetime);
    }

    /* rate  -------------------------------------------- */
    cTemp = cJSON_GetObjectItem(cChild, "rate");
    if(cTemp == NULL)
    {
        LOGE("payload", "cJSON_GetObjectItem(root, \"time\") return NULL");
    }
    else
    {
        strValue = cTemp->valuestring;
        LOGV("payload", "rate = %s", strValue);

        sscanf(strValue, "%f", &fTemp);
        LOGW("payload", "fTemp = %f", fTemp);
        if(fTemp != 0)
        {
            gFlashParam.st.mqttPublishInterval = fTemp;
            LOGW("payload", "gVenusParam.mqttPublishInterval = %d", gFlashParam.st.mqttPublishInterval);
            Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        }
    }

    /* data ----------------------------------------------------------------------------------------- */
    cChild = cJSON_GetObjectItem(root, "data");
    if(cChild == NULL)
    {
        LOGE("payload", "cJSON_GetObjectItem(root, \"data\") return NULL");
        cJSON_Delete(root);
        return;
    }

    /* ctrlPoint  -------------------------------------------- */
    cTemp = cJSON_GetObjectItem(cChild, "id");
    if (cTemp == NULL)
    {
        LOGE("payload", "have no ctrlPoint");
        cJSON_Delete(root);
        return;
    }

    strValue = cTemp->valuestring;
    memset(cyTempBuf, '\0', sizeof(cyTempBuf) );
    memcpy(cyTempBuf, strValue, 19);
    LOGV("payload", "ctrlPoint = %s", cyTempBuf);

		if(commondtype ==1)
		{
				for(i = 0; i < MAX_CTRLP_NUM; i++) //find control point
				{
						memset(cyRtuIdStr, '\0', sizeof(cyRtuIdStr) );
						memcpy(cyRtuIdStr, gRtu_InfoPacket.Rtu_Info[rtu_idx].RtuIdInfo, 16);
						cyRtuIdStr[16] = '_';
						sprintf((char *)cyBuf, "%02u", onertu_ctrlP_idx + 1);
						memcpy(&cyRtuIdStr[17], cyBuf, 2);

						if(0 == memcmp(cyTempBuf, cyRtuIdStr, 19)) //find it
						{		
								LOGW("payload", "find it ctrlPoint = %s", cyRtuIdStr);
							
								char *payload = (char *)pvPortMalloc(1024);
								char *topic = (char *)pvPortMalloc(128);
								int payloadlen = 0;
								memset(topic, 0, 128);
								memcpy(topic, gFlashParam.st.mqttPub, 100);
								memset(payload, 0, 1024);
								
								payload_string_t pyldStr;
								rtc_datetime_t datetime;
								uint8_t cyBuf[12];

								memset(&pyldStr, '\0', sizeof(pyldStr));

								//KSDC120200630001
								memcpy(pyldStr.IdStr, gFlashParam.st.idInfo, 16);

								//KSDDES4200630001_01
								memcpy(pyldStr.RtuIdStr, gRtu_InfoPacket.Rtu_Info[rtu_idx].RtuIdInfo, 16);
								pyldStr.RtuIdStr[16] = '_';
								sprintf((char *)cyBuf, "%02u", onertu_ctrlP_idx + 1);
								memcpy(&pyldStr.RtuIdStr[17], cyBuf, 2);

								//DES4
								memcpy(pyldStr.TerminalTypeStr, (uint8_t *)&gRtu_InfoPacket.Rtu_Info[rtu_idx].RtuIdInfo[18], 4);

								//K
								Handle_RtuCtrlP_CtrlPTypeStr(gRtu_InfoPacket.Rtu_Info[rtu_idx].RtuType, onertu_ctrlP_idx, pyldStr.DataTypeStr);

								//D 0
								Handle_RtuCtrlP_CtrlPValStr(gRtu_InfoPacket.Rtu_Info[rtu_idx].RtuType, onertu_ctrlP_idx, PyldP_Idx, pyldStr.MonitorTypeStr, pyldStr.ValueStr);

								//N/A
								Handle_RtuCtrlP_CtrlPAlmStr(gRtu_InfoPacket.Rtu_Info[rtu_idx].RtuType, onertu_ctrlP_idx, PyldP_Idx,
																						pyldStr.Alarm1Str, pyldStr.Alarm1UpStr, pyldStr.Alarm1DownStr,
																						pyldStr.Alarm2Str, pyldStr.Alarm2UpStr, pyldStr.Alarm2DownStr);

								//NORMAL
								Handle_RtuCtrlP_CtrlPAltStr(rtu_idx, PyldP_Idx, pyldStr.AlertStr);

								RTC_GetDatetime(&datetime);

								if(Handle_RtuCtrlP_PyldType(gRtu_InfoPacket.Rtu_Info[rtu_idx].RtuType, onertu_ctrlP_idx) == PYLD_IO_TYPE)
								{
										sprintf(payload, "{\"header\":{\"client\":\"%s\",\"time\":\"%d/%d/%d %d:%d:%d\"},\
								\"data\":{\"id\":\"%s\",\
								\"terminal_type\":\"%s\",\
								\"data_type\":\"%s\",\
								\"value\":\"%s\"}}",
														(unsigned char *)pyldStr.IdStr, datetime.year, datetime.month, datetime.day, datetime.hour, datetime.minute, datetime.second, \
														(unsigned char *)pyldStr.RtuIdStr, \
														(unsigned char *)pyldStr.TerminalTypeStr, \
														(unsigned char *)pyldStr.DataTypeStr, \
														(unsigned char *)pyldStr.ValueStr);
								}
								else
								{
										sprintf(payload, "{\"header\":{\"client\":\"%s\",\"time\":\"%d/%d/%d %d:%d:%d\"},\
								\"data\":{\"id\":\"%s\",\
								\"terminal_type\":\"%s\",\
								\"data_type\":\"%s\",\
								\"value\":\"%s\"}}",
														(unsigned char *)pyldStr.IdStr, datetime.year, datetime.month, datetime.day, datetime.hour, datetime.minute, datetime.second, \
														(unsigned char *)pyldStr.RtuIdStr, \
														(unsigned char *)pyldStr.TerminalTypeStr, \
														(unsigned char *)pyldStr.DataTypeStr, \
														(unsigned char *)pyldStr.ValueStr);
								}
							
								payloadlen = strlen(payload);

								Mqtt_Transmit(topic, payload, payloadlen);
							
						}
						
						PyldP_Idx++;
						onertu_ctrlP_idx++;
						if(onertu_ctrlP_idx == CtrlPNum_Table[gRtu_InfoPacket.Rtu_Info[rtu_idx].RtuType])
						{
								rtu_idx++;
								if(rtu_idx == gRtu_Num)
								{
										break;
								}
								onertu_ctrlP_idx = 0;
						}
				}
		}
		else if(commondtype == 2)
		{
				for(i = 0; i < MAX_CTRLP_NUM; i++) //find control point
				{
						memset(cyRtuIdStr, '\0', sizeof(cyRtuIdStr) );
						memcpy(cyRtuIdStr, gRtu_InfoPacket.Rtu_Info[rtu_idx].RtuIdInfo, 16);
						cyRtuIdStr[16] = '_';
						sprintf((char *)cyBuf, "%02u", onertu_ctrlP_idx + 1);
						memcpy(&cyRtuIdStr[17], cyBuf, 2);

						if(0 == memcmp(cyTempBuf, cyRtuIdStr, 19)) //find it
						{		
								LOGW("payload", "find it ctrlPoint = %s", cyRtuIdStr);
							
								cTemp = cJSON_GetObjectItem(cChild, "value");
								if(cTemp == NULL)
								{
										LOGE("payload", "cJSON_GetObjectItem(root, \"value\") return NULL");
								}
								else
								{	
										strValue = cTemp->valuestring;
										LOGV("payload", "value = %s", strValue);

										if (0 != memcmp(strValue, "N/A", 3) )
										{
												fTemp = 0;
												sscanf(strValue, "%f", &fTemp);
												uint8_t sendBuf[6];
												if(0 == memcmp(&cyRtuIdStr[3], "G1A3", 4))
												{							
														sendBuf[0] = gRtu_InfoPacket.Rtu_Info[rtu_idx].RtuIdNum;
														sendBuf[1] = 0x06;
														sendBuf[2] = 0x01;
														sendBuf[3] = 0x07;
														sendBuf[4] = 0x00;
														sendBuf[5] = fTemp;
														if( (gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_COM1)
														{
																uart_addCRC_send_buffer(&huart1, sendBuf, 6);
														}
														else if( (gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_COM2)
														{
																uart_addCRC_send_buffer(&huart2, sendBuf, 6);
														}
												}
												else if(0 == memcmp(&cyRtuIdStr[3], "G2A3", 4))
												{									
														sendBuf[0] = gRtu_InfoPacket.Rtu_Info[rtu_idx].RtuIdNum;
														sendBuf[1] = 0x06;
														sendBuf[2] = 0x00;
														sendBuf[3] = 0x04;
														sendBuf[4] = 0x00;
														sendBuf[5] = fTemp;
														if( (gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_COM1)
														{
																uart_addCRC_send_buffer(&huart1, sendBuf, 6);
														}
														else if( (gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_COM2)
														{
																uart_addCRC_send_buffer(&huart2, sendBuf, 6);
														}
												}
										 }
									}
							}

						onertu_ctrlP_idx++;
						if(onertu_ctrlP_idx == CtrlPNum_Table[gRtu_InfoPacket.Rtu_Info[rtu_idx].RtuType])
						{
								rtu_idx++;
								if(rtu_idx == gRtu_Num)
								{
										break;
								}
								onertu_ctrlP_idx = 0;
						}
				}
		}

    cJSON_Delete(root);
}

