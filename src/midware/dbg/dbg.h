#ifndef DBG_MW_H_
#define DBG_MW_H_

#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>
#include "../ble/ble.h"
#include "../tt/scm.h"
extern void ShellInit( void );
extern void checkcmd(void);
extern void RingbufferInit( void );
extern void debuguart_init(void);

extern int  at_log;
extern int ble_print_flage;

extern uint8_t tcp_flag;
extern uint8_t rx_ok_flag;
extern uint32_t count_rx_tcp;




#endif /* DBG_MW_H_ */
