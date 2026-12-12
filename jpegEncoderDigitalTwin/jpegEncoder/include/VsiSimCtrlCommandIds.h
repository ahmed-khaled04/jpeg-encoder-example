//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2026 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its licensors.    //
//--------------------------------------------------------------------------//

#ifndef _VsiSimCtrlCommandIds_h_
#define _VsiSimCtrlCommandIds_h_

#define SET_SYNC_COMMAND_IDENTIFIER                             0
#define GET_SYNC_COMMAND_IDENTIFIER                             1
#define SET_DATA_EXCHANGE_RATE_COMMAND_IDENTIFIER               2
#define GET_DATA_EXCHANGE_RATE_COMMAND_IDENTIFIER               3
#define SET_STEP_COMMAND_IDENTIFIER                             4
#define GET_STEP_COMMAND_IDENTIFIER                             5
#define SET_SYNC_RATIO_COMMAND_IDENTIFIER                       6
#define GET_SYNC_RATIO_COMMAND_IDENTIFIER                       7
#define SHOW_COMMAND_IDENTIFIER                                 8
#define SHOW_FULL_COMMAND_IDENTIFIER                            9
#define DISPLAY_CLIENT_INFO_COMMAND_IDENTIFIER                  10
#define ENABLE_SNOOPING_COMMAND_IDENTIFIER                      11
#define DISABLE_SNOOPING_COMMAND_IDENTIFIER                     12
#define ENABLE_LOGGING_COMMAND_IDENTIFIER                       13
#define DISABLE_LOGGING_COMMAND_IDENTIFIER                      14
#define ENABLE_PERIODIC_DATA_EXCHANGE_RATE_COMMAND_IDENTIFIER   15
#define DISABLE_PERIODIC_DATA_EXCHANGE_RATE_COMMAND_IDENTIFIER  16
#define CONFIG_COMMAND_IDENTIFIER                               17
#define STEP_COMMAND_IDENTIFIER                                 18
#define RUN_COMMAND_IDENTIFIER                                  19
#define GET_TIME_COMMAND_IDENTIFIER                             20
#define EXIT_COMMAND_IDENTIFIER                                 21
#define HELP_COMMAND_IDENTIFIER                                 22
#define GET_VSIROUTE_CONNECTION_STATUS_COMMAND_IDENTIFIER       23
#define GET_VSIROUTE_PARAMETER_COMMAND_IDENTIFIER               24
#define SET_VP_ASYNC_MODE_COMMAND_IDENTIFIER                    25
#define SET_VSIROUTE_ASYNC_MODE_COMMAND_IDENTIFIER              26
#define SET_STEP_RATIO_COMMAND_IDENTIFIER                       27
#define GET_STEP_RATIO_COMMAND_IDENTIFIER                       28
#ifdef DMTCP
#define CKPT_COMMAND_IDENTIFIER                                 29
#endif

#endif // _VsiSimCtrlCommandIds_h_
