//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2023 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRouteDefs_h
#define _VsiRouteDefs_h

#define ENABLE_PORTAL_DEBUG_LEVEL 1

#define vsiRoutePortalPrint(debug_level, ...) do { \
if (ENABLE_PORTAL_DEBUG_LEVEL >= (debug_level)) { \
      printf("VSI-ROUTE-PORTAL-INFO: @%lld ns +=+ ",convert.timeInNs()); \
      printf(__VA_ARGS__); \
   } \
} while(0);

volatile static bool lineSepPrinted = true;

#define vsiRoutePortalEndLinePrint() \
if (!lineSepPrinted) { \
      printf("------------------------------------------------------------------------\n"); fflush(stdout);\
      lineSepPrinted = true; \
} else lineSepPrinted = false;

#define DEFAULT_VSI_ROUTE_DATA_EXCHANGE_PORT	2048
#define DEFAULT_VSI_ROUTE_QUANT_SYNC_PORT	1024
#define DEFAULT_VSI_ROUTE_QUANT_SYNC_PERIOD	100

// The default channel on which AXI packets (represented in X_Protocol structs)
// would be sent/received to/from the VSI-Route
#define DEFAULT_AXI_CHANNEL   7

// The default channel on which UART packets (represented in X_Protocol structs)
// would be sent/received to/from the VSI-Route
#define DEFAULT_UART_CHANNEL   6

// The default channel on which GPIO packets (represented in X_Protocol structs)
// would be sent/received to/from the VSI-Route
#define DEFAULT_GPIO_CHANNEL  5

// The default channel on which PWM packets (represented in X_Protocol structs)
// would be sent/received to/from the VSI-Route
#define DEFAULT_PWM_CHANNEL  4

// The default channel on which SPI packets (represented in X_Protocol structs)
// would be sent/received to/from the VSI-Route
#define DEFAULT_SPI_CHANNEL  3

// The maximum number of channels supported by the VSI Route
#define MAX_VSIROUTE_CHANNEL  8

#define MAX_CAN_SIZE    8

// The maximum DLC sent by CANFD packet should be 15 as we expect the encoded DLC
#define MAX_CANFD_SIZE  15

enum VSI_ROUTE_PORTAL_PROTOCOL
{
    PORTAL_ETHERNET,
    PORTAL_CAN,
    PORTAL_CANFD,
    PORTAL_LIN,
    PORTAL_AXI,
    PORTAL_UART,
    PORTAL_GPIO,
    PORTAL_PWM,
    PORTAL_SPI
};

#endif // _VsiRouteDefs_h
