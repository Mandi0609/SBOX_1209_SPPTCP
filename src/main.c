#include "global.h"
#include "sbox_driver.h"

#include "./interface/uart/uart_interface.h"
#include "./midware/dbg/dbg.h"
#include "./interface/rtc/rtc_interface.h"
#include "./midware/wdg/wdg.h"
#include "./midware/exflash/exflash.h"
#include "./midware/flash/flash.h"

#include "./midware/can/can.h"
#include "../midware/pm/power.h"
#include "../app/tboxcan/can_nm_autosar.h"
#include "./midware/hse/HseTest.h"
#include "candbc_set.h"
#include "./midware/adc/adc.h"
#include "./midware/cfg/cfg_api.h"
#include "./midware/eth/eth.h"
#include "../interface/gpio/gpio_interface.h"
#include "global.h"

uint8_t ucHeap[RTOS_HEAP_SIZE_BLOCK1];
__attribute__ ((section(".my_shared"))) uint8_t ucHeap2[RTOS_HEAP_SIZE_BLOCK2];
//__attribute__ ((section(".my_heap"))) uint8_t ucHeap3[RTOS_HEAP_SIZE_BLOCK3];
HeapRegion_t xHeapRegions[] =
{
	{ ( uint8_t * )ucHeap, RTOS_HEAP_SIZE_BLOCK1 },
    { ( uint8_t * )ucHeap2, RTOS_HEAP_SIZE_BLOCK2 },
//	{ ( uint8_t * )ucHeap3, RTOS_HEAP_SIZE_BLOCK3 },
    { NULL, 0 }
};


C40_Ip_StatusType C40_Ip_Status ;
C40_Ip_VirtualSectorsType vSector ;
int sys_start_time;

TaskHandle_t InitTask_Handle = NULL;
TaskHandle_t HSETask_Handle = NULL;
extern void log_init();
extern void fatfs_init();
extern void log_systeminit();
uint8_t AllIsOk_GoToUpdateBoot = 0;
extern uint8_t g_sleep_flag;


void HSE_Task(void *pvParameters)
{
   hse_init();
   hse_demo();

   while(1)
   {
   	vTaskDelete(HSETask_Handle);
   }
}

/**
 * @brief FakeSwitchPart() 更改分区切换标志
 * @param null
 *
 * @return null
 *     -<em>false</em> fail
 *     -<em>true</em> succeed
 */
extern int copytoboot(int update_retry);
extern void BackupCopy();
extern void getwakeup_once();

void vSend5C3CanMessageTask(void* pvParameters);

void GmacIf_RxNotification();
void GmacIf_TxNotification();
void InitSystem_Entry(void *pvParameters)
{
	
//	vTaskDelay(1000);
//	PowerInit();

	debuguart_init();

//	InitQueue();
//	/* initializes Semaphore */
//	InitSemaphore();
//	SpiFlash_Init();
	
//	cfg_init_para();
//	xTaskCreate(CANFD_Task, "CANFDTask", configMINIMAL_STACK_SIZE*2, NULL, (tskIDLE_PRIORITY + 2), NULL);
//	xTaskCreate(CAN_NM_task, "CAN_NM_task", configMINIMAL_STACK_SIZE*2, NULL, (tskIDLE_PRIORITY + 2), NULL);   //网络报文管理
	
	//SpiFlash_Init();
	vTaskDelay(20UL);
//	InitParamBuf();

	sys_start_time = xTaskGetTickCount();

	xTaskCreate(Shell_Task, "ShellTask", configMINIMAL_STACK_SIZE * 4, NULL, (tskIDLE_PRIORITY + 2), NULL);
    xTaskCreate(Ble_Task, "BTTask", configMINIMAL_STACK_SIZE*4, NULL, (tskIDLE_PRIORITY + 2), NULL);
//    xTaskCreate(SCM300B_Task, "SCM300BTask", configMINIMAL_STACK_SIZE*3, NULL, (tskIDLE_PRIORITY + 2), NULL);
//    xTaskCreate(GNSS_Task, "GNSSTask", configMINIMAL_STACK_SIZE*3, NULL, (tskIDLE_PRIORITY + 2), NULL);
    xTaskCreate(PM_Task, "PowerManagerTask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 2), NULL);
	xTaskCreate(vSend5C3CanMessageTask, "vSend5C3CanMessageTask", configMINIMAL_STACK_SIZE*2, NULL, (tskIDLE_PRIORITY + 2), NULL);


//    xTaskCreate(mainLoopTask, "mainloop", configMINIMAL_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, NULL);
//     xTaskCreate(lwip_Task, "lwipTask", configMINIMAL_STACK_SIZE*4, NULL, tskIDLE_PRIORITY + 2, NULL);
//     xTaskCreate(sms_reg_Task, "sms_reg_Task", configMINIMAL_STACK_SIZE*2, NULL, tskIDLE_PRIORITY + 2, NULL);
//    xTaskCreate(can_busoff, "BusOffTask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 2), NULL);
	// xTaskCreate(HSE_Task, "HSETask", configMINIMAL_STACK_SIZE, NULL, (tskIDLE_PRIORITY + 1), &HSETask_Handle);
    vTaskPrioritySet(InitTask_Handle, (tskIDLE_PRIORITY + 1));


	vTaskDelete(InitTask_Handle);
}

void time_delay(uint32_t time)
{
	volatile  uint32_t Ftime = 0x1000*time;
	while(Ftime--){}
}
int main(void)
{
	extern void dcache_deinit();
	dcache_deinit();

	
	/* Set RMII configuration for EMAC in DCM module */
//	IP_DCM_GPR->DCMRWF1 = (IP_DCM_GPR->DCMRWF1 & ~DCM_GPR_DCMRWF1_MAC_CONF_SEL_MASK) | DCM_GPR_DCMRWF1_MAC_CONF_SEL(0U);
    /* Initialize Clock */
    Clock_Ip_Init(Clock_Ip_aClockConfig);

	/* Initialize all pins using the Port driver */
	    Siul2_Port_Ip_PortStatusType Status_Init_Port = SIUL2_PORT_ERROR;
	    Status_Init_Port = Siul2_Port_Ip_Init(NUM_OF_CONFIGURED_PINS_PortContainer_0_BOARD_InitPeripherals, g_pin_mux_InitConfigArr_PortContainer_0_BOARD_InitPeripherals);



    /*  初始化PMC,关闭引脚保持功能 */
	Power_Ip_Init(&Power_Ip_HwIPsConfigPB);
//	Power_Ip_SetMode(&Power_Ip_aModeConfigPB[0]);

    /* 失能和清除API中断，否则上电启动进入中断 */
    Rtc_Ip_DisableInterrupt(RTC_INST, RTC_IP_API_INTERRUPT);


    getwakeup_once();

PowerCtrlX(V3V3_EN,ON);
PowerCtrlX(V1V8_EN,ON);
	/* 初始化中断路由 */
	IntCtrl_Ip_Init(&IntCtrlConfig_0);



	Rm_Init(NULL_PTR);

//        hse_init();

	/* 初始化DMA */
	Dma_Ip_Init(&Dma_Ip_xDmaInitPB);
	/* 初始化DMA中断 */
	IntCtrl_Ip_InstallHandler(DMATCD4_IRQn, Dma0_Ch4_IRQHandler, NULL_PTR);
	IntCtrl_Ip_EnableIrq(DMATCD4_IRQn);
	IntCtrl_Ip_InstallHandler(DMATCD5_IRQn, Dma0_Ch5_IRQHandler, NULL_PTR);
	IntCtrl_Ip_EnableIrq(DMATCD5_IRQn);

	IntCtrl_Ip_InstallHandler(DMATCD2_IRQn, Dma0_Ch2_IRQHandler, NULL_PTR);
	IntCtrl_Ip_EnableIrq(DMATCD2_IRQn);
	IntCtrl_Ip_InstallHandler(DMATCD3_IRQn, Dma0_Ch3_IRQHandler, NULL_PTR);
	IntCtrl_Ip_EnableIrq(DMATCD3_IRQn);
	
//	IntCtrl_Ip_InstallHandler(DMATCD2_IRQn, Dma0_Ch2_IRQHandler, NULL_PTR);
//	IntCtrl_Ip_EnableIrq(DMATCD2_IRQn);
//	IntCtrl_Ip_InstallHandler(DMATCD3_IRQn, Dma0_Ch3_IRQHandler, NULL_PTR);
//	IntCtrl_Ip_EnableIrq(DMATCD3_IRQn);



    //初始化fls
	C40_Ip_Status = C40_Ip_Init(&C40_Ip_InitCfg);
	while(C40_IP_STATUS_SUCCESS != C40_Ip_Status);

//    /*initializes WDG1*/
//	driverWDGInit();
//	/*disable WDG1*/
//	driverWDGDisable();

	PowerCtrlX(WDI_EN,ON);
	toggle_gpio_output(WDI_PORT,WDI_PIN);

	vPortDefineHeapRegions(xHeapRegions);
	g_sleep_flag = 0;
    /* Create  task */
	xTaskCreate(InitSystem_Entry, "InitSystem_Entry", configMINIMAL_STACK_SIZE * 2, NULL,(tskIDLE_PRIORITY + 2), &InitTask_Handle);
    vTaskStartScheduler();

    for( ;; );

    return 0;
}

char buff1[1000] = "AT+WFSEND=3,0960,123456789101112131415161718192021222324252627282930313233343536373839404142434445464748495051525354555657585960616263646566676869707172737475767778798081828384858687888990919293949596979899100101102103104105106107108109110111112113114115116117118119120121122123124125126127128129130131132133134135136137138139140141142143144145146147148149150151152153154155156157158159160161162163164165166167168169170171172173174175176177178179180181182183184185186187188189190191192193194195196197198199200201202203204205206207208209210211212213214215216217218219220221222223224225226227228229230231232233234235236237238239240241242243244245246247248249250251252253254255256257258259260261262263264265266267268269270271272273274275276277278279280281282283284285286287288289290291292293294295296297298299300301302303304305306307308309310311312313314315316317318319320321322323324325326327328329330331332333334335336337338339340341342343344345346347348349350351352353354355356\r\n";

char buff2[40] = "AT+WFSEND=3,0003,123\r\n";

char buff3[1000] = "AT+SPPSEND=960,123456789101112131415161718192021222324252627282930313233343536373839404142434445464748495051525354555657585960616263646566676869707172737475767778798081828384858687888990919293949596979899100101102103104105106107108109110111112113114115116117118119120121122123124125126127128129130131132133134135136137138139140141142143144145146147148149150151152153154155156157158159160161162163164165166167168169170171172173174175176177178179180181182183184185186187188189190191192193194195196197198199200201202203204205206207208209210211212213214215216217218219220221222223224225226227228229230231232233234235236237238239240241242243244245246247248249250251252253254255256257258259260261262263264265266267268269270271272273274275276277278279280281282283284285286287288289290291292293294295296297298299300301302303304305306307308309310311312313314315316317318319320321322323324325326327328329330331332333334335336337338339340341342343344345346347348349350351352353354355356\r\n";

char buff4[40] = "AT+SPPSEND=003,123\r\n";


// 周期发送0x5C3 CAN报文的任务函数
void vSend5C3CanMessageTask(void* pvParameters)
{

	//首先连上，然后输入rx_ok，串口接收中断会开始计数，这时候打开tcp循环发送
	//然后输入clc_count，同时飞易通会往外发
	static uint32_t count = 0;
    // 循环发送报文
    while (1)
    {
//  	    uart_transmit_interface(BLUETOOTH_UART, buff, 960, 800000);
    	if(tcp_flag == 1)
    	{
			count_rx_tcp += 960;
			count_wifi -= 6;
			BT_UART_SEND(buff3,strlen(buff3));
    	}
    	else if(tcp_flag == 0)
    	{
    		count_rx_tcp = 0;
    	}



    	if(rx_ok_flag == 0)
    	{
    		count_wifi = 0;
    	}

    	if(++count == 50)
    	{
    		count = 0;
    		Debug_Printf(PRINT_LEVEL_LOG,"rx: %d      tx:%d\r\n",count_wifi,count_rx_tcp);
    		Debug_Printf(PRINT_LEVEL_LOG,"rx_cnt0: %d      rx_cnt1:%d      rx_cnt2:%d\r\n",cnt_rx_wifi[0],cnt_rx_wifi[1],cnt_rx_wifi[2]);
//    		Debug_Printf(PRINT_LEVEL_LOG,"rx_buff_x:");
//    		for(int i = 0;i<sizeof(ble_uart_user_buffer);i++)
//    		{
//    			Debug_Printf(PRINT_LEVEL_LOG,"%x",ble_uart_user_buffer[i]);
//    		}
//    		Debug_Printf(PRINT_LEVEL_LOG,"\r\n");
    	}
        // 延时1秒
        vTaskDelay(pdMS_TO_TICKS(60));
    }
}


/** @} */
