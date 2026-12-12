//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2023 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiCommon_h
#define _VsiCommon_h

#include <stdint.h>
#include <stdio.h>
#include <unordered_map>
#include <string>
#include <stdexcept>

#define VSI_ERROR(header, ...) { \
    printf("=+= %s-ERROR: ", header); printf(__VA_ARGS__); fflush(stdout); }

// Use this in SystemC modules only, and messageBuffer must be "const char*"
#define VSI_SC_FATAL(header, messageBuffer) { \
    char msgHeader[1024]; \
    sprintf(msgHeader, "=+= %s-FATAL: ", header); \
    SC_REPORT_FATAL( \
        std::string(msgHeader).c_str(), messageBuffer ); }

#define VSI_RAWC_FATAL(header, messageBuffer) { \
    char msgHeader[1024]; \
    sprintf(msgHeader, "=+= %s-FATAL: ", header); \
    RAWC_REPORT_FATAL( \
        std::string(msgHeader).c_str(), messageBuffer ); }

#define VSI_RT_ERROR(header, messageBuffer) { \
    char fullMessage[1024]; \
    sprintf(fullMessage, "=+= %s-RTE: %s", header, messageBuffer); \
    throw std::runtime_error(fullMessage); }

#define VSI_INFO(header, ...) { \
    printf("=+= %s-INFO: " , header); printf(__VA_ARGS__); fflush(stdout); }

#define VSI_WARN(header, ...) { \
    printf("=+= %s-WARN: " , header); printf(__VA_ARGS__); fflush(stdout); }

#ifdef DEBUG
#define VSI_DEBUG(header, ...) { \
    printf("=+= %s-DEBUG: %s: ", header, __func__); printf(__VA_ARGS__); fflush(stdout); }
#else
#define VSI_DEBUG(header, ...)
#endif

#ifdef VSI_SYSTEM_C_CLIENT
#define VSI_REPORT_FATAL VSI_SC_FATAL
#else
#define VSI_REPORT_FATAL VSI_RAWC_FATAL
#endif

#define MSG_VSI_BUILD         "VSI-BUILD"
#define MSG_VSI_PORTAL        "VSI-VSIROUTEPORTAL"
#define MSG_VSI_SYNC          "VSI-VSIROUTESYNC"
#define MSG_VSI_NODE          "VSI-VSIROUTENODE"
#define MSG_VSI_SIMCTRL       "VSI-SIMCTRL"
#define MSG_VSI_FMI           "VSI-FMI"
#define MSG_VSI_DB            "VSI-DB"

#define MSG_VSI_LOG           "VSI-LOG"
#define MSG_VSI_PIPE          "VSI-PIPE"
#define MSG_VSI_NIT_WRITER   "VSI-NIT-WRITER"
#define MSG_VSI_ROUTE_REPLAY  "VSIROUTE-REPLAY"
#define MSG_VSI_SERVER_CONFIG "VSI-SERVER-CONFIG"
#define MSG_VSI_PORT_CONFIG   "VSI-PORT-CONFIG"
#define MSG_VSI_SW_SWITCH     "VSI-SW-SWITCH"

#define MSG_VSI_CAN_GATEWAY            "VSI-CAN-GATEWAY"
#define MSG_VSI_CANFD_GATEWAY          "VSI-CANFD-GATEWAY"
#define MSG_VSI_ETH_GATEWAY            "VSI-ETH-GATEWAY"
#define MSG_VSI_TCP_GATEWAY            "VSI-TCP-GATEWAY"
#define MSG_VSI_UDP_GATEWAY            "VSI-UDP-GATEWAY"
#define MSG_VSI_LIN_MASTER_GATEWAY     "VSI-LIN-MASTER-GATEWAY"
#define MSG_VSI_LIN_SLAVE_GATEWAY      "VSI-LIN-SLAVE-GATEWAY"
#define MSG_VSI_GPIO_GATEWAY           "VSI-GPIO-GATEWAY"
#define MSG_VSI_PWM_GATEWAY            "VSI-PWM-GATEWAY"
#define MSG_VSI_SPI_MASTER_GATEWAY     "VSI-SPI-MASTER-GATEWAY"
#define MSG_VSI_SPI_SLAVE_GATEWAY      "VSI-SPI-SLAVE-GATEWAY"
#define MSG_VSI_GENERIC_TLM_GATEWAY    "VSI-GENERIC-TLM-GATEWAY"
#define MSG_VSI_VIDEO_GATEWAY          "VSI-VIDEO-GATEWAY"
#define MSG_VSI_FMI_MASTER_GATEWAY     "VSI-FMI-MASTER-GATEWAY"
#define MSG_VSI_SIMULINK_GATEWAY       "VSI-SIMULINK-GATEWAY"


#define MSG_VSI_MONITOR                "VSI-MONITOR"
#define MSG_VSI_CAN_MONITOR            "VSI-CAN-MONITOR"
#define MSG_VSI_CANFD_MONITOR          "VSI-CANFD-MONITOR"
#define MSG_VSI_LIN_MONITOR            "VSI-LIN-MONITOR"
#define MSG_VSI_ETH_MONITOR            "VSI-ETH-MONITOR"
#define MSG_VSI_SPI_MONITOR            "VSI-SPI-MONITOR"
#define MSG_VSI_PWM_MONITOR            "VSI-PWM-MONITOR"
#define MSG_VSI_GENERIC_MONITOR        "VSI-GENERIC-MONITOR"
#define MSG_VSI_QEMU_BRIDGE            "VSI-QEMU-BRIDGE"
#define MSG_VSI_QEMU_SYNC              "VSI-QEMU-SYNC"
#define MSG_VSI_QEMU_GATEWAY           "VSI-QEMU-GATEWAY"

#define MSG_VSI_DMTCP                  "VSI-DMTCP"
#define MSG_VSI_SYSTEM_CONTROLLER      "VSI-SYSTEM-CONTROLLER"


enum class SignalDirection : uint8_t {
    input = 1,
    output = 0,
    in_out = 2
};

// Create a map to associate string values with enum values
const std::unordered_map<std::string, SignalDirection> directionMap = {
    {"i", SignalDirection::input},
    {"o", SignalDirection::output},
    {"i/o", SignalDirection::in_out}
};

namespace VsiCommon {
    inline void printArray(uint8_t arr[], uint8_t size)
    {
        printf( "[" );
        for( unsigned i=size; i>0; i-- ){
            if( (i != size) && (((size-i)%4) == 0) ) printf( " " );
            printf( "%02x", arr[i-1] );
        }
        printf( "] " );
    }

    inline void genericMessage(
        char* messageBuffer,
        const char *functionName,
        const char *message,
        int line=0, const char *file=NULL)
    {
        if ( line==0 && file==NULL )
            sprintf( messageBuffer, "%s: %s.\n", functionName, message );
        else
            sprintf( messageBuffer, "%s: %s [line #%d of '%s'].\n",
                functionName, message, line, file );
    }
}

#endif //_VsiCommon_h
