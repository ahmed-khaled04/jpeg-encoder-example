//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiGpioGateway_h
#define _VsiGpioGateway_h

#define MAX_NUM_GPIO_BITS 32
#define GPIO_PAYLOAD_NUM_BYTES 4

#ifdef VSI_SYSTEM_C_CLIENT
#include "systemc.h"
#include "simple_target_socket.h"
#include "simple_initiator_socket.h"
#else
#define VSI_RAWC_TLM
#include "RawcTlmApi.h"
#include "RawcTlmApiThreaded.h"
#include "ConvertVpiSimTime.h"
using namespace RawcTlmApi;
namespace RawcTlmApi
{
    class RawcTlmApiThreaded;
    class RawcTlmInitiatorSocket;
    class RawcTlmTargetSocket;
};
#endif
#include "XlTlmGpioConfig.h"
#include "tlm.h"
#include "VsiTlmCommon.h"

#include "VsiBitBasedGateway.h"

typedef void (*VsiGpioGatewayRxCallbackType) (XlTlmGpioConfig& gpioPacket, void *context);

class VsiGpioGateway: public VsiBitBasedGateway
#ifdef VSI_SYSTEM_C_CLIENT
, public sc_module
#endif
{
    public:
    #ifdef VSI_SYSTEM_C_CLIENT
        SC_HAS_PROCESS(VsiGpioGateway);
        tlm_utils::simple_initiator_socket<VsiGpioGateway, 32> txFrameSocket;
        tlm_utils::simple_target_socket<VsiGpioGateway, 32> rxFrameSocket;
    #else
        RawcTlmApi::RawcTlmInitiatorSocket *txFrameSocket;
        RawcTlmApi::RawcTlmTargetSocket *rxFrameSocket;
    #endif
        XlTlmGpioConfig dTxGpioPacket;
        void *gpioPacketCallbackContext;
        VsiGpioGatewayRxCallbackType gpioPacketCallback;

        VsiGpioGateway(
        #ifdef VSI_SYSTEM_C_CLIENT
            sc_module_name name,
        #else
            RawcTlmApi::RawcTlmApiThreaded *session,
        #endif
            const char *txConduitId,
            const char *rxConduitId); 
        ~VsiGpioGateway();

        void sendGpioPacket();
        void registerRxCallback(void *context, VsiGpioGatewayRxCallbackType callback);
        void transportFw(tlm_generic_payload &trans, tlm_phase &phase);

        //---------------------------------------------------------
        // Method: setGpioPayloadBits()
        // This method receives a variable with any datatype and then it sets
        // the value of the "dTxGpioPacket" to that variable starting at the 
        // bit number "startBit" argument to the bit number "startBit+bitSize"
        //---------------------------------------------------------
        template<typename T> void setGpioPayloadBits(T& dataToSet, uint8_t startBit, uint8_t bitSize)
        {
            // Extract the value from the XlTlmGpioConfig
            uint32_t value = dTxGpioPacket.getValue();
            uint32_t state = dTxGpioPacket.getState();
            unsigned char valuePointer[GPIO_PAYLOAD_NUM_BYTES];
            unsigned char* pValue = reinterpret_cast<unsigned char*>(&value);
            for (int i = 0; i < GPIO_PAYLOAD_NUM_BYTES; i++) 
            {
                valuePointer[i] = pValue[i];
            }

            // The maximum number of bits that can be read from any variable
            // with any type is the number of bits that can fit into a GPIO
            // frame, so we need to limit the bitSize argument to be equal to
            // the value specified in MAX_NUM_GPIO_BITS.
            // If the variable we are trying to send is taking a number of bits
            // that is less than the number of bits that a GPIO frame can carry
            // then this is handled implicitly as by default the constructor of
            // the bitset variables sets all the bits to zeros
            if (startBit + bitSize > MAX_NUM_GPIO_BITS)
            {
                bitSize = MAX_NUM_GPIO_BITS - startBit;
                warnExceedPayloadSize("VsiGpioGateway::setGpioPayloadBits",
                        __LINE__, __FILE__ );
            }

            unsigned char* dataPointer = reinterpret_cast<unsigned char*>(getDataPointer(dataToSet));
            copyBitsFromPtrToPtr(dataPointer, valuePointer, MAX_NUM_GPIO_BITS-startBit-bitSize, bitSize, 0, MAX_NUM_GPIO_BITS-startBit-bitSize);

            // Extract back the value from valuePointer to value variable
            for (int i = 0; i < GPIO_PAYLOAD_NUM_BYTES; i++) 
            {
                value |= static_cast<uint32_t>(valuePointer[i]) << (i * 8);
            }
            
            uint32_t reversedValue = reverseBits(value, startBit, bitSize);

            // Set state as a fixed bitmask of the active GPIO pins based on startBit and bitSize.
            // State must not change with the transmitted value — it reflects the configured pin range only.
            state |= ((1U << bitSize) - 1) << (MAX_NUM_GPIO_BITS - startBit - bitSize);

            dTxGpioPacket.setValue(reversedValue);
            dTxGpioPacket.setState(state);
        }

        //---------------------------------------------------------
        // Method: readGpioPayloadBits()
        // This method reads from the "dRxGpioConfig" payload starting at bit
        // number "startBit" argument to bit number "startBit+bitSize" argument
        // and then it stores the result in the passed argument "dataToRead"
        //---------------------------------------------------------
        template<typename T> void readGpioPayloadBits(T &dataToRead, uint8_t startBit, uint8_t bitSize)
        {
            // Extract the value from the XlTlmGpioConfig
            uint32_t value = dRxGpioConfig.getValue();
            // GPIO reverses the value bits, so we reverse them back
            // before copying them into dataToRead
            uint32_t reversedValue = reverseBits(value, startBit, bitSize);
            uint32_t state = dRxGpioConfig.getState();
            unsigned char valuePointer[GPIO_PAYLOAD_NUM_BYTES];
            unsigned char* pValue = reinterpret_cast<unsigned char*>(&reversedValue);
            for (int i = 0; i < GPIO_PAYLOAD_NUM_BYTES; i++) 
            {
                valuePointer[i] = pValue[i];
            }
             
            // To avoid the case we are trying to copy <n> bits into <n+> bits variable we need to
            // limit the number of bits to read to the size of that the variable takes
            if(bitSize > sizeof(*getDataPointer(dataToRead))*8)
            {
                bitSize = sizeof(*getDataPointer(dataToRead))*8;
            }
            
            // The maximum number of bits can fit in a variable of type <T> is the size
            // of that variable so we need to limit the number of bitSize to the number
            // of bits in the variable
            if (bitSize > MAX_NUM_GPIO_BITS)
            {
                bitSize = MAX_NUM_GPIO_BITS;
            }

            unsigned char* dataPointer = reinterpret_cast<unsigned char*>(getDataPointer(dataToRead));
            copyBitsFromPtrToPtr(valuePointer, dataPointer, MAX_NUM_GPIO_BITS-startBit-bitSize, bitSize, MAX_NUM_GPIO_BITS-startBit-bitSize, 0);
        }

        void errorOnTransport(
            const char *functionName,
            const char *socketName,
            tlm_sync_enum expectedSyncStatus,
            tlm_sync_enum actualSyncStatus,
            int line, const char *file) const
        {
            char messageBuffer[1024];
            VsiTlmCommon::errorOnTransportSyncStatus(
                messageBuffer, functionName, socketName,
                expectedSyncStatus, actualSyncStatus, line, file);
            VSI_REPORT_FATAL(MSG_VSI_GPIO_GATEWAY, messageBuffer);
        }

        void errorOnTransport(
            const char *functionName,
            const char *socketName,
            tlm_response_status expectedStatus,
            tlm_response_status actualStatus,
            int line, const char *file) const
        {
            char messageBuffer[1024];
            VsiTlmCommon::errorOnTransportStatus(
                messageBuffer, functionName, socketName,
                expectedStatus, actualStatus, line, file);
            VSI_REPORT_FATAL(MSG_VSI_GPIO_GATEWAY, messageBuffer);
        }

        void errorOnTransport(
            const char *functionName,
            const char *socketName,
            tlm_phase expectedPhase,
            tlm_phase actualPhase,
            int line, const char *file ) const
        {
            char messageBuffer[1024];
            VsiTlmCommon::errorOnTransportPhase(
                messageBuffer, functionName, socketName,
                expectedPhase, actualPhase, line, file);
            VSI_REPORT_FATAL(MSG_VSI_GPIO_GATEWAY, messageBuffer);
        }

        void warnExceedPayloadSize(
            const char *functionName,
            int line,
            const char *file )
        {
            char messageBuffer[1024];
            sprintf( messageBuffer,
                "%s: attempting to access bits exceeding the payload size. "
                "Access is limited to the payload size. [line #%d of '%s']. "
                "\n", functionName, line, file);
            VSI_WARN(MSG_VSI_GPIO_GATEWAY, messageBuffer);
        }

        void warnReadingDisabledPin(
            const char *functionName,
            uint8_t startBit,
            uint8_t bitSize,
            uint8_t disabledPin )
        {
            char messageBuffer[1024];
            sprintf( messageBuffer,
                "%s: attempting to read disabled pin number '%d' "
                "while reading '%d' bits at start bit '%d'\n",
                functionName, disabledPin, bitSize, startBit);
            VSI_WARN( MSG_VSI_GPIO_GATEWAY, messageBuffer );
        }

    private:
        XlTlmGpioConfig dRxGpioConfig;
        tlm_generic_payload dTxGpioTrans;

    #ifdef VSI_SYSTEM_C_CLIENT 
        void rxFrameBTransport(tlm_generic_payload &trans, sc_time &delay );
        tlm_sync_enum rxFrameNbTransportFw(tlm_generic_payload &trans, 
            tlm_phase &phase, sc_time &delay );   
    #endif
        void setTransConfigurations();   
        uint32_t reverseBits(uint32_t bits, uint8_t startBit, uint8_t bitSize)         
        {
            uint16_t actualStartBit = MAX_NUM_GPIO_BITS - 1 - startBit;
            // Create a mask of the size of bits to reverse
            uint32_t mask = (1 << bitSize) - 1;
            // Shift mask to the correct position
            mask <<= (actualStartBit - bitSize + 1); 
            // Extract the bits to reverse  
            uint32_t selectedBits = (bits & mask) >> (actualStartBit - bitSize + 1);
            // Reverse the extracted bits
            uint32_t reversedBits = 0;
            for (int i = 0; i < bitSize; ++i) 
            {
                reversedBits = (reversedBits << 1) | (selectedBits & 1);
                selectedBits >>= 1;
            }
            // Place the reversed bits back
            reversedBits <<= (actualStartBit - bitSize + 1);
            return (bits & ~mask) | reversedBits;
        }
};

//---------------------------------------------------------
// Method: ::setGpioPayloadBits()
// This method is a template specialization for the string datatype
// of the setGpioPayloadBits() method. It sets the payload of the
// "dTxGpioPacket" to the string starting at the bit number "startBit"
// argument to the bit number "startBit+bitSize" argument
//---------------------------------------------------------
template <> inline void VsiGpioGateway::setGpioPayloadBits<std::string>(std::string &dataToSet, uint8_t startBit, uint8_t bitSize)
{
    // If the payload startBit is larger than the payload size then return
    if (startBit >= 8*GPIO_PAYLOAD_NUM_BYTES)
    {
        return;
    }

    // If the startBit + bitSize is larger than the payload size then set the
    // bitSize to the remaining bits
    if (startBit + bitSize > 8*GPIO_PAYLOAD_NUM_BYTES)
    {
        bitSize = 8*GPIO_PAYLOAD_NUM_BYTES - startBit;
        warnExceedPayloadSize("VsiGpioGateway::setGpioPayloadBits",
            __LINE__, __FILE__ );
    }

    // if the bitSize is larger than the payload size then set the bitSize to 
    // the payload size
    if (bitSize > (dataToSet.length() + 1) * 8)
    {
        bitSize = (dataToSet.length() + 1) * 8;
    }
    
    uint32_t value = dTxGpioPacket.getValue();
    uint32_t state = dTxGpioPacket.getState();
    unsigned char valuePointer[GPIO_PAYLOAD_NUM_BYTES];
    unsigned char* pValue = reinterpret_cast<unsigned char*>(&value);
    for (int i = 0; i < GPIO_PAYLOAD_NUM_BYTES; i++) 
    {
        valuePointer[i] = pValue[i];
    }

    uint16_t maxBits = 8*GPIO_PAYLOAD_NUM_BYTES;
    setStringPayloadValue(dataToSet, valuePointer, MAX_NUM_GPIO_BITS-startBit-bitSize, bitSize, maxBits);

    for (int i = 0; i < GPIO_PAYLOAD_NUM_BYTES; i++) 
    {
        value |= static_cast<uint32_t>(valuePointer[i]) << (i * 8);
    }

    uint32_t reversedValue = reverseBits(value, startBit, bitSize);
    // Set state as a fixed bitmask of the active GPIO pins based on startBit and bitSize.
    // State must not change with the transmitted value — it reflects the configured pin range only.
    state |= ((1U << bitSize) - 1) << (MAX_NUM_GPIO_BITS - startBit - bitSize);

    dTxGpioPacket.setValue(reversedValue);
    dTxGpioPacket.setState(state);
}

//---------------------------------------------------------
// Method: readGpioPayloadBits()
// This method is a template specialization for the string datatype
// of the readGpioPayloadBits() method. It reads the payload of the
// "dRxGpioConfig" starting at the bit number "startBit" argument to the
// bit number "startBit+bitSize" argument and then it stores the result
// in the passed argument "dataToRead".
// The arraySize argument is used only in case of sending a
// dynamically-allocated arrays, because in that case, the size of 
// dataToRead is equal to the size of the data type the pointer is
// pointing to, so we pass the size of the array to get the correct
// size of the data to read. In case of static arrays, sizeof(dataToRead)
// will return the correct size of the array in bytes.
//---------------------------------------------------------
template <> inline void VsiGpioGateway::readGpioPayloadBits<std::string>(std::string &dataToRead, uint8_t startBit, uint8_t bitSize)
{
    // Clear the destination string
    dataToRead.clear();
    
    // Start bit exceeds the payload size
    if (startBit >= 8*GPIO_PAYLOAD_NUM_BYTES) 
    {
        warnExceedPayloadSize("VsiGpioGateway::readGpioPayloadBits",
            __LINE__, __FILE__ );
    }
    // Reading more bits than the payload size
    if (startBit + bitSize > 8*GPIO_PAYLOAD_NUM_BYTES) 
    {
        bitSize = 8*GPIO_PAYLOAD_NUM_BYTES - startBit;
        warnExceedPayloadSize("VsiGpioGateway::readGpioPayloadBits",
            __LINE__, __FILE__);
    }

    uint32_t value = dRxGpioConfig.getValue();
    unsigned char valuePointer[GPIO_PAYLOAD_NUM_BYTES];
    unsigned char* pValue = reinterpret_cast<unsigned char*>(&value);
    for (int i = 0; i < GPIO_PAYLOAD_NUM_BYTES; i++) 
    {
        valuePointer[i] = pValue[i];
    }

    readString(dataToRead, valuePointer, startBit, bitSize);
}

#endif
