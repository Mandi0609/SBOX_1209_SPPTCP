#include "../app/stcm/mux_public.h"
#include "sbox_driver.h"
#include "./scm.h"
#include "../pm/power.h"
#include "../interface/uart/uart_interface.h"

__attribute__ ((section(".my_data1")))static uint8_t recvPipe[SCM_BUFFER_LEN];
static uint8_t recvPipe_uart4[1024];
static uint16_t recvPtr = 0;
static uint16_t recvPtr_uart4 = 0;
__attribute__ (( section (".non_cacheable_data"), aligned(8) )) uint8_t scm_uart_user_buffer[TT_UART_LEN];
__attribute__ (( section (".non_cacheable_data"), aligned(8) )) uint8_t SAM_uart_user_buffer[TT_UART_LEN];
int SCM_START_FLAGE=0;
extern xQueueHandle SCMCmdQueue, SAM_UART4_CmdQueue;




 /*****************************************************************************
 *Function   :       scm_uart_rx_callback
 *Description:       SCM串口接收函数
 *****************************************************************************/
/* Asynchronously receive callback function. */
extern bool switch_mux_flag; 
extern ScmQueue scmdataqueuq;
extern bool open_mux_ok;
//uint8_t scm_uart_data[1024 * 16];
extern uint8_t scm_test_flag;
void scm_uart_rx_callback(uint8_t rx_data)
{
	if(scm_test_flag == 1)return;
    uint8_t tempchar;
    static uint8_t lastchar;
    static uint8_t Is_F9_Once = 0;

        tempchar = rx_data;
        /* Transmit received data */
        //sdrv_uart_sync_transmit(ctrl, scm_uart_user_buffer, 1,NULL, TIMES_OUT);

//        if(open_mux_ok)
//        {
//        recvPtr ++;
//        if(recvPtr <= 16384)
          if(muxorcar_select)
            scm_enqueue(&scmdataqueuq, tempchar);
          else
          {
            if(recvPtr>=SCM_BUFFER_LEN) {recvPtr = 0;}
            recvPipe[recvPtr++] = tempchar;
            if(tempchar == '\n')
            {
                recvPipe[recvPtr++] = 0;
                recvPtr = 0;
                xQueueSendFromISR(SCMCmdQueue, recvPipe, 0);
            }
          }
            //Debug_Printf(PRINT_LEVEL_LOG," %x ", tempchar);
//        }
//        else
//        {
//            //if(recvPtr>=256) {recvPtr = 0;}
//            //recvPipe[recvPtr++] = tempchar;        
//                 
//            if(tempchar == 0xF9)
//            {
//                Is_F9_Once ++;
//                recvPipe[recvPtr++] = tempchar;
//                if(Is_F9_Once == 2)
//                {
//                    Is_F9_Once = 0;
//                    recvPipe[recvPtr++] = 0;
//                    recvPtr = 0;
//                    xQueueSendFromISR(SCMCmdQueue, recvPipe, 0);
//                }
//            }
//            else if(Is_F9_Once == 1)
//            {
//                recvPipe[recvPtr++] = tempchar;          
//            }
//        }
    
        lastchar = tempchar;

    return;
}
void SAM_uart_rx_callback(uint8_t rx_data)
{
	  uint8_t tempchar;
	  static uint8_t lastchar;
	  static uint16_t recvPtr = 0;

	  tempchar = rx_data;

	    if(recvPtr_uart4>=1024) {recvPtr_uart4 = 0;}
	    recvPipe_uart4[recvPtr_uart4++] = tempchar;
	    if(tempchar == '\n' )
	    {
	    	recvPipe_uart4[recvPtr_uart4++] = 0;
			recvPtr_uart4 = 0;
			xQueueSendFromISR(SAM_UART4_CmdQueue, recvPipe_uart4, 0);
	    }

	return;
}
 /*****************************************************************************
 *Function   :       SCM_UART_SEND
 *Description:       SCM串口发送函数
 *****************************************************************************/
uint8_t SCM_UART_SEND(const char *buf, int len)
{
	//uint8_t ret = 1;
    //if(SCM_START_FLAGE==1)
   // {
    	while (uart_txfifo_empty_interface(SCM_UART) != true) {vTaskDelay(1);};
    		//uart_transmit_interface(SCM_UART, buf, len, 1000000);
	    	Lpuart_Uart_Ip_StatusType ret;
	    	    	ret = LPUART_UART_IP_STATUS_ERROR;
	    	    	uint8_t cnt = 0;
	    	    	while(ret != LPUART_UART_IP_STATUS_SUCCESS)
	    	    	{

	    	    		ret = uart_transmit_interface(SCM_UART, buf, len, 10000);

	    	    		if(cnt >= 10)
	    	    		{
	    	    			m_printf("send TT failed\r\n");
//	    	    			ret = 0;
	    	    			break;
	    	    		}
	    				if(ret != LPUART_UART_IP_STATUS_SUCCESS)
	    				{
	    					m_printf("ret :%d,cnt :%d\r\n",ret,cnt);
	    					cnt++;
	    					vTaskDelay(100);
	    				}
	    	    	}
//	    	    	if(cnt != 0)
//	    	    	{
//	    	    		m_printf("TT send cnt :%d\r\n",cnt);
//	    	    	}
        Debug_Printf(PRINT_LEVEL_DEBUG,"--->SCM_send_start_\r\n");
        if(ret == LPUART_UART_IP_STATUS_SUCCESS)
        {
        	return 1;
    }
        else
    {
        	return 0;
    }
}
uint8_t SAM_UART4_SEND(const char *buf, int len)
{
	while (uart_txfifo_empty_interface(4) != true) {vTaskDelay(1);};
	uart_transmit_interface(4, buf, len, 10000);
}
//主串口uart5  Y0,Y1,Y2,Y3:MUX6 UART5 CTSN,MUX6 UART5 RTSN,MUX4 UART5 TXD,MUX4 UART5 RXD
//备用口uart4  Y4,Y5:MUX4 UART6 TXD,MUX4 UART6 RXD
 /*****************************************************************************
 *Function   :       scm_uart_init
 *Description:       SCM串口初始化函数
 *****************************************************************************/
void scm_uart_init(void)
{
	uart_init_interface(SCM_UART);
	uart_init_interface(4);
}

 /*****************************************************************************
 *Function   :       scm_uart_init
 *Description:       SCM串口初始化函数
 *****************************************************************************/
void scm_uart_init_921600(void)
{
	Lpuart_Uart_Ip_SetBaudRate(SCM_UART,921600,40000000);
}


void scmup_uart_rx_callback(uint8_t rx_data)
{
    uint8_t tempchar;
    static uint8_t lastchar;
    static uint8_t Is_F9_Once = 0;
    static uint16_t recvPtr = 0;  // 使用16位指针以防止溢出

    tempchar = rx_data;

    scm_enqueue(&scmdataqueuq, tempchar);

    return;
}
