
/* Private includes ----------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"

#include "app_log.h"
#include "app_opts.h"
#include "app_led.h"
#include "app_parameter.h"
#include "internet.h"


/* Private define ------------------------------------------------------------*/



/* Private variables ---------------------------------------------------------*/
/* Definitions for ledTask */
osThreadId_t led1_TaskHandle;
const osThreadAttr_t led1_Task_attributes =
{
    .name = "led1_Task",
    .priority = (osPriority_t) ledTaskPriority,
    .stack_size = 512
};

/* Definitions for ledTask */
osThreadId_t led2_TaskHandle;
const osThreadAttr_t led2_Task_attributes =
{
    .name = "led2_Task",
    .priority = (osPriority_t) ledTaskPriority,
    .stack_size = 512
};

/* Definitions for ledTask */
osThreadId_t led3_TaskHandle;
const osThreadAttr_t led3_Task_attributes =
{
    .name = "led3__Task",
    .priority = (osPriority_t) ledTaskPriority,
    .stack_size = 512
};

volatile uint32_t glv_led_event = 0;

/* Private function prototypes -----------------------------------------------*/
void Led1_Task(void *argument);
void Led2_Task(void *argument);
void Led3_Task(void *argument);


/* Private user code ---------------------------------------------------------*/
/**
  * @brief  LED灯闪一次
  * @param  uint8_t led_num 第几个LED灯
  * @param  uint16_t freq 闪烁频率(unit: ms)
  * @retval None
  */
void led_flash_once(uint8_t led_num, uint16_t freq)
{
    switch(led_num)
    {
    case LED_1:
        LED_1_G();
        osDelay(freq);
        LED_1_R();
        osDelay(freq);
        break;

    case LED_2:
        LED_2_G();
        osDelay(freq);
        LED_2_R();
        osDelay(freq);
        break;

    case LED_3:
        LED_3_G();
        osDelay(freq);
        LED_3_R();
        osDelay(freq);
        break;

    default:
        break;
    }
}

/**
  * @brief  LED1闪一下
  * @param  None
  * @retval None
  */
void LED_1_FlashOnce(void)
{
    glv_led_event |= EVENT_LED1_FLASH;
}

/**
  * @brief  LED2闪一下
  * @param  None
  * @retval None
  */
void LED_2_FlashOnce(void)
{
    glv_led_event |= EVENT_LED2_FLASH;
}

/**
  * @brief  LED3闪一下
  * @param  None
  * @retval None
  */
void LED_3_FlashOnce(void)
{
    glv_led_event |= EVENT_LED3_FLASH;
}

void LED_UART1_TX_FLASH(void)
{
#if   PROD_TYPE == PROD_FL || PROD_TYPE == PROD_FA || PROD_TYPE == PROD_FD
    LED_1_FlashOnce();
#elif PROD_TYPE == PROD_FG
    if( (gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_COM1)
    {
        LED_1_FlashOnce();
    }
#endif
}

void LED_UART1_RX_FLASH(void)
{
#if   PROD_TYPE == PROD_FL || PROD_TYPE == PROD_FA || PROD_TYPE == PROD_FD
    LED_2_FlashOnce();
#elif PROD_TYPE == PROD_FG
    if( (gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_COM1)
    {
        LED_2_FlashOnce();
    }
#endif
}

void LED_UART2_TX_FLASH(void)
{
#if PROD_TYPE == PROD_FG
    if( (gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_COM2)
    {
        LED_1_FlashOnce();
    }
#endif
}

void LED_UART2_RX_FLASH(void)
{
#if PROD_TYPE == PROD_FG
    if( (gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_COM2)
    {
        LED_2_FlashOnce();
    }
#endif
}

/**
  * @brief  新建线程（任务）
  * @param  None
  * @retval None
  */
void osThreadNew_ledTask(void)
{
    led1_TaskHandle = osThreadNew(Led1_Task, NULL, &led1_Task_attributes);
    led2_TaskHandle = osThreadNew(Led2_Task, NULL, &led2_Task_attributes);
    led3_TaskHandle = osThreadNew(Led3_Task, NULL, &led3_Task_attributes);
}

/**
  * @brief  Function implementing the ledTask thread.
  * @param  argument: Not used
  * @retval None
  */
void Led1_Task(void *argument)
{
    LOGD("app_led", "%s RUN. Free heap size is %d bytes", __func__, xPortGetFreeHeapSize());

    for(;;)
    {
#if PROD_TYPE == PROD_FSS
        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
        {
            if( (gFSS_Elem.st.SW[0] != 0) || (gFSS_Elem.st.SW[1] != 0) )
            {
                LED_1_R();
            }
            else
            {
                LED_1_G();
            }
        }
        else
        {
            if( (gFSS_Elem.st.SW[0] != 0) || (gFSS_Elem.st.SW[1] != 0) \
                    || (gFSS_Elem.st.SW[2] != 0) || (gFSS_Elem.st.SW[3] != 0) )
            {
                LED_1_R();
            }
            else
            {
                LED_1_G();
            }
        }
#elif PROD_TYPE == PROD_FS
        gFS_Elem.st.YL != 0 ? LED_1_R() : LED_1_G();
#else
        if(glv_led_event & EVENT_LED1_FLASH)
        {
            led_flash_once(LED_1, 5);
            glv_led_event &= ~EVENT_LED1_FLASH;
        }
#endif

        osDelay(200);
    }
}

void Led2_Task(void *argument)
{
    LOGD("app_led", "%s RUN. Free heap size is %d bytes", __func__, xPortGetFreeHeapSize());

    for(;;)
    {
#if PROD_TYPE == PROD_FSS
        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
        {
            if( (gFSS_Elem.st.Tmp[0] >= gFlashParam.st.SPD_Temp_Up) || (gFSS_Elem.st.Tmp[1] >= gFlashParam.st.SPD_Temp_Up) )
            {
                LED_2_R();
            }
            else
            {
                LED_2_G();
            }
        }
        else
        {
            if( (gFSS_Elem.st.Tmp[0] >= gFlashParam.st.SPD_Temp_Up) || (gFSS_Elem.st.Tmp[1] >= gFlashParam.st.SPD_Temp_Up) \
                    || (gFSS_Elem.st.Tmp[2] >= gFlashParam.st.SPD_Temp_Up) || (gFSS_Elem.st.Tmp[3] >= gFlashParam.st.SPD_Temp_Up) )
            {
                LED_2_R();
            }
            else
            {
                LED_2_G();
            }
        }
#elif PROD_TYPE == PROD_FS
        gFS_Elem.st.KL != 0 ? LED_2_R() : LED_2_G();
#else
        if(glv_led_event & EVENT_LED2_FLASH)
        {
            led_flash_once(LED_2, 5);
            glv_led_event &= ~EVENT_LED2_FLASH;
        }
#endif

        osDelay(200);
    }
}

void Led3_Task(void *argument)
{
    LOGD("app_led", "%s RUN. Free heap size is %d bytes", __func__, xPortGetFreeHeapSize());

    for(;;)
    {
#if PROD_TYPE == PROD_FSS
        if( ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEM2) || ((gFlashParam.st.Prod_Param & PARAM_XX) == PARAM_DEA2) )
        {
            if( (gFSS_Elem.st.L1 != 0) || (gFSS_Elem.st.PE != 0) )
            {
                LED_3_R();
            }
            else
            {
                LED_3_G();
            }
        }
        else
        {
            if( (gFSS_Elem.st.L1 != 0) || (gFSS_Elem.st.L2 != 0) \
                    || (gFSS_Elem.st.L3 != 0) || (gFSS_Elem.st.PE != 0) )
            {
                LED_3_R();
            }
            else
            {
                LED_3_G();
            }
        }
#elif PROD_TYPE == PROD_FL
        gParam.st.AlmState != 0 ? LED_3_R() : LED_3_G();
#elif PROD_TYPE == PROD_FS
        gFS_Elem.st.Pe != 0 ? LED_3_R() : LED_3_G();
#elif PROD_TYPE == PROD_FD
        if( (gFS_Elem.st.CurA >= gFlashParam.st.SPD_Cur_Up) || (gFS_Elem.st.CurB >= gFlashParam.st.SPD_Cur_Up) || (gFS_Elem.st.CurC >= gFlashParam.st.SPD_Cur_Up) )
        {
            LED_3_R();
        }
        else
        {
            LED_3_G();
        }
#elif PROD_TYPE == PROD_FG
        (gParam.st.NetLink_State & NET_STATE_MQTT) != 0 ? LED_3_R() : LED_3_G();
#else
        if(glv_led_event & EVENT_LED3_FLASH)
        {
            led_flash_once(LED_3, 5);
            glv_led_event &= ~EVENT_LED3_FLASH;
        }
#endif

        osDelay(200);
    }
}
