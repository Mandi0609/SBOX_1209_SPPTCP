#include <FreeRTOS.h>
#include "mux.h"
#include "mux_public.h"
#include <task.h>
#include "timers.h"
#include <queue.h>
#include "global.h"
#include "at.h"
#include "../midware/tt/scm.h"
#include "../midware/flash/flash.h"
#include "../app/bluetooth/ble_protocol.h"
#include "../midware/pm/power.h"
#include "semphr.h"
#include "candbc_set.h"
#include "../interface/uart/uart_interface.h"
#include "../../include/at.h"
#include "scmup.h"
#include "../midware/cfg/cfg_api.h"
#define SCM_Excp_1 "Attempt to read non page-aligned data"
#define SCM_Excp_2 "Attempt to read outside the flash area"
#define SCM_Excp_3 "NAND read from offset"
#define SCM_Excp_4 "decomprssion file size :"
size_t len_SCM_Excp_1 = strlen(SCM_Excp_1);
size_t len_SCM_Excp_2 = strlen(SCM_Excp_2);
size_t len_SCM_Excp_3 = strlen(SCM_Excp_3);
size_t len_SCM_Excp_4 = strlen(SCM_Excp_4);
TimerHandle_t  atTimer;
extern AT_INFO_T at_info;
extern bool tt_reset_flag;
extern uint8_t spp_connet_sta;
SemaphoreHandle_t dataMutex;

uint8_t APP_cmgs_flag = 0;//APP发短信 0-未发 1-发
uint8_t scm_error_cnt = 0;//
uint8_t sbox_cmgs_state = 0;//sbox短信状态 0-未发 1-发送中

uint8_t iccidValid = 0;
uint8_t imsiValid = 0;

uint8_t scm_init_success = 0;
/**********天通异常检测自动重启功能***********/
bool sys_reset_flag = false;
uint64_t scm_now_time=0; //当前时刻
uint64_t scm_rcv_time=0; //上次有天通数据的时刻
uint8_t timeout_cunt = 0;//连续超时次数
uint8_t scm_failed_cunt = 0;//天通重启失效次数

uint64_t atd_now_time=0; //atd响应的时刻
uint64_t atd_rcv_time=0; //app下发atd的时刻

uint8_t atd_timeout_cunt = 0;//连续超时次数
uint8_t creg_fail = 0;//注网状态与cfun状态不符情况的计数，目前设计为连续不符5分钟则重启模组
/********************************************/


uint8_t link_select = 1;//1表示走以太网，2表示走蓝牙；（默认走以太网）

uint8_t tt_rst_flag = 1;//1表示开始重启
void scm_rst();

extern void spp_protocol_send(uint8_t *data, uint8_t len);
extern uint8_t ATD_copy[23];
extern uint8_t ATD_len;
extern uint8_t app_ATDed;

uint8_t first_cfun1 = 0;//是否第一次进行注网
uint8_t rcv_cfun = 0;
uint8_t rcv_cfun0 = 0;
uint8_t scm_dbg = 0;

uint8_t ATD_nok_cunt = 0;
uint8_t ATD_noack_cunt = 0;//为ATD应答

volatile uint32_t scm_uart_rcv_cunt = 0;//标记天通下发，用于判断天通工作状态
volatile uint32_t Downlink_data1 = 0;
volatile uint32_t Downlink_data2 = 0;
volatile uint32_t Downlink_data3 = 0;
volatile uint32_t Downlink_data4 = 0;
volatile uint32_t scm_enqueue_cunt = 0;
volatile uint32_t scm_cunt_subtract = 0;
volatile uint32_t scm_enqueue_cunt2 = 0;
volatile uint32_t send_while_cunt = 0;
volatile uint32_t send_error_cunt = 0;
volatile uint32_t send_to_app_cunt = 0;
volatile uint32_t bt_rcv1 = 0;
volatile uint32_t bt_rcv2 = 0;

uint8_t cend_flag=0;//通话结束标志
uint8_t atok_flag=0;//天通回ok标志

uint8_t call_end_flag = 0;//通话结束标志
extern uint8_t scm_uart_user_buffer[1024];
extern ScmQueue scmdataqueuq;
extern int  at_log;
xQueueHandle SCMCmdQueue, SAM_UART4_CmdQueue;
extern void BT_UART_SEND(const char *buf, int len);
extern xQueueHandle SCM_SMSQueue;
extern void  at_task_normal_mode();
extern void auto_at_check();
extern uint8_t ECALL_STATUS;
extern void    creat_sms_pdu(uint8_t* pdu,uint8_t* sms_msg, char *phone_number);
//msg_heard  msgheard;
extern xQueueHandle send_sms_que,BTCmdQueue, que_to_SCM, que_to_BT,que_dbc_to_ecall,que_ecall_to_dbc,que_to_ECALL,SCM_SMSQueue,SCMCmdQueue,BleCmdQueue;
extern char* defalut_phone_number;
extern uint32_t Get_VIN_VOL();
extern unsigned char on_statue_check(void);
extern bool atdflag;//atd标识 打电话为0
extern int SCM_START_FLAGE;
char defalut_sms_phone_number[20] = "";
char defalut_call_phone_number[20]= "";
/*****天通升级*****/
extern uint8_t scm_ota_start;
extern SCM_UpgradeSt upgrade_status;

TimerHandle_t  at_poll_timer;
extern AT_INFO_T at_info;
extern  Param_Info PamBuffer;
int scm300b_status=0;
int BT_status=0;
int CAN_status=0;
int GNSS_status=0;
int my_poll_at = 0;
 /*****************************************************************************
 *Function   :       check_mode_status
 *Description:       SCM.蓝牙，can'，gnss四个模块状态检测函数
 *****************************************************************************/
void check_mode_status(TimerHandle_t xTimer)
{
  Debug_Printf(PRINT_LEVEL_LOG,"--->SCM300B_status:%d \r\n",scm300b_status);
  Debug_Printf(PRINT_LEVEL_LOG,"--->BT_status:%d \r\n",BT_status);
  Debug_Printf(PRINT_LEVEL_LOG,"--->CAN_status:%d \r\n",CAN_status);
  Debug_Printf(PRINT_LEVEL_LOG,"--->GNSS_status:%d \r\n",GNSS_status);
  scm300b_status=0;
  BT_status=0;
  CAN_status=0;
  GNSS_status=0;
}

 /*****************************************************************************
 *Function   :       scm_cmd_queue_init
 *Description:       SCM消息队列初始化函数
 *****************************************************************************/
void scm_cmd_queue_init(void)
{
    SCMCmdQueue = xQueueCreate( 5, SCM_BUFFER_LEN );
    SAM_UART4_CmdQueue = xQueueCreate( 5, 1024 );
}

 /*****************************************************************************
 *Function   :       scm_cmd_queue_asnsy
 *Description:       SCM串口数据处理函数
 *****************************************************************************/
extern char *MuxHex2Char(char *pString, unsigned short len);
extern bool switch_mux_flag;
bool send_once_flag = false;
static int data_cnt = 0;
bool open_mux_ok = false;
bool net_is_ok = false;
extern void ble_protocol_send1(uint8_t *data, uint8_t len);
uint8_t CSQ[5] = {0x2b, 0x43, 0x53, 0x51, 0x3a};
//char check[6] = "^CPST:";
//char check_pos[] = "^POSITION:";
//char check_mode[] = "^MODE: 15,8";
extern bool atdflag;
#define test_len 2048

uint8_t VOICEFORMAT[27]={0xf9,0x09,0xef,0x2b,0x0d,0x0a,0x5e,0x56,0x4f,0x49,0x43,0x45,0x46,0x4f,0x52,0x4d,0x41,0x54,0x3a,0x20,0x31,0x2c,0x30,0x0d,0x0a,0x00,0xf9};
uint8_t CONN[19] = {0xf9,0x09,0xef,0x1b,0x0d,0x0a,0x5e,0x43,0x4f,0x4e,0x4e,0x3a,0x31,0x2c,0x30,0x0d,0x0a,0x00,0xf9};//CONN
uint8_t CEND[27] = {0xF9,0x09,0xEF,0x2B,0x0D,0x0A,0x5E,0x43,0x45,0x4E,0x44,0x3A,0x31,0x2C,0x2C,0x31,0x30,0x34,0x2C,0x31,0x36,0x2C,0x30,0x0D,0x0A,0x00,0xF9};//CEND

TT_MOUDLE_STATE_t ttMoudleState = TT_MOUDLE_ST_INIT;

__attribute__ ((section(".my_data")))uint8_t tmpdata[test_len] = {0};
void scmsendtest(uint8_t flag)
{
	switch(flag)
	{
	    case 1:
	    	spp_protocol_send(VOICEFORMAT, 27);
	    	break;
	    case 2:
	    	spp_protocol_send(CONN, 19);
			break;
	    case 3:
//	    	spp_protocol_send(CEND, 27);
			break;
	    default:
	    	break;
	}
}

//uint8_t tmpdata[test_len] = {0};
extern void tcp_send_to_icc(const void *data, int size);
extern void tcp_send_to_ios(const void *data, int size);
uint8_t ethSelect = 0; //1:默认选择以太网车机  0:选择蓝牙   2:初始化
extern uint8_t callstate;  //0未通话，1通话
int call_parse_time = 0;
int call_parse_time2 = 0;
CALL_STATE_t allCallState = CALL_ST_INIT;
ECALL_STATE_t ecallStateWork = ECALL_ST_INTI0;  //ecall通话状态
extern uint8_t ecall_regsms_flag;
//新方案——以太网、蓝牙热切换
uint8_t gMsdEcallState = 0;
uint8_t gMsdEcallLastState = 0;
extern AUTO_ECALL_STATE_t ecallState;
void scm_cmd_queue_asnsy()
{
	int len = scmdataqueuq.count;
	if(len > 0)
	{
		scm_rcv_time = xTaskGetTickCount();
		for(int i = 0; i < len; i++)
		{
		  tmpdata[i] = scm_dequeue(&scmdataqueuq);
		  m_printf("%c",tmpdata[i]);
		}
//		scm_dequeue(&scmdataqueuq);

    }
}
 /*****************************************************************************
 *Function   :       set_mode_check
 *Description:       控制check_mode_status定时器函数的函数
 *****************************************************************************/
void set_mode_check( uint8_t cmdSource,uint32_t instance,unsigned int  argc, unsigned char **argv)
{
//    int data;
//    sscanf((char const*)argv[0], "%u", &data );
//    if(data==0)
//    {
//      xTimerStop(mode_check, 0);
//      return;
//    }
//    else if(data == 1)
//    {
//      xTimerStart(mode_check,0);
//      return;
//
//
//    }
//     Debug_Printf(PRINT_LEVEL_LOG,"  set_mode_check 0 - close printf   set_mode_check 1 -open printf\r\n");
}


/*****************************************************************************
 *Function   :       at_set_cfun
 *Description:       设置CFUN状态
 *Notes      :          0-最小功能状态 1-正常工作状态
 * @param[in] enable   具体的CFUN状态
 * @return     void
 *****************************************************************************/
void at_set_cfun(uint32_t enable)
{
    AT_CMD_T at;
    memset(&at, 0, sizeof(AT_CMD_T));
    at_cfun(&at, &enable);
    //log(at.str);
    at_send_enable(&at, AT_NOR_PRI);

}
/*****************************************************************************
 *Function   :       at_call_phone
 *Description:       输入电话号码并播打电话
 *Notes      :
 * @param[in] enable   电话号码
 * @return     void
 *****************************************************************************/
void at_call_phone(uint8_t* enable)
{
    AT_CMD_T at;
  //  char buf[]="AT^AUDIOCFG=2,16,8000,0,1,0,0,0\r\n";
  //  SCM_UART_SEND(buf,strlen(buf));
   // Debug_Printf(PRINT_LEVEL_LOG,"---->PCM_CFG:  AT^AUDIOCFG=2,16,8000,0,1,0,0,0\r\n" );
    memset(&at, 0, sizeof(AT_CMD_T));
    at_atd(&at, enable);
    at_send_enable(&at, AT_HIGH_PRI);
}
/*****************************************************************************
 *Function   :       at_ans_phone
 *Description:       接电话
 *Notes      :
 * @param[in] void
 * @return     void
 *****************************************************************************/
void at_ans_phone()
{
    AT_CMD_T at;
    memset(&at, 0, sizeof(AT_CMD_T));
    at_ata(&at);
    at_send_enable(&at, AT_HIGH_PRI);
}
/*****************************************************************************
 *Function   :       at_close_phone
 *Description:       挂断电话
 *Notes      :
 * @param[in] void
 * @return     void
 *****************************************************************************/
void at_close_phone()
{
    AT_CMD_T at;
    memset(&at, 0, sizeof(AT_CMD_T));
    at_ath(&at);
    at_send_enable(&at, AT_HIGH_PRI);
}

/*****************************************************************************
 *Function   :       at_send_sms
 *Description:       以PDU格式发送短信
 *Notes      :
 * @param[in] enable   PDU短信数据
* @param[in] len        数据长度
 * @return     void
 *****************************************************************************/
void at_send_sms(uint8_t* enable,uint32_t len)
{

    if(PamBuffer.config_param.val_message>=0)
    {
        AT_CMD_T at;
        memset(&at, 0, sizeof(AT_CMD_T));
        at_cmgs(&at, enable,len);
        at_send_enable(&at, AT_HIGH_PRI);
        Debug_Printf(PRINT_LEVEL_LOG,"sms_cnt:%d  \n",PamBuffer.config_param.val_message);
        PamBuffer.config_param.val_message--;
        at_info.send_sms_cnt=500-PamBuffer.config_param.val_message;
    }
    else{

      Debug_Printf(PRINT_LEVEL_LOG,"sms_cnt  is empty,need pay phone bill   \n");

    }
  }
    //WriteIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
    //Debug_Printf(PRINT_LEVEL_LOG,"at send sms test end\n");




/*****************************************************************************
 *Function   :       close_at_mode
 *Description:       软关机
 *****************************************************************************/
void close_at_mode()
{
    at_set_cfun(0);


}

 /*****************************************************************************
 *Function   :       task_at()
 *Description:      bt-at状态处理函数，处理bt模块产生的事件
 *****************************************************************************/


void  task_at()
{

  msg_heard  recvmsg;

  if(xQueueReceive(que_to_SCM, &recvmsg,1))
  {
    switch (recvmsg.type)
    {


    case  CALL:
      {
        Debug_Printf(PRINT_LEVEL_LOG,"CALL\r\n");
        char phnoetemp[20]={0};
        at_call_phone(recvmsg.data);
        sprintf(phnoetemp,"AT#CW%s\r\n",recvmsg.data);


        BT_UART_SEND (phnoetemp, strlen(phnoetemp));
        Debug_Printf(PRINT_LEVEL_DEBUG,"---->BT:%s\r\n",phnoetemp);

        break;
      }
    case  ANSWER:     //hang
      {
        Debug_Printf(PRINT_LEVEL_LOG,"ANSWER\r\n");
        at_ans_phone();
          BT_UART_SEND ("AT#CE\r\n", strlen("AT#CE\r\n"));
          Debug_Printf(PRINT_LEVEL_DEBUG,"---->BT:AT#CE\r\n");
        break;
      }
    case  HUNG:
      {

        Debug_Printf(PRINT_LEVEL_LOG,"HUNG\r\n");
        at_close_phone();
          BT_UART_SEND ("AT#CF\r\n", strlen("AT#CF\r\n"));
          Debug_Printf(PRINT_LEVEL_DEBUG,"---->BT:AT#CF\r\n");

        break;
      }
    case  SMS:
      {
        uint8_t pdu_s[150] = {0};
        Debug_Printf(PRINT_LEVEL_LOG,"SMS\r\n");
        BT_MAIL temp;
        memset(&temp,0,sizeof(BT_MAIL));
        xQueueReceive(send_sms_que, &temp, 1);
        creat_sms_pdu(pdu_s,temp.data,temp.phone);
        at_send_sms(pdu_s,strlen(pdu_s));
        memset(&temp,0,sizeof(SMS_HEARD));
        memset(&recvmsg,0,sizeof(msg_heard));

        break;

      }//SMS


    }
  }
}
 /*****************************************************************************
 *Function   :       at_get_at_info
 *Description:      状态管理函数
 *Notes      网络状态  1-注册网络成功  其他情况为为注册成
             存储信号状态     为99时候表示无信号，正常情况值越大越好
              存储sim卡状态 1-读到卡  0-没读卡
 * @param[in] net_status   网络状态
 * @param[in] sig_status    存储信号状态
 * @param[in] sim_card_status    存储sim卡状态
 * @return
 *****************************************************************************/
void  at_get_at_info(unsigned int net_statue,unsigned int sig_statue,unsigned int sim_card_statue)
{
  net_statue= at_info.op_mode;
  sig_statue=at_info.sig_level;
  sim_card_statue=at_info.sim_status;

}

/*以下的 connect_DLC1~9 别动，虽然好像只使用了 1 和 9，但咱还是参考华力的建议开 1 2 3 和 9*/
/*
*DLC的建链流程，写死了的，别动
*/
void connect_DLC1()
{
    char mux_cmd1[6] = {0xf9, 0x07, 0x3f, 0x01, 0xde, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x07, 0x8d, 0xee, 0xf9};
    SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2));
    set_g_MuxDlcMng(0);
}

void connect_DLC2()
{
    set_g_MuxDlcMng(1);
    char mux_cmd1[6] = {0xf9, 0x0b, 0x3f, 0x01, 0x59, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x0b, 0x8d, 0xee, 0xf9};
    SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2));
}

void connect_DLC3()
{
    set_g_MuxDlcMng(2);
    char mux_cmd1[6] = {0xf9, 0x0f, 0x3f, 0x01, 0x9b, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x0f, 0x8d, 0xee, 0xf9};
    SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2));
}

void connect_DLC4()
{
    set_g_MuxDlcMng(3);
    char mux_cmd1[6] = {0xf9, 0x13, 0x3f, 0x01, 0x96, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x13, 0x8d, 0xee, 0xf9};
    SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2));
}

void connect_DLC5()
{
    set_g_MuxDlcMng(4);
    char mux_cmd1[6] = {0xf9, 0x17, 0x3f, 0x01, 0x54, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x17, 0x8d, 0xee, 0xf9};
    SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2));
}

void connect_DLC6()
{
    set_g_MuxDlcMng(5);
    char mux_cmd1[6] = {0xf9, 0x1b, 0x3f, 0x01, 0xd3, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x1b, 0x8d, 0xee, 0xf9};
    SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2));
}

void connect_DLC9()
{
    set_g_MuxDlcMng(8);
    char mux_cmd1[6] = {0xf9, 0x27, 0x3f, 0x01, 0x0b, 0xf9};
    SCM_UART_SEND(mux_cmd1, sizeof(mux_cmd1));

    vTaskDelay(10UL);
    char mux_cmd2[10] = {0xf9, 0x03, 0xff, 0x09, 0xe1, 0x05, 0x27, 0x8d, 0xee, 0xf9};
    if(1 == SCM_UART_SEND(mux_cmd2, sizeof(mux_cmd2)))
    {
    	scm_init_success = 1;
    }
    else
    {
    	scm_init_success = 0;
    }
}

/*
*开启 mux
*/
void open_mux()
{
    char mux_cmd[30]="AT+CMUX=0,0,5,1600\r\n";
    SCM_UART_SEND(mux_cmd, strlen(mux_cmd));
    Debug_Printf(PRINT_LEVEL_LOG,"send mux open cmd : %s \r\n", mux_cmd);
    vTaskDelay(2000UL);  //开启后过一段时间发送建链流程，防止建链失败
}

/*
*本来是打算用于建链失败后，定时器周期创建的，但好像没建链失败，先放在这里
*/
void DLC_init()
{
    open_mux();
    connect_DLC1();
    connect_DLC2();
    connect_DLC3();
    connect_DLC9();
}

void send_at_once(TimerHandle_t pxTimer)
{
    char at_cmd[30]={0};

    snprintf(at_cmd,30,"AT+CIMI\r\n\0");
    SCM_UART_SEND(at_cmd,strlen(at_cmd));

    snprintf(at_cmd,30,"AT+CCID\r\n\0");
    SCM_UART_SEND(at_cmd,strlen(at_cmd));

    snprintf(at_cmd,30,"AT+CGMR\r\n\0");
    SCM_UART_SEND(at_cmd,strlen(at_cmd));
}

#if 1 //add module check 20250121
uint8_t callstate = 0;  //0未通话，1通话
module_lose_t module_tbl[MODULE_LOST_ID_MAX] = {
        { MODULE_LOST_ID_BT,  0, 5000, 0, 0},
        { MODULE_LOST_ID_TT,  0, 5000, 0, 0},
        { MODULE_LOST_ID_GPS, 0, 5000, 0, 0},
};

void module_id_rcvtime_update(unsigned id, uint64_t time64)
{
    for (int i = 0; i < MODULE_LOST_ID_MAX; i++)
    {
        if (id == module_tbl[i].id)
        {
        	module_tbl[i].rcvtime = time64;
            break;
        }
    }
}

extern uint8_t bt_reset_cnt;
extern uint8_t gps_reset_cnt;

extern uint8_t bt_moudle_curretn_error;
extern uint8_t gps_moudle_curretn_error;

extern uint8_t scm_failed_cunt;//天通重启失效次数
extern uint8_t tt_reset_cnt;
extern bool tt_reset_flag;
//return 1:lose,0:normal
extern uint8_t update_flag;
int module_flt_check(int id)
{
    if (id >= MODULE_LOST_ID_MAX)
    {
        return 1;
    }

    if(module_tbl[id].fltcnt < 15)
    {
    	UpdateSboxStatus(id + 2, 0);
		if (module_tbl[id].fltcnt % 10 == 1)
		{
			Debug_Printf(PRINT_LEVEL_LOG,"module %d is ok, cnt = %d \r\n", id, module_tbl[id].fltcnt);

   			if(!callstate && (id == 0) && update_flag != 1)
   			{
   				BT_UART_SEND("AT#MM\r\n", strlen("AT#MM\r\n"));
   			}
		}

		if((id == MODULE_LOST_ID_BT))
		{
			bt_moudle_curretn_error = 0;
		}
		else if((id == MODULE_LOST_ID_GPS))
		{
			gps_moudle_curretn_error = 0;
		}

    	return 0;
    }

    if(module_tbl[id].istmo == 2)
    {
		if((id == MODULE_LOST_ID_BT) && (bt_reset_cnt >= 2))
		{
			UpdateSboxStatus(id + 2, 1);
		}
		else if((id == MODULE_LOST_ID_TT) && (tt_reset_cnt >= 2))
		{
			UpdateSboxStatus(id + 2, 1);
		}
		else if((id == MODULE_LOST_ID_GPS) && (gps_reset_cnt >= 2))
		{
			UpdateSboxStatus(id + 2, 1);
		}

		if((id == MODULE_LOST_ID_BT))
		{
			bt_moudle_curretn_error = 1;
		}
		else if((id == MODULE_LOST_ID_GPS))
		{
			gps_moudle_curretn_error = 1;
		}

		if (module_tbl[id].fltcnt % 10 == 1)
		{
   			Debug_Printf(PRINT_LEVEL_LOG,"module %d is error, cnt = %d \r\n", id, module_tbl[id].fltcnt);
		}
    	return 1;
    }
//    else
//    {
//    	UpdateSboxStatus(id + 2, 0);
//    	return 0;
//    }

//    return (module_tbl[id].istmo==2?1:0);
}

//uint8_t RegistNetworkCheck()
//{
//	uint8_t ret = 0;
//	ret |=  (GetSboxStatus(SBOX_ST_SIM) ? 1 << 1: 0);
//	ret |=  ((GetSboxStatus(SBOX_ST_TTSIGNAL) != 99)? 1 << 0 : 0);
//
//	if(ret == 3)
//	{
//
//		return 1; //有卡，有网时没注册成功，则注网异常
//	}
//}
extern bool gEnginnerModeFlag;
extern uint8_t bt_reset_flag;
extern uint8_t gps_reset_flag;
extern uint8_t scm_ota_start;
void module_id_tmo_chk(uint64_t time64)
{
    unsigned ret = 0;
    unsigned onst = 0;
    unsigned voltg = 0;

    onst = on_statue_check();
    voltg = Get_VIN_VOL();

    ret |= (!onst ? 1 << 0 : 0);
    ret |= (voltg < 9000 ? 1 << 1 : (voltg > 16000 ? 1 << 2 : 0));
//    ret |= (!atdflag ? 1 << 3 : 0);
    ret |= (callstate ? 1 << 3 : 0);
    ret |= (gEnginnerModeFlag ? 1 << 4 : 0);
    ret |= (!SCM_START_FLAGE ? 1 << 5 : 0);
    ret |= (bt_reset_flag ? 1 << 6 : 0);
    ret |= (gps_reset_flag ? 1 << 7 : 0);
	ret |= (update_flag ? 1 << 8 : 0);
	ret |= (!scm_ota_start ? 1 << 9 : 0);

//    m_printf("module_id_tmo_chk, ret = %d\r\n", ret);

    for (int i = 0; i < MODULE_LOST_ID_MAX; i++)
    {
        if (ret)
        {
//        	if((i == MODULE_LOST_ID_BT) && (bt_reset_flag == 1))
//        	{
//            	module_tbl[MODULE_LOST_ID_BT].istmo = 0;
//            	module_tbl[MODULE_LOST_ID_BT].rcvtime = time64;
//            	module_tbl[MODULE_LOST_ID_BT].fltcnt = 0;
//        	}
//        	else if((i == MODULE_LOST_ID_TT) && (SCM_START_FLAGE == 0))
//        	{
//            	module_tbl[MODULE_LOST_ID_TT].istmo = 0;
//            	module_tbl[MODULE_LOST_ID_TT].rcvtime = time64;
//            	module_tbl[MODULE_LOST_ID_TT].fltcnt = 0;
//        	}
//        	else if((i == MODULE_LOST_ID_GPS) && (gps_reset_flag == 1))
//        	{
//            	module_tbl[MODULE_LOST_ID_GPS].istmo = 0;
//            	module_tbl[MODULE_LOST_ID_GPS].rcvtime = time64;
//            	module_tbl[MODULE_LOST_ID_GPS].fltcnt = 0;
//        	}
//        	else
//        	{
			module_tbl[i].istmo = 0;
			module_tbl[i].rcvtime = time64;
			module_tbl[i].fltcnt = 0;
//        	}
        }
        else if (time64 > (module_tbl[i].rcvtime + module_tbl[i].tmotime))
        {
        	module_tbl[i].istmo = 2;
        	module_tbl[i].fltcnt++;
        }
        else
        {
        	module_tbl[i].istmo = 1;
        	module_tbl[i].fltcnt = 0;
        }

        module_flt_check(i);
    }
}

/*
 * 0: sn无效，不全为数字
 * 1: sn有效
 */
extern char full_imei[16];
extern void IMER_Create(char *snr);
#include "ctype.h"
uint8_t is_sn_valid()
{
    uint8_t snlen = 8;
    uint8_t sndata[10] = {0};
    cfg_get_para(CFG_ITEM_SN, sndata, &snlen);

    for(uint8_t i = 0; i < 8; i++)
    {
    	if(!isdigit(sndata[i]))
    	{
    		return 0;
    	}
    }

    return 1;
}

extern uint8_t APP_ETH_login_flag;
extern uint8_t tt_gps[50];
extern bool get_gps_state();
extern uint8_t up0_flag;
extern uint8_t L1_flag;
uint8_t tt_reset_cnt = 0;
uint8_t imeiValid = 0;
extern uint8_t set_tt_imei;
extern uint8_t sreg_send;
extern uint8_t sn_set_flag;
void send_at_and_bt(TimerHandle_t pxTimer)
{
	if(APP_cmgs_flag == 1)
	{
		APP_cmgs_flag = 0;
		return;
	}
//	if(at_info.cfun == 1)
//	{
//		if(atdflag)
//		{
			//若是还没配pcm就配一下，配过就不重复配
//			atdflag = 0;
//			UihFrameCreate("AT^VOICEMODE=1\r\n", sizeof("AT^VOICEMODE=1\r\n"));
//			m_printf("\r\ncfun0->1!do AT^VOICEMODE=1!\r\n");
//		}
//	}
	if(!callstate)
	{
		if(SCM_START_FLAGE)
		{
			//天通以 AT+CSQ 信号强度作为判断丢失标志
			MyDLCUihFrameCreate("AT+CSQ\r\n", sizeof("AT+CSQ\r\n"),1,0);
//			if((first_cfun1 == 0) || (at_info.cfun == 1))
//			{
//				if(rcv_cfun == 1)//跳过收到cfun这轮
//				{
//					rcv_cfun = 0;
//				}
//				else
//				{
//					MyDLCUihFrameCreate("AT^SIMST?\r\n", sizeof("AT^SIMST?\r\n"),1,0);
//				}
//			}
//			MyDLCUihFrameCreate("AT+CREG?\r\n", sizeof("AT+CREG?\r\n"),1,0);
				if(rcv_cfun == 1)//跳过收到cfun这轮
				{
					rcv_cfun = 0;
				}
				else
			{
				MyDLCUihFrameCreate("AT+CFUN?\r\n", sizeof("AT+CFUN?\r\n"),1,0);
				if(((first_cfun1 == 0) || (at_info.cfun == 1)) && (rcv_cfun0 == 0))
				{
					MyDLCUihFrameCreate("AT^SIMST?\r\n", sizeof("AT^SIMST?\r\n"),1,0);
				}
			}
			MyDLCUihFrameCreate("AT+CREG?\r\n", sizeof("AT+CREG?\r\n"),1,0);
//			UihFrameCreate("AT^VOICEMODE?\r\n", sizeof("AT^VOICEMODE?\r\n"));

			MyDLCUihFrameCreate("AT+CGMR\r\n", sizeof("AT+CGMR\r\n"),1,0);
			MyDLCUihFrameCreate("AT^HVER\r\n", sizeof("AT^HVER\r\n"),1,0);
			if(get_gps_state() == 1)
			{
				MyDLCUihFrameCreate(tt_gps,sizeof(tt_gps) ,1,0);
			}

			if(iccidValid == 0)
			{
				UihFrameCreate("AT+CCID\r\n", sizeof("AT+CCID\r\n"));
			}
			else if(imsiValid == 0)
			{
				UihFrameCreate("AT+CIMI\r\n", sizeof("AT+CIMI\r\n"));
			}
			else if(imeiValid == 0)
			{
				UihFrameCreate("AT+CGSN\r\n", sizeof("AT+CGSN\r\n"));
			}

			/*
			 * 天通IMEI内部值为空
			 */
			if(set_tt_imei == 1)
			{
				set_tt_imei = 0;

				unsigned int len = 16;
				uint8_t imei[16] = {0};
			    cfg_get_para(CFG_ITEM_IMEI, imei, &len);   //本地IMEI值，出厂会配置

			    uint8_t tmp_at[50] = "";

			    if(memcmp(imei, "86994008", 8) == 0)
			    {
				    /*
				     * 出厂配置 IMEI 不为空
				     */
				    snprintf(tmp_at, sizeof(tmp_at) ,"AT^CGSN=\"%s\"\r\n", imei);
				    UihFrameCreate(tmp_at, 26);
				    m_printf("send at,imei(1-local imei valid) %s\r\n", tmp_at);
			    }
			    else
			    {
					/*
					 * 取ICCID后6位
					 */
					unsigned int len = 25;
					uint8_t iccid[26] = {0};
					if(iccidValid == 1)
					{
						cfg_get_para(CFG_ITEM_ICCID, iccid, &len);

						uint8_t imei_tmp[7] = {0};
						memcpy(imei_tmp, &iccid[14], 6);
						IMER_Create(imei_tmp);

						cfg_set_para(CFG_ITEM_IMEI, full_imei, 16);

						snprintf(tmp_at, sizeof(tmp_at) ,"AT^CGSN=\"%s\"\r\n", full_imei);
						UihFrameCreate(tmp_at, 26);
						m_printf("send at,imei(2-local imei invalid, use iccid) %s\r\n", tmp_at);
					}
			    }



			}
		}

		//蓝牙以 AT#MM 蓝牙名称作为判断丢失标志
		if(update_flag != 1)
		{
			BT_UART_SEND("AT#MM\r\n", strlen("AT#MM\r\n"));
		}
	}
	module_id_tmo_chk(xTaskGetTickCount());

	scm_now_time = xTaskGetTickCount();//取当前时间进行判断
	if (scm_now_time > (scm_rcv_time + 5000))
	{
		if(SCM_START_FLAGE)
		{
			timeout_cunt++;
				m_printf("\r\nSCM timeout %d\r\n", timeout_cunt);
			if(timeout_cunt == 2)
			{
				at_info_clear();
			}
		}
	}
	else
	{
		if(module_tbl[MODULE_LOST_ID_TT].fltcnt >= 15)
		{
			timeout_cunt = 20;
			module_tbl[MODULE_LOST_ID_TT].fltcnt = 0;
			m_printf("\r\nSCM timeout fltcnt > 15 %d\r\n", timeout_cunt);
		}
		else
		{
			timeout_cunt=0;
			scm_failed_cunt=0;
		}
	}
	if(timeout_cunt > 15)//cunt6=30秒
	{
		scm_failed_cunt++;//天通连续重启次数记录
		timeout_cunt=0;
//		m_printf("\r\nSCM error,do tt_rst!\r\n");

		if(scm_failed_cunt <= 2)
		{
			tt_reset_flag = true;
			m_printf("\r\nSCM error,do tt_rst! %d\r\n", scm_failed_cunt);
			tt_reset_cnt++;
		}
//		tt_reset_cnt++;
	}
	if(scm_failed_cunt>6)
	{
		m_printf("\r\nSCM rst failed,do sys_rst!\r\n");
//		m_log("SCM rst failed,do sys_rst!\n");
		sys_reset_flag = true;//天通完全失效时重启系统
	}
	if(at_info.cfun==1)
	{
		if(at_info.op_mode == 1)//cfun1且creg1
		{
			creg_fail = 0;
		}
		else
		{
			creg_fail++;
		}
	}
	if((creg_fail > 60) && (at_info.sig_level < 34))//注网异常状态持续30分钟且有信号则认为模组异常执行重启
	{
		creg_fail = 0;
		tt_reset_flag = true;
		m_printf("\r\ncreg fail,do tt_rst!\r\n");
//		m_log("\r\ncreg fail,do tt_rst!\r\n");
	}

	if (atd_now_time > (atd_rcv_time + 5000))
	{
		if(SCM_START_FLAGE)
		{
			atd_timeout_cunt++;
		}
	}
	if(atd_timeout_cunt > 6)//cunt6=30秒
	{
		//atd 30未响应则重启算天通异常
		atd_timeout_cunt = 0;
		m_printf("\r\nATD timeout,do rst!\r\n");
		tt_reset_flag = true;
	}


}
#endif

//天通模组开关机接口 —— AT+CFUN命令
void HTDM1310_CFUN(uint8_t val)
{
	rcv_cfun = 1;
	if(val == 0)
	{
//		UihFrameCreate("AT+CHUP\r\n", sizeof("AT+CHUP\r\n"));//关机先挂断
	}
	vTaskDelay(1000UL);
	char at_cmd[30]={0};
    snprintf(at_cmd,30,"AT+CFUN=%d\r\n\0",val);
    MyDLCUihFrameCreate(at_cmd,strlen(at_cmd),1,0);
    vTaskDelay(500UL);
    if(val == 1)
    {
    	UihFrameCreate("AT^VOICEMODE=1\r\n", sizeof("AT^VOICEMODE=1\r\n"));//每次起来都配一下
    }
}
 /*****************************************************************************
 *Function   :       SCM300B_Task
 *Description:       SCM300B任务函数
 *****************************************************************************/
extern int  at_log;
//extern ScmQueue scmdataqueuq;
extern void hexToAscii(char* hexStr, int length);
extern void ble_protocol_send_spp(uint8_t *data, uint8_t len);
extern void ble_protocol_send_new(uint8_t *data, uint8_t len);
TickType_t SCM_TIME_START = 0;

static bool ulock_muxorcar_mode = 0;  //0是车机，1是APP
extern int SCM_START_FLAGE;
extern void uart_receive_interface(uint8_t uart_id, uint8_t *data, uint32_t size);
extern void restore_ecall();
void scm_mux_init(void)
{
	ttMoudleState = TT_MOUDLE_ST_INITING;
	MuxInit();
	AtMuxStartReq();/* XQF ADD */
	vTaskDelay(8000UL);
	//天通重启状态置
	tt_rst_flag = 0;
	SCM_UART_SEND("AT^BAUD=0\r\n", sizeof("AT^BAUD=0\r\n"));   //天通模块波特率不支持掉电保存，默认115200
	vTaskDelay(2000UL);
	uart_abortrcv_interface(SCM_UART);
	vTaskDelay(500);
	uart_set_baudrate_interface(SCM_UART, 921600);
	vTaskDelay(500);
	uart_receive_interface(SCM_UART, scm_uart_user_buffer, 1024);
	vTaskDelay(500);
	open_mux();
	set_dlc0_statues();
	connect_DLC1();
	connect_DLC2();
	connect_DLC3();
	connect_DLC9();
	vTaskDelay(500UL);
	UihFrameCreate("AT^PCMMODE=1,0,1,2,0,0,0\r\n", sizeof("AT^PCMMODE=1,0,1,2,0,0,0\r\n"));
//	SCM_START_FLAGE=1;
	vTaskDelay(2000UL);
//	if(GetSboxStatus(SBOX_ST_BTCONNECT)!=0)
//	{
//	UihFrameCreate("AT+CFUN=1\r\n", sizeof("AT+CFUN=1\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT^VOICEMODE=1\r\n", sizeof("AT^VOICEMODE=1\r\n"));vTaskDelay(500UL);
//	}
	UihFrameCreate("AT^USIMTYPE=1\r\n", sizeof("AT^USIMTYPE=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^CPST=1\r\n", sizeof("AT^CPST=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^DSCI=1\r\n", sizeof("AT^DSCI=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT+CNMI=1,2,2,1,1\r\n", sizeof("AT+CNMI=1,2,2,1,1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT+CREG=1\r\n", sizeof("AT+CREG=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^DRXENABLE=0\r\n", sizeof("AT^DRXENABLE=0\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^DETACH=0\r\n", sizeof("AT^DETACH=0\r\n"));vTaskDelay(500UL);
	vTaskDelay(500UL);
//	UihFrameCreate("AT+CCID\r\n", sizeof("AT+CCID\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT+CGMR\r\n", sizeof("AT+CGMR\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT+CIMI\r\n", sizeof("AT+CIMI\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT+CGSN\r\n", sizeof("AT+CGSN\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT^HVER\r\n", sizeof("AT^HVER\r\n"));vTaskDelay(500UL);
	if(scm_init_success == 1){
	SCM_START_FLAGE=1;
	}
	ttMoudleState = TT_MOUDLE_ST_OK;

	if(PamBuffer.bat_param_mon == 0xA5)
	{
		restore_ecall();
	}
}
extern void HuaLi_power_off();
extern uint8_t scm_test_flag;
void stop_tt_timer()
{
	if( (atTimer != NULL) && (xTimerIsTimerActive(atTimer) == pdTRUE) )
	{
		xTimerStop(atTimer, 0);//重启时暂停定时器
	}
}

void clear_moudle_error()
{
	for (int i = 0; i < MODULE_LOST_ID_MAX; i++)
	{
		module_tbl[i].istmo = 0;
		module_tbl[i].rcvtime = xTaskGetTickCount();
		module_tbl[i].fltcnt = 0;
	}
}
uint8_t cfun_ste_flag = 0;//保存旧cfun状态
void scm_rst()
{
	if(1 == at_info.cfun)
	{
		cfun_ste_flag = 1;
	}
	stop_tt_timer();
	tt_rst_flag = 1;//重启开始的信号量

	/********天通重启清所有标志！！********/
	first_cfun1 = 0;
	callstate = 0;//重启时通话状态置为未通话
	atdflag = 1; //重启后需要重新配pcmmode
	at_info_clear();//清除cfun等AT状态
	scm_test_flag = 0;
	/*************************************/
	ttMoudleState = TT_MOUDLE_ST_RESTING;

	Debug_Printf(PRINT_LEVEL_LOG,"\n*****do tt power_off...\r\n");
	HuaLi_power_off();//下电
	at_info.cfun =  0;
	at_info.sig_level = 0;
	SCM_START_FLAGE=0;
	clear_moudle_error();
	vTaskDelay(1000UL);
//	domuxfree();
	Debug_Printf(PRINT_LEVEL_LOG,"\n*****do tt power_on...\r\n");
	TT_init();//上电
	vTaskDelay(8000UL);
#if 01
	//波特率改为和tt相同：
	uart_abortrcv_interface(SCM_UART);
	vTaskDelay(500);
	uart_set_baudrate_interface(SCM_UART, 115200);
	vTaskDelay(500);
	uart_receive_interface(SCM_UART, scm_uart_user_buffer, 1024);

	//改tt波特率：
	SCM_UART_SEND("AT^BAUD=0\r\n", sizeof("AT^BAUD=0\r\n"));   //天通模块波特率不支持掉电保存，默认115200
//	vTaskDelay(1000UL);
	vTaskDelay(500UL);
	uart_abortrcv_interface(SCM_UART);
	vTaskDelay(500);
	uart_set_baudrate_interface(SCM_UART, 921600);
	vTaskDelay(500);
	uart_receive_interface(SCM_UART, scm_uart_user_buffer, 1024);
	vTaskDelay(500);

	Debug_Printf(PRINT_LEVEL_LOG,"\n*****do mux init...\r\n");
	//配mux
	open_mux();
	set_dlc0_statues();
	connect_DLC1();
	connect_DLC2();
	connect_DLC3();
	connect_DLC9();
	vTaskDelay(500UL);
	tt_rst_flag = 0;//重启结束的信号量
	UihFrameCreate("AT^PCMMODE=1,0,1,2,0,0,0\r\n", sizeof("AT^PCMMODE=1,0,1,2,0,0,0\r\n"));
//	vTaskDelay(2000UL);
	vTaskDelay(500UL);
//	if(GetSboxStatus(SBOX_ST_BTCONNECT)==1)
//	{
//		UihFrameCreate("AT+CFUN=1\r\n", sizeof("AT+CFUN=1\r\n"));vTaskDelay(500UL);
//		UihFrameCreate("AT^VOICEMODE=1\r\n", sizeof("AT^VOICEMODE=1\r\n"));vTaskDelay(500UL);
//	}
	UihFrameCreate("AT^USIMTYPE=1\r\n", sizeof("AT^USIMTYPE=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^DSCI=1\r\n", sizeof("AT^DSCI=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT+CNMI=1,2,2,1,1\r\n", sizeof("AT+CNMI=1,2,2,1,1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT+CREG=1\r\n", sizeof("AT+CREG=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^CSQ=1\r\n", sizeof("AT^CSQ=1\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^DRXENABLE=0\r\n", sizeof("AT^DRXENABLE=0\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT^DETACH=0\r\n", sizeof("AT^DETACH=0\r\n"));vTaskDelay(500UL);
	vTaskDelay(500UL);
//	UihFrameCreate("AT+CCID\r\n", sizeof("AT+CCID\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT+CGMR\r\n", sizeof("AT+CGMR\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT+CIMI\r\n", sizeof("AT+CIMI\r\n"));vTaskDelay(500UL);
	UihFrameCreate("AT+CGSN\r\n", sizeof("AT+CGSN\r\n"));vTaskDelay(500UL);
//	UihFrameCreate("AT^HVER\r\n", sizeof("AT^HVER\r\n"));vTaskDelay(500UL);
	Debug_Printf(PRINT_LEVEL_LOG,"\n*****tt rst end!\r\n");
	ttMoudleState = TT_MOUDLE_ST_OK;
	if(scm_init_success == 1){
	SCM_START_FLAGE=1;
	}
	if(1 == cfun_ste_flag)
	{
		cfun_ste_flag = 0;
		UihFrameCreate("AT+CFUN=1\r\n", sizeof("AT+CFUN=1\r\n"));vTaskDelay(500UL);
	}
	xTimerStart(atTimer, 0);//重启后恢复定时器

	if(1 == gMsdEcallState)
	{
		restore_ecall();
	}
#endif
}

void scm_databuffer_rst()
{
	scm_initQueue(&scmdataqueuq);  //初始化巨大的接收缓存 buff
}
uint8_t isscmdataover()
{
	if(scmdataqueuq.count==0)
	{
		return 0;
	}
	else
	{
		return 1;
	}
}

/*
 * PamBuffer.bat_param_mon
 * ecall补发状态---用于异常重启时再次开启ECALL
 * A5---本轮上电周期触发ECALL,但未结束（未收到挂断操作）
 * A6---本轮上电周期触发ECALL,因卡未激活导致失败
 * 00---本轮上电周期触发ECALL成功
 */
void ecall_reissue_status()
{
	if((0 == gMsdEcallLastState) && (1 == gMsdEcallState))
	{
		/*
		 * 本次ECALL正在触发，触发状态写入到flash
		 */
		Debug_Printf(PRINT_LEVEL_LOG,"\nECALL triggers the start of recording.\r\n");
		PamBuffer.bat_param_mon = 0xA5;
		write_param();

	}
	else if((1 == gMsdEcallLastState) && (0 == gMsdEcallState) && (ecallState == ECALL_ST_OK) && (PamBuffer.bat_param_mon != 0x00))
	{
		/*
		 * 本次ECALL成功触发，成功状态写入到flash
		 * 0 == gMsdEcallState 和ecallState == ECALL_ST_OK 需要满足正常通话后的挂断，否则异常挂断（未响铃接通）导致下次终端异常重启无法注网接听回拨
		 */
		Debug_Printf(PRINT_LEVEL_LOG,"\nECALL triggers end recording.\r\n");
		PamBuffer.bat_param_mon = 0x00;
		write_param();
	}

	gMsdEcallLastState = gMsdEcallState;
}

uint8_t xtimer_flag = 1;
uint8_t tt_moudle_ota = 0;
uint8_t bt_moudle_ota = 0;
void SCM300B_Task(void* pvParameters)//uart5
{
	PowerCtrlX(HM1310_UART_EN,1);
    scm_cmd_queue_init();
    TT_init();
    scm_uart_init();
    scm_initQueue(&scmdataqueuq);  //初始化巨大的接收缓存 buff


    Debug_Printf(PRINT_LEVEL_LOG,"SCM300B_Task running. task name:%s\r\n",pcTaskGetName(NULL));


    while (1)
    {
    	uint8_t cmd[1024]= {0};
    	if(xQueueReceive(SAM_UART4_CmdQueue, cmd, 1))
    	{
    		Debug_Printf(PRINT_LEVEL_LOG,"%s\n",cmd);
    	}
		scm_cmd_queue_asnsy();
    	vTaskDelay(10);
    }
}
