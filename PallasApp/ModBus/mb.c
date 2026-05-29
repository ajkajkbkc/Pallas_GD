
/* Private includes ----------------------------------------------------------*/
#include "mb.h"
#include "mb_maptable.h"
#include "mb_crc.h"
#include "app_parameter.h"
#include "app_log.h"
#include "app_tool.h"
#include "app_rtc.h"
#include "app_uart.h"
#include "app_etcr2900.h"
#include "app_att7022eu.h"
#include "app_rn8209d.h"


/* Private define ------------------------------------------------------------*/



/* Private variables ---------------------------------------------------------*/




/* Private function prototypes -----------------------------------------------*/



/* Private user code ---------------------------------------------------------*/
/**
  * @brief  modbus返回信息
  * @param  *pMsg 数据
  * @retval None
  */
void mb_slave_verify_resp_msg(md_slave_msg_pack *pMsg)
{
    //sender is UART
    if ((pMsg->mcv_Sender == MB_SENDER_UART1) || (pMsg->mcv_Sender == MB_SENDER_UART2) ||
            (pMsg->mcv_Sender == MB_SENDER_UART3) || (pMsg->mcv_Sender == MB_SENDER_UART4) )
    {
        uint16_t lsv_Crc = calc_crc16(pMsg->mcp_RespBuff, pMsg->msv_RespLen);
        pMsg->mcp_RespBuff[pMsg->msv_RespLen] = (unsigned char)(lsv_Crc & 0xFF);
        pMsg->mcp_RespBuff[pMsg->msv_RespLen + 1] = (unsigned char)(lsv_Crc >> 0x08);
        pMsg->msv_RespLen += 2;
        hexdump(pMsg->mcp_RespBuff, pMsg->msv_RespLen); //after add crc, print log

        if(pMsg->uart_resp_func != NULL)
        {
            pMsg->uart_resp_func(pMsg->mcp_RespBuff, pMsg->msv_RespLen);
        }
    }
    //sender is MQTT
    else if (pMsg->mcv_Sender == MB_SENDER_MQTT)
    {
        if (pMsg->mqtt_resp_func != NULL)
        {
            pMsg->mqtt_resp_func(pMsg->mcp_RespBuff);
        }
    }
    //sender is TCP
    else if (pMsg->mcv_Sender == MB_SENDER_TCP)
    {
        if (pMsg->tcp_resp_func != NULL)
        {
            pMsg->tcp_resp_func(pMsg->mcp_RespBuff, pMsg->msv_RespLen, pMsg->clientID);
        }
    }
    //no sender
    else if (pMsg->mcv_Sender == ADD_CRC_NO_SENDER)
    {
        uint16_t lsv_Crc = calc_crc16(pMsg->mcp_RespBuff, pMsg->msv_RespLen);
        pMsg->mcp_RespBuff[pMsg->msv_RespLen] = (unsigned char)(lsv_Crc & 0xFF);
        pMsg->mcp_RespBuff[pMsg->msv_RespLen + 1] = (unsigned char)(lsv_Crc >> 0x08);
        pMsg->msv_RespLen += 2;
    }
}

/**
  * @brief  modbus返回错误信息
  * @param  *pMsg 数据
  * @retval None
  */
void mb_slave_error_resp(md_slave_msg_pack *pMsg)
{
    unsigned short lsv_Crc;

    if(pMsg->mcv_IsBroadcastInfo)
    {
        LOGE("mb", "Broadcast , just return");
        return;
    }

    pMsg->mcp_RespBuff[0] = pMsg->mcp_ReceiveBuff[0];
    pMsg->mcp_RespBuff[1] = pMsg->mcp_ReceiveBuff[1] | 0x80;
    pMsg->mcp_RespBuff[2] = pMsg->mcv_ErrorCode;
    pMsg->msv_RespLen = 3;

    if ((pMsg->mcv_Sender == MB_SENDER_UART1) || (pMsg->mcv_Sender == MB_SENDER_UART2) ||
            (pMsg->mcv_Sender == MB_SENDER_UART3) || (pMsg->mcv_Sender == MB_SENDER_UART4) )
    {
        lsv_Crc = calc_crc16(pMsg->mcp_RespBuff, 3);

        /*CRC是小端序,低字节在前*/
        pMsg->mcp_RespBuff[3] = (unsigned char)lsv_Crc;
        pMsg->mcp_RespBuff[4] = (unsigned char)(lsv_Crc >> 8);
        pMsg->msv_RespLen = 5;

        if(pMsg->uart_resp_func != NULL)
        {
            //pMsg->uart_resp_func(pMsg->mcp_RespBuff, pMsg->msv_RespLen); //错误不需要返回
        }
    }
    else if (pMsg->mcv_Sender == MB_SENDER_MQTT)
    {
        if (pMsg->mqtt_resp_func != NULL)
        {
            //pMsg->mqtt_resp_func(pMsg->mcp_RespBuff); //错误不需要返回
        }
    }
    else if (pMsg->mcv_Sender == MB_SENDER_TCP)
    {
        if (pMsg->tcp_resp_func != NULL)
        {
            //pMsg->tcp_resp_func(pMsg->mcp_RespBuff, pMsg->msv_RespLen, pMsg->clientID); //错误不需要返回
        }
    }
}

/**
  * @brief  读寄存器
  * @param  None
  * @retval None
  */
void mb_slave_read_holding_register(md_slave_msg_pack *pMsg)
{
    bool lcv_Ret;
#if PROD_TYPE == PROD_FSS
    uint8_t r_reg;
#endif
    unsigned short lsv_ModbusAddr, lsv_ElementAddr, lsv_ElementCnt, lsv_ElementValue;
    unsigned char lcv_ElementType, lcv_Broadcast;
    unsigned short i;
    unsigned short lsv_DataLen = 0;
    uint16_t lsv_temp;
    uint16_t lsv_buf[32] = {0};
    rtc_datetime_t datetime;
    uint32_t llv_C32Value;

    if(pMsg->msv_ReceiveLen != 8)
    {
        pMsg->mcv_ErrorCode = MB_ILIEGAL_DATA;
        mb_slave_error_resp(pMsg);
        return;
    }

    lsv_ModbusAddr = GET_BIGPU16_DATA(&pMsg->mcp_ReceiveBuff[2]);
    lsv_ElementCnt = GET_BIGPU16_DATA(&pMsg->mcp_ReceiveBuff[4]);

    if(lsv_ElementCnt > MB_MAX_R_WORD_NUM) //超过读字元件最大数量
    {
        pMsg->mcv_ErrorCode = MB_ILIEGAL_ADDR;
        mb_slave_error_resp(pMsg);
        return;
    }

    lcv_Ret = mb_slave_convert_element_info(MB_WORD_ELEMENT, lsv_ModbusAddr, lsv_ElementCnt, &lcv_ElementType, &lsv_ElementAddr, &lcv_Broadcast);
    if(lcv_Ret != true)
    {
        pMsg->mcv_ErrorCode = MB_ILIEGAL_ADDR;
        mb_slave_error_resp(pMsg);
        return;
    }

    if(pMsg->mcv_Sender != MB_SENDER_TCP) //mdtcp不需要判断站号
    {
        /*支持广播消息*/
        if( (pMsg->mcv_IsBroadcastInfo) && (lcv_Broadcast == MB_NOBROADCAST) )
        {
            LOGE("mb", "In Broadcast, modbus address 0x%04x illegal!", lsv_ModbusAddr);
            pMsg->mcv_ErrorCode = MB_ILIEGAL_ADDR;
            mb_slave_error_resp(pMsg);
            return ;
        }
    }

    switch(lcv_ElementType)
    {
    /* 自定义类型 compatible old protocol ------------------------------------- */
    case MB_WORD_IDINFO:
        lsv_DataLen = lsv_ElementCnt * 2;
        memcpy(&pMsg->mcp_RespBuff[3], gFlashParam.st.idInfo, lsv_DataLen);
        break;

    case MB_WORD_MQTTUSERNAME:
        lsv_DataLen = lsv_ElementCnt * 2;
        memcpy(&pMsg->mcp_RespBuff[3], gFlashParam.st.mqttUserName, lsv_DataLen);
        break;

    case MB_WORD_MQTTPASSWORD:
        lsv_DataLen = lsv_ElementCnt * 2;
        memcpy(&pMsg->mcp_RespBuff[3], gFlashParam.st.mqttPassword, lsv_DataLen);
        break;

    case MB_WORD_MQTTPUB:
        lsv_DataLen = lsv_ElementCnt * 2;
        memcpy(&pMsg->mcp_RespBuff[3], gFlashParam.st.mqttPub, lsv_DataLen);
        break;

    case MB_WORD_MQTTSUB:
        lsv_DataLen = lsv_ElementCnt * 2;
        memcpy(&pMsg->mcp_RespBuff[3], gFlashParam.st.mqttSub, lsv_DataLen);
        break;

    case MB_WORD_MQTTALARMPUB:
        lsv_DataLen = lsv_ElementCnt * 2;
        memcpy(&pMsg->mcp_RespBuff[3], gFlashParam.st.mqttAlarmPub, lsv_DataLen);
        break;

    case MB_WORD_GATEWAYIP:
        lsv_DataLen = lsv_ElementCnt * 2;
        for (i = 0; i < 4; i++)
        {
            pMsg->mcp_RespBuff[3 + i] = gFlashParam.st.gatewayIP[3 - i];
        }
        break;

    case MB_WORD_LOCALIP:
        lsv_DataLen = lsv_ElementCnt * 2;
        for (i = 0; i < 4; i++)
        {
            pMsg->mcp_RespBuff[3 + i] = gFlashParam.st.localIP[3 - i];
        }
        break;

    case MB_WORD_S0TARGETIP:
        lsv_DataLen = lsv_ElementCnt * 2;
        for (i = 0; i < 4; i++)
        {
            pMsg->mcp_RespBuff[3 + i] = gFlashParam.st.s0TargetIP[3 - i];
        }
        break;

    case MB_WORD_S0LOCALPORT:
        lsv_DataLen = lsv_ElementCnt * 2;
        pMsg->mcp_RespBuff[3] = (gFlashParam.st.s0LocalPort & 0xFF00) >> 8;
        pMsg->mcp_RespBuff[4] = (gFlashParam.st.s0LocalPort & 0x00FF);
        break;

    case MB_WORD_S0TARGETPORT:
        lsv_DataLen = lsv_ElementCnt * 2;
        pMsg->mcp_RespBuff[3] = (gFlashParam.st.s0TargetPort & 0xFF00) >> 8;
        pMsg->mcp_RespBuff[4] = (gFlashParam.st.s0TargetPort & 0x00FF);
        break;

    case MB_WORD_S1TARGETIP:
        lsv_DataLen = lsv_ElementCnt * 2;
        for (i = 0; i < 4; i++)
        {
            pMsg->mcp_RespBuff[3 + i] = gFlashParam.st.s1TargetIP[3 - i];
        }
        break;

    case MB_WORD_S1LOCALPORT:
        lsv_DataLen = lsv_ElementCnt * 2;
        pMsg->mcp_RespBuff[3] = (gFlashParam.st.s1LocalPort & 0xFF00) >> 8;
        pMsg->mcp_RespBuff[4] = (gFlashParam.st.s1LocalPort & 0x00FF);
        break;

    case MB_WORD_S1TARGETPORT:
        lsv_DataLen = lsv_ElementCnt * 2;
        pMsg->mcp_RespBuff[3] = (gFlashParam.st.s1TargetPort & 0xFF00) >> 8;
        pMsg->mcp_RespBuff[4] = (gFlashParam.st.s1TargetPort & 0x00FF);
        break;

    case MB_WORD_NODECHECKINTER:
        lsv_DataLen = lsv_ElementCnt * 2;
        pMsg->mcp_RespBuff[3] = (gFlashParam.st.getRtuCycleTime & 0xFF00) >> 8;
        pMsg->mcp_RespBuff[4] = (gFlashParam.st.getRtuCycleTime & 0x00FF);
        break;

    case MB_WORD_MQTTPUBINTER:
        lsv_DataLen = lsv_ElementCnt * 2;
        pMsg->mcp_RespBuff[3] = (gFlashParam.st.mqttPublishInterval & 0xFF00) >> 8;
        pMsg->mcp_RespBuff[4] = (gFlashParam.st.mqttPublishInterval & 0x00FF);
        break;

    case MB_WORD_MACADDR:
        lsv_DataLen = lsv_ElementCnt * 2;
        memcpy(&pMsg->mcp_RespBuff[3], gFlashParam.st.macAddr, lsv_DataLen);
        break;

    case MB_WORD_MASKIP:
        lsv_DataLen = lsv_ElementCnt * 2;
        for (i = 0; i < 4; i++)
        {
            pMsg->mcp_RespBuff[3 + i] = gFlashParam.st.maskIP[3 - i];
        }
        break;

    case MB_WORD_RTCTIME:
        lsv_DataLen = lsv_ElementCnt * 2;
        RTC_GetDatetime(&datetime);
        pMsg->mcp_RespBuff[3] = datetime.year % 100;
        pMsg->mcp_RespBuff[4] = datetime.month;
        pMsg->mcp_RespBuff[5] = datetime.day;
        pMsg->mcp_RespBuff[6] = datetime.hour;
        pMsg->mcp_RespBuff[7] = datetime.minute;
        pMsg->mcp_RespBuff[8] = datetime.second;
        break;

    case MB_WORD_DESXLJCLEAR:
        /* only write */
        break;

    case MB_WORD_IDNUMBER:
        lsv_DataLen = lsv_ElementCnt * 2;
        pMsg->mcp_RespBuff[3] = gFlashParam.st.idNum >> 8;
        pMsg->mcp_RespBuff[4] = gFlashParam.st.idNum;
        break;

    case MB_WORD_L1AICLEAR:
        lsv_DataLen = lsv_ElementCnt * 2;
        pMsg->mcp_RespBuff[3] = (uint16_t)gLtList.st.length >> 8;
        pMsg->mcp_RespBuff[4] = (uint8_t)gLtList.st.length;
        break;

    case MB_WORD_G1A3INTERVAL:
        lsv_DataLen = lsv_ElementCnt * 2;
        pMsg->mcp_RespBuff[3] = (uint16_t)gFlashParam.st.GResGetInter >> 8;
        pMsg->mcp_RespBuff[4] = (uint8_t)gFlashParam.st.GResGetInter;
        break;

    case MB_WORD_G1A3GETNUM:
        lsv_DataLen = lsv_ElementCnt * 2;
        pMsg->mcp_RespBuff[3] = (uint16_t)gFlashParam.st.GResGetTimes >> 8;
        pMsg->mcp_RespBuff[4] = (uint8_t)gFlashParam.st.GResGetTimes;
        break;

    case MB_WORD_VALUE:
#if PROD_TYPE == PROD_FL
        lsv_temp = gLtList.st.length < 1 ? 1 : gLtList.st.length;
        lsv_temp = (lsv_temp - 1) * (sizeof(LtElem_st) / 2) + 2; //显示最后一次雷击信息 +2指gLtList.st.length所占空间2个16bit寄存器
        lsv_buf[0] = (uint16_t)gLtList.st.length;
        memcpy(&lsv_buf[1], &gLtList.lsv_buff[lsv_temp], sizeof(LtElem_st)); //sizeof(LtElem_st) = 20

        for(i = 0 ; i < lsv_ElementCnt; i++)
        {
            lsv_ElementValue = lsv_buf[lsv_ElementAddr + i];
            pMsg->mcp_RespBuff[3 + i * 2] = (unsigned char)(lsv_ElementValue >> 8);
            pMsg->mcp_RespBuff[4 + i * 2] = (unsigned char)(lsv_ElementValue);
            lsv_DataLen += 2;
        }
#elif (PROD_TYPE == PROD_FD) || (PROD_TYPE == PROD_FS)
        lsv_temp = 0; /* do nothing */
        memset(lsv_buf, 0, sizeof(lsv_buf));
        lsv_buf[0] = lsv_temp;
        memcpy(lsv_buf, &gFS_Elem.st, sizeof(gFS_Elem));
        for(i = 0 ; i < lsv_ElementCnt; i++)
        {
            lsv_ElementValue = lsv_buf[lsv_ElementAddr + i];
            pMsg->mcp_RespBuff[3 + i * 2] = (unsigned char)(lsv_ElementValue >> 8);
            pMsg->mcp_RespBuff[4 + i * 2] = (unsigned char)(lsv_ElementValue);
            lsv_DataLen += 2;
        }
#elif PROD_TYPE == PROD_FR
        lsv_temp = 0; /* do nothing */
        memset(lsv_buf, 0, sizeof(lsv_buf));
        lsv_buf[0] = lsv_temp;
        lsv_buf[0] = gFlashParam.st.GResGetTimes;
        lsv_buf[1] = gFlashParam.st.GResGetInter;
        lsv_buf[2] = gFlashParam.st.GResVal;
        lsv_buf[3] = 0xFFFF;
        lsv_buf[4] = 0xFFFF;

        for(i = 0 ; i < lsv_ElementCnt; i++)
        {
            lsv_ElementValue = lsv_buf[lsv_ElementAddr + i];
            pMsg->mcp_RespBuff[3 + i * 2] = (unsigned char)(lsv_ElementValue >> 8);
            pMsg->mcp_RespBuff[4 + i * 2] = (unsigned char)(lsv_ElementValue);
            lsv_DataLen += 2;
        }
#elif PROD_TYPE == PROD_FA
        lsv_temp = 0; /* do nothing */
        memset(lsv_buf, 0, sizeof(lsv_buf));
        lsv_buf[0] = lsv_temp;
        lsv_buf[1] = lsv_temp;
        lsv_buf[2] = gtv_AfdDevice.mcv_AlmStatus;
        lsv_buf[3] = gtv_AfdDevice.msv_ArcTimes;

        for(i = 0 ; i < lsv_ElementCnt; i++)
        {
            lsv_ElementValue = lsv_buf[lsv_ElementAddr + i];
            pMsg->mcp_RespBuff[3 + i * 2] = (unsigned char)(lsv_ElementValue >> 8);
            pMsg->mcp_RespBuff[4 + i * 2] = (unsigned char)(lsv_ElementValue);
            lsv_DataLen += 2;
        }
#elif PROD_TYPE == PROD_FSS
        lsv_temp = 0; /* do nothing */
        memset(lsv_buf, 0, sizeof(lsv_buf));
        lsv_buf[0] = lsv_temp;
        memcpy(lsv_buf, &gFSS_Elem, sizeof(gFSS_Elem));
        for(i = 0; i < lsv_ElementCnt; i++)
        {
            lsv_ElementValue = lsv_buf[lsv_ElementAddr + i];
            pMsg->mcp_RespBuff[3 + i * 2] = (unsigned char)(lsv_ElementValue >> 8);
            pMsg->mcp_RespBuff[4 + i * 2] = (unsigned char)(lsv_ElementValue);
            lsv_DataLen += 2;
        }
#else /* do nothing, cancer program warning */
        lsv_temp = 0;
        memset(lsv_buf, 0, sizeof(lsv_buf));
        lsv_buf[0] = lsv_temp;
        for(i = 0; i < lsv_ElementCnt; i++)
        {
            lsv_ElementValue = lsv_buf[lsv_ElementAddr + i];
            pMsg->mcp_RespBuff[3 + i * 2] = (unsigned char)(lsv_ElementValue >> 8);
            pMsg->mcp_RespBuff[4 + i * 2] = (unsigned char)(lsv_ElementValue);
            lsv_DataLen += 2;
        }
#endif
        break;

    case MB_WORD_SETDES4LIM:
        memset(lsv_buf, 0, sizeof(lsv_buf));
#if PROD_TYPE == PROD_FSS
        lsv_buf[0] = gFlashParam.st.SPD_L1_Up;
        lsv_buf[1] = gFlashParam.st.SPD_L2_Up;
        lsv_buf[2] = gFlashParam.st.SPD_L3_Up;
#else
        lsv_buf[0] = gFlashParam.st.SPD_YL_Up;
        lsv_buf[1] = gFlashParam.st.SPD_KL_Up;
        lsv_buf[2] = gFlashParam.st.SPD_PE_Up;
#endif
        for(i = 0 ; i < lsv_ElementCnt; i++)
        {
            lsv_ElementValue = lsv_buf[lsv_ElementAddr + i];
            pMsg->mcp_RespBuff[3 + i * 2] = (unsigned char)(lsv_ElementValue >> 8);
            pMsg->mcp_RespBuff[4 + i * 2] = (unsigned char)(lsv_ElementValue);
            lsv_DataLen += 2;
        }
        break;

    case MB_WORD_G1A3OFFSET:
        memset(lsv_buf, 0, sizeof(lsv_buf));
        lsv_buf[0] = gFlashParam.st.GRes_K;
        lsv_buf[1] = gFlashParam.st.GRes_B;
        for(i = 0 ; i < lsv_ElementCnt; i++)
        {
            lsv_ElementValue = lsv_buf[lsv_ElementAddr + i];
            pMsg->mcp_RespBuff[3 + i * 2] = (unsigned char)(lsv_ElementValue >> 8);
            pMsg->mcp_RespBuff[4 + i * 2] = (unsigned char)(lsv_ElementValue);
            lsv_DataLen += 2;
        }
        break;

    case MB_WORD_RSTZIGBEE:
        /* only write */
        break;

    /* new -------------------------------------------------------------------- */
    case MB_WORD_SD:
        if( (lsv_ElementCnt % 2 != 0) || (lsv_ModbusAddr % 2 == 0) )//当读取长度为奇数或读取地址为偶数时，为非法数据
        {
            LOGE("mb", "read double word register addr 0x%04x, len %d illegal", lsv_ModbusAddr, lsv_ElementCnt);
            pMsg->mcv_ErrorCode = MB_ILIEGAL_DATA;
            mb_slave_error_resp(pMsg);
            return ;
        }
        for(i = 0; i < lsv_ElementCnt / 2; i++)
        {
            llv_C32Value = GET_FLASH_WORD_PARAM_VALUE(lsv_ElementAddr + i * 2);
            pMsg->mcp_RespBuff[3 + i * 4] = (unsigned char)(llv_C32Value >> 24);
            pMsg->mcp_RespBuff[4 + i * 4] = (unsigned char)(llv_C32Value >> 16);
            pMsg->mcp_RespBuff[5 + i * 4] = (unsigned char)(llv_C32Value >> 8);
            pMsg->mcp_RespBuff[6 + i * 4] = (unsigned char)(llv_C32Value);
            lsv_DataLen += 4;
        }
        break;

    case MB_HALF_WORD_SD:
        for(i = 0; i < lsv_ElementCnt; i++)
        {
            lsv_ElementValue = GET_FLASH_HALFWORD_PARAM_VALUE(lsv_ElementAddr + i);
            pMsg->mcp_RespBuff[3 + i * 2] = (unsigned char)(lsv_ElementValue >> 8);
            pMsg->mcp_RespBuff[4 + i * 2] = (unsigned char)(lsv_ElementValue);
            lsv_DataLen += 2;
        }
        break;

    case MB_BYTE_SD:
        if(lsv_ModbusAddr == 0x07D1) //0x07D1是海雷克终端的寄存器地址，不能返回信息
        {
            return ;
        }
        for(i = 0; i < lsv_ElementCnt; i++)
        {
            lsv_ElementValue = GET_FLASH_HALFWORD_PARAM_VALUE(lsv_ElementAddr + i);
            pMsg->mcp_RespBuff[3 + i * 2] = (unsigned char)(lsv_ElementValue);
            pMsg->mcp_RespBuff[4 + i * 2] = (unsigned char)(lsv_ElementValue >> 8);
            lsv_DataLen += 2;
        }
        break;

    case MB_WORD_PARAM:
        if( (lsv_ElementCnt % 2 != 0) || (lsv_ModbusAddr % 2 == 0) )//当读取长度为奇数或读取地址为偶数时，为非法数据
        {
            LOGE("mb", "read double word register addr 0x%04x, len %d illegal", lsv_ModbusAddr, lsv_ElementCnt);
            pMsg->mcv_ErrorCode = MB_ILIEGAL_DATA;
            mb_slave_error_resp(pMsg);
            return ;
        }
        for(i = 0; i < lsv_ElementCnt / 2; i++)
        {
            llv_C32Value = GET_WORD_PARAM_VALUE(lsv_ElementAddr + i * 2);
            pMsg->mcp_RespBuff[3 + i * 4] = (unsigned char)(llv_C32Value >> 24);
            pMsg->mcp_RespBuff[4 + i * 4] = (unsigned char)(llv_C32Value >> 16);
            pMsg->mcp_RespBuff[5 + i * 4] = (unsigned char)(llv_C32Value >> 8);
            pMsg->mcp_RespBuff[6 + i * 4] = (unsigned char)(llv_C32Value);
            lsv_DataLen += 4;
        }
        break;

    case MB_HALF_WORD_PARAM:
        for(i = 0; i < lsv_ElementCnt; i++)
        {
            lsv_ElementValue = GET_HALFWORD_PARAM_VALUE(lsv_ElementAddr + i);
            pMsg->mcp_RespBuff[3 + i * 2] = (unsigned char)(lsv_ElementValue >> 8);
            pMsg->mcp_RespBuff[4 + i * 2] = (unsigned char)(lsv_ElementValue);
            lsv_DataLen += 2;
        }
        break;

    case MB_BYTE_PARAM:
        for(i = 0; i < lsv_ElementCnt; i++)
        {
            lsv_ElementValue = GET_HALFWORD_PARAM_VALUE(lsv_ElementAddr + i);
            pMsg->mcp_RespBuff[3 + i * 2] = (unsigned char)(lsv_ElementValue);
            pMsg->mcp_RespBuff[4 + i * 2] = (unsigned char)(lsv_ElementValue >> 8);
            lsv_DataLen += 2;
        }
        break;

    case MB_HALF_WORD_LTLIST:
        //LOGW("mb", "enter MB_HALF_WORD_LTLIST......");
        for(i = 0; i < lsv_ElementCnt; i++)
        {
            lsv_ElementValue = GET_HALFWORD_LTLIST_VALUE(lsv_ElementAddr + i);
            pMsg->mcp_RespBuff[3 + i * 2] = (unsigned char)(lsv_ElementValue >> 8);
            pMsg->mcp_RespBuff[4 + i * 2] = (unsigned char)(lsv_ElementValue);
            lsv_DataLen += 2;
        }
        break;

#if  PROD_TYPE == PROD_FSS
    case MB_WORD_METER:
        //LOGW("mb", "enter MB_WORD_METER......");
        if( lsv_ElementCnt % 2 != 0)//当读取长度为奇数时，为非法数据
        {
            LOGE("mb", "read double word register addr 0x%04x, len %d illegal", lsv_ModbusAddr, lsv_ElementCnt);
            pMsg->mcv_ErrorCode = MB_ILIEGAL_DATA;
            mb_slave_error_resp(pMsg);
            return ;
        }
        r_reg = (uint8_t)lsv_ModbusAddr;
        for(i = 0; i < lsv_ElementCnt / 2; i++)
        {
            if((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA4)  //三相全电流
            {
                llv_C32Value = ATT7022_Get_MeterPara(r_reg);
            }
            else
            {
                llv_C32Value = RN8209D_Get_MeterPara(r_reg);
            }

            pMsg->mcp_RespBuff[3 + i * 4] = (unsigned char)(llv_C32Value >> 8);
            pMsg->mcp_RespBuff[4 + i * 4] = (unsigned char)(llv_C32Value);
            pMsg->mcp_RespBuff[5 + i * 4] = (unsigned char)(llv_C32Value >> 24);
            pMsg->mcp_RespBuff[6 + i * 4] = (unsigned char)(llv_C32Value >> 16);
            r_reg += 1;
            lsv_DataLen += 4;
        }
        break;

    case MB_WORD_CALICMD:
        lsv_DataLen = lsv_ElementCnt * 2;
        if((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA4)  //三相全电流
        {
            pMsg->mcp_RespBuff[3] = (gMeterRunInfo.EmuWork & 0xFF00) >> 8;
            pMsg->mcp_RespBuff[4] = (gMeterRunInfo.EmuWork & 0x00FF);
        }
        else
        {
            pMsg->mcp_RespBuff[3] = (rn_gMeterRunInfo.EmuWork & 0xFF00) >> 8;
            pMsg->mcp_RespBuff[4] = (rn_gMeterRunInfo.EmuWork & 0x00FF);
        }
        break;
#endif

    default:
        LOGE("mb", "In %s(), modbus address 0x%04x ,function code 0x03 illegal!", __func__, lsv_ModbusAddr);
        pMsg->mcv_ErrorCode = MB_ILIEGAL_ADDR;
        mb_slave_error_resp(pMsg);
        return ;
    }

    /*组响应帧*/
    //PCsend:00 03 00 16 00 02 24 1E resp:00 03 04 F2 45 52 34 F5 29
    pMsg->mcp_RespBuff[0] = pMsg->mcp_ReceiveBuff[0];
    pMsg->mcp_RespBuff[1] = pMsg->mcp_ReceiveBuff[1];
    pMsg->mcp_RespBuff[2] = lsv_DataLen;
    pMsg->msv_RespLen = lsv_DataLen + 3;

    mb_slave_verify_resp_msg(pMsg);
}

/**
  * @brief  写单寄存器
  * @param  None
  * @retval None
  */
void mb_slave_write_register(md_slave_msg_pack *pMsg)
{
    unsigned char lcv_Ret;
    unsigned short lsv_ModbusAddr, lsv_ElementAddr, lsv_ElementValue;
    unsigned char lcv_ElementType, lcv_Broadcast;
    unsigned char i;
    LtElem_st LtElemTemp;

    lsv_ModbusAddr = GET_BIGPU16_DATA(&pMsg->mcp_ReceiveBuff[2]);
    lsv_ElementValue = GET_BIGPU16_DATA(&pMsg->mcp_ReceiveBuff[4]);

    lcv_Ret = mb_slave_convert_element_info(MB_WORD_ELEMENT, lsv_ModbusAddr, 1, &lcv_ElementType, &lsv_ElementAddr, &lcv_Broadcast);
    if(lcv_Ret != true)
    {
        pMsg->mcv_ErrorCode = MB_ILIEGAL_ADDR;
        mb_slave_error_resp(pMsg);
        return;
    }

    if(pMsg->mcv_Sender != MB_SENDER_TCP) //mdtcp不需要判断站号
    {
        /*支持广播消息*/
        if( (pMsg->mcv_IsBroadcastInfo) && (lcv_Broadcast == MB_NOBROADCAST) )
        {
            LOGE("mb", "In Broadcast, modbus address 0x%04x illegal!", lsv_ModbusAddr);
            pMsg->mcv_ErrorCode = MB_ILIEGAL_ADDR;
            mb_slave_error_resp(pMsg);
            return ;
        }
    }

    switch(lcv_ElementType)
    {
    /* 自定义类型 compatible old protocol ------------------------------------- */
    case MB_WORD_MQTTUSERNAME:
        //can not use 0x06 function code
        break;

    case MB_WORD_MQTTPASSWORD:
        //can not use 0x06 function code
        break;

    case MB_WORD_MQTTPUB:
        //can not use 0x06 function code
        break;

    case MB_WORD_MQTTSUB:
        //can not use 0x06 function code
        break;

    case MB_WORD_MQTTALARMPUB:
        //can not use 0x06 function code
        break;

    case MB_WORD_GATEWAYIP:
        //can not use 0x06 function code
        break;

    case MB_WORD_LOCALIP:
        //can not use 0x06 function code
        break;

    case MB_WORD_S0TARGETIP:
        //can not use 0x06 function code
        break;

    case MB_WORD_S0LOCALPORT:
        //can not use 0x06 function code
        break;

    case MB_WORD_S0TARGETPORT:
        //can not use 0x06 function code
        break;

    case MB_WORD_S1TARGETIP:
        //can not use 0x06 function code
        break;

    case MB_WORD_S1LOCALPORT:
        //can not use 0x06 function code
        break;

    case MB_WORD_S1TARGETPORT:
        //can not use 0x06 function code
        break;

    case MB_WORD_NODECHECKINTER:
        //can not use 0x06 function code
        break;

    case MB_WORD_MQTTPUBINTER:
        //can not use 0x06 function code
        break;

    case MB_WORD_MACADDR:
        //can not use 0x06 function code
        break;

    case MB_WORD_MASKIP:
        //can not use 0x06 function code
        break;

    case MB_WORD_RTCTIME:
        //can not use 0x06 function code
        break;

    case MB_WORD_DESXLJCLEAR:
#if PROD_TYPE == PROD_FSS
        gFSS_Elem.st.LtNum = 0;
#else
        gFS_Elem.st.LtNum = 0;
#endif
        break;

    case MB_WORD_IDNUMBER:
        gFlashParam.st.idNum = lsv_ElementValue;
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_L1AICLEAR:
        if(lsv_ElementValue == 0) //clear all
        {
            LtListInit();
        }
        else //clear one 1 ~ 100
        {
            if(LtListFlashDelete(lsv_ElementValue, &LtElemTemp))
            {
                LOGW("mb", "the following %d LtElem delete sucess: ", lsv_ElementValue);
                PrintLtElem(LtElemTemp);
            }
            else
            {
                LOGE("mb", "the following %d LtElem delete fail: ", lsv_ElementValue);
                pMsg->mcv_ErrorCode = MB_ILIEGAL_DATA;
                mb_slave_error_resp(pMsg);
                return;
            }
        }
        break;

    case MB_WORD_G1A3INTERVAL:
        gFlashParam.st.GResGetInter = lsv_ElementValue == 0 ? 1 : lsv_ElementValue;
        gR2900ItvTime = gFlashParam.st.GResGetInter * 60;  //获取秒数
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_G1A3GETNUM:
        gFlashParam.st.GResGetTimes = lsv_ElementValue;
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_VALUE:
#if PROD_TYPE == PROD_FL
        if(lsv_ModbusAddr == 0x0106)
        {
            if(lsv_ElementValue == 0)
            {
                LtListInit();
            }
        }
#elif (PROD_TYPE == PROD_FD) || (PROD_TYPE == PROD_FS)
        if(lsv_ModbusAddr == 0x0109)
        {
            gFS_Elem.st.LtNum = lsv_ElementValue;
        }
#elif PROD_TYPE == PROD_FSS
        if(lsv_ModbusAddr == 0x010E)
        {
            gFS_Elem.st.LtNum = lsv_ElementValue;
        }
#elif PROD_TYPE == PROD_FR
        if(lsv_ModbusAddr == 0x0106)
        {
            gFlashParam.st.GResGetTimes = lsv_ElementValue;
        }
        else if(lsv_ModbusAddr == 0x0107)
        {
            gFlashParam.st.GResGetInter = lsv_ElementValue == 0 ? 1 : lsv_ElementValue;
            gR2900ItvTime = gFlashParam.st.GResGetInter * 60;  //获取秒数
        }
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
#elif PROD_TYPE == PROD_FA
        if(lsv_ModbusAddr == 0x0108)
        {
            if(lsv_ElementValue != 0)
            {
                gtv_AfdDevice.mcv_AlmStatus = 1;
            }
            else
            {
                gtv_AfdDevice.mcv_AlmStatus = 0;
            }
        }
        else if(lsv_ModbusAddr == 0x0109)
        {
            gtv_AfdDevice.msv_ArcTimes = lsv_ElementValue;
        }
#else /* do nothing, cancer program warning */
        //can not use 0x06 function code
#endif
        break;

    case MB_WORD_SETDES4LIM:
#if PROD_TYPE == PROD_FSS
        if( (lsv_ModbusAddr == 0x0134) || (lsv_ModbusAddr == 0x0145) )
        {
            gFlashParam.st.SPD_YL_Up = lsv_ElementValue;
        }
        else if( (lsv_ModbusAddr == 0x0135) || (lsv_ModbusAddr == 0x0146) )
        {
            gFlashParam.st.SPD_KL_Up = lsv_ElementValue;
        }
        else if( (lsv_ModbusAddr == 0x0136) || (lsv_ModbusAddr == 0x0147) )
        {
            gFlashParam.st.SPD_PE_Up = lsv_ElementValue;
        }
#else
        if( (lsv_ModbusAddr == 0x0134) || (lsv_ModbusAddr == 0x0145) )
        {
            gFlashParam.st.SPD_L1_Up = lsv_ElementValue;
        }
        else if( (lsv_ModbusAddr == 0x0135) || (lsv_ModbusAddr == 0x0146) )
        {
            gFlashParam.st.SPD_L2_Up = lsv_ElementValue;
        }
        else if( (lsv_ModbusAddr == 0x0136) || (lsv_ModbusAddr == 0x0147) )
        {
            gFlashParam.st.SPD_L3_Up = lsv_ElementValue;
        }
#endif
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_G1A3OFFSET:
        if(lsv_ModbusAddr == 0x0180) //阻值矫正系数K
        {
            gFlashParam.st.GRes_K = lsv_ElementValue;
        }
        else if(lsv_ModbusAddr == 0x0181) //阻值矫正常数B
        {
            gFlashParam.st.GRes_B = lsv_ElementValue;
        }
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_RSTZIGBEE:
        if(lsv_ElementValue)
        {
            zigbee_reset_default();
        }
        else
        {
            zigbee_reset();
        }
        break;

    /* new -------------------------------------------------------------------- */
    case MB_WORD_SD:
        //WORD_SD can not use 0x06 function code
        break;

    case MB_HALF_WORD_SD:
        SET_FLASH_HALFWORD_PARAM_VALUE(lsv_ElementAddr, lsv_ElementValue);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_BYTE_SD:
        lsv_ElementValue = GET_SMLPU16_DATA(&pMsg->mcp_ReceiveBuff[4]);
        SET_FLASH_HALFWORD_PARAM_VALUE(lsv_ElementAddr, lsv_ElementValue);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_PARAM:
        //WORD_SD can not use 0x06 function code
        break;

    case MB_HALF_WORD_PARAM:
        SET_HALFWORD_PARAM_VALUE(lsv_ElementAddr, lsv_ElementValue);
        break;

    case MB_BYTE_PARAM:
        lsv_ElementValue = GET_SMLPU16_DATA(&pMsg->mcp_ReceiveBuff[4]);
        SET_HALFWORD_PARAM_VALUE(lsv_ElementAddr, lsv_ElementValue);
        break;

    case MB_HALF_WORD_LTLIST:
        //MB_HALF_WORD_LTLIST can not use 0x06 function code. Only read
        break;

#if  PROD_TYPE == PROD_FSS
    case MB_WORD_CALICMD:
        if((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA4)  //三相全电流
        {
            gMeterRunInfo.EmuWork = lsv_ElementValue;
        }
        else
        {
            rn_gMeterRunInfo.EmuWork = lsv_ElementValue;
        }
        break;
#endif

    default:
        LOGE("mb", "In %s(), modbus address 0x%04x ,function code 0x06 illegal!", __func__, lsv_ModbusAddr);
        pMsg->mcv_ErrorCode = MB_ILIEGAL_ADDR;
        mb_slave_error_resp(pMsg);
        return ;
    }

    /* PC发送
     * 站号 功能码 寄存器地址  数据   CRC
     *  01    06     02 01     00 01  18 72
     * 组响应帧,返回帧为请求帧的复制
     */
    for(i = 0; i < 6; i++)
    {
        pMsg->mcp_RespBuff[i] = pMsg->mcp_ReceiveBuff[i];
    }
    pMsg->msv_RespLen = 6;
    mb_slave_verify_resp_msg(pMsg);
}

/**
  * @brief  写多寄存器
  * @param  None
  * @retval None
  */
void mb_slave_write_multiple_registers(md_slave_msg_pack *pMsg)
{
    unsigned char lcv_Ret;
    unsigned short lsv_ModbusAddr, lsv_ElementCnt, lsv_ElementAddr;
    unsigned char lcv_ElementType, lcv_ValueByteNum, lcv_Broadcast;
    unsigned short i;
    unsigned short *lsp_Value;
    rtc_datetime_t datetime;
    uint32_t llv_C32Value;

    lsv_ModbusAddr = GET_BIGPU16_DATA(&pMsg->mcp_ReceiveBuff[2]);
    lsv_ElementCnt = GET_BIGPU16_DATA(&pMsg->mcp_ReceiveBuff[4]);
    lcv_ValueByteNum = pMsg->mcp_ReceiveBuff[6];
    LOGD("mb", "Enter %s(), lsv_ModbusAddr = 0x%04x, lsv_ElementCnt = %u, lcv_ValueByteNum = %u", __func__, lsv_ModbusAddr, lsv_ElementCnt, lcv_ValueByteNum);
    if((lsv_ElementCnt > MB_MAX_W_WORD_NUM) || (lsv_ElementCnt < 1))
    {
        pMsg->mcv_ErrorCode = MB_ILIEGAL_DATA;
        mb_slave_error_resp(pMsg);
        return;
    }

    if(lsv_ElementCnt != lcv_ValueByteNum >> 1)
    {
        pMsg->mcv_ErrorCode = MB_ILIEGAL_DATA;
        mb_slave_error_resp(pMsg);
        return;
    }

    if(lcv_ValueByteNum + 9 != pMsg->msv_ReceiveLen)  //写入长度与帧内长度不一致
    {
        pMsg->mcv_ErrorCode = MB_ILIEGAL_DATA;
        mb_slave_error_resp(pMsg);
        return;
    }

    lcv_Ret = mb_slave_convert_element_info(MB_WORD_ELEMENT, lsv_ModbusAddr, lsv_ElementCnt, &lcv_ElementType, &lsv_ElementAddr, &lcv_Broadcast);
    if(lcv_Ret != true)
    {
        pMsg->mcv_ErrorCode = MB_ILIEGAL_ADDR;
        mb_slave_error_resp(pMsg);
        return;
    }

    lsp_Value = (unsigned short *)&pMsg->mcp_ReceiveBuff[7];
    LOGD("mb", "lcv_ElementType = %u, lsv_ElementAddr = %u", lcv_ElementType, lsv_ElementAddr);

    if(pMsg->mcv_Sender != MB_SENDER_TCP) //mdtcp不需要判断站号
    {
        /*支持广播消息*/
        if( (pMsg->mcv_IsBroadcastInfo) && (lcv_Broadcast == MB_NOBROADCAST) )
        {
            LOGE("mb", "In Broadcast, modbus address 0x%04x illegal!", lsv_ModbusAddr);
            pMsg->mcv_ErrorCode = MB_ILIEGAL_ADDR;
            mb_slave_error_resp(pMsg);
            return ;
        }
    }

    switch(lcv_ElementType)
    {
    /* 自定义类型 compatible old protocol ------------------------------------- */
    case MB_WORD_IDINFO:
        memset(gFlashParam.st.idInfo, 0, sizeof(gFlashParam.st.idInfo));
        memcpy(gFlashParam.st.idInfo, (uint8_t *)lsp_Value, lcv_ValueByteNum);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_MQTTUSERNAME:
        memset(gFlashParam.st.mqttUserName, 0, sizeof(gFlashParam.st.mqttUserName));
        memcpy(gFlashParam.st.mqttUserName, (uint8_t *)lsp_Value, lcv_ValueByteNum);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_MQTTPASSWORD:
        memset(gFlashParam.st.mqttPassword, 0, sizeof(gFlashParam.st.mqttPassword));
        memcpy(gFlashParam.st.mqttPassword, (uint8_t *)lsp_Value, lcv_ValueByteNum);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_MQTTPUB:
        memset(gFlashParam.st.mqttPub, 0, sizeof(gFlashParam.st.mqttPub));
        memcpy(gFlashParam.st.mqttPub, (uint8_t *)lsp_Value, lcv_ValueByteNum);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_MQTTSUB:
        memset(gFlashParam.st.mqttSub, 0, sizeof(gFlashParam.st.mqttSub));
        memcpy(gFlashParam.st.mqttSub, (uint8_t *)lsp_Value, lcv_ValueByteNum);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_MQTTALARMPUB:
        memset(gFlashParam.st.mqttAlarmPub, 0, sizeof(gFlashParam.st.mqttAlarmPub));
        memcpy(gFlashParam.st.mqttAlarmPub, (uint8_t *)lsp_Value, lcv_ValueByteNum);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_GATEWAYIP:
        for (i = 0; i < 4; i++)
        {
            gFlashParam.st.gatewayIP[3 - i] = *((uint8_t *)lsp_Value + i);
        }
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_LOCALIP:
        for (i = 0; i < 4; i++)
        {
            gFlashParam.st.localIP[3 - i] = *((uint8_t *)lsp_Value + i);
        }
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_S0TARGETIP:
        for (i = 0; i < 4; i++)
        {
            gFlashParam.st.s0TargetIP[3 - i] = *((uint8_t *)lsp_Value + i);
        }
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_S0LOCALPORT:
        gFlashParam.st.s0LocalPort = GET_BIGPU16_DATA((uint8_t *)lsp_Value);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_S0TARGETPORT:
        gFlashParam.st.s0TargetPort = GET_BIGPU16_DATA((uint8_t *)lsp_Value);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_S1TARGETIP:
        for (i = 0; i < 4; i++)
        {
            gFlashParam.st.s1TargetIP[3 - i] = *((uint8_t *)lsp_Value + i);
        }
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_S1LOCALPORT:
        gFlashParam.st.s1LocalPort = GET_BIGPU16_DATA((uint8_t *)lsp_Value);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_S1TARGETPORT:
        gFlashParam.st.s1TargetPort = GET_BIGPU16_DATA((uint8_t *)lsp_Value);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_NODECHECKINTER:
        gFlashParam.st.getRtuCycleTime = GET_BIGPU16_DATA((uint8_t *)lsp_Value);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_MQTTPUBINTER:
        gFlashParam.st.mqttPublishInterval = GET_BIGPU16_DATA((uint8_t *)lsp_Value);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_MACADDR:
        memcpy(gFlashParam.st.macAddr, (uint8_t *)lsp_Value, lcv_ValueByteNum);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_MASKIP:
        for (i = 0; i < 4; i++)
        {
            gFlashParam.st.maskIP[3 - i] = *((uint8_t *)lsp_Value + i);
        }
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_RTCTIME:
        if( (*((uint8_t *)lsp_Value + 1) > 12) || (*((uint8_t *)lsp_Value + 2) > 31) || (*((uint8_t *)lsp_Value + 3) > 23) || \
                (*((uint8_t *)lsp_Value + 4) > 59) || (*((uint8_t *)lsp_Value + 5) > 59) )
        {
            pMsg->mcv_ErrorCode = MB_ILIEGAL_DATA;
            mb_slave_error_resp(pMsg);
            return ;
        }
        datetime.year   = 2000 + *((uint8_t *)lsp_Value);
        datetime.month  = *((uint8_t *)lsp_Value + 1);
        datetime.day    = *((uint8_t *)lsp_Value + 2);
        datetime.hour   = *((uint8_t *)lsp_Value + 3);
        datetime.minute = *((uint8_t *)lsp_Value + 4);
        datetime.second = *((uint8_t *)lsp_Value + 5);
        RTC_SetDatetime(&datetime);
        break;

    case MB_WORD_DESXLJCLEAR:
#if PROD_TYPE == PROD_FSS
        gFSS_Elem.st.LtNum = 0;
#else
        gFS_Elem.st.LtNum = 0;
#endif
        break;

    case MB_WORD_IDNUMBER:
        gFlashParam.st.idNum = GET_BIGPU16_DATA((uint8_t *)&lsp_Value[0]);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_L1AICLEAR:
        //can not use 0x10 function code
        break;

    case MB_WORD_G1A3INTERVAL:
        gFlashParam.st.GResGetInter = GET_BIGPU16_DATA((uint8_t *)&lsp_Value[0]) == 0 ? 1 : GET_BIGPU16_DATA((uint8_t *)&lsp_Value[0]);
        gR2900ItvTime = gFlashParam.st.GResGetInter * 60;  //获取秒数
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_G1A3GETNUM:
        gFlashParam.st.GResGetTimes = GET_BIGPU16_DATA((uint8_t *)&lsp_Value[0]);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_VALUE:
        //can not use 0x10 function code
        break;

    case MB_WORD_SETDES4LIM:
#if PROD_TYPE == PROD_FSS
        gFlashParam.st.SPD_YL_Up = GET_BIGPU16_DATA((uint8_t *)&lsp_Value[0]);
        gFlashParam.st.SPD_KL_Up = GET_BIGPU16_DATA((uint8_t *)&lsp_Value[1]);
        gFlashParam.st.SPD_PE_Up = GET_BIGPU16_DATA((uint8_t *)&lsp_Value[2]);
#else
        gFlashParam.st.SPD_L1_Up = GET_BIGPU16_DATA((uint8_t *)&lsp_Value[0]);
        gFlashParam.st.SPD_L2_Up = GET_BIGPU16_DATA((uint8_t *)&lsp_Value[1]);
        gFlashParam.st.SPD_L3_Up = GET_BIGPU16_DATA((uint8_t *)&lsp_Value[2]);
#endif
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_G1A3OFFSET:
        gFlashParam.st.GRes_K = GET_BIGPU16_DATA((uint8_t *)&lsp_Value[0]);
        gFlashParam.st.GRes_B = GET_BIGPU16_DATA((uint8_t *)&lsp_Value[1]);
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_RSTZIGBEE:
        if(lsp_Value[0])
        {
            zigbee_reset_default();
        }
        else
        {
            zigbee_reset();
        }
        break;

    /* new -------------------------------------------------------------------- */
    case MB_WORD_SD:
        if( (lsv_ElementCnt % 2 != 0) || (lsv_ModbusAddr % 2 == 0) )//当读取长度为奇数或读取地址为偶数时，为非法数据
        {
            LOGE("mb", "read double word register addr 0x%04x, len %d illegal", lsv_ModbusAddr, lsv_ElementCnt);
            pMsg->mcv_ErrorCode = MB_ILIEGAL_DATA;
            mb_slave_error_resp(pMsg);
            return ;
        }
        for(i = 0; i < lsv_ElementCnt; i += 2)
        {
            //llv_C32Value = (unsigned long)(lsp_Value[i]<<16) + lsp_Value[i+1];
            llv_C32Value = GET_BIGPU32_DATA((uint8_t *)&lsp_Value[i]);
            SET_FLASH_WORD_PARAM_VALUE(lsv_ElementAddr + i, llv_C32Value);
        }
        if( lsv_ModbusAddr == 0x042B && llv_C32Value == (PROD_FL | PARAM_M1AI) )  //配置产品参数为雷电流
        {
            gFlashParam.st.Adc_K01_K02 = 300;

            gFlashParam.st.PAdc01_K = 280;     //280  => 0.0280
            gFlashParam.st.PAdc01_B = -278;    //-278 => -2.78
            gFlashParam.st.NAdc01_K = 280;
            gFlashParam.st.NAdc01_B = -278;
            gFlashParam.st.PAdc02_K = 311;     //311  => 0.0311
            gFlashParam.st.PAdc02_B = -370;    //-370 => -3.70
            gFlashParam.st.NAdc02_K = 311;
            gFlashParam.st.NAdc02_B = -370;
        }
        else if( lsv_ModbusAddr == 0x042B && llv_C32Value == (PROD_FL | PARAM_L2AI))  //配置产品参数为瞬态电流
        {
            gFlashParam.st.Adc_K01_K02 = 2000;

            gFlashParam.st.PAdc01_K = 4900;    //4900  => 0.4900
            gFlashParam.st.PAdc01_B = -5455;   //-5455 => -54.55
            gFlashParam.st.NAdc01_K = 4900;
            gFlashParam.st.NAdc01_B = -5455;
            gFlashParam.st.PAdc02_K = 5580;    //5580  => 0.5580
            gFlashParam.st.PAdc02_B = -18773;  //-18773 => -187.73
            gFlashParam.st.NAdc02_K = 5580;
            gFlashParam.st.NAdc02_B = -18773;
        }
        else if( lsv_ModbusAddr == 0x042B && ((llv_C32Value & PROD_XX) == PROD_FSS))  //配置产品参数为智能SPD
        {
            gFlashParam.st.magicNum = 0;  //恢复出厂设置
        }
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_HALF_WORD_SD:
        for(i = 0; i < lsv_ElementCnt; i++)
        {
            SET_FLASH_HALFWORD_PARAM_VALUE(lsv_ElementAddr + i, GET_BIGPU16_DATA((uint8_t *)&lsp_Value[i]));
        }
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_BYTE_SD:
        if( (lsv_ModbusAddr >= 1622) && (lsv_ModbusAddr < 1647) )  //域名
        {
            memset(gFlashParam.st.domainName, 0, sizeof(gFlashParam.st.domainName));
        }
        for(i = 0; i < lsv_ElementCnt; i++)
        {
            SET_FLASH_HALFWORD_PARAM_VALUE(lsv_ElementAddr + i, GET_SMLPU16_DATA((uint8_t *)&lsp_Value[i]));
        }
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    case MB_WORD_PARAM:
        if( (lsv_ElementCnt % 2 != 0) || (lsv_ModbusAddr % 2 == 0) )//当读取长度为奇数或读取地址为偶数时，为非法数据
        {
            LOGE("mb", "read double word register addr 0x%04x, len %d illegal", lsv_ModbusAddr, lsv_ElementCnt);
            pMsg->mcv_ErrorCode = MB_ILIEGAL_DATA;
            mb_slave_error_resp(pMsg);
            return ;
        }
        for(i = 0; i < lsv_ElementCnt; i += 2)
        {
            //llv_C32Value = (unsigned long)(lsp_Value[i]<<16) + lsp_Value[i+1];
            llv_C32Value = GET_BIGPU32_DATA((uint8_t *)&lsp_Value[i]);
            SET_WORD_PARAM_VALUE(lsv_ElementAddr + i, llv_C32Value);
        }
        break;

    case MB_HALF_WORD_PARAM:
        for(i = 0; i < lsv_ElementCnt; i++)
        {
            SET_HALFWORD_PARAM_VALUE(lsv_ElementAddr + i, GET_BIGPU16_DATA((uint8_t *)&lsp_Value[i]));
        }
        break;

    case MB_BYTE_PARAM:
        for(i = 0; i < lsv_ElementCnt; i++)
        {
            SET_HALFWORD_PARAM_VALUE(lsv_ElementAddr + i, GET_SMLPU16_DATA((uint8_t *)&lsp_Value[i]));
        }
        break;

    case MB_HALF_WORD_LTLIST:
        //MB_HALF_WORD_LTLIST can not use 0x10 function code
        break;

#if  PROD_TYPE == PROD_FSS
    case MB_WORD_CALICMD:
        if((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA4)  //三相全电流
        {
            gMeterRunInfo.EmuWork = GET_BIGPU16_DATA((uint8_t *)lsp_Value);
        }
        else
        {
            rn_gMeterRunInfo.EmuWork = GET_BIGPU16_DATA((uint8_t *)lsp_Value);
        }
        break;
#endif

    default:
        LOGE("mb", "In %s(), modbus address 0x%04x ,function code 0x10 illegal!", __func__, lsv_ModbusAddr);
        pMsg->mcv_ErrorCode = MB_ILIEGAL_ADDR;
        mb_slave_error_resp(pMsg);
        return ;
    }

    /* PC发送
     * 站号 功能码 寄存器地址 寄存器长度 写入字节数 数据1 数据2 数据3  CRC
     * 01    10     02 01      00 03        06     01 02 03 04 05 06 06 3B
     * 组响应帧
     */
    for(i = 0; i < 6; i++)
    {
        pMsg->mcp_RespBuff[i] = pMsg->mcp_ReceiveBuff[i];
    }
    pMsg->msv_RespLen = 6;
    mb_slave_verify_resp_msg(pMsg);
}

/**
  * @brief  检测CRC校验是否正确
  * @param  *pStr 数据
  * @param  sLen 数据长度
  * @retval true/false
  */
bool checkRev_crc16(uint8_t *pStr, uint16_t sLen)
{
    unsigned short lsv_Crc;

    if(sLen < 2)
    {
        return false;
    }

    lsv_Crc = *(pStr + sLen - 1);
    lsv_Crc <<= 8;
    lsv_Crc |= *(pStr + sLen - 2);
    if( lsv_Crc != calc_crc16(pStr, sLen - 2) )
    {
        return false;
    }
    return true;
}

/**
  * @brief  判断是否是modbus协议
  * @param  *pData 数据
  * @param  len 数据长度
  * @retval true/false
  */
bool is_mb_protocol(uint8_t *pData, uint16_t len)
{
    if (pData[0] != (uint8_t)gFlashParam.st.idNum && pData[0] != 0x00) //判断站号
    {
        LOGE("mb", "recvive idNum is 0x%02x, but device idNum is 0x%02x", pData[0], (uint8_t)gFlashParam.st.idNum);
        return false;
    }

    if(len < 5)
    {
        return false;
    }

    if(checkRev_crc16(pData, len) != true)
    {
        return false;
    }

    switch (pData[1])
    {
    case MB_READ_HOLDING_REGISTER:
        if(len != 8)  //length error
        {
            return false;
        }
        return true;

    case MB_WRITE_REGISTER:
        return true;

    case MB_WRITE_MULTIPLE_REGISTERS:
        if(pData[6] + 9 != len)  //length error
        {
            return false;
        }
        return true;

    case MB_RESET_REGISTERS:
        if(len != 5)  //length error
        {
            return false;
        }
        return true;

    default:
        return false;
    }
}

/**
  * @brief  解析从站modbus协议
  * @param  *pMsg 数据指针
  * @retval None
  */
void mb_slave_msg_handler(md_slave_msg_pack *pMsg)
{
    LOGV("mb", "Enter %s\r\n", __func__);
    if (pMsg->msv_ReceiveLen < 5)
    {
        LOGE("mb", "msv_ReceiveLen(%u) < 5, so just RETURN!\r\n", pMsg->msv_ReceiveLen);
        if (pMsg->msv_ReceiveLen != 0)
        {
            hexdump(pMsg->mcp_ReceiveBuff, pMsg->msv_ReceiveLen);
        }
        return;
    }

    if(checkRev_crc16(pMsg->mcp_ReceiveBuff, pMsg->msv_ReceiveLen) != true)
    {
        LOGE("mb", "CRC ERROR!");
        pMsg->mcv_ErrorCode = MB_ERROR_FRAME;
        mb_slave_error_resp(pMsg);
        return;
    }

    switch(pMsg->mcp_ReceiveBuff[1])
    {
    /*读寄存器值*/
    case MB_READ_HOLDING_REGISTER:
        mb_slave_read_holding_register(pMsg);
        break;
    /*写寄存器*/
    case MB_WRITE_REGISTER:
        mb_slave_write_register(pMsg);
        break;
    /*写多个寄存器*/
    case MB_WRITE_MULTIPLE_REGISTERS:
        mb_slave_write_multiple_registers(pMsg);
        break;

    /*系统复位*/
    case MB_RESET_REGISTERS:
        if(pMsg->mcp_ReceiveBuff[2] == 0x18)
        {
            memcpy(pMsg->mcp_RespBuff, pMsg->mcp_ReceiveBuff, 5);

            //sender is UART
            if ((pMsg->mcv_Sender == MB_SENDER_UART1) || (pMsg->mcv_Sender == MB_SENDER_UART2) ||
                    (pMsg->mcv_Sender == MB_SENDER_UART3) || (pMsg->mcv_Sender == MB_SENDER_UART4) )
            {
                if(pMsg->uart_resp_func != NULL)
                {
                    pMsg->msv_RespLen = 5;
                    pMsg->uart_resp_func(pMsg->mcp_RespBuff, pMsg->msv_RespLen);
                }
            }
            //sender is TCP
            else if (pMsg->mcv_Sender == MB_SENDER_TCP)
            {
                if (pMsg->tcp_resp_func != NULL)
                {
                    pMsg->msv_RespLen = 3;
                    pMsg->tcp_resp_func(pMsg->mcp_RespBuff, pMsg->msv_RespLen, pMsg->clientID);
                }
            }

            NVIC_SystemReset();
        }
        break;

    default:
        pMsg->mcv_ErrorCode = MB_ILIEGAL_CODE;
        mb_slave_error_resp(pMsg);
    }
    LOGV("mb", "Leave %s\r\n", __func__);
}



