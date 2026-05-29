
#ifndef __MB_H
#define __MB_H

/* Includes ------------------------------------------------------------------*/
#include <stdbool.h>
#include "main.h"

/* Exported types ------------------------------------------------------------*/
/*Modbus从站接收到信息发送端定义*/
typedef enum __MB_MSG_SENDER_E
{
    MB_SENDER_UART1 = 0x01,
    MB_SENDER_UART2,
    MB_SENDER_UART3,
    MB_SENDER_UART4,
    MB_SENDER_TCP,
    MB_SENDER_MQTT,
    ADD_CRC_NO_SENDER,
    MB_SENDER_MAX
} mb_msg_sender_e;

/*Modbus 数据传输结构体定义*/
typedef struct __MD_SLAVE_MSG_PACK_ST
{
    /*信息发送源*/
    unsigned char mcv_Sender;
    /*接收数据长度*/
    unsigned short msv_ReceiveLen;
    /*发送数据长度*/
    unsigned short msv_RespLen;
    /*是否为广播数据包*/
    unsigned char mcv_IsBroadcastInfo;
    /*错误码*/
    unsigned char mcv_ErrorCode;

    /*接收数据缓存*/
    unsigned char *mcp_ReceiveBuff;
    /*响应数据缓存指针*/
    unsigned char *mcp_RespBuff;

    /*TCP响应回掉函数指针*/
    void (*tcp_resp_func)(unsigned char *pBuff, unsigned short len, unsigned char clientID);
    unsigned char isTcpClient; // 1: This is TCP client.
    unsigned char clientID;

    /*MQTT响应回掉函数指针*/
    void (*mqtt_resp_func)(unsigned char *payload);

    /*UART响应回掉函数指针*/
    void (*uart_resp_func)(unsigned char *, unsigned short);
} md_slave_msg_pack;

/* Exported constants --------------------------------------------------------*/


/* Private defines -----------------------------------------------------------*/
/* MODBUS 错误码定义 ------------------------------------------------ */
/*非法功能码*/
#define MB_ILIEGAL_CODE                 0x01
/*非法寄存器地址*/
#define MB_ILIEGAL_ADDR                 0x02
/*非法数据*/
#define MB_ILIEGAL_DATA                 0x03
/*非法从模式操作*/
#define MB_ERROR_SLAVE_OP               0x04
/*从站忙*/
#define MB_ERROR_SLAVE_BUSY             0x06
/*非法文件类型*/
#define MB_ILIEGAL_FILE_TYPE            0x07
/*密码校验失败*/
#define MB_PASSWORD_CHECK_FAIL          0x09
/*参数错误，设定主从模式错误*/
#define MB_SERVER_SLAVE_MODE_ERR        0x12
/*指令设置站号和本身站号相同错误*/
#define MB_SAME_SLAVE_ID_ERR            0x13
/*信息帧错误,包括信息长度错误,校验错误*/
#define MB_ERROR_FRAME                  0x18
/*无上载权限*/
#define MB_UPLOAD_FORBID                0x22

/* MODBUS 功能码定义 ------------------------------------------------ */
/*读寄存器值*/
#define MB_READ_HOLDING_REGISTER        0x03
/*写寄存器*/
#define MB_WRITE_REGISTER               0x06
/*写多个寄存器*/
#define MB_WRITE_MULTIPLE_REGISTERS     0x10
/*写复位寄存器*/
#define MB_RESET_REGISTERS              0x6A

/* 单次最大读位元件数量 --------------------------------------------- */
/*单次最大读位元件数量*/
#define MB_MAX_R_BIT_NUM                0x7D0
/*单次最大写位元件数量*/
#define MB_MAX_W_BIT_NUM                0x7B0
/*单次最大读字元件数量*/
#define MB_MAX_R_WORD_NUM               0x25A
/*单次最大写字元件数量*/
#define MB_MAX_W_WORD_NUM               0x78

#if 0 //in <app_tool.h>
/* 按照大端序取值 --------------------------------------------------- */
#define GET_BIGPU16_DATA(x)  (unsigned short)((*(x)<<8) + (*(x+1)))
#define GET_BIGPU32_DATA(x)  (unsigned long)((*(x)<<24) + (*(x+1)<<16) + (*(x+2)<<8) + (*(x+3)))

/* 按照小端序取值 --------------------------------------------------- */
#define GET_SMLPU16_DATA(x)  (unsigned short)((*(x + 1)<<8) + (*(x)))
#define GET_SMLPU32_DATA(x)  (unsigned long)((*(x+3)<<24) + (*(x+2)<<16) + (*(x+1)<<8) + (*(x)))
#endif

/* Private functions ---------------------------------------------------------*/
bool checkRev_crc16(uint8_t *pStr, uint16_t sLen);
bool is_mb_protocol(uint8_t *pData, uint16_t len);
void mb_slave_msg_handler(md_slave_msg_pack *pMsg);

#endif /* __MB_H */
