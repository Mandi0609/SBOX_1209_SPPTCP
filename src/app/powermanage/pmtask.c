
#include "sbox_driver.h"
#include "global.h"
#include "../midware/pm/power.h"
#include "../midware/adc/adc.h"
#include "../battery/battery.h"
#include "../interface/gpio/gpio_interface.h"
#include "../interface/uart/uart_interface.h"
#include "candbc_set.h"
#include "timers.h"
#include "../tboxcan/can_nm_autosar.h"
#include "../app/log/log.h"

extern void charge(bool state);
extern int sys_start_time;
//void BAT_Task(void* pvParameters)
//{
//    Debug_Printf(PRINT_LEVEL_LOG,"BAT_Task running. task name:%s\r\n",pcTaskGetName(NULL));
//    while(Get_BAT_status() != BAK_NORMAL)
//    {
//        vTaskDelay(500UL);
//    }
//    BAT_POWER_OPEN();
//    while (1)
//    {
//    	BAT_charge_status_printf();
//        if(Get_BAT_status() == BAK_NORMAL)
//        {
//        	BAT_chargedischargeStrategy();
//        }
//        else
//        {
//            charge(false);
//            //bat_charge_off();
//            BAT_POWER_CLOSE();
//            while(Get_BAT_status() != BAK_NORMAL)
//            {
//                vTaskDelay(1000UL);
//            }
//            BAT_POWER_OPEN();
//        }
//        vTaskDelay(100UL);
//    }
//}

void ADC_Task(void* pvParameters)
{
    adc_init();
    charge(false);
    //PowerCtrlX(BAT_K, 1);

    while(1)
    {
        adc_run();
        BATTemperature_refresh();
        on_line_check();
        uart_error_event();

        vTaskDelay(20UL);
    }
}

extern int cantx_status(unsigned port);
extern void can_busoff_manage_jl(uint8_t port, uint8_t state);
extern void busoff();

#ifdef CAN_BUSOFF_TEST
uint8_t once_debug_flag = 0;
extern int busoff_time;
#endif
void BUSOFF_Task(void* pvParameters)
{
    while(1)
    {
    	if((cantx_status(0) & STAT_BUSOFF) > 0)
    	{
#ifdef CAN_BUSOFF_TEST
    		if(once_debug_flag == 0)
    		{
    			Debug_Printf(PRINT_LEVEL_LOG, "busoff_time %d  (now : %d)\r\n", busoff_time, xTaskGetTickCount());
    			once_debug_flag = 1;
    		}
#endif
    		can_busoff_manage_jl(0, 0x02);
    	}

    	busoff();

        vTaskDelay(2UL);
    }
}

TimerHandle_t wdi_timer;
extern void rtc_init(void);
void wdi_handler(TimerHandle_t pxTimer)
{
	toggle_gpio_output(WDI_PORT,WDI_PIN);
}

extern uint8_t uds_27_seed_flag;
extern uint32_t tmp_seed;
extern FIL         fp;
uint8_t can_log_cnt;
extern int g_can_send_buzy_cnt;
extern int can_send_buzy_id[10];
extern uint8_t wakeup_source_mask_cycle;
void PM_Task(void* pvParameters)
{
//	PowerInit();
    Debug_Printf(PRINT_LEVEL_LOG,"PM_Task running. task name:%s\r\n",pcTaskGetName(NULL));



    while (1)
    {
    	uart_error_event();
//    	UpdateSboxStatus(SBOX_ST_RUNTIME, (uint16_t)((xTaskGetTickCount() - sys_start_time) / (1000 * 60)));
          vTaskDelay(250UL);
    }
}
