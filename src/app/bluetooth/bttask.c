#include "global.h"
#include "ble_protocol.h"
#include <queue.h>

#include "../midware/ble/ble.h"
#include "../midware/cfg/cfg_api.h"
#include "../midware/cfg/cfg_para.h"
#include "../midware/flash/flash.h"
#include "candbc_set.h"

#include "../app/update/uds_did.h"
#include "../app/log/log.h"
#include "../midware/exflash/exflash.h"
#include "../midware/fatfs/ff.h"

#define TT_OTA_SIZE_FLAG        (5*1024*1024) /*5MB,天通ota包大小标杆*/

#define BLE_LOGIN_PWD "K312HVS"
uint8_t ble_login = 0;//维护模式登录验证：0未登录；1已登录
uint8_t ble_sta = 0;//ble连接状态，0未连接，1已连接
uint8_t up1_st = 0;//1表示手动开启了up1
uint8_t up0_flag = 0;//默认未收到
uint8_t L1_flag = 0;//默认未收到

uint8_t OB_state = 0xff;//
uint8_t UP_state = 0xff;//

uint8_t rcv_cmgs = 0;//
uint8_t send_cmgs_error_cnt = 0;//

extern ScmQueue scmdataqueuq;
#include "../app/stcm/mux.h"
#include "../app/stcm/mux_public.h"
#include "timers.h"
#include "../../include/at.h"
extern AT_INFO_T at_info;
extern uint8_t link_select;
extern uint8_t ethSelect;
extern uint8_t callstate;
uint8_t binding_code[6] = {0};//车机绑定码
uint8_t authentication_mode = 0;//是否在验证模式，0表示否；默认否；
uint8_t is_carbt_connected = 0;
uint8_t APP_OTA_TYPE = 0;//手动OTA类型，0不限制（自动模式），1强制OTA BOOT，2强制OTA APP；默认自动；
bool    gEnginnerModeFlag = 0;

uint8_t gReturnEcallToApp = 0;
uint8_t app_test_mode_switch = 0;//默认测试模式关闭
uint8_t ATD_copy[23]={0};
uint8_t ATD_len = 0;
uint8_t app_ATDed = 0;//是否打过电话标志
TaskHandle_t LoginitTask_Handle = NULL;
//extern callback g_callback;
//extern void display(int progress);
extern uint8_t StayInBattery;
extern void module_id_rcvtime_update(unsigned id, uint64_t time64);
extern void bt_power_init();
extern uint8_t gpsuploadnow[24] ;
extern void HTDM1310_CFUN(uint8_t val);
extern scm_databuffer_rst();
extern uint8_t call_end_flag;
extern xQueueHandle que_to_BT,SCM_SMSQueue,que_to_SCM;
extern int BT_status;
char  bt_version[20]={0};
char  bt_name[20]={0};
xQueueHandle BleCmdQueue,APP_to_BT,BT_UPQUE, test_que;
extern int ble_print_flage;
extern uint8_t update_flag;
extern uint32_t bt_update_id;
extern int do_exit;
extern int upgradeConnected;
//uint8_t irqbuf[USB_RESPONSE_MAX_SIZE + 2] = {0};
extern uint8_t mcu_recv;
extern uint8_t ble_uart_recv;
extern TT_MOUDLE_STATE_t ttMoudleState;
uint8_t is_spp_con=0;
uint8_t linkchange_ctrl=0;//链路切换控制限制
extern AT_INFO_T at_info;
uint8_t login_bag_flag=0;//是否收到登录包

//__attribute__ ((section(".my_data1"))) uint8_t app_log_data_buffer[2048];//暂存要发送的log帧
uint32_t log_bag_num = 0;//发送log帧的计数
uint32_t logfile_num = 0; //文件数量
uint32_t seq_num = 0; //文件序号

TimerHandle_t  bt_connect_timer = NULL;
TimerHandle_t  bt_state_timer = NULL;
TimerHandle_t  rcv_cmgs_timer = NULL;
//RQa4b61e4eff64,845083
//  a4b61e4eff64
//uint8_t Carappaddr[12] = {0}; //车机地址，1个  //已经加入系统参数
//uint8_t Whitelist[5][12] = {0};//手机APP设备白名单，暂定5个
//uint8_t Blacklist[2][12] = {0};//手机APP设备黑名单，暂定2个
extern Param_Info PamBuffer;

volatile uint8_t is_unknow_device = 0;//标记是否首次连接的设备
volatile uint8_t req_code_send = 0;//是否要发送一次请求绑定码的标志
volatile uint8_t bt_timer_running = 0;//认证定时器是否在运行
uint8_t btaddr[12] = {0};//当前要连入的设备地址
volatile uint8_t temp1 = 0;//temp
volatile uint8_t temp2 = 0;//temp

volatile uint8_t clear_this_mac = 0;//是否要清除当前连接的mac；0=不操作；1=要发送PL；2=已经发送PL
__attribute__ ((section(".my_data")))  uint8_t logining = 0;//是否正在进行连接认证
volatile uint8_t spp_connet_sta = 0;//当前蓝牙是否连接

volatile int8_t threshold_cfg[8] = {0};//配置阈值功能
uint8_t update_flag_last = 0;

void rcv_cmgs_timeout()
{
	m_printf("\n*rcv_cmgs = 0*\r\n");
	rcv_cmgs = 0;
}
void rcv_cmgs_reset()
{
	xTimerReset(rcv_cmgs_timer, 0);
}

//判断是否属于白名单
uint8_t  iswhite(uint8_t * rcvmac)
{

	for(uint8_t i = 0;i<WHITELISTNUM;i++)
	{
		if(strncmp(rcvmac, &PamBuffer.Whitelist[i][1], 12) == 0)
		{
			return 1; // 1表示属于
		}


	}

	return 0; // 0表示不属于
}
//判断是否属于黑名单
uint8_t  isblack(uint8_t * rcvmac)
{
	uint8_t ret = 0;

	for(uint8_t i = 0;i<BLACKLISTNUM;i++)
	{
		if(strncmp(rcvmac, &PamBuffer.Blacklist[i][1], 12) != 0)
		{
			return 0;//0表示不属于
		}

	}

	return 1;//1表示属于
}
//加入白名单
void  addwhite(uint8_t * rcvmac)
{
	char addr_check = 0;
	if(rcvmac == NULL)return;
	for(char i=0;i<12;i++)
	{
		if (rcvmac[i] != 0)
		{
			addr_check = 1;
		}
	}
	if(addr_check == 0)
	{
		m_printf("bt mac empty;");
		return;
	}

	for (int i = 1; i < WHITELISTNUM; i++)
	{
		memcpy(&PamBuffer.Whitelist[i - 1][1],&PamBuffer.Whitelist[i][1] ,12);
	}
	memcpy(&PamBuffer.Whitelist[WHITELISTNUM - 1][1],rcvmac ,12);
#if 0
	printf("Saved string: %s\n", new_string);
	for(uint8_t i = 0;i<WHITELISTNUM;i++)
	{
		if( PamBuffer.Whitelist[i][0]  == 0)
		{
			PamBuffer.Whitelist[i][0] = i+1;//标记序号
			memcpy(&PamBuffer.Whitelist[i][1],rcvmac ,12);
			m_printf("\naddwhite!!\r\n");
			return ;
		}
	}
	uint8_t mix_num = PamBuffer.Whitelist[0][0];
	uint8_t mix_index = 0;
	for(uint8_t i = 0;i<WHITELISTNUM;i++)
	{
		if( PamBuffer.Whitelist[i][0] < mix_num)
		{
			mix_num = PamBuffer.Whitelist[i][0];
			mix_index = i;
		}
	}
	PamBuffer.Whitelist[mix_index][0] += 5; //标记序号更新
	memcpy(&PamBuffer.Whitelist[mix_index][1],rcvmac ,12);

	//循环
	mix_index = 0;
	for(uint8_t i = 0;i<WHITELISTNUM;i++)
	{
		if(PamBuffer.Whitelist[i][0] == 0xff)
		{
			mix_index = 1;
		}
	}
	if(mix_index != 0)
	{
		for(uint8_t i = 0;i<WHITELISTNUM;i++)
		{
			PamBuffer.Whitelist[i][0] = (PamBuffer.Whitelist[i][0] %(0xff-WHITELISTNUM));
		}
	}
#endif
}
//加入黑名单
void  addblack(uint8_t * rcvmac)
{

	for(uint8_t i = 0;i<BLACKLISTNUM;i++)
	{
		if( PamBuffer.Blacklist[i][0]  == 0)
		{
			PamBuffer.Blacklist[i][0] = i+1;//标记序号
			memcpy(&PamBuffer.Blacklist[i][1],rcvmac ,12);
			m_printf("\naddBlacklist!!\r\n");
			return ;
		}
	}
	uint8_t mix_num = PamBuffer.Blacklist[0][0];
	uint8_t mix_index = 0;
	for(uint8_t i = 0;i<BLACKLISTNUM;i++)
	{
		if( PamBuffer.Blacklist[i][0] < mix_num)
		{
			mix_num = PamBuffer.Blacklist[i][0];
			mix_index = i;
		}
	}
	PamBuffer.Blacklist[mix_index][0] += BLACKLISTNUM; //标记序号更新
	memcpy(&PamBuffer.Blacklist[mix_index][1],rcvmac ,12);

	//循环
	mix_index = 0;
	for(uint8_t i = 0;i<BLACKLISTNUM;i++)
	{
		if(PamBuffer.Blacklist[i][0] == 0xff)
		{
			mix_index = 1;
		}
	}
	if(mix_index != 0)
	{
		for(uint8_t i = 0;i<BLACKLISTNUM;i++)
		{
			PamBuffer.Blacklist[i][0] = (PamBuffer.Blacklist[i][0] %(0xff-BLACKLISTNUM));
		}
	}
}

void  LoginitTask()
{
	log_init();
	m_printf("\n\n-->log_init done!!\r\n");
	vTaskDelete(LoginitTask_Handle);

}

void ble_cmd_queue_init(void)
{
  BleCmdQueue = xQueueCreate( 20, BT_BUFFER_LEN );
//  test_que = xQueueCreate( 1, BT_BUFFER_LEN );

}

void ble_protocol_queue_init(void)
{
  APP_to_BT = xQueueCreate( 10, 256 );
}

void ble_update_queue_init(void)
{
//  BT_UPQUE = xQueueCreate( 10, 256 );
  BT_UPQUE = xQueueCreate( 10, (USB_RESPONSE_MAX_SIZE + 2) );
}

/*****************************************************************************
 *Function   :       bt_get_info
 *Description:       打印蓝牙名称和版本号
 * @param[in] version   存储版本号的字符串
 * @param[in] name    存储蓝牙名称的字符串
 * @return
 *****************************************************************************/
void bt_get_info(char* version,char* name)
{

  strcpy(version,bt_version);
  strcpy(name,bt_name);

}

/*****************************************************************************
 *Function   :       printf_bt_info
 *Description:       打印蓝牙名称和版本号
 *****************************************************************************/
void printf_bt_info()
{
  Debug_Printf(PRINT_LEVEL_LOG,"BT version :%s \r\n", bt_version);
  Debug_Printf(PRINT_LEVEL_LOG,"BT name :%s \r\n", bt_name);
}
/*****************************************************************************
 *Function   :       BT_SCM_CALL
 *Description:       蓝牙-车机通信，拨打电话
 **************************************************************************/
void BT_SCM_CALL(msg_heard SCM_STATUS)
{
  char cmd[256] = {0};
  sprintf(cmd,"AT#CI%s\r\n",SCM_STATUS.data);
  BT_UART_SEND(cmd, strlen(cmd));
}
/*****************************************************************************
 *Function   :       BT_mail
 *Description:       蓝牙-车机通信，发短信
 **************************************************************************/
//extern  char sms_msg[170], phone_num[12], send_sms_at[50];
//void BT_send_sms(uint8_t *cmd)
//{
//  char *p_SCM = NULL;
//  static uint8_t mail_pack_num = 0;
//  BT_MAIL mail;
//  memset(&mail,0,sizeof(BT_MAIL));
//
//  //sscanf(cmd, "MS%[^,],%[^,],%[^,],%[^,],%s",&mail.type, mail.phone, mail.time, &mail.pack_num, mail.data);
//  memcpy(mail.data, cmd, strlen(sms_msg));
//  memcpy(mail.phone, phone_num, strlen(phone_num));
////  memcpy(mail.phone, phone_num, strlen(phone_num));
////  memcpy(mail.phone, phone_num, strlen(phone_num));
////  memcpy(mail.phone, phone_num, strlen(phone_num));
//
//  xQueueSend(send_sms_que, &mail,1);
//  msg_heard  recvmsg;
//  recvmsg.type=SMS;
//  xQueueSend(que_to_SCM, &recvmsg,1);
//}
/*****************************************************************************
 *Function   :       bt_connect_device
 *Description:       根据传入的MAC地址连接蓝牙设备
 *Notes      :
 * @param[in] mac   连接设备的MAC地址
 * @return
 *************************************************************************/
void bt_connect_device(char* mac)
{
  char temp[20]={0};

    sprintf(temp,"AT#CC%s",mac);//取后11字符
    BT_UART_SEND(temp,strlen(temp));
}
/*****************************************************************************
 *Function   :       bt_version_update
 *Description:       进入蓝牙版本升级模式

 *************************************************************************/
void bt_version_update()
{

  BT_UART_SEND("AT#UP1",strlen("AT#UP1"));
}
/*****************************************************************************
 *Function   :       set_BT_name
 *Description:       根据VIN码设置蓝牙名称
 *************************************************************************/
void set_BT_name()
{
  char temp[20]={0};
  if(strlen(PamBuffer.config_param.vin))
  {
    sprintf(temp,"AT#MMZEEKR%s\r\n",PamBuffer.config_param.vin+6);//取后11字符
    BT_UART_SEND(temp,strlen(temp));
  }
  else
  {
	  BT_UART_SEND("AT#MMINTEST\r\n",strlen("AT#MMINTEST\r\n"));
	  
  }
}

LOG_querry_response_t log_querry_response;
extern void sys_reset(void);
extern BLE_ota_request_t ota_data;
extern char filenamelist[205][18];//系统当前日志文件名列表
extern uint32_t flash_addr;//写flash
extern xQueueHandle que_to_ECALL;//sos用
extern void MyDLCUihFrameCreate(unsigned char *pBuffer, unsigned short usBufferLen, uint8_t dlc, uint8_t uart_id);
extern short sbox_status[SBOX_ST_MAX];//给0x34用
uint8_t recv_uds_data[4096]; //APP升级用，作为OTA数据包缓存区
uint32_t res_index = 0; //OTA数据包缓存区数组index
extern uint8_t mcu_recv;
uint8_t big_bag_rcv=0;//文件分包开始接收标志
uint8_t big_bag_get=0;//一个分包接收完成标志
uint32_t bagsize = 1043;//单包文件大小，debug用
extern uint8_t g_filecache[1024] ;
extern int write_updateflash(uint8_t *pBuffer, unsigned int addr, unsigned int size);
extern int read_updateflash(uint8_t* pBuffer, unsigned int addr, unsigned int size);
extern bool   EcuResetFlag ;
extern uint8_t callstate;

static char filepath[18];
uint8_t match_failed_cnt = 0;//手机绑定码匹配失败次数
typedef struct APP_protocol
{
    //帧头
    uint8_t  cmd;
    //内容
    uint8_t  data[100 - 4 - 1 - 4];//最大接收长度
    //帧尾
    uint32_t crc32;
}APP_protocol_t;
//入参，去掉S P之外的
uint8_t dlc10_rcv(uint8_t *receive_data)
{
	uint8_t ret=0;
	uint8_t cmd=0;//存交互中接收数据的cmd
	uint32_t spplen;  //sp len字段
	char str[3] = {0};
	str[0] = receive_data[0];
	str[1] = receive_data[1];
	str[2] = receive_data[2];   //蓝牙sp包的len字段
	char *endptr = NULL;
	spplen = strtol(str,&endptr,16);

#if 01 //debug
	 if(ble_print_flage==2){
	Debug_Printf(PRINT_LEVEL_LOG,"\n***DLC10_rcv[len%d]:\n", spplen);
	for(int i=0;i<spplen;i++)
	{
		{
			Debug_Printf(PRINT_LEVEL_LOG,"%02x ",receive_data[4+i]);
		}
	}
	Debug_Printf(PRINT_LEVEL_LOG,"\n\n", spplen);
	 }
#endif

	//APP升级数据
	if(big_bag_rcv==1)
	{
		memcpy(&recv_uds_data[res_index],&receive_data[4],spplen);
		res_index  += spplen;
		if(res_index < bagsize)
		{
			big_bag_get = 0;
		}
		else
		{
			big_bag_get = 1;
			big_bag_rcv = 0;
			
//			cmd = 0x14;
			cmd = recv_uds_data[4];

//			Debug_Printf(PRINT_LEVEL_LOG,"\n\n***bigbag_rcv[len%d]:\n", res_index);
//			for(int i=0;i<res_index;i++)
//			{
//				{
//					Debug_Printf(PRINT_LEVEL_LOG,"%02x ",recv_uds_data[i]);
//				}
//			}

			res_index = 0;
		}
	}
	else
	{
		cmd=receive_data[8];
	}
//	APP_protocol_t app_data;
	//判断是否自定义通道 -lsj
//	if((receive_data[4]==0xf9) && ((receive_data[5]>>2) == 10))
	if(((receive_data[4]==0xf9) && ((receive_data[5]>>2) == 10)) || (mcu_recv==1))
	{

		switch(cmd)
		{
			case 0x06:
			{
				if(0x01 == receive_data[9])//字段1// 0x01 请求导出
				{
					uint8_t seqend[41] = {0};
					seqend[0] = 0x07;
					seqend[1] = 0x01;

				    unsigned int tmp_len = 17;

					uint8_t tmpiccid[30] = {0};
					uint8_t tmpvin[30] = {0};
				    cfg_get_para(CFG_ITEM_VIN, tmpvin, &tmp_len);
				    memcpy(&seqend[2], tmpvin, 17);

				    tmp_len = 25;
				    cfg_get_para(CFG_ITEM_ICCID, tmpiccid, &tmp_len);
				    memcpy(&seqend[19], tmpiccid, 20);

				    MyDLCUihFrameCreate(seqend, 41,10,1);
				}
				else
				{
					uint8_t seqend[6]={0x07,0x02,0x02,0x02,0,0};//心跳响应
					MyDLCUihFrameCreate(seqend, 6,10,1);
				}
				break;
			}
			case 0x37: /*日志列表上传*/
			{
				uint8_t seq[2+40+4] = {0};//根据协议文档
				uint8_t file_num = 0;

				seq[0]=0x38;
				seq[1]=0x01;

				file_num = get_filenum();//当前文件数

				FILINFO info;
				for(int i = 0;i<file_num;i++)
				{
					f_stat(filenamelist[i+1], &info);

					uint32_t year,month,day;
					uint8_t hour,min,sec;
					year = ((info.fdate&0b1111111000000000) >> 9) + 1980;
					month = (info.fdate&0b111100000) >> 5;
					day = info.fdate&0b11111;

					hour = (info.ftime&0b1111100000000000) >> 11;
					min = (info.ftime&0b11111100000) >> 5;
					sec = (info.ftime&0b11111) << 1;

					snprintf(&seq[2], 40, "%s,%d-%d-%d %d:%d:%d\r\n", filenamelist[i+1],year,month,day,hour,min,sec);

	//					BT_UART_SEND(seq, sizeof(seq));//直接发给蓝牙

					MyDLCUihFrameCreate(seq, 46,10,1);
				}
				uint8_t seqend[6]={0x38,0x02,0,0,0,0};
	//				BT_UART_SEND(seqend, 4);
				Debug_Printf(PRINT_LEVEL_LOG,"!!do 0x 37!! \n\n\n");
				MyDLCUihFrameCreate(seqend, 6,10,1);
				break;
			}
//#if 0
			case 0x01: //CMD 0x01：日志导出查询（从->主）

				if(0x01 == receive_data[9])//字段1// 0x01 请求导出
				{

					FRESULT res;
					UINT   br;
					uint32_t logfilesize = 0;//日志文件大小

					logfile_num = getIntBy4Bytes(&receive_data[10]);
					seq_num = getIntBy4Bytes(&receive_data[14]);
					m_printf("\n***logfile_num:%d seq_num:%d\r\n",logfile_num,seq_num);
					if(seq_num == 1)
					{
						res = f_sync(&fp);//同步当前缓存以专心上传文件
						if(res)
						{
							m_printf("f_sync    res = %d\r\n", res);
						}

						log_close();
					}
					else
					{
						res = f_close(&fp);
						if(res)
						{
							m_printf("f_close    res = %d\r\n", res);
						}
					}
					snprintf(filepath,18,"%s",(char const*)(&receive_data[19]));//字段2 文件名
					m_printf("\n***filepath:%s\r\n",filepath);


					res = f_open(&fp, filepath, FA_READ|FA_OPEN_EXISTING);
					if(res)
					{
						m_printf("f_open    res = %d\r\n", res);
						m_printf("false file path\r\n", res);
						return -1;
					}
					logfilesize = f_size(&fp);

//					memset(recv_uds_data,0,4096);//用之前清
//					res = f_read(&fp, recv_uds_data, logfilesize, &br);//先把文件读出来
//					if(res)
//					{
//						m_printf("f_read    res = %d\r\n", res);
//					}
//					m_printf("\n***file data:%s \r\n", recv_uds_data);

					uint8_t log[12] = {0};//发响应报文
					log_querry_response.log_size   = logfilesize;
					log_querry_response.bag_len    = 1024;
					uint8_t log_bagnum = 0;
					if(log_querry_response.log_size % log_querry_response.bag_len == 0)
					{
						log_bagnum = log_querry_response.log_size / log_querry_response.bag_len;
					}
					else
					{
						log_bagnum = log_querry_response.log_size / log_querry_response.bag_len +1; //0+1
					}
					log_querry_response.log_bagnum = log_bagnum;

					log[0] = (log_querry_response.log_size >> 24) & 0xff ;
					log[1] = (log_querry_response.log_size >> 16) & 0xff ;
					log[2] = (log_querry_response.log_size >> 8) & 0xff ;
					log[3] = log_querry_response.log_size & 0xff ;
					log[4] = (log_querry_response.log_bagnum >> 24) & 0xff ;
					log[5] = (log_querry_response.log_bagnum >> 16) & 0xff ;
					log[6] = (log_querry_response.log_bagnum >> 8) & 0xff ;
					log[7] = log_querry_response.log_bagnum & 0xff ;
					log[8] = (log_querry_response.bag_len >> 24) & 0xff ;
					log[9] = (log_querry_response.bag_len >> 16) & 0xff ;
					log[10] = (log_querry_response.bag_len >> 8) & 0xff ;
					log[11] = log_querry_response.bag_len & 0xff ;

					uint8_t responsefream[17] = {0};
					responsefream[0] = 0x02;
					memcpy(&responsefream[1] , log ,12);
					responsefream[13] = 0x00;
					responsefream[14] = 0x00;
					responsefream[15] = 0x00;
					responsefream[16] = 0x00;
					MyDLCUihFrameCreate(responsefream , 17,10,1);
					Debug_Printf(PRINT_LEVEL_LOG,"!!do 0x 01!! \n\n\n");



//					if(logfile_num == seq_num)
//					{
//						m_printf("\n***log file upload end!***\r\n");
//						log_init();//最后一个文件读完，结束读文件状态，恢复到之前
////						xTaskCreate(LoginitTask, "LoginitTask", configMINIMAL_STACK_SIZE * 2, NULL,(tskIDLE_PRIORITY + 2), &LoginitTask_Handle);
//						vTaskDelay(1000UL);
//					}
				}
//				else if(0x02 == ble_data.data[0]) //0x02清除
//				{
//					fatfs_reinit();
//					log_querry_response.log_size = 0; //清除ok
//					ble_protocol_send(log_querry_response.log, sizeof(log_querry_response), 0x02);
//				}

//				uint32_t logfile_num = 0; //文件数量
//				uint32_t seq_num = 0; //文件序号
//				logfile_num = getIntBy4Bytes(&receive_data[10]);
//				seq_num = getIntBy4Bytes(&receive_data[14]);
//				m_printf("\n***logfile_num:%d seq_num:%d\r\n",logfile_num,seq_num);
//				if(logfile_num == seq_num)
//				{
//					m_printf("\n***log file upload end!***\r\n");
//					log_init();//最后一个文件读完，结束读文件状态，恢复到之前
//					m_printf("\n-->log_init done!!\r\n");
//				}

				break;

			case 0x03://APP响应，APP准备接收日志文件
				if(0x01 == receive_data[9])
				{
					uint32_t logbagsize = 0;//本帧data len
					if(log_querry_response.log_bagnum>1)
					{
						logbagsize = log_querry_response.bag_len;
					}
					else
					{
						logbagsize = log_querry_response.log_size;
					}

//					FRESULT res;
//					char path[20] = {0};
//					uint8_t send_log_data[133];
//					memset(log_data,0,4096);//初始化发送文件缓存
//
//					log_querry_response.log_bagnum = 32;
//
//					memcpy(path,&ble_data.data[1],ble_data.len - 12);

//					app_log_data_buffer[0] = 0x04;
					memset(recv_uds_data,0,2048);
					recv_uds_data[0] = 0x04;

					log_bag_num++;
					recv_uds_data[1] = (log_bag_num >> 24) & 0xff ;
					recv_uds_data[2] = (log_bag_num >> 16) & 0xff ;
					recv_uds_data[3] = (log_bag_num >> 8) & 0xff ;
					recv_uds_data[4] = log_bag_num & 0xff ;

					recv_uds_data[5] = (logbagsize >> 24) & 0xff ;//本包长度
					recv_uds_data[6] = (logbagsize >> 16) & 0xff ;
					recv_uds_data[7] = (logbagsize >> 8) & 0xff ;
					recv_uds_data[8] = logbagsize & 0xff ;

					FRESULT res;
					UINT   br;
					res = f_read(&fp, &recv_uds_data[9], logbagsize, &br);//先把文件读出来
					m_printf("f_read %d    res = %d \r\n", logbagsize,res);
					if(res)
					{
						m_printf("f_read    res = %d\r\n", res);
					}
//					memcpy(&recv_uds_data[9], recv_uds_data, log_querry_response.bag_len);

					recv_uds_data[logbagsize+9] = 0;
					recv_uds_data[logbagsize+10] = 0;
					recv_uds_data[logbagsize+11] = 0;
					recv_uds_data[logbagsize+12] = 0;

					MyDLCUihFrameCreate(recv_uds_data, (logbagsize+13),10,1);
					Debug_Printf(PRINT_LEVEL_LOG,"!!do 0x 03!! \n\n\n");
					if(log_querry_response.log_bagnum <= 1)
					{
						if(logfile_num == seq_num)
						{
							m_printf("\n***log file upload end!***\r\n");
							log_init();//最后一个文件读完，结束读文件状态，恢复到之前
							vTaskDelay(1000UL);
						}
					}
//					app_log_data_buffer[len+11] = (crc_temp >> 8) & 0xff;
//					app_log_data_buffer[len+12] = crc_temp & 0xff;

//					send_log_data[0] = (log_bag_num >> 24) & 0xff ;
//					send_log_data[1] = (log_bag_num >> 16) & 0xff ;
//					send_log_data[2] = (log_bag_num >> 8) & 0xff ;
//					send_log_data[3] = log_bag_num & 0xff ;
//
//					send_log_data[4] = LOGBAGSIZE;
//
//					memcpy(&send_log_data[5],log_data,LOGBAGSIZE);
//
//					ble_protocol_send(send_log_data, sizeof(send_log_data), 0x04);
				}
				else if(0x02 == receive_data[9])//APP收0x02帧失败
				{
					Debug_Printf(PRINT_LEVEL_LOG,"-------------> ble protocol log message rcv error\r\n");
					memset(log_querry_response.log,0,sizeof(log_querry_response));
//					memset(log_data,0,sizeof(log_data));
					log_bag_num = 0;
				}
				break;

			case 0x05://日志包响应
				if(0x01 == receive_data[9])//字段1
				{

//					uint8_t send_log_data[133];
//					send_log_data[4] = LOGBAGSIZE;
					uint32_t logbagsize = 0;//本帧data len
					if(log_querry_response.log_bagnum>1)
					{
						logbagsize = log_querry_response.bag_len;
					}
					else
					{
						logbagsize = log_querry_response.log_size;
					}


					log_bag_num = getIntBy4Bytes(&receive_data[10]);//字段2
					if(log_bag_num >=  log_querry_response.log_bagnum)//分包总数
					{
						memset(log_querry_response.log,0,sizeof(log_querry_response));
//						memset(log_data,0,sizeof(log_data));
						log_bag_num = 0;
						break;
					}
					else
					{
//						memcpy(&app_log_data_buffer[9],&recv_uds_data[log_bag_num * log_querry_response.bag_len],log_querry_response.bag_len);
					}

					memset(recv_uds_data,0,2048);
					recv_uds_data[0] = 0x04;
					FRESULT res;
					UINT   br;
					res = f_read(&fp, &recv_uds_data[9], logbagsize, &br);//先把文件读出来
					m_printf("f_read %d    res = %d \r\n", logbagsize,res);
					if(res)
					{
						m_printf("f_read    res = %d\r\n", res);
					}
					log_bag_num++;
//					Debug_Printf(PRINT_LEVEL_LOG,"-------------> ble protocol log bag num = %d\r\n",log_bag_num);
					recv_uds_data[1] = (log_bag_num >> 24) & 0xff ;
					recv_uds_data[2] = (log_bag_num >> 16) & 0xff ;
					recv_uds_data[3] = (log_bag_num >> 8) & 0xff ;
					recv_uds_data[4] = log_bag_num & 0xff ;

					if(log_bag_num >= log_querry_response.log_bagnum )
					{
						logbagsize = log_querry_response.log_size - log_querry_response.bag_len * (log_querry_response.log_bagnum - 1);
					}

					recv_uds_data[5] = (logbagsize >> 24) & 0xff ;//本包长度
					recv_uds_data[6] = (logbagsize >> 16) & 0xff ;
					recv_uds_data[7] = (logbagsize >> 8) & 0xff ;
					recv_uds_data[8] = logbagsize & 0xff ;

					recv_uds_data[logbagsize+9] = 0;
					recv_uds_data[logbagsize+10] = 0;
					recv_uds_data[logbagsize+11] = 0;
					recv_uds_data[logbagsize+12] = 0;
					MyDLCUihFrameCreate(recv_uds_data, (logbagsize+13),10,1);
					if(log_querry_response.log_bagnum == log_bag_num)
					{
						if(logfile_num == seq_num)
						{
							m_printf("\n***log file upload end!***\r\n");
							log_init();//最后一个文件读完，结束读文件状态，恢复到之前
							vTaskDelay(1000UL);
						}
					}
//					send_log_data[0] = (log_bag_num >> 24) & 0xff ;
//					send_log_data[1] = (log_bag_num >> 16) & 0xff ;
//					send_log_data[2] = (log_bag_num >> 8) & 0xff ;
//					send_log_data[3] = log_bag_num & 0xff ;
//
//					ble_protocol_send(send_log_data, sizeof(send_log_data), 0x04);
				}
				else if(0x02 == receive_data[9])
				{
					//失败
					memset(log_querry_response.log,0,sizeof(log_querry_response));
//					memset(log_data,0,sizeof(log_data));
					log_bag_num = 0;
				}
				break;

			case 0x12://蓝牙OTA操作请求
			{

				mcu_recv = 1;//标志进入OTA模式
				//本次升级相关管理信息存到全局变量ota_data中；
				ota_data.type = receive_data[9]; //ota类型
				Debug_Printf(PRINT_LEVEL_LOG,"\nfield-1:%02x\n", ota_data.type);
				ota_data.ver[0] = receive_data[10];
				ota_data.ver[1] = receive_data[11];
				ota_data.ver[2] = receive_data[12];
				ota_data.ver[3] = receive_data[13];
				Debug_Printf(PRINT_LEVEL_LOG,"\nfield-2:%02x %02x %02x %02x\n", ota_data.ver[0],ota_data.ver[1],ota_data.ver[2],ota_data.ver[3]);

				ota_data.size = getIntBy4Bytes(&receive_data[14]); //字段3-升级文件总大小
				Debug_Printf(PRINT_LEVEL_LOG,"\nfield-3[%d]:%02x %02x %02x %02x\n",ota_data.size, receive_data[14],receive_data[15],receive_data[16],receive_data[17]);

				ota_data.len = getIntBy4Bytes(&receive_data[18]);  //字段4-分包每包大小
				Debug_Printf(PRINT_LEVEL_LOG,"\nfield-4:%02x\n", ota_data.len);

				ota_data.bagnum = getIntBy4Bytes(&receive_data[22]); //分包后总包数
				Debug_Printf(PRINT_LEVEL_LOG,"\nfield-5[%d]:%02x %02x %02x %02x\n", ota_data.bagnum,receive_data[22],receive_data[23],receive_data[24],receive_data[25]);

				uint8_t data[6] = {0};
//				getVersion(&(data[1]));
/*
				if((data[1] == ota_data.ver[0]) && (data[2] == ota_data.ver[1]) && (data[3] == ota_data.ver[2]) && data[4] == ota_data.ver[3])
				{
					data[0] = 0x02;
					ble_protocol_send(data, sizeof(data), 0x13);
					memset(&ota_data,0,sizeof(ota_data));
					break;
				}
*/
				data[1] = 0x01;//字段1
//				ble_protocol_send(data, sizeof(data), 0x13);//0x13 升级请求的响应
				data[0] = 0x13;//cmd
				MyDLCUihFrameCreate(data, sizeof(data),10,1);

				if(APP_OTA_TYPE == 1)
				{
					ota_data.type = 4;
				}
				else if(APP_OTA_TYPE == 2)
				{
					ota_data.type = 2;
				}
				else
				{
					uint32_t ota_bin_size = PamBuffer.Blacklist[0][0]*100*1024;
//					if(ota_bin_size == 0)//参数检查
					if(PamBuffer.Blacklist[0][0] !=5)//参数检查
					{
						Debug_Printf(PRINT_LEVEL_LOG,"\nOTA ERROR:size have not set!\r\n");
						mcu_recv = 0;//退出ota
						big_bag_rcv = 0;
						return;
					}
					Debug_Printf(PRINT_LEVEL_LOG,"\nOTA size limit:%d-%d;\r\n",ota_data.size, ota_bin_size);
					if(ota_data.size > ota_bin_size)//大于认为是mcu-app
					{
						if(ota_data.size < TT_OTA_SIZE_FLAG)
						{
							Debug_Printf(PRINT_LEVEL_LOG,"\nOTA size to app\r\n");
							ota_data.type = 2;
						}
						else/*大于天通size标杆*/
						{
							Debug_Printf(PRINT_LEVEL_LOG,"\nOTA size to TT\r\n");
							ota_data.type = 3;
						}
					}
					else
					{
						Debug_Printf(PRINT_LEVEL_LOG,"\nOTA size to boot\r\n");
						ota_data.type = 4;
					}
					Debug_Printf(PRINT_LEVEL_LOG,"\nOTA type%d\r\n",ota_data.type);
				}
				if(0x01 == ota_data.type)//蓝牙升级文件接收
				{
//					flash_addr = BT_FLASH_BASE;
//					PamBuffer.sys_param.ble_update_size = 0;
//					write_workflash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE,sizeof(Param_Info));
//					mcu_recv = 1;
				}
				else if(0x02 == ota_data.type)//mcu升级文件接收
				{
					flash_addr = CODE_FLASH_BASE;
					mcu_recv = 1;

					big_bag_rcv = 1;
				}
				else if(0x03 == ota_data.type)//模组升级文件接收
				{
					flash_addr = SCM_FLASH_BASE;
					mcu_recv = 1;

					big_bag_rcv = 1;
				}
				else if(0x04 == ota_data.type)//boot升级文件接收
				{
					flash_addr = BOOT_FLASH_BASE;
					mcu_recv = 1;
					big_bag_rcv = 1;
				}
				else
				{
					break;
				}
				break;

			}
			case 0x14://0x14 接收来自APP的包
			{

//				Debug_Printf(PRINT_LEVEL_LOG,"\n***do 0x14：\n");
				uint32_t bagnum = 0; //字段1-帧序号
				uint32_t len = 0; //字段2-本包长度
				uint8_t response[10] = {0};//响应帧数据
				uint8_t response_state=0;//1成功，2crc失败，3len错误，4mem不足；

				//crc处理
				uint16_t crc32_rcv,crc32_local;
				crc32_rcv = recv_uds_data[ota_data.len +19 -3] + (recv_uds_data[ota_data.len +19- 4] << 8);
				crc32_local = GetCRC16(&recv_uds_data[4],ota_data.len+9);
//				Debug_Printf(PRINT_LEVEL_LOG," crc32 seccuss = 0x%x 0x%x\r\n",crc32_rcv,crc32_local);
				if(crc32_rcv != crc32_local)
				{
					Debug_Printf(PRINT_LEVEL_LOG,"receive data packet crc32 error = 0x%x 0x%x\r\n",crc32_rcv,crc32_local);
								ble_uart_recv = 0;
								big_bag_rcv = 0;
								mcu_recv = 0;
					return;
				}

				bagnum = getIntBy4Bytes(&recv_uds_data[5]);//字段1-帧序号

				m_printf("\n*** OTA bagnum：%d\n",bagnum);

				len = getIntBy4Bytes(&recv_uds_data[9]);
//				Debug_Printf(PRINT_LEVEL_LOG,"\n*** len：   %d\n",len);

//				flash_addr=CODE_FLASH_BASE;
				if(SpiFlash_bankcheck(flash_addr) == 1) //擦flash
				{
					if(clear_uds_workflash(flash_addr) == 1)
					{
						Debug_Printf(PRINT_LEVEL_LOG, "clear flash error, address = %x\r\n", flash_addr);
					}
				}
#if 0 //debug 打印要写flash的
				Debug_Printf(PRINT_LEVEL_LOG,"\n\n**!!!!!!!!!!!!!!!*writedata!!:\n");
				for(int i=0;i<1024;i++)
				{
					{
						Debug_Printf(PRINT_LEVEL_LOG,"%02x ",recv_uds_data[i+13]);
					}
				}
#endif
				if (write_updateflash(&recv_uds_data[13], flash_addr, 1024) == 1) //写flash
				{
//					uint32_t myaddr = flash_addr;
#if 0 //debug 读刚写的东西
					memset(g_filecache,0,1024);//清缓存
					read_updateflash(g_filecache, flash_addr, 1024);
					Debug_Printf(PRINT_LEVEL_LOG,"\n\n***read_flash:\n");
					for(int i=0;i<1024;i++)
					{
						{
							Debug_Printf(PRINT_LEVEL_LOG,"%02x ",g_filecache[i]);
						}
					}
#endif


					flash_addr += 1024;

					response[0] = 0x15;//cmd
					response[1] = 0x01;//state
					memcpy(&response[2],&recv_uds_data[5],4);
					MyDLCUihFrameCreate(response, sizeof(response), 10,1); //收包的应答 0x15 0x01
					m_printf("OTA response done!\r\n");

					big_bag_rcv = 1;//处理完毕，准备接收下一包
					memset(recv_uds_data,0,4096);//清缓存
				}//写flash完成

				if(bagnum == ota_data.bagnum )//接收完毕
				{
					m_log("bt ota down(type-%d)",ota_data.type);
					mcu_recv = 0;
					big_bag_rcv = 0;
					response[0] = 0x16;//cmd
					response[1] = 0x01;//state
					memcpy(&response[2],&recv_uds_data[5],4);
					MyDLCUihFrameCreate(response, sizeof(response), 10,1); //
					m_printf("*************OTA receive file ok!!*************\r\n");
#if 1
					uint8_t s_ver[8] = {0};
					read_updateflash(s_ver, BOOT_VERSION_S_VER_BASE, 5);//"JIETU V0.00"
					m_printf("bin_boot_ver read back:%s\r\n",s_ver);
					if(0x02 == ota_data.type)//升MCU_APP
					{
//						if(memcmp(s_ver, "JIETU", strlen("JIETU")) == 0)
//						{
//							m_printf("OTA bin is inconsistent with ota_type!\r\n");
//							break;
//						}
//						else
//						{
//							m_printf("OTA bin check success!\r\n");
//						}
						PamBuffer.sys_param.bootparam = 0xAA55AA01;
						PamBuffer.Appvalid = 0x01;   //APP升级后改为 03; 01是有效; 00是无效;02是升级中
						PamBuffer.AppFileSize = ((bagnum-1)*1024+len);

					 write_param();
					 sys_sleep_ms(1000);
						 BackUp_Info BackUp = {0xA5};
					   BackUp_write(&BackUp);
					   STAY_IN_BOOT0_Info data = {0xA5};
						  StayInBoot_write(&data);

						  AUTO_PART_Info AutoPart = {0};

						  AutoPart.info = 0x5AA5;
						AutoPart_write(&AutoPart);

						ReadIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE, sizeof(Param_Info));
						Debug_Printf(PRINT_LEVEL_LOG,"****read back[%X] [%d]****\r\n ",PamBuffer.sys_param.bootparam,PamBuffer.AppFileSize);
//
						Debug_Printf(PRINT_LEVEL_LOG,"****APP -->> BOOT:\r\n****");
						EcuResetFlag = true;
						m_printf("\r\ndo mcu_app update:\r\n");
						break;
					}
					if(0x04 == ota_data.type)//升BOOT
					{
//						if(memcmp(s_ver, "JIETU", strlen("JIETU")) != 0)
//						{
//							m_printf("OTA bin is inconsistent with ota_type!\r\n");
//							break;
//						}
//						else
//						{
//							m_printf("OTA bin check success!\r\n");
//						}
						PamBuffer.BootValid = 0x01;   //APP升级后改为 03; 01是有效; 00是无效;02是升级中
						PamBuffer.BootFileSize = ((bagnum-1)*1024+len);
						write_param();
						sys_sleep_ms(1000);
						m_printf("\r\ndo boot update:\r\n");
						break;
					}
					if(0x03 == ota_data.type)//升天通
					{
						PamBuffer.ScmFileSize = ((bagnum-1)*1024+len);
						m_printf("size:%d\r\n",PamBuffer.ScmFileSize);
						tt_ota_start();
						mcu_recv = 0;
						big_bag_rcv = 0;
						break;
					}
#else
					if(0x01 == ota_data.type)
					{
//						ble_ota_update(flash_addr);
						break;
					}
					else if(0x02 == ota_data.type)
					{
						PamBuffer.AppFileSize = ((bagnum-1)*1024+len);
						Debug_Printf(PRINT_LEVEL_LOG,"****save file size[%d]****\r\n ",PamBuffer.AppFileSize);
						PamBuffer.sys_param.bootparam = 0xAA55AA01;
						write_param();
						sys_sleep_ms(1000);


						ReadIntWorkFlash((uint8_t*)&PamBuffer,PARAM_FLASH_BASE, sizeof(Param_Info));
						Debug_Printf(PRINT_LEVEL_LOG,"****read back[%x] [%d]****\r\n ",PamBuffer.sys_param.bootparam,PamBuffer.AppFileSize);
//
						Debug_Printf(PRINT_LEVEL_LOG,"****APP -->> BOOT:\r\n****");
//						sys_reset();//跳到boot
						EcuResetFlag = true;
						break;
					}
#endif
				}

				break;

			}
			case 0x30: /*定位信息上报*/
			{
//				m_log("gps report!!!");
				uint8_t dataupload[1+1+24+4] = {0};
				dataupload[0] = 0x31;  //cmd
				dataupload[1] = 0x01;  //字段1
				strncpy(&dataupload[2],gpsuploadnow,24);  //字段2
				dataupload[26] = 0x00;  //4字节crc
				dataupload[27] = 0x00;
				dataupload[28] = 0x00;
				dataupload[29] = 0x00;
				MyDLCUihFrameCreate(dataupload, 30,10,1);
				m_printf("\r\nGNSS[%s] report to app_BT!\r\n",&dataupload[2]);
				m_log("\r\nGNSS[%s] report to app_BT!\r\n",&dataupload[2]);
				break;
			}
			case 0x32: /*SOS*/
			{
//				if( (PamBuffer.SinReg == 1) && (PamBuffer.TspReg==1) )
//				{
//				}
//				else
//				{
//						Debug_Printf(PRINT_LEVEL_LOG,"\n no SinReg&TspReg,can not Ecall !!\r\n");
//						break;
//				}

				if(0x01 == receive_data[9])
				{
					uint8_t response[2+20+20+4]= {0};
					unsigned int len = 16;
					uint8_t default_num[20] = {0};
					memset(default_num, 0x20, 20);
					cfg_get_para(CFG_ITEM_SMS_FORWARD_NUM, defalut_sms_phone_number, &len);
					cfg_get_para(CFG_ITEM_CALL_CENTER_NUM, defalut_call_phone_number, &len);
					response[0] = 0x33;
					if(memcmp(default_num, defalut_call_phone_number, 16) == 0)
					{
						/* ecall 无效 */
						response[1] = 0x03;
					}
					else
					{
						response[1] = 0x01;
					}
					memcpy(&response[2], defalut_call_phone_number, 20);
					memcpy(&response[22], defalut_sms_phone_number, 20);

					MyDLCUihFrameCreate(response, (2+20+20+4), 10, 1);
//				strncpy(sosshortmsg,"SOStest",8);
//
//				creat_sms_pdu(sospdu,sosshortmsg,"15586196038");//产生pdu数据
//
//				uint32_t temp=(strlen(sospdu)/2)-1;
//				snprintf(sosdate, 256, "AT+CMGS=%d \r\n%s", temp,sospdu);
//				// SCM_UART_SEND(at->str,strlen((const uint8_t *)at->str));
//				uint8_t end_code[3]={0x1A,0x0D,0x0A};
//				strcat(sosdate,end_code);
////				SCM_UART_SEND(pdu,strlen(pdu));
//				DLC10UihFrameCreate(sosdate,strlen(sosdate),3,0);

				//0927 修改为此处只触发，给将命令和号码传给ecall就完了；
				msg_heard ecall_test = {0};
				ecall_test.type=MANUALECACLL;
				ecall_test.len=0;
				xQueueSend(que_to_ECALL, &ecall_test, 1);
					m_log("bt sos!!!\r\n");
					gReturnEcallToApp |= ECALL_SOS_KEY;
				}
				else if(0x02 == receive_data[9])
				{
					uint8_t response[2+20+20+4]= {0};
					unsigned int len = 16;
					cfg_get_para(CFG_ITEM_SMS_FORWARD_NUM, defalut_sms_phone_number, &len);
					cfg_get_para(CFG_ITEM_CALL_CENTER_NUM, defalut_call_phone_number, &len);
					response[0] = 0x33;
					response[1] = 0x02;
					memcpy(&response[2], defalut_call_phone_number, 20);
					memcpy(&response[22], defalut_sms_phone_number, 20);
					MyDLCUihFrameCreate(response, (2+20+20+4), 10, 1);
				}

				break;
			}
			case 0x34: /*app-sbox接口-配置查询，上报*/
			{
				UpdateSboxStatus(SBOX_ST_SIMACTION, PamBuffer.SinReg);
				UpdateSboxStatus(SBOX_ST_TSPACTION, PamBuffer.TspReg);
				uint8_t dbgdata[SBOX_ST_MAX*2]={0};
				memcpy(dbgdata,sbox_status,SBOX_ST_MAX*2);
				for(int i=0;i<(SBOX_ST_MAX*2);i++)//debug
				{
//					Debug_Printf(PRINT_LEVEL_LOG,"%02x ",dbgdata[i]);
				}

				uint8_t dataupload[1+1+SBOX_ST_MAX*2+4] = {0};
				dataupload[0] = 0x35;  //cmd
				dataupload[1] = 0x01;  //字段1
				memcpy(&dataupload[2],sbox_status,SBOX_ST_MAX*2);  //字段2
				dataupload[SBOX_ST_MAX*2+2] = 0x00;  //4字节crc
				dataupload[SBOX_ST_MAX*2+3] = 0x00;
				dataupload[SBOX_ST_MAX*2+4] = 0x00;
				dataupload[SBOX_ST_MAX*2+5] = 0x00;
				MyDLCUihFrameCreate(dataupload, 1+1+SBOX_ST_MAX*2+4,10,1);
				break;
			}
			case 0x39: /*app连接认证*/
			{

//				uint8_t authentication_mode = 0;//是否在验证模式，0表示否；默认否；
				if(0x01 == receive_data[9])//车机绑定码  binding_code
				{

					authentication_mode = 1;//进入绑定验证模式
					m_printf("\nBT!!!into authentication_mode!!!\r\n");
					m_log("into authentication_mode\r\n");
//					xTimerStart(bt_connect_timer, 0);//取消进认证模式的超时，因为认证模式存在不影响其他功能；
//					bt_timer_running = 1;

					memcpy(binding_code,&receive_data[10],6);

					Debug_Printf(PRINT_LEVEL_LOG,"\n BT car binding_code rcv:");
					for(uint8_t i=0;i<6;i++)
					{
						Debug_Printf(PRINT_LEVEL_LOG,"%02x ",binding_code[i]);
					}
					m_printf("\r\n");
					uint8_t seqend[6]={0x40,0x02,0,0,0,0};//响应车机app绑定码下发
					MyDLCUihFrameCreate(seqend, 6,10,1);
				}

				if(0x02 == receive_data[9])//手机正在输入绑定码
				{
					m_printf("\nphone code conmming...\r\n");
					m_log("\nphone code conmming...\r\n");
				}

				if(0x03 == receive_data[9])//手机绑定码
				{
					m_printf("\nphone code come!\r\n[");
					for(uint8_t i=0;i<4;i++)
					{
						Debug_Printf(PRINT_LEVEL_LOG,"%02x ",binding_code[i]);
					}
					m_printf("][");
					for(uint8_t i=0;i<4;i++)
					{
						Debug_Printf(PRINT_LEVEL_LOG,"%02x ",receive_data[i+10]);
					}
					m_printf("]\r\n");
					login_bag_flag =1;
					for(uint8_t i=0;i<6;i++)
					{
						if(binding_code[i] != receive_data[10 +i])//匹配失败Match failed
						{
							match_failed_cnt++;
							if(match_failed_cnt<=3)
							{
							req_code_send = 1;//匹配错误请求重发
							}
							m_printf("\nphone code error!re_req:\r\n");
							m_log("phone code error\r\n");
							uint8_t seqend[6]={0x40,0x04,0,0,0,0};//响应
							MyDLCUihFrameCreate(seqend, 6,10,1);//失败回调
							break;
						}
					}

					if(strncmp(binding_code,&receive_data[10],6)==0)  //0表示相同
					{
						uint8_t seqend[6]={0x40,0x03,0,0,0,0};//响应
						if(lwip_connect_icc == lwip_connect_tcp1)
						{
							MyDLCUihFrameCreate(seqend, 6,10,TO_ETH);
						}
						else if(lwip_connect_icc == lwip_connect_tcp2)
						{
							MyDLCUihFrameCreate(seqend, 6,10,TO_ETH2);
						}
						MyDLCUihFrameCreate(seqend, 6,10,1);//成功也给手机
						m_printf("\nphone code matched successfully!\r\n");
						m_printf("\naddwhite[%s]!\r\n",btaddr);
						m_log("\naddwhite[%s]!\r\n",btaddr);
						addwhite(btaddr);//拉白，然后结束整个认证流程
						write_param();//更新到flash
						m_printf("\nauthentication_mode end!!!!\r\n");
						authentication_mode = 0;
						//记得清状态：
						match_failed_cnt =0;
						logining = 0;//拉白后认为认证结束
						if(bt_timer_running == 1)
						{
							xTimerStop(  bt_connect_timer , 0);
							m_log("stop bt timer;\r\n");
						}
					}
				}


				break;
			}
			case 0x41: /*车机登录，回0x42*/
			{
				if(0x01 == receive_data[9])
				{
					m_printf("\n*****car bt login*****\r\n");
					is_carbt_connected = 1;//车机连接标志
					if(authentication_mode == 1)
					{
						authentication_mode = 0;
					}
				}
				else if(0x02 == receive_data[9])
				{
					m_printf("\n*****phone bt login*****\r\n");
					m_log("\n**bt login**\r\n");
				}

				else if(0x03 == receive_data[9])
				{
					/* 工程机接入 */
					Debug_Printf(PRINT_LEVEL_LOG, "enter enginner mode!!!\r\n");
					m_log("enter enginner mode!!!\r\n");
					gEnginnerModeFlag = 1;
					Debug_Printf(PRINT_LEVEL_LOG, "enter enginner mode!!!\r\n");
					addwhite(btaddr);//工程机加入白名单
					write_param();
				}
				else if(0x04 == receive_data[9])//维护app接入
				{
					addwhite(btaddr);
					write_param();
				}

				uint8_t seqend[6]={0x42,0,0,0,0,0};//响应
				seqend[1]=receive_data[9];
				MyDLCUihFrameCreate(seqend, 6,10,1);

				break;
			}
			case 0x43: /*心跳交互。回0x44*/
			{
				if(0x01 == receive_data[9])
				{

				}

				if(0x01 == receive_data[10])//请求入网
				{
					m_printf("\ninline!\r\n");
					m_log("\ninline!\r\n");
					HTDM1310_CFUN(1);
				}
				if(0x02 == receive_data[10])//请求退网
				{
					m_printf("\noutline!\r\n");
					m_log("\noutline!\r\n");
					HTDM1310_CFUN(0);
				}
				uint8_t seqend[6+4+1+1+1+1]={0};//心跳响应
	//				BT_UART_SEND(seqend, 4);
//				Debug_Printf(PRINT_LEVEL_LOG,"!!do 0x 37!! \n\n\n");
				seqend[0] = 0x44;
				seqend[1] = 1;
				seqend[2] = at_info.cfun;//cfun
				seqend[3] = ethSelect;//以太网连接状态
				seqend[4] = link_select;//焦点状态
				seqend[5] = callstate;//通话状态
				seqend[6] = linkchange_ctrl;//检点切换限制状态
				seqend[7] = gReturnEcallToApp; //当前通话状态（未使用）
				seqend[8] = sbox_cmgs_state; //sreg状态: 0-未执行; 1-执行中
				seqend[9] = sbox_ota_flag; //ota状态: 0-未执行; 1-执行中
				MyDLCUihFrameCreate(seqend, 10+1+1+1+1,10,1);

				break;
			}
			case 0x45: /*阈值配置。回0x46*/
			{
				if(0x01 == receive_data[9]) //阈值下发
				{
					m_printf("\nrcv threshold_cfg-1:%02x %02x\r\n",receive_data[10],receive_data[11]);
					memcpy(threshold_cfg,&receive_data[10],2);

				}
				if(0x02 == receive_data[9]) //阈值下发
				{
					m_printf("\nrcv threshold_cfg-2:%02x %02x\r\n",receive_data[10],receive_data[11]);
					memcpy(&threshold_cfg[2],&receive_data[10],2);

				}
				if(0x03 == receive_data[9]) //阈值下发
				{
					m_printf("\nrcv threshold_cfg-3:%02x %02x\r\n",receive_data[10],receive_data[11]);
					memcpy(&threshold_cfg[4],&receive_data[10],2);

				}
				if(0x04 == receive_data[9]) //阈值下发
				{
					m_printf("\nrcv threshold_cfg-4:%02x %02x\r\n",receive_data[10],receive_data[11]);
					memcpy(&threshold_cfg[6],&receive_data[10],2);

				}
				if(0x05 == receive_data[9])  //阈值查询
				{
					uint8_t dataupload[1+1+8+4] = {0};
					dataupload[0] = 0x46;  //cmd
					dataupload[1] = 0x01;  //字段1
					memcpy(&dataupload[2],threshold_cfg,8);  //字段2
					dataupload[8+2] = 0x00;  //4字节crc
					dataupload[8+3] = 0x00;
					dataupload[8+4] = 0x00;
					dataupload[8+5] = 0x00;
					MyDLCUihFrameCreate(dataupload, 14,10,1);//阈值查询响应
					MyDLCUihFrameCreate(dataupload, 14,10,1);//阈值查询响应
					m_printf("\nthreshold_cfg Report:\r\n");
					for(int i=0;i<8;i++)
					{
						m_printf("%02x ",threshold_cfg[i]);
					}
					m_printf("\r\n");
				}
				break;
			}
			case 0x47: /*白名单管理。回0x48*/
			{
				if(0x01 == receive_data[9])
				{

				}

				uint8_t seqmac[6+12*5]={0};//mac响应
				seqmac[0] = 0x48;
				seqmac[1] = 0x01;
				for(uint8_t i = 0;i<WHITELISTNUM;i++)
				{
					memcpy(&seqmac[2+i*12],&PamBuffer.Whitelist[i][1],12);
				}

				MyDLCUihFrameCreate(seqmac, (6+12*5),10,1);
				break;
			}
			case 0x58:
			{
				extern CALL_STATE_t allCallState;
				extern ecallStateWork;

				if(0x00 == receive_data[9])
				{
					/* 通话中 */
//		            if(ecallStateWork == ECALL_ST_RING)
//		            {
//		            	Set_SBox_CANID_0x545(msdState, ECALL_ST_LINE);
//						ecallStateWork = ECALL_ST_LINE;
						callstate = 1;
//		            }

					allCallState = CALL_ST_CONN;
				}
				else if(0x02 == receive_data[9])
				{
					/* 拨号中 */
//		        	if(ecallStateWork == ECALL_ST_INIT)
//		        	{
//		            	Set_SBox_CANID_0x545(msdState, ECALL_ST_DIALING);
//						ecallStateWork = ECALL_ST_DIALING;
						callstate = 1;
//		        	}

					allCallState = CALL_ST_ORIG;
				}
				else if(0x03 == receive_data[9])
				{
					/* 振铃中 */
//		        	if(ecallStateWork == ECALL_ST_DIALING)
//					{
//						Set_SBox_CANID_0x545(msdState, ECALL_ST_RING);
//						ecallStateWork = ECALL_ST_RING;
						callstate = 1;
//					}

					allCallState = CALL_ST_VOICEFORMAT;
				}
				else if(0x06 == receive_data[9])
				{
					/* 呼叫结束 */
//		            if(ecallStateWork == ECALL_ST_LINE || ecallStateWork == ECALL_ST_DIALING
//		            		|| ecallStateWork == ECALL_ST_RING || ecallStateWork == ECALL_ST_INIT)
//		            {
//		            	Set_SBox_CANID_0x545(msdState, ECALL_ST_HANGUP);
//						ecallStateWork = ECALL_ST_HANGUP;
						callstate = 0;
//		            }

					allCallState = CALL_ST_CEND;
				}

				Debug_Printf(PRINT_LEVEL_LOG,"recv call state %d(real %d)\r\n", receive_data[9], allCallState);

//				uint8_t res[2] = {0x00};
//				res[0] = 0x59;
//				res[1] = receive_data[9];
//
//				MyDLCUihFrameCreate(res, 2,10,1);

				break;
			}
			case 0x56: /*链路切换控制交互。回0x57*/
			{
//				m_log("bt set link_select%s\r\n", link_select);
				link_select = receive_data[9];
				uint8_t req_link[7]={0};
				req_link[0] = 0x57;
				req_link[1] = 0x01;
				req_link[2] = link_select;
				MyDLCUihFrameCreate(req_link, 7,10,1);
				MyDLCUihFrameCreate(req_link, 7,10,TO_ETH);
				m_log("bt set link_select%d\r\n", link_select);
				break;
			}
			case 0x60: /*版本号交互。回0x61*/
			{
//				link_select = receive_data[9];
				m_printf("APP Search version!\r\n");
				uint8_t response[2+17+20+11+11+20+30+4]= {0};

				uint8_t vin[17] = {0};
				uint8_t iccid[25] = {0};
				unsigned int tmp_len = 17;
				cfg_get_para(CFG_ITEM_VIN, vin, &tmp_len);
				tmp_len = 25;
				cfg_get_para(CFG_ITEM_ICCID, iccid, &tmp_len);

				response[0] = 0x61;
				response[1] = 0x01;
				memcpy(&response[2], vin, 17);
				memcpy(&response[19], iccid, 20);

				BOOT_VERSION version = {0};
    			ReadIntWorkFlash(&version,BOOT_VERSION_BASE,sizeof(BOOT_VERSION));
				memcpy(&response[39], version.minor_ver, 11);
				memcpy(&response[50], MINOR_VER, 11);
				uint8_t tmp_version[30] = {0x00};
				tmp_len = 20;
				cfg_get_para(CFG_ITEM_BT_VERSION, tmp_version, &tmp_len);//蓝牙版本
				memcpy(&response[61], tmp_version, 20);
				tmp_len = 30;
				cfg_get_para(CFG_ITEM_TT_SW_VERSION, tmp_version, &tmp_len);//天通版本
				memcpy(&response[81], tmp_version, 30);
				MyDLCUihFrameCreate(response, (2+17+20+11+11+20 +30 +4), 10, 1);
				break;
			}
			case 0x62: /*链路切换控制交互。回0x63*/
			{
				linkchange_ctrl = receive_data[9];

				uint8_t response[2+1+4]= {0};
				response[0] = 0x63;
				response[1] = 0x01;
				response[2] = linkchange_ctrl;
				MyDLCUihFrameCreate(response, (2+1+4), 10, 1);
				MyDLCUihFrameCreate(response, (2+1+4), 10, TO_ETH);//发给两边
				m_log("bt set linkchange_ctrl%d\r\n", linkchange_ctrl);
				break;
			}
			case 0x17: /*注网条件交互。回0x18*/
			{
				uint8_t response[2+2+4]= {0};
				response[0] = 0x18;
				response[1] = 0x01;
				response[2] = (char)GetSboxStatus(SBOX_ST_SIM);
				response[3] = (char)GetSboxStatus(SBOX_ST_TTANT);
				MyDLCUihFrameCreate(response, (2+2+4), 10, 1);
				break;
			}
			default:
				break;
		}
		ret = 1;
	}
	else
	{
		ret = 0;
	}
	return ret;
}

extern DBC_DATA  dbcdata;
void MyDLCUihFrameSendApp(void)
{
	uint8_t dataupload[1+1+20+20+4] = {0};
				dataupload[0] = 0x36;  //cmd
	/* CAN信号 0x0: 被动ECALL, 0x1: 按键ECALL */
	if(0 == dbcdata.TboxEcall.TBOX_MSD_EcallType)
	{
		/* 蓝牙自定义协议 1--碰撞 */
		dataupload[1] = 0x01;  //字段1
	}
	else
	{
		/* 蓝牙自定义协议 2--按键 */
		dataupload[1] = 0x02;  //字段1
	}

	unsigned int len = 16;
	cfg_get_para(CFG_ITEM_SMS_FORWARD_NUM, defalut_sms_phone_number, &len);
	cfg_get_para(CFG_ITEM_CALL_CENTER_NUM, defalut_call_phone_number, &len);
	memcpy(&dataupload[2], defalut_call_phone_number, 20);
	memcpy(&dataupload[22], defalut_sms_phone_number, 20);
				
	uint8_t default_num[20] = {0};
	memset(default_num, 0x20, 20);
	if(memcmp(defalut_call_phone_number, default_num, 16) == 0)
	{
		dataupload[1] = 0x03;
	}

	if(lwip_connect_icc != -1)
	{
		if(lwip_connect_icc == lwip_connect_tcp1)
		{
			MyDLCUihFrameCreate(dataupload, 1+1+20+20+4 ,10,TO_ETH);
		}
		else if( lwip_connect_icc == lwip_connect_tcp2)
		{
			MyDLCUihFrameCreate(dataupload, 1+1+20+20+4 ,10,TO_ETH2);
		}
	}
}
/*****************************************************************************
 *Function   :       BT_status_handle
 *Description:       蓝牙状态机处理函数
 *****************************************************************************/
void at_chup()
{
	UihFrameCreate("AT+CHUP\r\n", sizeof("AT+CHUP\r\n"));
}
extern bool NowIsCallMustCloseDebugPrintf;
bool atdflag = 1;//atd标识
uint32_t ble_que_ls = 0;
extern void SCM_UART_SEND(const char *buf, int len);
extern void UihFrameCreate(char *pBuffer, unsigned short usBufferLen);
extern void HTDM1310_CFUN(uint8_t val);
extern int SCM_START_FLAGE;
extern void scm_uart_rx_callback(uint8_t rx_data);
extern uint8_t cend_flag;
extern uint8_t atok_flag;
extern uint8_t callstate;
extern int lwip_tcp_link(void);
extern uint8_t ethSelect;
#include "../include/at.h"
extern AT_INFO_T at_info;
bool tt_reset_flag = false;
extern int gSmsSendTime;
extern uint16_t recvPtr;
extern uint8_t recvPipe[256];
extern void kernelSetTaskEvent( unsigned int* mask,unsigned int event );
extern unsigned int mask;
uint8_t message_cnt = 9;
extern uint8_t bt_reset_cnt;
extern uint8_t bt_reset_lock;
extern void ble_clean_recvPtr();
extern void smStart(void);
extern uint8_t tt_moudle_ota;
extern uint8_t bt_moudle_ota;


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h> // 为了 isdigit

/**
 * @brief  解析+SPPDATA指令，提取固定三位的字长
 * @param  cmd: 输入指令字符串（如"+SPPDATA=0,002,25"）
 * @param  out_len: 输出参数，解析成功后存储字长（0-999）
 * @retval ParseResult: 解析结果（成功返回0，失败返回对应错误码）
 */
int parse_sppdata_length_robust(const char *command_str, int *length_out) {
    // 1. 检查输入指针是否有效
    if (command_str == NULL || length_out == NULL) {
        return -1; // 无效的输入指针
    }

    // 2. 跳过所有前导的空白字符 (空格, \t, \n, \r 等)
    const char *start_ptr = command_str;
    while (*start_ptr && isspace((unsigned char)*start_ptr)) {
        start_ptr++;
    }

    // 3. 检查指令前缀
    const char *prefix = "+SPPDATA=";
    if (strncmp(start_ptr, prefix, strlen(prefix)) != 0) {
        return -1; // 前缀不匹配
    }

    // 从前缀之后开始查找
    const char *data_start = start_ptr + strlen(prefix);

    // 4. 找到第一个逗号
    const char *first_comma = strchr(data_start, ',');
    if (first_comma == NULL) {
        return -1; // 找不到第一个逗号
    }

    // 字长字符串的起始位置
    const char *length_start = first_comma + 1;

    // 5. 检查从字长开始的位置，后面是否至少还有3个字符
    //    这里使用 strlen 是为了防止 length_start[0], [1], [2] 访问越界
    if (strlen(length_start) < 3) {
        return -1; // 字长部分不足3位
    }

    // 6. 严格校验这3位是否都是数字，并提取
    char length_buffer[4]; // 3个字符 + 1个字符串结束符'\0'
    for (int i = 0; i < 3; i++) {
        if (!isdigit((unsigned char)length_start[i])) {
            return -1; // 错误：字长部分包含非数字字符
        }
        length_buffer[i] = length_start[i];
    }
    length_buffer[3] = '\0';

    // 7. 转换为整数并输出
    *length_out = atoi(length_buffer);

    return 0; // 解析成功
}

void spp_protocol_send_TEST(uint8_t *data, uint8_t len)
{
#if 0
	BT_UART_SEND(data, len);
#else

        uint8_t send_paket[1000]= {0};//限制入参len160  AT#SG
        uint8_t ble_lenth[4] = {0};

        ble_lenth[0] = (len)/100 + 0x30;
        ble_lenth[1] = (((len)/10)%10) + 0x30;
        ble_lenth[2] = ((len)%10) + 0x30;
//        m_printf("\nBT_SEND len[%s]\r\n",ble_lenth);

        send_paket[0] = 'A';
		send_paket[1] = 'T';
		send_paket[2] = '+';
		send_paket[3] = 'S';
		send_paket[4] = 'P';
		send_paket[5] = 'P';
		send_paket[6] = 'S';
		send_paket[7] = 'E';
		send_paket[8] = 'N';
		send_paket[9] = 'D';
		send_paket[10] = '=';
        send_paket[11] = ble_lenth[0];
		send_paket[12] = ble_lenth[1];
		send_paket[13] = ble_lenth[2];
        send_paket[14] = ',';
        //memcpy(&(send_paket[9]), data, len);
        for(int i = 0; i < len; i++)
        {
          send_paket[15 + i] = data[i];
        }

        send_paket[len+15] = 0x0D;//'/r'
        send_paket[len+16] = 0x0A;//'/n'

        BT_UART_SEND(send_paket, len + 17);


        extern uint32_t Downlink_data4;
		Downlink_data4+=len;

//	m_printf("\nBT_SEND[%s]\r\n",send_paket);

#endif
}

void BT_status_handle()
{
  uint8_t cmd[1024]= {0};  //ble_uart_user_buffer  BT_BUFFER_LEN
  //uint8_t cmd[2048]= {0};
  uint32_t len = 0;
//  Debug_Printf(PRINT_LEVEL_LOG,"\n------>1111111\r\n");
  if(xQueueReceive(BleCmdQueue, cmd, 1))  //data is from bt to bt uart(mcu)
  {

	  if (strncmp((char*)cmd, "\r\n+SPPDATA", 10) == 0 && cmd[16] == ',')
	  {
		  len = (cmd[13] - '0') * 100 + (cmd[14] - '0') * 10 + (cmd[15] - '0');//蓝牙sp包的len字段
	  }
	  if (strncmp((char*)cmd, "+SPPDATA", 8) == 0 && cmd[14] == ',')
	  {
		  len = (cmd[11] - '0') * 100 + (cmd[12] - '0') * 10 + (cmd[13] - '0');//蓝牙sp包的len字段
	  }
	  count_wifi += len;
	  /*直接打印从BW256收到的*/
//	if(fyt_debug_flag == 1)
//	{
		Debug_Printf(PRINT_LEVEL_LOG,"\n------>BLERECEIVE:%s\r\n", cmd);
		Debug_Printf(PRINT_LEVEL_LOG,"\n------>2222222-len:%d\r\n",len);
//	}
//	static uint32_t count = 0;
//	if(++count == 500)
//	{
//		count = 0;
//
//	}
//	spp_protocol_send_TEST(&cmd[13],len);

//	if(parse_sppdata_length_robust(cmd,&len) == 0)
//	{
//		count_wifi += len;
//	}
//    m_printf("\r\nBW256rcv:");
//    m_printf("%02x ",rx_data);
//    m_printf("\r\n");

    /*对接收的数据进行解析：*/


  }


}



/*****************************************************************************
 *Function   :       Ble_Task
 *Description:       蓝牙任务调度函数
 *****************************************************************************/
uint8_t temp_call_end_flag_cunt=0;
extern uint8_t isscmdataover();
void Ble_Task(void *pvParameters)//正式版为A8，A9。uart12
{

  /*初始化AT指令收发队列*/
  ble_cmd_queue_init();//Rtos资源申请不用放入ble.c

  /*初始化蓝牙占用的uart12*/
  ble_uart_init();//ble.c
  PowerCtrlX(BT_PWR_EN,1);
  PowerCtrlX(BT_PWR_KEY,1);
  vTaskDelay(1000UL);

  Debug_Printf(PRINT_LEVEL_LOG,"BT_Task running. task name:%s\r\n",pcTaskGetName(NULL));

  while (1) {


    	BT_status_handle();

    	vTaskDelay(3UL);

  }
}
