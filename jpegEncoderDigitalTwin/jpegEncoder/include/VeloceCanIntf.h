#ifndef _VELOCE_CAN_INTF_H
#define _VELOCE_CAN_INTF_H

#define SUCCESS 0
#define FAILURE -1

/* Function call to get the Veloce CAN Bridge handle. On successful call returns a valid void pointer to Veloce CANoe Bridge handle*/
extern "C" const void* veloce_canoe_get_handle(const char* BridgeHdlScope, bool is_quanta_synced = true);

/* Function call to send the CAN data packet. On successful call returns SUCCESS. */
extern "C" int veloce_canoe_put_data(const void* handle, unsigned int base_msg_id, unsigned int ext_msg_id, unsigned int data_length, const char* data, bool is_rtr = false, bool is_ext_id = false, bool is_edl = false, bool is_brs = false);

/* Function call to get the CAN data & remote packet. On successful call returns SUCCESS. */
extern "C" int veloce_canoe_register_get_data_callback(const void* handle, int (* f_ptr)(void* context, unsigned int base_msg_id, unsigned int ext_msg_id, unsigned int data_length, const char* data, bool is_rtr, bool is_ext_id, bool is_edl, bool is_brs), void* context);

/* Function call to get the Tx and Rx error count. On successful call returns SUCCESS. */
extern "C" int veloce_canoe_get_error_counter(const void* handle, unsigned int& txCount, unsigned int& rxCount);

/* Register the callback function that reports the error frame on can bus. On successful call returns SUCCESS. */
extern "C" int veloce_canoe_register_error_info_callback(const void* handle, int (* f_ptr)(void* context, unsigned int error_frame_number, bool node_type, bool bus_state), void* context);

/* Register the callback function that reports the arbitration lost on can bus. On successful call returns SUCCESS. */
extern "C" int veloce_canoe_register_arbitration_lost_info_callback(const void* handle, int (* f_ptr)(void* context, unsigned int arbitration_loss_frame_number), void* context);

#endif
