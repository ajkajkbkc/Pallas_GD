/*
 * Copyright (c) 2006-2018, Fexlink Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2022-06-23     Arrbow       first implementation
 */

#ifndef __APP_OLED_H
#define __APP_OLED_H

/* Includes ------------------------------------------------------------------*/
#include "app_opts.h"

#include "main.h"


/* Private defines -----------------------------------------------------------*/

/**
  @brief 参数断线时的值
  */
#define PARAM_SIGNED_DISCONNECT_VALUE            (0x7FFF)
#define PARAM_UNSIGNED_DISCONNECT_VALUE          (0xFFFF)

/**
  @brief 时间
  */
#define TIME_OUT_TO_DISPLAY_START_GUI            5000   //显示开始界面时间（ms）
#define TIME_REFRESH_TO_DISPLAY_GUI              1000   //页面刷新时间（ms）
#define TIME_REFRESH_TO_LOOP_DISPLAY_GUI         10     //轮询切换界面时间等于10*TIME_REFRESH_TO_DISPLAY_GUI（ms）

/**
  @brief 通用标题 （值小于20）
  */
#define GUI_TITLE_MAIN_MENU                             0   //主菜单
#define GUI_TITLE_LOOKUP_PARAM                          1   //查询参数
#define GUI_TITLE_ELECTRIC_PARAM                        2   //电气参数
#define GUI_TITLE_COMMON_CONFIG                         3   //通用设置
#define GUI_TITLE_MODULE_CONFIG                         4   //模组设置
#define GUI_TITLE_ALARM_INFO                            5   //报警信息

#define GUI_TITLE_COMMON_CONFIG_MODBUS_ADDR             6   //设置地址
#define GUI_TITLE_COMMON_CONFIG_SERIAL_NUMBER           7   //序列号
#define GUI_TITLE_COMMON_CONFIG_FMW_VERSION             8   //固件版本
#define GUI_TITLE_COMMON_CONFIG_FACTORY_RESET           9   //恢复出厂设置

/**
  @brief 各界面的索引值 （值小于8）
  */
typedef enum __OLED_GUI_INDEX_E
{
    GUI_START                               =   0,   /* 开始页面 */

    GUI_MAIN_MENU_POINT_LOOP_PARAM          =   1,   /* 主菜单：轮询显示 */
    GUI_MAIN_MENU_POINT_LOOKUP_PARAM        =   2,   /* 主菜单：查询显示 */
    GUI_MAIN_MENU_POINT_COMMON_CONFIG       =   3,   /* 主菜单：通用设置 */
    GUI_MAIN_MENU_POINT_MODULE_CONFIG       =   4,   /* 主菜单：模组设置 */
    GUI_MAIN_MENU_POINT_ALARM_INFO          =   5,   /* 主菜单：报警信息 */

    GUI_COMMON_CONFIG_POINT_MODBUS_ADDR     =   6,   /* 通用设置：Modbus地址 */
    GUI_COMMON_CONFIG_POINT_SERIAL_NUMBER   =   7,   /* 通用设置：序列号 */
    GUI_COMMON_CONFIG_POINT_FMW_VERSION     =   8,   /* 通用设置：固件版本 */
    GUI_COMMON_CONFIG_POINT_FACTORY_RESET   =   9,   /* 通用设置：恢复出厂设置 */

    GUI_CONFIG_MODBUS_ADDR                  =   10,  /* Modbus地址 */
    GUI_CONFIG_SERIAL_NUMBER                =   11,  /* 序列号 */
    GUI_CONFIG_FMW_VERSION                  =   12,  /* 固件版本 */
    GUI_CONFIG_FACTORY_RESET_POINT_NO       =   13,  /* 恢复出厂设置否 */
    GUI_CONFIG_FACTORY_RESET_POINT_YES      =   14,  /* 恢复出厂设置是 */

} oled_gui_index_e;

/**
  @brief 左右箭头
  */
#define GUI_TITLE_HAVE_NONE          0   //没有箭头
#define GUI_TITLE_HAVE_LEFT          1   //有左箭头
#define GUI_TITLE_HAVE_RIGHT         2   //有右箭头
#define GUI_TITLE_HAVE_LEFT_RIGHT    3   //有左右箭头

/**
  @brief 清除保持
  */
#define OLED_DISPLAY_CLEAR           0   //清屏
#define OLED_DISPLAY_KEEP            1   //保持

/**
  @brief 显示位
  */
#define OLED_DISPLAY_POS_BIT_COLOUR(cur_bit, set_bit)  ((set_bit == cur_bit) ? OLED_BLACK_ON_WHITE : OLED_WHITE_ON_BLACK)

/**
  @brief 标志位定义
  */
#define OLED_FLAG_LOOP_PARAM     0x01

/**
  @brief 显示单位定义
  */
#define OLED_DISPLAY_UNIT_A      0x01
#define OLED_DISPLAY_UNIT_mA     0x02
#define OLED_DISPLAY_UNIT_uA     0x03


#if PROD_TYPE == PROD_FSS
/**
  @brief 标题 （值从20开始）
  */
#define GUI_TITLE_MODULE_CONFIG_COUNT_SET          20   //计数设置

/**
  @brief 各界面的索引值 （值从15开始）
  */
typedef enum __MODULE_OLED_GUI_INDEX_E
{
    GUI_LOOKUP_PARAM_POINT_sanxiang         =   15,  /* 查询参数：三相状态 */
    GUI_LOOKUP_PARAM_POINT_tuokou           =   16,  /* 查询参数：脱扣状态 */
    GUI_LOOKUP_PARAM_POINT_T1_T2            =   17,  /* 查询参数：温度状态 */
    GUI_LOOKUP_PARAM_POINT_I1_I2_I3         =   18,  /* 查询参数：漏流1/2/3 */
    GUI_LOOKUP_PARAM_POINT_COUNT_LIFE       =   19,  /* 查询参数：计数寿命 */

    GUI_ELECTRIC_PARAM_POINT_sanxiang       =   20,  /* 电气参数：三相状态 */
    GUI_ELECTRIC_PARAM_POINT_tuokou         =   21,  /* 电气参数：脱扣状态 */
    GUI_ELECTRIC_PARAM_POINT_T1_T2          =   22,  /* 电气参数：温度状态 */
    GUI_ELECTRIC_PARAM_POINT_I1_I2_I3       =   23,  /* 电气参数：漏流1/2/3 */
    GUI_ELECTRIC_PARAM_POINT_COUNT_LIFE     =   24,  /* 电气参数：计数寿命 */

    GUI_ALARM_INFO                          =   25,  /* 报警信息 */

    GUI_MODULE_CONFIG_POINT_COUNT_SET       =   26,  /* 模组设置：计数设置 */

    GUI_SET_COUNT                           =   27,  /* 计数设置 */

} module_oled_gui_index_e;

#endif /* PROD_TYPE == PROD_ESM */

/* Exported types ------------------------------------------------------------*/

typedef struct
{
    uint8_t cur_index;//当前索引项
    uint8_t next;//选择
    uint8_t enter;//确定
    void (*current_operation)(uint8_t, uint8_t); //	当前索引执行的函数(界面)

} key_oled_gui_t;

typedef struct
{
    uint8_t cur_index; //当前页面索引
    uint8_t last_index; //上一页面索引
    uint8_t flag; //轮询显示参数标志
    uint8_t alarm_status; //报警状态

} key_oled_run_info_t;


/* Exported constants --------------------------------------------------------*/




/* Private functions ---------------------------------------------------------*/
extern void osThreadNew_keyOled(void);

extern void oled_display_main_menu_gui(uint8_t page_index, uint8_t key_val);
extern void oled_display_common_config_gui(uint8_t page_index, uint8_t key_val);
extern void oled_display_config_modbus_addr_gui(uint8_t page_index, uint8_t key_val);
extern void oled_display_config_serial_number_gui(uint8_t page_index, uint8_t key_val);
extern void oled_display_config_fmw_version_gui(uint8_t page_index, uint8_t key_val);
extern void oled_display_config_factory_reset_gui(uint8_t page_index, uint8_t key_val);

extern void module_oled_display_start_gui(uint8_t page_index, uint8_t key_val);
extern void module_oled_display_lookup_param_gui(uint8_t page_index, uint8_t key_val);
extern void module_oled_display_electric_param_gui(uint8_t page_index, uint8_t key_val);
extern void module_oled_display_alarm_info(uint8_t page_index, uint8_t key_val);
extern void module_oled_display_module_config_gui(uint8_t page_index, uint8_t key_val);



extern void module_oled_display_set_count_gui(uint8_t page_index, uint8_t key_val);

extern void module_oled_display_output_control_gui(uint8_t page_index, uint8_t key_val);

extern void oled_display_ESE_main_menu_gui(uint8_t page_index, uint8_t key_val);
extern void module_oled_display_energy_param_lookup_gui(uint8_t page_index, uint8_t key_val);
extern void module_oled_display_energy_param_gui(uint8_t page_index, uint8_t key_val);
extern void module_oled_display_harmonic_param_lookup_gui(uint8_t page_index, uint8_t key_val);
extern void module_oled_display_harmonic_param_gui(uint8_t page_index, uint8_t key_val);

extern void iotb_key_init(void);
extern uint8_t Val_To_String(uint8_t Sign, uint32_t Val, uint8_t *pBuf);
extern uint8_t ValDivideBy10_To_String(uint8_t Sign, uint32_t Val, uint8_t *pBuf);

#define  KEY_TURN_ON_LEVEL        1   //按键有效电平
#define  KEY_SCAN_CYCLE           20  //扫描按键频率(ms)

/**
  @brief 标志位定义
  */
#define StateAlm0                 0       //gFlashParam.st.State_Alarm[0]
#define StateAlm0_L1_Msk          0x0001  //A相异常
#define StateAlm0_L2_Msk          0x0002  //B相异常
#define StateAlm0_L3_Msk          0x0004  //C相异常
#define StateAlm0_PE_Msk          0x0008  //接地异常
#define StateAlm0_NT1_Msk         0x0010  //A相脱扣异常
#define StateAlm0_NT2_Msk         0x0020  //B相脱扣异常
#define StateAlm0_NT3_Msk         0x0040  //C相脱扣异常
#define StateAlm0_NT_Msk          0x0080  //N相脱扣异常
#define StateAlm0_LIFE_Msk        0x0800  //寿命异常
#define StateAlm0_T1_Msk          0x1000  //A相温度异常
#define StateAlm0_T2_Msk          0x2000  //B相温度异常
#define StateAlm0_T3_Msk          0x4000  //C相温度异常
#define StateAlm0_TN_Msk          0x8000  //N相温度异常
#define StateAlm0_Phase_Msk       (StateAlm0_L1_Msk | StateAlm0_L2_Msk | StateAlm0_L3_Msk | StateAlm0_PE_Msk)
#define StateAlm0_ANT_Msk         (StateAlm0_NT1_Msk | StateAlm0_NT2_Msk | StateAlm0_NT3_Msk |StateAlm0_NT_Msk)
#define StateAlm0_TMP_Msk         (StateAlm0_T1_Msk | StateAlm0_T2_Msk | StateAlm0_T3_Msk | StateAlm0_TN_Msk)
#define StateAlm0_ALL_Msk         (StateAlm0_Phase_Msk | StateAlm0_ANT_Msk | StateAlm0_TMP_Msk | StateAlm0_LIFE_Msk)
typedef enum
{
    USER_BUTTON_1 = 0,
    USER_BUTTON_2,
    USER_BUTTON_MAX
} iotb_user_button_t;


#endif /* __APP_OLED_H */
