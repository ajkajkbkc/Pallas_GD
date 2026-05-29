
#ifndef __APP_NTC_H
#define __APP_NTC_H

/* Includes ------------------------------------------------------------------*/



/* Exported types ------------------------------------------------------------*/
typedef enum
{
    USER_NTC_1 = 0,
    USER_NTC_2,
    USER_NTC_3,
    USER_NTC_4,
    USER_NTC_MAX
} user_ntc_t;


/* Exported constants --------------------------------------------------------*/



/* Private defines -----------------------------------------------------------*/



/* Private functions ---------------------------------------------------------*/
void osThreadNew_ntcTask(void);


#endif /* __APP_NTC_H */
