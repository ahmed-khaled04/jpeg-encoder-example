#ifndef TCP_STACK_H_
#define TCP_STACK_H_
#ifdef _WIN32
#include "pch.h"
#endif				

#ifdef __cplusplus
extern "C" {  // only need to export C interface if
			  // used by C++ source code
#endif
#ifdef _WIN32

	__declspec(dllimport) int8_t tcp_listen(uint16_t server_port, uint16_t clients_num, uint16_t* clients_port_arr);
	__declspec(dllimport) uint8_t tcp_stack_init(uint8_t* MAC_address, uint8_t* IP_address, int16_t(*ether_send_packet)(uint8_t *data, uint16_t length), uint16_t(*ether_recv_packet)(uint8_t *data, uint16_t length),
		uint8_t(*network_interface_status)(void));
	__declspec(dllimport) uint16_t tcp_connect(uint8_t* server_ip, uint16_t server_port, uint16_t client_port);
	__declspec(dllimport) int32_t tcp_decapsulate(uint8_t* App_data, uint16_t size, uint16_t* recv_client_port);
	__declspec(dllimport) int32_t tcp_encapsulate(uint8_t* App_data, uint16_t size, uint16_t client_port);

#endif

#ifndef _WIN32
int8_t tcp_listen(uint16_t server_port, uint16_t clients_num, uint16_t* clients_port_arr);
uint8_t tcp_stack_init(uint8_t* MAC_address, uint8_t* IP_address, 
        int16_t  (*ether_send_packet)(uint8_t *data, uint16_t length, void *callback_context), 
        uint16_t (*ether_recv_packet)(uint8_t *data, uint16_t length, void *callback_context),
        uint8_t  (*network_interface_status)(void* callback_context), void *callback_context);
uint16_t tcp_connect(uint8_t* server_ip, uint16_t server_port, uint16_t client_port);
int32_t tcp_decapsulate(uint8_t* App_data, uint16_t size, uint16_t* recv_client_port);
int32_t tcp_encapsulate(uint8_t* App_data, uint16_t size, uint16_t client_port);
uint8_t tcp_close(void);

#endif

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // TCP_STACK_H_