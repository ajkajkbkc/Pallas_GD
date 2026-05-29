/*
 * Copyright (c) 2006-2018, Fexlink Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2022-06-23     Arrbow       first implementation
 */

/* Private includes ----------------------------------------------------------*/
#include "app_oled.h"

#if PROD_TYPE == PROD_FSS 
#include <stdio.h>
#include "app_main.h"
#include "oled_i2c.h"
#include "oled_codetab.h"
#include "app_log.h"
#include "app_tool.h"
#include "app_parameter.h"
#include "app_key.h"
#include "app_version.h"
#include "app_att7022.h"
#include "app_att7022eu.h"

#include "flexible_button.h"

/* Private define ------------------------------------------------------------*/

#define  SysErr0_Oled_Msk         0x0001
#define  KEY_TURNON_LEVEL         1

/* Private variables ---------------------------------------------------------*/
/* Definitions for Task */
osThreadId_t keyOledTaskHandle;
const osThreadAttr_t keyOledTask_attributes =
{
    .name = "keyOledTask",
    .priority = (osPriority_t) keyTaskOLEDPriority,
    .stack_size = 1024
};

static const char *TAG = "KeyOled";

static flex_button_t iotb_user_button[USER_BUTTON_MAX];
volatile uint8_t key_scan_cycle = KEY_SCAN_CYCLE;
bool iotb_button_scan_enable = true;

uint32_t gTemp_config_param; //临时配置参数
key_oled_run_info_t gOledRunInfo;


#if PROD_TYPE == PROD_FSS
key_oled_gui_t g_oled_display_table[] =
{
    //开始界面
    {GUI_START, GUI_MAIN_MENU_POINT_LOOP_PARAM, GUI_MAIN_MENU_POINT_LOOP_PARAM, module_oled_display_start_gui},
    //主菜单
    {GUI_MAIN_MENU_POINT_LOOP_PARAM, GUI_MAIN_MENU_POINT_LOOKUP_PARAM, GUI_ELECTRIC_PARAM_POINT_sanxiang, oled_display_main_menu_gui},
    {GUI_MAIN_MENU_POINT_LOOKUP_PARAM, GUI_MAIN_MENU_POINT_COMMON_CONFIG, GUI_LOOKUP_PARAM_POINT_sanxiang, oled_display_main_menu_gui},
    {GUI_MAIN_MENU_POINT_COMMON_CONFIG, GUI_MAIN_MENU_POINT_MODULE_CONFIG, GUI_COMMON_CONFIG_POINT_MODBUS_ADDR, oled_display_main_menu_gui},
    {GUI_MAIN_MENU_POINT_MODULE_CONFIG, GUI_MAIN_MENU_POINT_ALARM_INFO, GUI_MODULE_CONFIG_POINT_COUNT_SET, oled_display_main_menu_gui},
    {GUI_MAIN_MENU_POINT_ALARM_INFO, GUI_MAIN_MENU_POINT_LOOP_PARAM, GUI_ALARM_INFO, oled_display_main_menu_gui},
    //通用设置
    {GUI_COMMON_CONFIG_POINT_MODBUS_ADDR, GUI_COMMON_CONFIG_POINT_SERIAL_NUMBER, GUI_CONFIG_MODBUS_ADDR, oled_display_common_config_gui},
    {GUI_COMMON_CONFIG_POINT_SERIAL_NUMBER, GUI_COMMON_CONFIG_POINT_FMW_VERSION, GUI_CONFIG_SERIAL_NUMBER, oled_display_common_config_gui},
    {GUI_COMMON_CONFIG_POINT_FMW_VERSION, GUI_COMMON_CONFIG_POINT_FACTORY_RESET, GUI_CONFIG_FMW_VERSION, oled_display_common_config_gui},
    {GUI_COMMON_CONFIG_POINT_FACTORY_RESET, GUI_COMMON_CONFIG_POINT_MODBUS_ADDR, GUI_CONFIG_FACTORY_RESET_POINT_NO, oled_display_common_config_gui},
    //通用设置内容
    {GUI_CONFIG_MODBUS_ADDR, GUI_CONFIG_MODBUS_ADDR, GUI_START, oled_display_config_modbus_addr_gui},
    {GUI_CONFIG_SERIAL_NUMBER, GUI_START, GUI_START, oled_display_config_serial_number_gui},
    {GUI_CONFIG_FMW_VERSION, GUI_START, GUI_START, oled_display_config_fmw_version_gui},
    {GUI_CONFIG_FACTORY_RESET_POINT_NO, GUI_CONFIG_FACTORY_RESET_POINT_YES, GUI_START, oled_display_config_factory_reset_gui},
    {GUI_CONFIG_FACTORY_RESET_POINT_YES, GUI_CONFIG_FACTORY_RESET_POINT_NO, GUI_START, oled_display_config_factory_reset_gui},

    /* --------- module -------- */
    //查询参数
    {GUI_LOOKUP_PARAM_POINT_sanxiang, GUI_LOOKUP_PARAM_POINT_tuokou, GUI_ELECTRIC_PARAM_POINT_sanxiang, module_oled_display_lookup_param_gui},
    {GUI_LOOKUP_PARAM_POINT_tuokou, GUI_LOOKUP_PARAM_POINT_T1_T2, GUI_ELECTRIC_PARAM_POINT_tuokou, module_oled_display_lookup_param_gui},
    {GUI_LOOKUP_PARAM_POINT_T1_T2, GUI_LOOKUP_PARAM_POINT_I1_I2_I3, GUI_ELECTRIC_PARAM_POINT_T1_T2, module_oled_display_lookup_param_gui},
    {GUI_LOOKUP_PARAM_POINT_I1_I2_I3, GUI_LOOKUP_PARAM_POINT_COUNT_LIFE, GUI_ELECTRIC_PARAM_POINT_I1_I2_I3, module_oled_display_lookup_param_gui},
    {GUI_LOOKUP_PARAM_POINT_COUNT_LIFE, GUI_LOOKUP_PARAM_POINT_sanxiang, GUI_ELECTRIC_PARAM_POINT_COUNT_LIFE, module_oled_display_lookup_param_gui},
    //电气参数
    {GUI_ELECTRIC_PARAM_POINT_sanxiang, GUI_ELECTRIC_PARAM_POINT_tuokou, GUI_MAIN_MENU_POINT_LOOP_PARAM, module_oled_display_electric_param_gui},
    {GUI_ELECTRIC_PARAM_POINT_tuokou, GUI_ELECTRIC_PARAM_POINT_T1_T2, GUI_MAIN_MENU_POINT_LOOP_PARAM, module_oled_display_electric_param_gui},
    {GUI_ELECTRIC_PARAM_POINT_T1_T2, GUI_ELECTRIC_PARAM_POINT_I1_I2_I3, GUI_MAIN_MENU_POINT_LOOP_PARAM, module_oled_display_electric_param_gui},
    {GUI_ELECTRIC_PARAM_POINT_I1_I2_I3, GUI_ELECTRIC_PARAM_POINT_COUNT_LIFE, GUI_MAIN_MENU_POINT_LOOP_PARAM, module_oled_display_electric_param_gui},
    {GUI_ELECTRIC_PARAM_POINT_COUNT_LIFE, GUI_ELECTRIC_PARAM_POINT_sanxiang, GUI_MAIN_MENU_POINT_LOOP_PARAM, module_oled_display_electric_param_gui},
    //报警信息
    {GUI_ALARM_INFO, GUI_ALARM_INFO, GUI_MAIN_MENU_POINT_LOOP_PARAM, module_oled_display_alarm_info},
    //模组设置
    {GUI_MODULE_CONFIG_POINT_COUNT_SET, GUI_MODULE_CONFIG_POINT_COUNT_SET, GUI_SET_COUNT, module_oled_display_module_config_gui},
    //计数设置
    {GUI_SET_COUNT, GUI_SET_COUNT, GUI_START, module_oled_display_set_count_gui},

};
#endif /* PROD_TYPE == PROD_ESM */

/* Private function prototypes -----------------------------------------------*/
void KeyOledTask(void *argument);

void module_oled_display_title(uint8_t title, uint8_t colour);
void module_oled_save_param_in_enter(uint8_t page_index);



/* Private user code ---------------------------------------------------------*/


/**
  * @brief  数据修改
  * @param  data 数据
  * @param  sign 有无符号位
  * @param  set_bit 选择位
  * @retval None
  */
void oled_set_data_bit_loop_add_one(uint32_t *data, uint8_t sign, uint8_t set_bit)
{
    uint8_t i;
    uint32_t add_val;
    uint32_t temp;

    add_val = 1;
    for(i = 0; i < set_bit; i++)
    {
        add_val *= 10;
    }

    if(sign && ((int32_t)(*data) < 0))
    {
        temp = -((int32_t)(*data));
    }
    else
    {
        temp = *data;
    }

    i = temp / add_val % 10;
    if(i == 9)
    {
        temp = temp - 9 * add_val;
    }
    else
    {
        temp = temp + add_val;
    }

    if(sign && (*((int32_t *)data) < 0))
    {
        *data = -temp;
    }
    else
    {
        *data = temp;
    }
}

/**
  * @brief  数据内容显示
  * @param  data 数据
  * @param  sign 有无符号位
  * @param  disp_all_bit 显示所有位数（不包括小数点，若有符号，则包括符号位）
  * @param  disp_point_bit 显示小数点位数
  * @param  set_bit 选择位（不包括小数点，若有符号，则包括符号位）
  * @param  clear 清除使能
  * @retval None
  */
void oled_display_config_data_content(uint32_t data, uint8_t sign, uint8_t disp_all_bit, uint16_t disp_point_bit, uint8_t disp_set_bit, uint8_t clear)
{
    uint32_t temp;
    uint16_t bit;
    uint8_t x, y, bit_val;
    uint8_t str[5];

    y = 2;
    if(sign && ((int32_t)data < 0))
    {
        temp = -data;
    }
    else
    {
        temp = data;
    }

    x = 80;
    for(bit = 0; bit < disp_all_bit; bit++)
    {
        if(bit == disp_point_bit && disp_point_bit != 0)
        {
            if(clear == OLED_DISPLAY_CLEAR)
            {
                OLED_ShowStr(x, y, (uint8_t *)".", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            }
            x -= 8;
        }

        if(clear == OLED_DISPLAY_CLEAR)
        {
            if(bit == disp_all_bit - 1 && sign) //有符号的最后一位
            {
                if((int32_t)data < 0)
                {
                    OLED_ShowStr(x, y, (uint8_t *)"-", OLED_CHAR_EN_SIZE_8x16, OLED_DISPLAY_POS_BIT_COLOUR(bit, disp_set_bit));
                }
                else
                {
                    OLED_ShowStr(x, y, (uint8_t *)"+", OLED_CHAR_EN_SIZE_8x16, OLED_DISPLAY_POS_BIT_COLOUR(bit, disp_set_bit));
                }
            }
            else
            {
                bit_val = temp % 10;
                sprintf((char *)str, "%u", bit_val);
                OLED_ShowStr(x, y, str, OLED_CHAR_EN_SIZE_8x16, OLED_DISPLAY_POS_BIT_COLOUR(bit, disp_set_bit));
            }
        }
        else
        {
            if(bit == disp_set_bit) //只显示选中的数字
            {
                bit_val = temp % 10;
                sprintf((char *)str, "%u", bit_val);
                OLED_ShowStr(x, y, str, OLED_CHAR_EN_SIZE_8x16, OLED_DISPLAY_POS_BIT_COLOUR(bit, disp_set_bit));
            }
        }

        x -= 8;
        temp /= 10;
    }
}

/**
  * @brief  显示标题内容
  * @param  title 显示标题
  * @param  colour 颜色
  * @retval None
  */
void oled_display_title_content(uint8_t title, uint8_t colour)
{
    uint8_t x, y, index;

    index = 0;
    y = 0;
    OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
    switch(title)
    {
    case GUI_TITLE_MAIN_MENU:
        x = 40;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhu, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_cai, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_dan, colour);
        break;

    case GUI_TITLE_LOOKUP_PARAM:
        x = 32;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_cha, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xun, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_can, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_shu, colour);
        break;

    case GUI_TITLE_ELECTRIC_PARAM:
        x = 32;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_dian, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_qi, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_can, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_shu, colour);
        break;

    case GUI_TITLE_COMMON_CONFIG:
        x = 32;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_tong, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_yong, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_she, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhi1, colour);
        break;

    case GUI_TITLE_MODULE_CONFIG:
        x = 32;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_mo, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zu, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_she, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhi1, colour);
        break;

    case GUI_TITLE_ALARM_INFO:
        x = 32;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_bao, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_jing, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xin, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xi, colour);
        break;

    case GUI_TITLE_COMMON_CONFIG_MODBUS_ADDR:
        x = 24;
        OLED_ShowStr(x, y, (uint8_t *)"Modbus", OLED_CHAR_EN_SIZE_8x16, colour);
        x += 48;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_di, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhi, colour);
        break;

    case GUI_TITLE_COMMON_CONFIG_SERIAL_NUMBER:
        x = 40;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xu, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_lie, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_hao, colour);
        break;

    case GUI_TITLE_COMMON_CONFIG_FMW_VERSION:
        x = 32;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_gu, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_jian1, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_ban, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_ben, colour);
        break;

    case GUI_TITLE_COMMON_CONFIG_FACTORY_RESET:
        x = 32;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_shi2, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_fou, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_hui, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_fu, colour);
        break;

    default:
        module_oled_display_title(title, colour);
        break;
    }

}

/**
  * @brief  显示标题
  * @param  title 显示标题
  *            @arg GUI_TITLE_MAIN_MENU: 主菜单
  *            @arg GUI_TITLE_LOOKUP_PARAM: 查询参数
  *            @arg GUI_TITLE_ELECTRIC_PARAM: 电气参数
  *            @arg GUI_TITLE_COMMON_CONFIG: 通用设置
  *            @arg GUI_TITLE_MODULE_CONFIG: 模组设置
  *            @arg GUI_TITLE_ALARM_INFO: 报警信息
  *            @arg GUI_TITLE_COMMON_CONFIG_MODBUS_ADDR: Modbus地址
  * @param  part 显示箭头
  *            @arg GUI_TITLE_HAVE_NONE:         XXX
  *            @arg GUI_TITLE_HAVE_LEFT:       < XXX
  *            @arg GUI_TITLE_HAVE_RIGHT:        XXX >
  *            @arg GUI_TITLE_HAVE_LEFT_RIGHT: < XXX >
  * @param  clear 清除使能
  *            @arg OLED_DISPLAY_KEEP: 保持（不清除）
  *            @arg OLED_DISPLAY_CLEAR: 清除
  * @param  colour 颜色
  *            @arg OLED_WHITE_ON_BLACK: 黑底白字
  *            @arg OLED_BLACK_ON_WHITE: 白底黑字
  * @retval None
  */
void oled_display_title(uint8_t title, uint8_t part, uint8_t clear, uint8_t colour)
{
    uint8_t x1, x2, y;

    if(clear == OLED_DISPLAY_CLEAR)
    {
        oled_display_title_content(title, colour);
    }

    x1 = 1;
    x2 = 16 * 7 - 1;
    y = 0;
    OLED_ShowCN(x1, y, OLED_CHAR_zuojiantou0, colour);
    OLED_ShowCN(x2, y, OLED_CHAR_youjiantou0, colour);

    if(part & GUI_TITLE_HAVE_LEFT)
    {
        OLED_ShowCN(x1, y, OLED_CHAR_zuojiantou, colour);
    }

    if(part & GUI_TITLE_HAVE_RIGHT)
    {
        OLED_ShowCN(x2, y, OLED_CHAR_youjiantou, colour);
    }
}

/**
  * @brief  通用设置显示部分内容
  * @param  part 显示部分
  *            @arg GUI_COMMON_CONFIG_POINT_MODBUS_ADDR: 1.Modbus地址
  * @param  colour 显示颜色
  *            @arg OLED_BLACK_ON_WHITE: 白底黑字
  *            @arg OLED_WHITE_ON_BLACK: 黑底白字
  * @retval None
  */
void oled_display_common_config_gui_part(uint8_t part, uint8_t colour)
{
    uint8_t x, y, index;

    switch(part)
    {
    case GUI_COMMON_CONFIG_POINT_MODBUS_ADDR:
        x = 0;
        y = 2;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"1. Modbus", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 72;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_di, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhi, colour);
        break;

    case GUI_COMMON_CONFIG_POINT_SERIAL_NUMBER:
        x = 0;
        y = 4;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"2. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xu, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_lie, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_hao, colour);
        break;

    case GUI_COMMON_CONFIG_POINT_FMW_VERSION:
        x = 0;
        y = 6;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"3. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_gu, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_jian1, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_ban, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_ben, colour);
        break;

    case GUI_COMMON_CONFIG_POINT_FACTORY_RESET:
        x = 0;
        y = 2;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"4. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_hui, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_fu, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_chu, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_chang1, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_she, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhi1, colour);
        break;

    default:
        break;
    }
}

/**
  * @brief  通用设置
            ————————————————————————
            |       通用设置       |
            | 1.Modbus地址         |
            | 2.序列号             |
            | 3.固件版本           |
            ————————————————————————
  * @param  page_index 页面索引
  * @param  key_val 按键值
  * @retval None
  */
void oled_display_common_config_gui(uint8_t page_index, uint8_t key_val)
{
    switch(gOledRunInfo.last_index)
    {
    case GUI_COMMON_CONFIG_POINT_MODBUS_ADDR:
    case GUI_COMMON_CONFIG_POINT_SERIAL_NUMBER:
        oled_display_common_config_gui_part(gOledRunInfo.last_index, OLED_WHITE_ON_BLACK); //变为黑底白字
        break;

    case GUI_COMMON_CONFIG_POINT_FMW_VERSION: //第1页最后一行
        oled_display_title(GUI_TITLE_COMMON_CONFIG, GUI_TITLE_HAVE_LEFT, OLED_DISPLAY_KEEP, OLED_WHITE_ON_BLACK);
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 0, 128, 2, 8); //下3行 清屏
        oled_display_common_config_gui_part(GUI_COMMON_CONFIG_POINT_FACTORY_RESET, OLED_WHITE_ON_BLACK);
        break;

    case GUI_COMMON_CONFIG_POINT_FACTORY_RESET: //第2页最后一行
        oled_display_title(GUI_TITLE_COMMON_CONFIG, GUI_TITLE_HAVE_RIGHT, OLED_DISPLAY_KEEP, OLED_WHITE_ON_BLACK);
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 0, 128, 2, 8); //下3行 清屏
        oled_display_common_config_gui_part(GUI_COMMON_CONFIG_POINT_MODBUS_ADDR, OLED_WHITE_ON_BLACK);
        oled_display_common_config_gui_part(GUI_COMMON_CONFIG_POINT_SERIAL_NUMBER, OLED_WHITE_ON_BLACK);
        oled_display_common_config_gui_part(GUI_COMMON_CONFIG_POINT_FMW_VERSION, OLED_WHITE_ON_BLACK);
        break;

    default:
        OLED_Fill(OLED_DISPLAY_FILL_BLACK); //清屏
        if(page_index >= GUI_COMMON_CONFIG_POINT_MODBUS_ADDR && page_index <= GUI_COMMON_CONFIG_POINT_FMW_VERSION)
        {
            oled_display_title(GUI_TITLE_COMMON_CONFIG, GUI_TITLE_HAVE_RIGHT, OLED_DISPLAY_CLEAR, OLED_WHITE_ON_BLACK);
            oled_display_common_config_gui_part(GUI_COMMON_CONFIG_POINT_MODBUS_ADDR, OLED_WHITE_ON_BLACK);
            oled_display_common_config_gui_part(GUI_COMMON_CONFIG_POINT_SERIAL_NUMBER, OLED_WHITE_ON_BLACK);
            oled_display_common_config_gui_part(GUI_COMMON_CONFIG_POINT_FMW_VERSION, OLED_WHITE_ON_BLACK);
        }
        else if(page_index >= GUI_COMMON_CONFIG_POINT_FACTORY_RESET && page_index <= GUI_COMMON_CONFIG_POINT_FACTORY_RESET)
        {
            oled_display_title(GUI_TITLE_COMMON_CONFIG, GUI_TITLE_HAVE_LEFT, OLED_DISPLAY_CLEAR, OLED_WHITE_ON_BLACK);
            oled_display_common_config_gui_part(GUI_COMMON_CONFIG_POINT_FACTORY_RESET, OLED_WHITE_ON_BLACK);
        }
        break;
    }

    oled_display_common_config_gui_part(page_index, OLED_BLACK_ON_WHITE); //显示当前行

    gOledRunInfo.last_index = page_index;
}

/**
  * @brief  Modbus地址
            ————————————————————————
            |      Modbus地址      |
            |             255      |
            |                      |
            |                      |
            ————————————————————————
  * @param  page_index 页面索引
  * @param  key_val 按键值
  * @retval None
  */
void oled_display_config_modbus_addr_gui(uint8_t page_index, uint8_t key_val)
{
    static uint8_t set_bit = 0;
    uint8_t sign, all_bit, point_bit;

    sign = 0;
    all_bit = 3;
    point_bit = 0;
    switch(gOledRunInfo.last_index)
    {
    case GUI_CONFIG_MODBUS_ADDR:
        if(key_val == FLEX_BTN_PRESS_CLICK)
        {
            oled_set_data_bit_loop_add_one(&gTemp_config_param, sign, set_bit);
            oled_display_config_data_content(gTemp_config_param, sign, all_bit, point_bit, set_bit, OLED_DISPLAY_KEEP);
        }
        else if(key_val == FLEX_BTN_PRESS_SHORT_START)
        {
            set_bit = set_bit + 1 >= all_bit ? 0 : set_bit + 1;
            oled_display_config_data_content(gTemp_config_param, sign, all_bit, point_bit, set_bit, OLED_DISPLAY_CLEAR);
        }
        break;

    default:
        gTemp_config_param = gFlashParam.st.idNum;
        OLED_Fill(OLED_DISPLAY_FILL_BLACK); //清屏
        oled_display_title(GUI_TITLE_COMMON_CONFIG_MODBUS_ADDR, GUI_TITLE_HAVE_NONE, OLED_DISPLAY_CLEAR, OLED_WHITE_ON_BLACK);
        oled_display_config_data_content(gTemp_config_param, sign, all_bit, point_bit, set_bit, OLED_DISPLAY_CLEAR);
        break;
    }

    gOledRunInfo.last_index = page_index;
}

/**
  * @brief  序列号
            ————————————————————————
            |        序列号        |
            |   KSDE1E2220501001   |
            |                      |
            |                      |
            ————————————————————————
  * @param  page_index 页面索引
  * @param  key_val 按键值
  * @retval None
  */
void oled_display_config_serial_number_gui(uint8_t page_index, uint8_t key_val)
{
    uint8_t str[17];

    OLED_Fill(OLED_DISPLAY_FILL_BLACK); //清屏
    oled_display_title(GUI_TITLE_COMMON_CONFIG_SERIAL_NUMBER, GUI_TITLE_HAVE_NONE, OLED_DISPLAY_CLEAR, OLED_BLACK_ON_WHITE);
    memcpy(str, gFlashParam.st.idInfo, 16);
    str[16] = '\0';
    OLED_ShowStr(0, 2, str, OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);

    gOledRunInfo.last_index = page_index;
}

/**
  * @brief  固件版本
            ————————————————————————
            |       固件版本       |
            |   FLK-1.2.0818.01    |
            |                      |
            |                      |
            ————————————————————————
  * @param  page_index 页面索引
  * @param  key_val 按键值
  * @retval None
  */
void oled_display_config_fmw_version_gui(uint8_t page_index, uint8_t key_val)
{
    uint8_t x;

    OLED_Fill(OLED_DISPLAY_FILL_BLACK); //清屏
    oled_display_title(GUI_TITLE_COMMON_CONFIG_SERIAL_NUMBER, GUI_TITLE_HAVE_NONE, OLED_DISPLAY_CLEAR, OLED_BLACK_ON_WHITE);
    x = 0;
    OLED_ShowStr(x, 2, (uint8_t *)"FLK-", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
    x += 32;
    OLED_ShowStr(x, 2, (uint8_t *)SW_VERSION, OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);

    gOledRunInfo.last_index = page_index;
}

/**
  * @brief  显示部分内容
  * @param  part 显示部分
  * @param  colour 显示颜色
  *            @arg OLED_BLACK_ON_WHITE: 白底黑字
  *            @arg OLED_WHITE_ON_BLACK: 黑底白字
  * @retval None
  */
void oled_display_config_factory_reset_gui_part(uint8_t part, uint8_t colour)
{
    uint8_t x, y, index;

    switch(part)
    {
    case GUI_CONFIG_FACTORY_RESET_POINT_NO:
        x = 0;
        y = 2;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_fou, colour);
        break;

    case GUI_CONFIG_FACTORY_RESET_POINT_YES:
        x = 0;
        y = 4;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_shi2, colour);
        break;

    default:
        break;
    }
}

/**
  * @brief  恢复出厂设置
  * @param  page_index 页面索引
  * @param  key_val 按键值
  * @retval None
  */
void oled_display_config_factory_reset_gui(uint8_t page_index, uint8_t key_val)
{
    switch(gOledRunInfo.last_index)
    {
    case GUI_CONFIG_FACTORY_RESET_POINT_NO:
    case GUI_CONFIG_FACTORY_RESET_POINT_YES:
        oled_display_config_factory_reset_gui_part(gOledRunInfo.last_index, OLED_WHITE_ON_BLACK); //变为黑底白字
        break;

    default:
        OLED_Fill(OLED_DISPLAY_FILL_BLACK); //清屏
        oled_display_title(GUI_TITLE_COMMON_CONFIG_FACTORY_RESET, GUI_TITLE_HAVE_NONE, OLED_DISPLAY_CLEAR, OLED_WHITE_ON_BLACK);
        oled_display_config_factory_reset_gui_part(GUI_CONFIG_FACTORY_RESET_POINT_NO, OLED_WHITE_ON_BLACK);
        oled_display_config_factory_reset_gui_part(GUI_CONFIG_FACTORY_RESET_POINT_YES, OLED_WHITE_ON_BLACK);
        break;
    }

    oled_display_config_factory_reset_gui_part(page_index, OLED_BLACK_ON_WHITE); //显示当前行

    gOledRunInfo.last_index = page_index;
}

/**
  * @brief  OLED显示漏电
            |漏电Ic_No[0]: Ic[0]mA |
  * @param  y 显示在第几行
  * @param  Ic_No 漏流序号
  * @param  Ic 漏流值（mA）
  * @param  unit 显示单位
  *            @arg OLED_DISPLAY_UNIT_A: 安（A）
  *            @arg OLED_DISPLAY_UNIT_mA: 毫安（mA）
  *            @arg OLED_DISPLAY_UNIT_uA: 微安（uA）
  * @param  clear 清除使能
  *            @arg OLED_DISPLAY_KEEP: 保持（不清除）
  *            @arg OLED_DISPLAY_CLEAR: 清除
  * @retval None
  */
void oled_display_leakage_current(uint8_t y, uint8_t Ic_No, uint16_t Ic, uint8_t unit, uint8_t clear)
{
    uint16_t str_len;
    uint8_t x, x1, index;
    uint8_t str[10];

    str_len = 0;
    str_len += Val_To_String(0, Ic_No, str);
    x1 = str_len * 8 + 48; //获取数据起始位置x1
    if(clear == OLED_DISPLAY_CLEAR)
    {
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 0, 128, y, y + 2); //清除该行
        x = 0;
        index = 0;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_lou, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_liu, OLED_WHITE_ON_BLACK);
 
        x = 32;
        str[str_len++] = ':';
        str[str_len++] = '\0';
        OLED_ShowStr(x, y, str, OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        x = 111; // (128-1)-(8*2) = 111
        if(unit == OLED_DISPLAY_UNIT_A)
        {
            OLED_ShowStr(x, y, (uint8_t *)"A", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }
        else if(unit == OLED_DISPLAY_UNIT_mA)
        {
            OLED_ShowStr(x, y, (uint8_t *)"mA", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }
        else if(unit == OLED_DISPLAY_UNIT_uA)
        {
            OLED_ShowStr(x, y, (uint8_t *)"uA", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }
    }
    else
    {
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, x1, 111, y, y + 2);
    }
    str_len = 0;
    str_len += ValDivideBy10_To_String(0, Ic, str); //无符号除十值
    str[str_len++] = '\0';
    OLED_ShowStr(x1, y, str, OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);		//8*16字符
}

/**
  * @brief  相数显示成abc
  * @param  No 相数
  * @param  str 转换出的字符串
  * @retval 字符串长度
  */
uint8_t Number_to_char(uint8_t No, uint8_t *str)
{
    switch(No)
    {
    case 1:
        strcpy((char *)str, "A");
        break;

    case 2:
        strcpy((char *)str, "B");
        break;

    case 3:
        strcpy((char *)str, "C");
        break;

    case 12:
        strcpy((char *)str, "AB");
        break;

    case 23:
        strcpy((char *)str, "BC");
        break;

    case 31:
        strcpy((char *)str, "CA");
        break;

    default:
        strcpy((char *)str, "A");
        break;
    }

    return strlen((char *)str);
}

/**
  * @brief  开始界面显示的Modbus地址
  * @param  None
  * @retval None
  */
void oled_display_start_gui_part(void)
{
    uint8_t x, index;
    uint8_t str[5];

    x = 32;
    OLED_ShowStr(x, 4, (uint8_t *)"(A - ", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);		//8*16字符
    x += 5 * 8;
    index = Val_To_String(0, gFlashParam.st.idNum, str);
    str[index++] = ')';
    str[index++] = '\0';
    OLED_ShowStr(x, 4, str, OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);		//8*16字符
}

/**
  * @brief  主菜单显示部分内容
  * @param  part 显示部分
  *            @arg GUI_MAIN_MENU_POINT_LOOP_PARAM: 轮询显示
  *            @arg GUI_MAIN_MENU_POINT_LOOKUP_PARAM: 查询显示
  *            @arg GUI_MAIN_MENU_POINT_COMMON_CONFIG: 通用设置
  *            @arg GUI_MAIN_MENU_POINT_MODULE_CONFIG: 模组设置
  *            @arg GUI_MAIN_MENU_POINT_ALARM_INFO: 报警信息
  * @param  colour 显示颜色
  *            @arg OLED_BLACK_ON_WHITE: 白底黑字
  *            @arg OLED_WHITE_ON_BLACK: 黑底白字
  * @retval None
  */
void oled_display_main_menu_gui_part(uint8_t part, uint8_t colour)
{
    uint8_t x, y, index;

    switch(part)
    {
    case GUI_MAIN_MENU_POINT_LOOP_PARAM: //1.轮询显示
        x = 0;
        y = 2;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"1. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_lun, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xun, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xian, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_shi, colour);
        break;

    case GUI_MAIN_MENU_POINT_LOOKUP_PARAM: //2.查询显示
        x = 0;
        y = 4;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"2. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_cha, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xun, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xian, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_shi, colour);
        break;

    case GUI_MAIN_MENU_POINT_COMMON_CONFIG: //3.通用设置
        x = 0;
        y = 6;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"3. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_tong, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_yong, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_she, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhi1, colour);
        break;

    case GUI_MAIN_MENU_POINT_MODULE_CONFIG: //4.模组设置
        x = 0;
        y = 2;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"4. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_mo, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zu, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_she, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhi1, colour);
        break;

    case GUI_MAIN_MENU_POINT_ALARM_INFO: //5.报警信息
        x = 0;
        y = 4;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"5. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_bao, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_jing, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xin, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xi, colour);
        break;

    default:
        break;
    }
}

/**
  * @brief  主菜单
            ————————————————————————
            |        主菜单      > |
            | 1.轮询显示           |
            | 2.查询显示           |
            | 3.通用设置           |
            ————————————————————————
            ————————————————————————
            | <      主菜单        |
            | 4.模组设置           |
            | 5.报警信息           |
            |                      |
            ————————————————————————
  * @param  page_index 页面索引
  * @param  key_val 按键值
  * @retval None
  */
void oled_display_main_menu_gui(uint8_t page_index, uint8_t key_val)
{
    switch(gOledRunInfo.last_index)
    {
    case GUI_MAIN_MENU_POINT_LOOP_PARAM:
    case GUI_MAIN_MENU_POINT_LOOKUP_PARAM:
        oled_display_main_menu_gui_part(gOledRunInfo.last_index, OLED_WHITE_ON_BLACK); //变为黑底白字
        break;

    case GUI_MAIN_MENU_POINT_COMMON_CONFIG: //主菜单第1页最后一行
        oled_display_title(GUI_TITLE_MAIN_MENU, GUI_TITLE_HAVE_LEFT, OLED_DISPLAY_KEEP, OLED_WHITE_ON_BLACK);
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 0, 128, 2, 8); //下3行 清屏
        oled_display_main_menu_gui_part(GUI_MAIN_MENU_POINT_MODULE_CONFIG, OLED_WHITE_ON_BLACK);
        oled_display_main_menu_gui_part(GUI_MAIN_MENU_POINT_ALARM_INFO, OLED_WHITE_ON_BLACK);
        break;

    case GUI_MAIN_MENU_POINT_MODULE_CONFIG:
        oled_display_main_menu_gui_part(gOledRunInfo.last_index, OLED_WHITE_ON_BLACK); //变为黑底白字
        break;

    case GUI_MAIN_MENU_POINT_ALARM_INFO:  //主菜单第2页最后一行
        oled_display_title(GUI_TITLE_MAIN_MENU, GUI_TITLE_HAVE_RIGHT, OLED_DISPLAY_KEEP, OLED_WHITE_ON_BLACK);
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 0, 128, 2, 8); //下3行 清屏
        oled_display_main_menu_gui_part(GUI_MAIN_MENU_POINT_LOOP_PARAM, OLED_WHITE_ON_BLACK);
        oled_display_main_menu_gui_part(GUI_MAIN_MENU_POINT_LOOKUP_PARAM, OLED_WHITE_ON_BLACK);
        oled_display_main_menu_gui_part(GUI_MAIN_MENU_POINT_COMMON_CONFIG, OLED_WHITE_ON_BLACK);
        break;
    

    default:
        OLED_Fill(0); //清屏
        if(page_index >= GUI_MAIN_MENU_POINT_LOOP_PARAM && page_index <= GUI_MAIN_MENU_POINT_COMMON_CONFIG)
        {
            oled_display_title(GUI_TITLE_MAIN_MENU, GUI_TITLE_HAVE_RIGHT, OLED_DISPLAY_CLEAR, OLED_WHITE_ON_BLACK); //   主菜单 >
            oled_display_main_menu_gui_part(GUI_MAIN_MENU_POINT_LOOP_PARAM, OLED_WHITE_ON_BLACK);
            oled_display_main_menu_gui_part(GUI_MAIN_MENU_POINT_LOOKUP_PARAM, OLED_WHITE_ON_BLACK);
            oled_display_main_menu_gui_part(GUI_MAIN_MENU_POINT_COMMON_CONFIG, OLED_WHITE_ON_BLACK);
        }
        else if(page_index >= GUI_MAIN_MENU_POINT_MODULE_CONFIG && page_index <= GUI_MAIN_MENU_POINT_ALARM_INFO)
        {
            oled_display_title(GUI_TITLE_MAIN_MENU, GUI_TITLE_HAVE_LEFT, OLED_DISPLAY_CLEAR, OLED_WHITE_ON_BLACK); // < 主菜单
            oled_display_main_menu_gui_part(GUI_MAIN_MENU_POINT_MODULE_CONFIG, OLED_WHITE_ON_BLACK);
            oled_display_main_menu_gui_part(GUI_MAIN_MENU_POINT_ALARM_INFO, OLED_WHITE_ON_BLACK);
        }
        break;
    }

    oled_display_main_menu_gui_part(page_index, OLED_BLACK_ON_WHITE); //显示当前行

    gOledRunInfo.last_index = page_index;
}

/**
  * @brief  确认键后存储数据
  * @param  page_index 页面索引
  * @retval None
  */
void oled_save_param_in_enter(uint8_t page_index)
{
    switch(page_index)
    {
    case GUI_CONFIG_MODBUS_ADDR:
        if(gTemp_config_param > 0xFF)
        {
            gFlashParam.st.idNum = 0xFF;
        }
        else if(gTemp_config_param == 0)
        {
            gFlashParam.st.idNum = 1;
        }
        else
        {
            gFlashParam.st.idNum = gTemp_config_param;
        }
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        break;

    default:
        module_oled_save_param_in_enter(page_index);
        break;
    }
}


/**
  * @brief  开始界面
            ————————————————————————
            |                      |
            |     防雷监测模组     |
            |        (A-255)       |
            |                      |
            ————————————————————————
  * @param  page_index 页面索引
  * @param  key_val 按键值
  * @retval None
  */
void module_oled_display_start_gui(uint8_t page_index, uint8_t key_val)
{
    uint8_t x, index;
    
    if(gOledRunInfo.last_index == GUI_CONFIG_FACTORY_RESET_POINT_YES)
    {
        gFlashParam.st.magicNum = 0;
        Parameter_FlashWrite(PAR_SAVE_ADDR, &gFlashParam, sizeof(gFlashParam));
        NVIC_SystemReset();
    }

    OLED_Fill(0); //清屏
    x = 0;
    index = 0;
    OLED_ShowCN(x + (8 * index++), 2, OLED_CHAR_zkh, OLED_WHITE_ON_BLACK);
if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
    {
    OLED_ShowCN(x + (8 * index++), 2, OLED_CHAR_dan, OLED_WHITE_ON_BLACK);
    }
else
    {
    OLED_ShowCN(x + (8 * index++), 2, OLED_CHAR_san, OLED_WHITE_ON_BLACK);  
    }
    OLED_ShowCN(8 + (8 * index++), 2, OLED_CHAR_XIANG, OLED_WHITE_ON_BLACK);
    OLED_ShowCN(16 + (8 * index++), 2, OLED_CHAR_ykh, OLED_WHITE_ON_BLACK);
    OLED_ShowCN(16 + (8 * index++), 2, OLED_CHAR_dian, OLED_WHITE_ON_BLACK);
    OLED_ShowCN(24 + (8 * index++), 2, OLED_CHAR_YONG, OLED_WHITE_ON_BLACK);
    OLED_ShowCN(32 + (8 * index++), 2, OLED_CHAR_BAO, OLED_WHITE_ON_BLACK);
    OLED_ShowCN(40 + (8 * index++), 2, OLED_CHAR_HU, OLED_WHITE_ON_BLACK);
    OLED_ShowCN(48 + (8 * index++), 2, OLED_CHAR_QI, OLED_WHITE_ON_BLACK);

    oled_display_start_gui_part();
    gOledRunInfo.last_index = page_index;
}

/**
  * @brief  模组显示标题内容
  * @param  title 显示标题
  * @param  colour 颜色
  * @retval None
  */
void module_oled_display_title(uint8_t title, uint8_t colour)
{
    uint8_t x, y, index;

    index = 0;
    y = 0;
    switch(title)
    {
    case GUI_TITLE_MODULE_CONFIG_COUNT_SET:
        x = 32;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_ji, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_shu, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_she, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhi1, colour);
        break;

    default:
        break;
    }
}

/**
  * @brief  查询参数显示部分内容
  * @param  part 显示部分
  *            @arg GUI_LOOKUP_PARAM_POINT_sanxiang: 1.A/B/C三相状态
  *            @arg GUI_LOOKUP_PARAM_POINT_COUNT_LIFE: 2.计数寿命
  *            @arg GUI_LOOKUP_PARAM_POINT_T1_T2: 3.温度1/2
  *            @arg GUI_LOOKUP_PARAM_POINT_U1_U2_U3: 4.电压1/2/3
  *            @arg GUI_LOOKUP_PARAM_POINT_I1_I2_I3: 5.漏流1/2/3
  * @param  colour 显示颜色
  *            @arg OLED_BLACK_ON_WHITE: 白底黑字
  *            @arg OLED_WHITE_ON_BLACK: 黑底白字
  * @retval None
  */
void module_oled_display_lookup_param_gui_part(uint8_t part, uint8_t colour)
{
    uint8_t x, y, index;

    switch(part)
    {
    case GUI_LOOKUP_PARAM_POINT_sanxiang:
        x = 0;
        y = 2;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"1. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_dian, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_ya, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhuang, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_tai, colour);
        break;
    
    case GUI_LOOKUP_PARAM_POINT_tuokou:
        x = 0;
        y = 4;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"2. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_tuo, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_kou, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhuang, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_tai, colour);
        break;

    case GUI_LOOKUP_PARAM_POINT_T1_T2:
        x = 0;
        y = 6;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"3. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_wen, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_du, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_can, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_shu, colour);    
        break;

    case GUI_LOOKUP_PARAM_POINT_I1_I2_I3:
        x = 0;
        y = 2;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"4. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_lou, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_liu, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_can, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_shu, colour);    
        break;
    
    case GUI_LOOKUP_PARAM_POINT_COUNT_LIFE:
        x = 0;
        y = 4;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"5. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_ji, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_shu, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_shou, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_ming, colour);
        break;
      
    default:
        break;
    }
}

/**
  * @brief  查询参数
            ————————————————————————
            |       查询参数     > |
            | 1.相位连接       |
            | 2.脱扣状态           |
            | 3.温度信息           |
            ————————————————————————
            ————————————————————————
            | <     查询参数       |
            | 4.漏流参数          |
            | 5.计数寿命          |
            |                      |
            ————————————————————————
  * @param  page_index 页面索引
  * @param  key_val 按键值
  * @retval None
  */
void module_oled_display_lookup_param_gui(uint8_t page_index, uint8_t key_val)
{
    switch(gOledRunInfo.last_index)
    {
    case GUI_LOOKUP_PARAM_POINT_sanxiang:
    case GUI_LOOKUP_PARAM_POINT_tuokou:
        module_oled_display_lookup_param_gui_part(gOledRunInfo.last_index, OLED_WHITE_ON_BLACK); //变为黑底白字
        break;

    case GUI_LOOKUP_PARAM_POINT_T1_T2: //主菜单第1页最后一行
        oled_display_title(GUI_TITLE_LOOKUP_PARAM, GUI_TITLE_HAVE_LEFT, OLED_DISPLAY_KEEP, OLED_WHITE_ON_BLACK);
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 0, 128, 2, 8); //下3行 清屏
        module_oled_display_lookup_param_gui_part(GUI_LOOKUP_PARAM_POINT_I1_I2_I3, OLED_WHITE_ON_BLACK);
        module_oled_display_lookup_param_gui_part(GUI_LOOKUP_PARAM_POINT_COUNT_LIFE, OLED_WHITE_ON_BLACK);
        break;

    case GUI_LOOKUP_PARAM_POINT_I1_I2_I3:
        module_oled_display_lookup_param_gui_part(gOledRunInfo.last_index, OLED_WHITE_ON_BLACK); //变为黑底白字
        break;

    case GUI_LOOKUP_PARAM_POINT_COUNT_LIFE:  //主菜单第2页最后一行
        oled_display_title(GUI_TITLE_LOOKUP_PARAM, GUI_TITLE_HAVE_RIGHT, OLED_DISPLAY_KEEP, OLED_WHITE_ON_BLACK);
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 0, 128, 2, 8); //下3行 清屏
        module_oled_display_lookup_param_gui_part(GUI_LOOKUP_PARAM_POINT_sanxiang, OLED_WHITE_ON_BLACK);
        module_oled_display_lookup_param_gui_part(GUI_LOOKUP_PARAM_POINT_tuokou, OLED_WHITE_ON_BLACK);
        module_oled_display_lookup_param_gui_part(GUI_LOOKUP_PARAM_POINT_T1_T2, OLED_WHITE_ON_BLACK);
        break;

    default:
        OLED_Fill(0); //清屏
        if(page_index >= GUI_LOOKUP_PARAM_POINT_sanxiang && page_index <= GUI_LOOKUP_PARAM_POINT_T1_T2)
        {
            oled_display_title(GUI_TITLE_LOOKUP_PARAM, GUI_TITLE_HAVE_RIGHT, OLED_DISPLAY_CLEAR, OLED_WHITE_ON_BLACK); //   主菜单 >
            module_oled_display_lookup_param_gui_part(GUI_LOOKUP_PARAM_POINT_sanxiang, OLED_WHITE_ON_BLACK);
            module_oled_display_lookup_param_gui_part(GUI_LOOKUP_PARAM_POINT_tuokou, OLED_WHITE_ON_BLACK);
            module_oled_display_lookup_param_gui_part(GUI_LOOKUP_PARAM_POINT_T1_T2, OLED_WHITE_ON_BLACK);
        }
        else if(page_index >= GUI_LOOKUP_PARAM_POINT_I1_I2_I3 && page_index <= GUI_LOOKUP_PARAM_POINT_COUNT_LIFE)
        {
            oled_display_title(GUI_TITLE_LOOKUP_PARAM, GUI_TITLE_HAVE_LEFT, OLED_DISPLAY_CLEAR, OLED_WHITE_ON_BLACK); // < 主菜单
            module_oled_display_lookup_param_gui_part(GUI_LOOKUP_PARAM_POINT_I1_I2_I3, OLED_WHITE_ON_BLACK);
            module_oled_display_lookup_param_gui_part(GUI_LOOKUP_PARAM_POINT_COUNT_LIFE, OLED_WHITE_ON_BLACK);
        }
        break;
    }

    module_oled_display_lookup_param_gui_part(page_index, OLED_BLACK_ON_WHITE); //显示当前行

    gOledRunInfo.last_index = page_index;
}


/**
  * @brief  电压通断状态
  * @param  clear 清除使能
  *            @arg OLED_DISPLAY_KEEP: 保持（不清除）
  *            @arg OLED_DISPLAY_CLEAR: 清除
  * @retval None
  */
void module_oled_display_sanxiang(uint8_t clear)
{
    uint8_t i, x, y, index;

    y = 2;
    if(clear == OLED_DISPLAY_CLEAR)
    {
        x = 0;
        i = 0;
        index = 0;
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 0, 128, y, y + 6); //清除下3行
        
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_dian, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_ya, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_tong, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_duan, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhuang, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_tai, OLED_WHITE_ON_BLACK);
        OLED_ShowStr(x + (16 * index++), y + 2 * i, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);

        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
        {
            OLED_ShowCN(0, 4, OLED_CHAR_huo, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(16, 4, OLED_CHAR_xlan, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(32, 4, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
           
            OLED_ShowCN(0, 6, OLED_CHAR_jie, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(16, 6, OLED_CHAR_di, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(32, 6, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }
        else
        {
            OLED_ShowStr(0, 4, (uint8_t *)"A", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(8, 4, OLED_CHAR_XIANG, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(22, 4, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(66, 4, (uint8_t *)"B", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(74, 4, OLED_CHAR_XIANG, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(88, 4, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(0, 6, (uint8_t *)"C", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(8, 6, OLED_CHAR_XIANG, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(22, 6, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(68, 6, (uint8_t *)"P", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(78, 6, (uint8_t *)"E", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(88, 6, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }        

    }
    else
    {
        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
        {
            OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 40, 100, 4, 8);   
        }
        else
        {
            OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 30, 62, 4, 8);
            OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 96, 128, 4, 8);
        }
    }
        
        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
        {
            if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_L1_Msk))
            {
                OLED_ShowCN(40, 4, OLED_CHAR_bao, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(56, 4, OLED_CHAR_jing, OLED_WHITE_ON_BLACK);
            }
            else
            {
                OLED_ShowCN(40, 4, OLED_CHAR_zheng, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(56, 4, OLED_CHAR_chang, OLED_WHITE_ON_BLACK);
            }
            if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_PE_Msk))
            {
                OLED_ShowCN(40, 6, OLED_CHAR_bao, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(56, 6, OLED_CHAR_jing, OLED_WHITE_ON_BLACK);
            }
            else
            {
                OLED_ShowCN(40, 6, OLED_CHAR_zheng, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(56, 6, OLED_CHAR_chang, OLED_WHITE_ON_BLACK);
            }                          
        }
        else
        {    
            if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_L1_Msk))
            {
                OLED_ShowCN(30, 4, OLED_CHAR_bao, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(46, 4, OLED_CHAR_jing, OLED_WHITE_ON_BLACK);
            }
            else
            {
                OLED_ShowCN(30, 4, OLED_CHAR_zheng, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(46, 4, OLED_CHAR_chang, OLED_WHITE_ON_BLACK);
            }
            if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_L2_Msk))
            {
                OLED_ShowCN(96, 4, OLED_CHAR_bao, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(112, 4, OLED_CHAR_jing, OLED_WHITE_ON_BLACK);
            }
            else
            {
                OLED_ShowCN(96, 4, OLED_CHAR_zheng, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(112, 4, OLED_CHAR_chang, OLED_WHITE_ON_BLACK);
            }
             if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_L3_Msk))
            {
                OLED_ShowCN(30, 6, OLED_CHAR_bao, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(46, 6, OLED_CHAR_jing, OLED_WHITE_ON_BLACK);
            }
            else
            {
                OLED_ShowCN(30, 6, OLED_CHAR_zheng, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(46, 6, OLED_CHAR_chang, OLED_WHITE_ON_BLACK);
            }
            if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_PE_Msk))
            {
                OLED_ShowCN(96, 6, OLED_CHAR_bao, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(112, 6, OLED_CHAR_jing, OLED_WHITE_ON_BLACK);
            }
            else
            {
                OLED_ShowCN(96, 6, OLED_CHAR_zheng, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(112, 6, OLED_CHAR_chang, OLED_WHITE_ON_BLACK);
            }
        }

}
/**
  * @brief  脱扣状态
  * @param  clear 清除使能
  *            @arg OLED_DISPLAY_KEEP: 保持（不清除）
  *            @arg OLED_DISPLAY_CLEAR: 清除
  * @retval None
  */
void module_oled_display_tuokou(uint8_t clear)
{
    uint8_t i, x, y, index;

    y = 2;
    if(clear == OLED_DISPLAY_CLEAR)
    {
        x = 0;
        i = 0;
        index = 0;
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 0, 128, y, y + 6); //清除下3行
        
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_tuo, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_kou, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhuang, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_tai, OLED_WHITE_ON_BLACK);
        OLED_ShowStr(x + (16 * index++), y + 2 * i, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        
        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
        {
            OLED_ShowCN(0, 4, OLED_CHAR_huo, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(16, 4, OLED_CHAR_xlan, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(32, 4, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            
            OLED_ShowCN(0, 6, OLED_CHAR_ling, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(16, 6, OLED_CHAR_xlan, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(32, 6, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }
        else
        {
            OLED_ShowStr(0, 4, (uint8_t *)"A", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(8, 4, OLED_CHAR_XIANG, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(22, 4, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(66, 4, (uint8_t *)"B", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(74, 4, OLED_CHAR_XIANG, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(88, 4, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(0, 6, (uint8_t *)"C", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(8, 6, OLED_CHAR_XIANG, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(22, 6, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(66, 6, (uint8_t *)"N", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(74, 6, OLED_CHAR_XIANG, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(88, 6, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }
    }
    else
    {
        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
        {
            OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 40, 100, 4, 8);   
        }
        else
        {
            OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 30, 62, 4, 8);
            OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 96, 128, 4, 8);
        }
    }
        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
        {
            if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_NT1_Msk))
            {
                OLED_ShowCN(40, 4, OLED_CHAR_bao, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(56, 4, OLED_CHAR_jing, OLED_WHITE_ON_BLACK);
            }
            else
            {
                OLED_ShowCN(40, 4, OLED_CHAR_zheng, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(56, 4, OLED_CHAR_chang, OLED_WHITE_ON_BLACK);
            }
            if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_NT_Msk))
            {
                OLED_ShowCN(40, 6, OLED_CHAR_bao, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(56, 6, OLED_CHAR_jing, OLED_WHITE_ON_BLACK);
            }
            else
            {
                OLED_ShowCN(40, 6, OLED_CHAR_zheng, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(56, 6, OLED_CHAR_chang, OLED_WHITE_ON_BLACK);
            } 
        }
        else
        {            
            if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_NT1_Msk))
            {
                OLED_ShowCN(30, 4, OLED_CHAR_bao, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(46, 4, OLED_CHAR_jing, OLED_WHITE_ON_BLACK);
            }
            else
            {
                OLED_ShowCN(30, 4, OLED_CHAR_zheng, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(46, 4, OLED_CHAR_chang, OLED_WHITE_ON_BLACK);
            }
            if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_NT2_Msk))
            {
                OLED_ShowCN(96, 4, OLED_CHAR_bao, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(112, 4, OLED_CHAR_jing, OLED_WHITE_ON_BLACK);
            }
            else
            {
                OLED_ShowCN(96, 4, OLED_CHAR_zheng, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(112, 4, OLED_CHAR_chang, OLED_WHITE_ON_BLACK);
            }
             if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_NT3_Msk))
            {
                OLED_ShowCN(30, 6, OLED_CHAR_bao, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(46, 6, OLED_CHAR_jing, OLED_WHITE_ON_BLACK);
            }
            else
            {
                OLED_ShowCN(30, 6, OLED_CHAR_zheng, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(46, 6, OLED_CHAR_chang, OLED_WHITE_ON_BLACK);
            }
            if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_NT_Msk))
            {
                OLED_ShowCN(96, 6, OLED_CHAR_bao, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(112, 6, OLED_CHAR_jing, OLED_WHITE_ON_BLACK);
            }
            else
            {
                OLED_ShowCN(96, 6, OLED_CHAR_zheng, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(112, 6, OLED_CHAR_chang, OLED_WHITE_ON_BLACK);
            }
        }
}

/**
  * @brief  OLED显示温度
            |温度t_No[0]: t[0]℃  |
  * @param  y 显示在第几行
  * @param  t_No 温度序号
  * @param  t 温度值（℃）
  * @param  clear 清除使能
  *            @arg OLED_DISPLAY_KEEP: 保持（不清除）
  *            @arg OLED_DISPLAY_CLEAR: 清除
  * @retval None
  */
void oled_display_temperature(uint8_t clear)
{
    uint8_t x, y, index;

    uint16_t str_len;
    uint8_t str[10];

    y = 2;
    if(clear == OLED_DISPLAY_CLEAR)
    {
        x = 0;
        index = 0;
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 0, 128, y, y + 6); //清除下3行
        
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_wen, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_du, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xin, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xi, OLED_WHITE_ON_BLACK);
        OLED_ShowStr(x + (16 * index++), y, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(72, 2, OLED_CHAR_zkh, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_sheshidu, OLED_WHITE_ON_BLACK); //℃
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_ykh, OLED_WHITE_ON_BLACK);

        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
        {
            OLED_ShowCN(0, 4, OLED_CHAR_huo, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(16, 4, OLED_CHAR_xlan, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(32, 4, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            
            OLED_ShowCN(0, 6, OLED_CHAR_ling, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(16, 6, OLED_CHAR_xlan, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(32, 6, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }
        else
        {        
            OLED_ShowStr(0, 4, (uint8_t *)"A", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(8, 4, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(64, 4, (uint8_t *)"B", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(72, 4, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(0, 6, (uint8_t *)"C", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(8, 6, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(64, 6, (uint8_t *)"N", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            OLED_ShowStr(72, 6, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }
    }
    else
    {
        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
        {
            OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 40, 72, 4, 8);   
        }
        else
        {
            OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 16, 64, 4, 8);
            OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 80, 128, 4, 8);
        }
    }
       
        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
        {
            str_len = 0;
            str_len +=ValDivideBy10_To_String(1, gFSS_Elem.st.Tmp[0], str); //有符号除十值 
            str[str_len++] = '\0';    
            OLED_ShowStr(40, 4, str, OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        
            ValDivideBy10_To_String(1, gFSS_Elem.st.Tmp[1], str); //有符号除十值    
            OLED_ShowStr(40, 6, str, OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }
        else
        {
            str_len = 0;
            str_len +=ValDivideBy10_To_String(1, gFSS_Elem.st.Tmp[0], str); //有符号除十值 
            str[str_len++] = '\0';    
            OLED_ShowStr(16, 4, str, OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        
            ValDivideBy10_To_String(1, gFSS_Elem.st.Tmp[1], str); //有符号除十值    
            OLED_ShowStr(80, 4, str, OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);

            ValDivideBy10_To_String(1, gFSS_Elem.st.Tmp[2], str); //有符号除十值        
            OLED_ShowStr(16, 6, str, OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        
            ValDivideBy10_To_String(1, gFSS_Elem.st.Tmp[3], str); //有符号除十值        
            OLED_ShowStr(80, 6, str, OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }
}

/**
  * @brief  OLED显示计数寿命
            |计数: 9999次 |
            |寿命：100.0% |
  * @param  clear 清除使能
  *            @arg OLED_DISPLAY_KEEP: 保持（不清除）
  *            @arg OLED_DISPLAY_CLEAR: 清除
  * @retval None
  */
void module_oled_display_COUNT_LIFE(uint8_t clear)
{
    uint16_t str_len;
    uint8_t str[10];
    uint8_t i, x, x1, y, index;

    x1 = 48; //获取数据起始位置x1
    y = 2;
    if(clear == OLED_DISPLAY_CLEAR)
    {
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 0, 128, y, y + 6); //清除下3行
   
        x = 0;
        index = 0;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_she, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_bei, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_nai, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_jiu, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xin, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_xi, OLED_WHITE_ON_BLACK);
        OLED_ShowStr(x + (16 * index++), y, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        
        for(i = 1; i < 3; i++)
        {
            x = 0;
            index = 0;
            if(i == 1)
            {
                OLED_ShowCN(x + (16 * index++), y + 2 * i, OLED_CHAR_ji, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(x + (16 * index++), y + 2 * i, OLED_CHAR_shu, OLED_WHITE_ON_BLACK);
                x = 111;
                OLED_ShowCN(x, y + 2 * i, OLED_CHAR_ci, OLED_WHITE_ON_BLACK);
            }
            else
            {
                OLED_ShowCN(x + (16 * index++), y + 2 * i, OLED_CHAR_shou, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(x + (16 * index++), y + 2 * i, OLED_CHAR_ming, OLED_WHITE_ON_BLACK);
                x = 111;
                OLED_ShowStr(x, y + 2 * i, (uint8_t *)"%", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
            }
            x = 32;
            OLED_ShowStr(x, y + 2 * i, (uint8_t *)":", OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }
    }
    else
    {
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, x1, 111, 4, 8);
    }

    for(i = 1; i < 3; i++)
    {
        if(i == 1)
        {
            str_len = 0;
            str_len += Val_To_String(0, gFSS_Elem.st.LtNum, str);
            str[str_len++] = '\0';
            OLED_ShowStr(x1, y + 2 * i, str, OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }
        else
        {
            str_len = 0;
            str_len += ValDivideBy10_To_String(0, gFSS_Elem.st.Life, str);
            str[str_len++] = '\0';
            OLED_ShowStr(x1, y + 2 * i, str, OLED_CHAR_EN_SIZE_8x16, OLED_WHITE_ON_BLACK);
        }
    }
}

/**
  * @brief  查询参数显示部分内容
  * @param  part 显示部分
  *            @arg GUI_LOOKUP_PARAM_POINT_T1_T2: 1.温度1/2
  *            @arg GUI_LOOKUP_PARAM_POINT_T3_T4: 2.温度3/4
  *            @arg GUI_LOOKUP_PARAM_POINT_CURRENT: 3.漏流
  * @param  clear 清除使能
  * @retval None
  */
void module_oled_display_electric_param_gui_part(uint8_t part, uint8_t clear)
{
    switch(part)
    {
    case GUI_ELECTRIC_PARAM_POINT_sanxiang:
        module_oled_display_sanxiang(clear);
        break;
    
    case GUI_ELECTRIC_PARAM_POINT_tuokou:
        module_oled_display_tuokou(clear);
        break;

    case GUI_ELECTRIC_PARAM_POINT_T1_T2:
        oled_display_temperature(clear);
        break;

    case GUI_ELECTRIC_PARAM_POINT_I1_I2_I3:
        
        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
            
        {
            oled_display_leakage_current(2, 1, gFSS_Elem.st.Cur[0], OLED_DISPLAY_UNIT_uA, clear);       
        }
        else
        {   
            oled_display_leakage_current(2, 1, gFSS_Elem.st.Cur[0], OLED_DISPLAY_UNIT_uA, clear);          
            oled_display_leakage_current(4, 2, gFSS_Elem.st.Cur[1], OLED_DISPLAY_UNIT_uA, clear);
            oled_display_leakage_current(6, 3, gFSS_Elem.st.Cur[2], OLED_DISPLAY_UNIT_uA, clear);
        }
        break;
    
    case GUI_ELECTRIC_PARAM_POINT_COUNT_LIFE:
        module_oled_display_COUNT_LIFE(clear);
        break;
    default:
        break;
    }
}

/**
  * @brief  电气参数显示
  * @param  page_index 页面索引
  * @param  key_val 按键值
  * @retval None
  */
void module_oled_display_electric_param_gui(uint8_t page_index, uint8_t key_val)
{
    uint8_t clear;

    if(gOledRunInfo.last_index >= GUI_ELECTRIC_PARAM_POINT_sanxiang && gOledRunInfo.last_index <= GUI_ELECTRIC_PARAM_POINT_COUNT_LIFE)
    {
        OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 0, 128, 2, 8);
        clear = OLED_DISPLAY_KEEP;
    }
    else if(gOledRunInfo.last_index == GUI_MAIN_MENU_POINT_LOOP_PARAM) //从主菜单的轮询模式进入的
    {
        SET_BIT(gOledRunInfo.flag, OLED_FLAG_LOOP_PARAM); //进入轮询显示
        OLED_Fill(OLED_DISPLAY_FILL_BLACK); //清屏
        clear = OLED_DISPLAY_CLEAR;
    }
    else
    {
        OLED_Fill(OLED_DISPLAY_FILL_BLACK); //清屏
        clear = OLED_DISPLAY_CLEAR;
    }

    switch(page_index)
    {
    case GUI_ELECTRIC_PARAM_POINT_sanxiang:
        oled_display_title(GUI_TITLE_ELECTRIC_PARAM, GUI_TITLE_HAVE_RIGHT, clear, OLED_BLACK_ON_WHITE);
        break;
    case GUI_ELECTRIC_PARAM_POINT_tuokou:
        oled_display_title(GUI_TITLE_ELECTRIC_PARAM, GUI_TITLE_HAVE_LEFT_RIGHT, clear, OLED_BLACK_ON_WHITE);
        break;
    case GUI_ELECTRIC_PARAM_POINT_T1_T2:
        oled_display_title(GUI_TITLE_ELECTRIC_PARAM, GUI_TITLE_HAVE_LEFT_RIGHT, clear, OLED_BLACK_ON_WHITE);
        break;
    case GUI_ELECTRIC_PARAM_POINT_I1_I2_I3:
        oled_display_title(GUI_TITLE_ELECTRIC_PARAM, GUI_TITLE_HAVE_LEFT_RIGHT, clear, OLED_BLACK_ON_WHITE);
        break;        
    case GUI_ELECTRIC_PARAM_POINT_COUNT_LIFE:
        oled_display_title(GUI_TITLE_ELECTRIC_PARAM, GUI_TITLE_HAVE_LEFT, clear, OLED_BLACK_ON_WHITE);
        break;        

    default:
        break;
    }

    module_oled_display_electric_param_gui_part(page_index, OLED_DISPLAY_CLEAR);
    gOledRunInfo.last_index = page_index;
}

/**
  * @brief  报警是否变化
  * @param  None
  * @retval 是(1) 否(0)
  */
uint8_t is_alarm_trig(void)
{
    static uint16_t OldAlm;

    if(OldAlm == gParam.st.State_Alarm[StateAlm0])
    {
        return 0;
    }
    else
    {
        OldAlm = gParam.st.State_Alarm[StateAlm0];
        return 1;
    }
}

/**
  * @brief  报警信息显示部分内容
  * @param  page_index 页面索引
  * @param  key_val 按键值
  * @retval None
  */
void module_oled_display_alarm_info_part(void)
{
    uint8_t x, y, index;

    y = 0;
    if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_ALL_Msk))
    {
        if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_Phase_Msk))
        {
            x = 0;
            y += 2;
            index = 0;
            OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_dian, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_ya, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_lian, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_jie, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_YI, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_CHANG, OLED_WHITE_ON_BLACK);
        }        
        if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_ANT_Msk))
        {
            x = 0;
            y += 2;
            index = 0;
            OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_tuo, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_kou, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_YI, OLED_WHITE_ON_BLACK);
            OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_CHANG, OLED_WHITE_ON_BLACK);
        }
        
        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM4) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA4) ) 
        {
            if(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_TMP_Msk))
            {
                x = 0;
                y += 2;
                index = 0;
                OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_wen, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_du, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_YI, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_CHANG, OLED_WHITE_ON_BLACK);
            }
        }
        else
        {
            if((READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_T1_Msk))||(READ_BIT(gParam.st.State_Alarm[StateAlm0], StateAlm0_T2_Msk)))
            {
                x = 0;
                y += 2;
                index = 0;
                OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_wen, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_du, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_YI, OLED_WHITE_ON_BLACK);
                OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_CHANG, OLED_WHITE_ON_BLACK);
            }            
        }
    }
    else
    {
        x = 0;
        y = 2;
        index = 0;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_she, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_bei, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_wu, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_YI, OLED_WHITE_ON_BLACK);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_CHANG, OLED_WHITE_ON_BLACK);
    }
}

/**
  * @brief  报警信息显示
            ————————————————————————
            |       报警信息       |
            | 电压连接异常         |
            | 脱扣异常             |
            | 温度异常             |
            ————————————————————————
  * @param  page_index 页面索引
  * @param  key_val 按键值
  * @retval None
  */
void module_oled_display_alarm_info(uint8_t page_index, uint8_t key_val)
{
    OLED_Fill(OLED_DISPLAY_FILL_BLACK); //清屏
    oled_display_title(GUI_MAIN_MENU_POINT_ALARM_INFO, GUI_TITLE_HAVE_NONE, OLED_DISPLAY_CLEAR, OLED_BLACK_ON_WHITE);
    module_oled_display_alarm_info_part();
    gOledRunInfo.last_index = page_index;
}

/**
  * @brief  模组设置显示部分内容
  * @param  part 显示部分
  *            @arg GUI_MODULE_CONFIG_POINT_COUNT_SET: 1.计数设置
  * @param  colour 显示颜色
  *            @arg OLED_BLACK_ON_WHITE: 白底黑字
  *            @arg OLED_WHITE_ON_BLACK: 黑底白字
  * @retval None
  */
void module_oled_display_module_config_gui_part(uint8_t part, uint8_t colour)
{
    uint8_t x, y, index;

    switch(part)
    {
    case GUI_MODULE_CONFIG_POINT_COUNT_SET:
        x = 0;
        y = 2;
        index = 0;
        OLED_Fill_Part( colour == OLED_WHITE_ON_BLACK ? OLED_DISPLAY_FILL_BLACK : OLED_DISPLAY_FILL_WHILE, 0, 128, y, y + 2);
        OLED_ShowStr(x, y, (uint8_t *)"1. ", OLED_CHAR_EN_SIZE_8x16, colour);
        x = 24;
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_ji, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_shu, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_she, colour);
        OLED_ShowCN(x + (16 * index++), y, OLED_CHAR_zhi1, colour);
        break;

    default:
        break;
    }
}

/**
  * @brief  模组设置
            ————————————————————————
            |       模组设置       |
            | 1.计数设置           |
            |                      |
            |                      |
            ————————————————————————
  * @param  page_index 页面索引
  * @param  key_val 按键值
  * @retval None
  */
void module_oled_display_module_config_gui(uint8_t page_index, uint8_t key_val)
{
    switch(gOledRunInfo.last_index)
    {
    case GUI_MODULE_CONFIG_POINT_COUNT_SET:
        module_oled_display_module_config_gui_part(gOledRunInfo.last_index, OLED_WHITE_ON_BLACK); //变为黑底白字
        break;

    default:
        OLED_Fill(OLED_DISPLAY_FILL_BLACK); //清屏
        oled_display_title(GUI_TITLE_MODULE_CONFIG, GUI_TITLE_HAVE_NONE, OLED_DISPLAY_CLEAR, OLED_WHITE_ON_BLACK);
        module_oled_display_module_config_gui_part(GUI_MODULE_CONFIG_POINT_COUNT_SET, OLED_WHITE_ON_BLACK);
        break;
    }

    module_oled_display_module_config_gui_part(page_index, OLED_BLACK_ON_WHITE); //显示当前行

    gOledRunInfo.last_index = page_index;
}

/**
  * @brief  计数设置
            ————————————————————————
            |       计数设置       |
            |         9999         |
            |                      |
            |                      |
            ————————————————————————
  * @param  page_index 页面索引
  * @param  key_val 按键值
  * @retval None
  */
void module_oled_display_set_count_gui(uint8_t page_index, uint8_t key_val)
{
    static uint8_t set_bit = 0;
    uint8_t sign, all_bit, point_bit;

    sign = 0;
    all_bit = 4;
    point_bit = 0;
    switch(gOledRunInfo.last_index)
    {
    case GUI_SET_COUNT:
        if(key_val == FLEX_BTN_PRESS_CLICK)
        {
            oled_set_data_bit_loop_add_one(&gTemp_config_param, sign, set_bit);
            oled_display_config_data_content(gTemp_config_param, sign, all_bit, point_bit, set_bit, OLED_DISPLAY_KEEP);
        }
        else if(key_val == FLEX_BTN_PRESS_SHORT_START)
        {
            set_bit = set_bit + 1 >= all_bit ? 0 : set_bit + 1;
            oled_display_config_data_content(gTemp_config_param, sign, all_bit, point_bit, set_bit, OLED_DISPLAY_CLEAR);
        }
        break;

    default:
        gTemp_config_param = gFSS_Elem.st.LtNum;
        OLED_Fill(OLED_DISPLAY_FILL_BLACK); //清屏
        oled_display_title(GUI_TITLE_MODULE_CONFIG_COUNT_SET, GUI_TITLE_HAVE_NONE, OLED_DISPLAY_CLEAR, OLED_WHITE_ON_BLACK);
        oled_display_config_data_content(gTemp_config_param, sign, all_bit, point_bit, set_bit, OLED_DISPLAY_CLEAR);
        break;
    }

    gOledRunInfo.last_index = page_index;
}

void module_oled_display_param_gui(uint8_t page_index, uint8_t key_val)
{
    OLED_Fill(0);

    switch(page_index)
    {    
    case GUI_ELECTRIC_PARAM_POINT_COUNT_LIFE:
        oled_display_title(GUI_TITLE_ELECTRIC_PARAM, GUI_TITLE_HAVE_NONE, OLED_DISPLAY_CLEAR, OLED_BLACK_ON_WHITE);
        oled_display_main_menu_gui_part(page_index, OLED_DISPLAY_CLEAR);
        module_oled_display_electric_param_gui_part(page_index, OLED_DISPLAY_CLEAR);
        gOledRunInfo.last_index = page_index;
        break;        
    }
}

/**
  * @brief  确认键后存储数据
  * @param  page_index 页面索引
  * @retval None
  */
void module_oled_save_param_in_enter(uint8_t page_index)
{
    switch(page_index)
    {
    case GUI_SET_COUNT:
        if(gTemp_config_param > 9999)
        {
            gFSS_Elem.st.LtNum = 9999;
        }
        else
        {
            gFSS_Elem.st.LtNum = gTemp_config_param;
        }
        break;

    default:
        break;
    }
}

/**
  * @brief  参数刷新显示
  * @param  None
  * @retval None
  */
void module_oled_refresh_param_gui(void)
{
    static uint32_t mstick;
    static uint32_t times;

    if(HAL_GetTick() - mstick < TIME_REFRESH_TO_DISPLAY_GUI) //刷新时间未到
    {
        return;
    }
    mstick = HAL_GetTick();

    if(gOledRunInfo.cur_index >= GUI_ELECTRIC_PARAM_POINT_sanxiang && gOledRunInfo.cur_index <= GUI_ELECTRIC_PARAM_POINT_COUNT_LIFE)
    {
        module_oled_display_electric_param_gui_part(gOledRunInfo.cur_index, OLED_DISPLAY_KEEP);
        if(READ_BIT(gOledRunInfo.flag, OLED_FLAG_LOOP_PARAM))
        {
            if(times > TIME_REFRESH_TO_LOOP_DISPLAY_GUI) //是时候切换界面了
            {
                times = 0;
                gOledRunInfo.cur_index = g_oled_display_table[gOledRunInfo.cur_index].next;
                g_oled_display_table[gOledRunInfo.cur_index].current_operation(gOledRunInfo.cur_index, NULL);
            }
            times++;
        }
    }
    else if(gOledRunInfo.cur_index == GUI_ALARM_INFO)
    {
        if(is_alarm_trig())
        {
            OLED_Fill_Part(OLED_DISPLAY_FILL_BLACK, 0, 128, 2, 8); //下3行 清屏
            module_oled_display_alarm_info_part();
        }
    }
}


/**
  * @brief button 1 Callback
  * @retval None
  */
void btn_oled1_cb(flex_button_t *btn)
{
    switch(btn->event)
    {
    case FLEX_BTN_PRESS_DOWN:
        LOGD(TAG, "Button 1 FLEX_BTN_PRESS_DOWN");
        break;

    case FLEX_BTN_PRESS_CLICK:
        LOGD(TAG, "Button 1 FLEX_BTN_PRESS_CLICK");
        gOledRunInfo.cur_index = g_oled_display_table[gOledRunInfo.cur_index].next;
        g_oled_display_table[gOledRunInfo.cur_index].current_operation(gOledRunInfo.cur_index, btn->event);
        break;

    case FLEX_BTN_PRESS_DOUBLE_CLICK:
        LOGD(TAG, "Button 1 FLEX_BTN_PRESS_DOUBLE_CLICK");
        break;

    case FLEX_BTN_PRESS_SHORT_START:
        LOGD(TAG, "Button 1 FLEX_BTN_PRESS_SHORT_START");
        gOledRunInfo.cur_index = g_oled_display_table[gOledRunInfo.cur_index].next;
        g_oled_display_table[gOledRunInfo.cur_index].current_operation(gOledRunInfo.cur_index, btn->event);
        break;

    default:
        LOGW(TAG, "Button 1 other btn->event: %d", btn->event);
        break;
    }
}

/**
  * @brief button 2 Callback
  * @retval None
  */
void btn_oled2_cb(flex_button_t *btn)
{
    CLEAR_BIT(gOledRunInfo.flag, OLED_FLAG_LOOP_PARAM); //确认键退出轮询显示

    switch(btn->event)
    {
    case FLEX_BTN_PRESS_DOWN:
        LOGD(TAG, "Button 2 FLEX_BTN_PRESS_DOWN");
        break;

    case FLEX_BTN_PRESS_CLICK:
        LOGD(TAG, "Button 2 FLEX_BTN_PRESS_CLICK");
        oled_save_param_in_enter(gOledRunInfo.cur_index);
        gOledRunInfo.cur_index = g_oled_display_table[gOledRunInfo.cur_index].enter;
        g_oled_display_table[gOledRunInfo.cur_index].current_operation(gOledRunInfo.cur_index, btn->event);
        break;

    case FLEX_BTN_PRESS_DOUBLE_CLICK:
        LOGD(TAG, "Button 2 FLEX_BTN_PRESS_DOUBLE_CLICK");
        break;

    case FLEX_BTN_PRESS_SHORT_START:
        LOGD(TAG, "Button 2 FLEX_BTN_PRESS_SHORT_START");
        break;

    default:
        LOGW(TAG, "Button 2 other btn->event: %d", btn->event);
        break;
    }
}
static uint8_t button_key1_read(void)
{
    return HAL_GPIO_ReadPin(KEY_1_GPIO_Port, KEY_1_Pin);
}

/**
  * @brief button 2 read Pin
  * @retval None
  */
static uint8_t button_key2_read(void)
{
#if PROD_TYPE == PROD_FSS
    return HAL_GPIO_ReadPin(KEY_2_GPIO_Port, KEY_2_Pin);
#else
    return !KEY_TURNON_LEVEL;
#endif
}


void iotb_oledkey_init(void)
{
    uint8_t i;

    memset(&iotb_user_button[0], 0x0, sizeof(iotb_user_button));

    iotb_user_button[USER_BUTTON_1].usr_button_read = button_key1_read;
    iotb_user_button[USER_BUTTON_1].cb = (flex_button_response_callback)btn_oled1_cb;

    iotb_user_button[USER_BUTTON_2].usr_button_read = button_key2_read;
    iotb_user_button[USER_BUTTON_2].cb = (flex_button_response_callback)btn_oled2_cb;

    for (i = 0; i < USER_BUTTON_MAX; i ++)
    {
        iotb_user_button[i].status = 0;
        iotb_user_button[i].pressed_logic_level = KEY_TURNON_LEVEL;

        iotb_user_button[i].click_start_tick = 12;         //click press: keep time > click_start_tick * iotb_key_scan_cycle
        iotb_user_button[i].short_press_start_tick = 60;   //short press: keep time > short_press_start_tick * iotb_key_scan_cycle
        iotb_user_button[i].long_press_start_tick = 120;   //long press: keep time > long_press_start_tick * iotb_key_scan_cycle
        iotb_user_button[i].long_hold_start_tick = 180;    //long hold: keep time > long_hold_start_tick * iotb_key_scan_cycle

        flex_button_register(&iotb_user_button[i]);
    }
}
/**
  * @brief  新建按键线程（任务）
  * @param  None
  * @retval None
  */
void osThreadNew_keyOled(void)
{
    if(OLED_Init())
    {
        PAR_SET_BIT(gParam.st.State_SystemErr, SysErr0_Oled_Msk);
        return;  //异常
    }
    PAR_CLEAR_BIT(gParam.st.State_SystemErr, SysErr0_Oled_Msk);
    iotb_oledkey_init();

    keyOledTaskHandle = osThreadNew(KeyOledTask, NULL, &keyOledTask_attributes);
}

/**
  * @brief  Function implementing the keyOledTask thread.
  * @param  argument: Not used
  * @retval None
  */
void KeyOledTask(void *argument)
{
    LOGD(TAG, "%s RUN. Free heap size is %d bytes", __func__, xPortGetFreeHeapSize());

    gOledRunInfo.flag = 0;
    gOledRunInfo.cur_index = GUI_START;
    gOledRunInfo.last_index = GUI_START;

    module_oled_display_start_gui(gOledRunInfo.cur_index, NULL);
    osDelay(TIME_OUT_TO_DISPLAY_START_GUI);

//    gOledRunInfo.cur_index = GUI_MAIN_MENU_POINT_LOOP_PARAM;
//    oled_display_main_menu_gui(gOledRunInfo.cur_index, NULL);
    
    gOledRunInfo.cur_index = GUI_ELECTRIC_PARAM_POINT_COUNT_LIFE;
    module_oled_display_param_gui(gOledRunInfo.cur_index, NULL);
    
    for(;;)
    {
        if (iotb_button_scan_enable)
        {
            flex_button_scan();
        }
        osDelay(key_scan_cycle);

        module_oled_refresh_param_gui();
    }
}

#endif 

