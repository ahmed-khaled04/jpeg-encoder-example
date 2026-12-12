//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2024 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//--------------------------------------------------------------------------//

#ifndef _VsiLinSlaveGateway_h
#define _VsiLinSlaveGateway_h

#include <map>

#ifdef VSI_SYSTEM_C_CLIENT

#include "systemc.h"
#include "simple_target_socket.h"
#include "simple_initiator_socket.h"

#else
#define VSI_RAWC_TLM
#include "RawcTlmApi.h"
#include "RawcTlmApiThreaded.h"
using namespace RawcTlmApi;
namespace RawcTlmApi 
{
    class RawcTlmApiThreaded;
    class RawcTlmInitiatorSocket;
    class RawcTlmTargetSocket;
};

#endif
#include "ConvertVpiSimTime.h"
#include "tlm.h"
#include "VsiTlmCommon.h"
#include "VtlTlmLinCommon.h"
#include "VsiBitBasedGateway.h"

#include "VtlTlmLinSlaveConfig.h"
#include "XlLinSlaveFrame.h"

#define LIN_PAYLOAD_NUM_BYTES 8
#define DEFAULT_ASSOCIATED_ID -1

// The following struct couples the event triggered frame ID
// with the associated frame ID.
struct EventTriggeredAssociatedFramesPair
{
    uint8_t eventTriggeredFrameId; // The event triggered frame ID
    uint8_t associatedFrameId; // The associated frame ID
};

class VsiLinSlaveGateway: public VsiBitBasedGateway
#ifdef VSI_SYSTEM_C_CLIENT
, public sc_module 
#endif
{
  public:
#ifdef VSI_SYSTEM_C_CLIENT
    SC_HAS_PROCESS(VsiLinSlaveGateway);
    tlm_utils::simple_target_socket<VsiLinSlaveGateway, 32> rxFrameSocket;
    tlm_utils::simple_initiator_socket<VsiLinSlaveGateway, 32> txFrameSocket;
#else
    RawcTlmApi::RawcTlmInitiatorSocket *txFrameSocket;
    RawcTlmApi::RawcTlmTargetSocket *rxFrameSocket;
    RawcTlmApi::RawcTlmApiThreaded *dSession;
#endif
  private:
    std::map <uint8_t, XlLinSlaveFrame*> dFrameAcceptanceFilter;
    // Two vectors to hold the frame IDs && associated frame IDs that are used for the ETF frames
    std::vector<uint8_t> dEtfFrameIds;
    std::vector<uint8_t> dAssociatedFrameIds;
    std::vector<EventTriggeredAssociatedFramesPair> dEventTriggeredAssociatedFramesPairs;
    tlm_generic_payload dTxTrans;

  private:
    void sendSlaveResponse( uint8_t frameId );
    bool isBitsDifferent(
        const unsigned char* source, 
        const unsigned char* destination, 
        uint16_t bitOffset, 
        uint16_t bitLength
    );

    bool dIsFireAndForget;
    VtlTlmLinSlaveConfig *dLinConfig;

  public:
    VsiLinSlaveGateway( 
#ifdef VSI_SYSTEM_C_CLIENT
      sc_module_name name,
#else
      RawcTlmApiThreaded *session,
#endif
        const char* txConduitId,
        const char* rxConduitId,
        bool dIsFireAndForget=false
      );

    ~VsiLinSlaveGateway();

    void updateData( uint8_t frameId, uint8_t *data, bool isSend);
#ifdef VSI_SYSTEM_C_CLIENT
    void start_of_simulation() { }
#endif
    void addFrameId(
        uint8_t frameId,
        bool isPublisher,
        uint8_t dataLength,
        void (*callback)(XlLinSlaveFrame*, void* context)=nullptr,
        void *context=nullptr,
        int associatedFrameId = DEFAULT_ASSOCIATED_ID);
    
    void transportFw(tlm_generic_payload &trans, tlm_phase &phase);

    void setLinPayloadBitsForStringArray(std::string *stringArray, uint16_t arraySize, uint16_t startBit, uint16_t bitSize, uint8_t frameId);
    void readLinPayloadBitsForStringArray(std::string *stringArray, uint16_t arraySize, uint16_t startBit, uint16_t bitSize, uint8_t frameId);
    void consolidateEventTriggeredAndAssociatedFrames(
        uint8_t frameId,
        uint16_t startBit,
        uint16_t bitSize,
        unsigned char* payloadPointer
    );

    //---------------------------------------------------------
    // Method: setLinPayloadBits()
    // This method receives a variable with any datatype and then it sets
    // the payload of a specific frame to that variable starting at the 
    // bit number "startBit" argument to the bit number "startBit+bitSize"
    // This method gives control over the payload at the bit level.
    // dataToSet: The variable that we will copy from it into the LIN frame.
    // startBit: The bit number at the LIN frame at which we we want
    // to copy the data from the dataToSet variable into the LIN frame.
    // bitSize: The number of bits that will be copied from the dataToSet Variable.
    // frameId: The frame ID of the LIN frame that we want to set the payload for.
    //---------------------------------------------------------
    template<typename T> void setLinPayloadBits(T& dataToSet, uint16_t startBit, uint16_t bitSize, uint8_t frameId)
    {
        // Get the XlLinSlaveFrame from the frame acceptance filter
        if ( dFrameAcceptanceFilter.find(frameId) == dFrameAcceptanceFilter.end() ) {
            VSI_ERROR( MSG_VSI_LIN_SLAVE_GATEWAY, 
                "Trying to set payload for a frame that doesn't exist in the frame acceptance filter", frameId );
            return;
        }
        XlLinSlaveFrame* frame = dFrameAcceptanceFilter[frameId];
        unsigned char* payloadPointer = frame -> dData;
        
        // For the ETF frames, we need to prevent the user from writing any bits in
        // the first byte because it is reserved for the associatedFrameId
        if ((std::find(dEtfFrameIds.begin(), dEtfFrameIds.end(), frameId) != dEtfFrameIds.end() || 
             std::find(dAssociatedFrameIds.begin(), dAssociatedFrameIds.end(), frameId) != dAssociatedFrameIds.end()) 
             && startBit < 8) {
            VSI_ERROR( MSG_VSI_LIN_SLAVE_GATEWAY, 
                "Trying to set payload for an Event-triggered frame with ID %d at bit %d which is reserved for the associated frame IDs", frameId, startBit );
            return;
        }
        
        if (startBit + bitSize > 8*LIN_PAYLOAD_NUM_BYTES)
        {
            bitSize = 8*LIN_PAYLOAD_NUM_BYTES - startBit;
            warnExceedPayloadSize("VsiLinSlaveGateway::setLinPayloadBits",
                    __LINE__, __FILE__ );
        }
    
        unsigned char* dataPointer = reinterpret_cast<unsigned char*>(getDataPointer(dataToSet));
        
        // Check if bits are different before setting update
        bool dataIsDifferent = isBitsDifferent(dataPointer, payloadPointer, startBit, bitSize);
        if (dataIsDifferent)
        {
            copyBitsFromPtrToPtr(dataPointer, payloadPointer, startBit, bitSize, 0, startBit);
            // For event triggered frames we would like to couple the data set in the 
            // XlLinSlaveFrame object with the associated frame ID
            if (std::find(dEtfFrameIds.begin(), dEtfFrameIds.end(), frameId) != dEtfFrameIds.end() || 
                std::find(dAssociatedFrameIds.begin(), dAssociatedFrameIds.end(), frameId) != dAssociatedFrameIds.end())
                consolidateEventTriggeredAndAssociatedFrames(frameId, startBit, bitSize, payloadPointer);
            
            frame -> setSendUpdate(true);
        }
        // get the framePid from the frameId
        uint8_t framePid = VtlTlmLinCommon::getFramePidFromFrameId( frameId );
        frame -> dChecksum =  VtlTlmLinCommon::calculateChecksum(framePid, frame -> dData, frame -> getDataLength());
    }

    //---------------------------------------------------------
    // Method: readLinPayloadBits()
    // This method reads from the LIN frame payload starting at bit
    // number "startBit" argument to bit number "startBit+bitSize" argument
    // and then it stores the result in the passed argument "dataToRead".
    // The arraySize argument is used only in case of sending a
    // dynamically-allocated arrays, because in that case, the size of 
    // dataToRead is equal to the size of the data type the pointer is
    // pointing to, so we pass the size of the array to get the correct
    // size of the data to read. In case of static arrays, sizeof(dataToRead)
    // will return the correct size of the array in bytes.
    //---------------------------------------------------------
    template<typename T> void readLinPayloadBits(T &dataToRead, uint16_t startBit, uint16_t bitSize, uint8_t frameId, uint16_t arraySize = 1)
    {
        // Check if the frameId is in the frame acceptance filter
        if ( dFrameAcceptanceFilter.find(frameId) == dFrameAcceptanceFilter.end() ) {
            VSI_ERROR( MSG_VSI_LIN_SLAVE_GATEWAY, 
                "Trying to read payload for a frame that doesn't exist in the frame acceptance filter", frameId );
            return;
        }
        XlLinSlaveFrame* frame = dFrameAcceptanceFilter[frameId];
        unsigned char* payloadPointer = frame -> dData;

        // Reading more bits than the dataToRead object can hold
        if(bitSize > sizeof(*getDataPointer(dataToRead))*8*arraySize)
        {
            bitSize = sizeof(*getDataPointer(dataToRead))*8*arraySize;
            warnExceedDataSize("VsiLinSlaveGateway::readLinPayloadBits",
                __LINE__, __FILE__ );
        }
        
        // Reading more bits than the payload size
        if (startBit + bitSize > 8*LIN_PAYLOAD_NUM_BYTES)
        {
            bitSize = 8*LIN_PAYLOAD_NUM_BYTES - startBit;
            warnExceedPayloadSize("VsiLinSlaveGateway::readLinPayloadBits",
                __LINE__, __FILE__ );
        }

        // Extract the DLC from the XlLinSlaveFrame object
        unsigned int linPacketDlc = frame -> getDataLength();
        
        // Reading more data than the received DLC
        if (linPacketDlc < ceil((startBit+bitSize)/8))
        {
            warnExceedDlc("VsiLinSlaveGateway::readLinPayloadBits",
                __LINE__, __FILE__ );
        }

        unsigned char* dataPointer = reinterpret_cast<unsigned char*>(getDataPointer(dataToRead));
        copyBitsFromPtrToPtr(payloadPointer, dataPointer, startBit, bitSize, startBit, 0);
    }
    

#ifdef VSI_SYSTEM_C_CLIENT
    void rxFrameBTransport(
        tlm_generic_payload &trans, sc_time &delay );

    tlm::tlm_sync_enum rxFrameNbTransportFw(
        tlm_generic_payload &trans,
        tlm::tlm_phase &phase, sc_time &delay );
#endif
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
                expectedSyncStatus, actualSyncStatus, line, file );
            VSI_REPORT_FATAL( MSG_VSI_LIN_SLAVE_GATEWAY, messageBuffer );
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
                expectedStatus, actualStatus, line, file );
            VSI_REPORT_FATAL( MSG_VSI_LIN_SLAVE_GATEWAY, messageBuffer );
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
                expectedPhase, actualPhase, line, file );
            VSI_REPORT_FATAL( MSG_VSI_LIN_SLAVE_GATEWAY, messageBuffer );
        }
        void warnExceedDataSize(
            const char *functionName,
            int line,
            const char *file)
        {
            char messageBuffer[1024];
            sprintf(messageBuffer,
                "%s: attempting to access bits exceeding the size of the variable being read. "
                "Access is limited to the variable size. [line #%d of '%s']. "
                "\n", functionName, line, file);
            VSI_WARN(MSG_VSI_LIN_SLAVE_GATEWAY, messageBuffer);
        }

        void warnExceedDlc(
            const char *functionName,
            int line,
            const char *file)
        {
            char messageBuffer[1024];
            sprintf(messageBuffer,
                "%s: attempting to access bits exceeding the size of the LIN packet's DLC field. "
                "Possible corruption in read data. [line #%d of '%s']. "
                "\n", functionName, line, file);
            VSI_WARN(MSG_VSI_LIN_SLAVE_GATEWAY, messageBuffer);
        }

};

//---------------------------------------------------------
// Method: setLinPayloadBits()
// This method is a template specialization for the string datatype
// of the setLinPayloadBits() method. It sets the payload of the
// LIN frame with ID "frameId" to the string starting at the bit number "startBit"
// argument to the bit number "startBit+bitSize" argument
//---------------------------------------------------------
template <> inline void VsiLinSlaveGateway::setLinPayloadBits<std::string>(std::string &dataToSet, uint16_t startBit, uint16_t bitSize, uint8_t frameId)
{ 
    // Check if the frameId is in the frame acceptance filter
    if ( dFrameAcceptanceFilter.find(frameId) == dFrameAcceptanceFilter.end() ) {
        VSI_ERROR( MSG_VSI_LIN_SLAVE_GATEWAY, 
            "Trying to set payload for a frame that doesn't exist in the frame acceptance filter", frameId );
        return;
    }
    XlLinSlaveFrame* frame = dFrameAcceptanceFilter[frameId];
    unsigned char* payloadPointer = frame -> dData;

    // If the payload startBit is larger than the payload size then return
    if (startBit >= 8*LIN_PAYLOAD_NUM_BYTES)
    {
        return;
    }
    // For the ETF frames, we need to prevent the user from writing any bits in
    // the first byte because it is reserved for the associatedFrameId
    if ((std::find(dEtfFrameIds.begin(), dEtfFrameIds.end(), frameId) != dEtfFrameIds.end() || 
             std::find(dAssociatedFrameIds.begin(), dAssociatedFrameIds.end(), frameId) != dAssociatedFrameIds.end()) 
             && startBit < 8) {
        VSI_ERROR( MSG_VSI_LIN_SLAVE_GATEWAY, 
            "Trying to set payload for an Event-triggered frame with ID %d at bit %d which is reserved for the associated frame IDs", frameId, startBit );
        return;
    }

    // If the startBit + bitSize is larger than the payload size then set the
    // bitSize to the remaining bits
    if (startBit + bitSize > 8*LIN_PAYLOAD_NUM_BYTES)
    {
        bitSize = 8*LIN_PAYLOAD_NUM_BYTES - startBit;
        warnExceedPayloadSize("VsiLinSlaveGateway::setLinPayloadBits",
            __LINE__, __FILE__ );
    }
    // if the bitSize is larger than the payload size then set the bitSize to 
    // the payload size + 1 (to include the null terminator)
    if (bitSize > (dataToSet.length() + 1) * 8)
    {
        bitSize = (dataToSet.length() + 1) * 8;
    }

    // The theoretical max number bits we can write is the payload size in bits
    uint16_t maxBits = LIN_PAYLOAD_NUM_BYTES * 8;

    // dataToSet raw byte pointer for comparison
    const unsigned char* dataPtr = reinterpret_cast<const unsigned char*>(dataToSet.c_str());

    // If the string is taking the whole payload, then we need to omit the 
    // last byte of the string because it is reserved for the null terminator
    uint16_t numBitsToCompare = bitSize;
    if (dataToSet.length() >= bitSize / 8)
    {
        numBitsToCompare = bitSize - 8; // Omit the last byte for the null terminator
    }
    
    bool dataIsDifferent = isBitsDifferent(dataPtr, payloadPointer, startBit, numBitsToCompare);

    if (dataIsDifferent)
    {
        setStringPayloadValue(dataToSet, payloadPointer, startBit, bitSize, maxBits);
        // For event triggered frames we would like to couple the data set in the 
        // XlLinSlaveFrame object with the associated frame ID
        if (std::find(dEtfFrameIds.begin(), dEtfFrameIds.end(), frameId) != dEtfFrameIds.end() || 
             std::find(dAssociatedFrameIds.begin(), dAssociatedFrameIds.end(), frameId) != dAssociatedFrameIds.end())
            consolidateEventTriggeredAndAssociatedFrames(frameId, startBit, bitSize, payloadPointer);
        
        frame -> setSendUpdate(true);
    }
    else{
        frame -> setSendUpdate(false);
    }
    uint8_t framePid = VtlTlmLinCommon::getFramePidFromFrameId( frameId );
    frame -> dChecksum = VtlTlmLinCommon::calculateChecksum(framePid, frame -> dData, frame -> getDataLength());

}

//---------------------------------------------------------
// Method: readLinPayloadBits()
// This method is a template specialization for the string datatype
// of the readLinPayloadBits() method. It reads the payload of the
// LIN frame with id "frameId" starting at the bit number "startBit" argument 
// to the bit number "startBit+bitSize" argument and then it stores the result
// in the passed argument "dataToRead".
// The arraySize argument is used only in case of sending a
// dynamically-allocated arrays, because in that case, the size of 
// dataToRead is equal to the size of the data type the pointer is
// pointing to, so we pass the size of the array to get the correct
// size of the data to read. In case of static arrays, sizeof(dataToRead)
// will return the correct size of the array in bytes.
//---------------------------------------------------------
template <> inline void VsiLinSlaveGateway::readLinPayloadBits<std::string>(std::string &dataToRead, uint16_t startBit, uint16_t bitSize, uint8_t frameId, uint16_t arraySize)
{
    // Check if the frameId is in the frame acceptance filter
    if ( dFrameAcceptanceFilter.find(frameId) == dFrameAcceptanceFilter.end() ) {
        VSI_ERROR( MSG_VSI_LIN_SLAVE_GATEWAY, 
            "Trying to read payload for a frame that doesn't exist in the frame acceptance filter", frameId );
        return;
    }
    XlLinSlaveFrame* frame = dFrameAcceptanceFilter[frameId];
    unsigned char* payloadPointer = frame -> dData;

    // Clear the destination string
    dataToRead.clear();
    
    // Extract the DLC from the XlLinSlaveFrame object
    unsigned int linPacketDlc = frame->getDataLength();
    
    // Reading more data than the received DLC
    if (linPacketDlc < ceil((startBit+bitSize)/8))
    {
        warnExceedDlc("VsiLinSlaveGateway::readLinPayloadBits",
            __LINE__, __FILE__);
    }
    // Start bit exceeds the payload size
    if (startBit >= 8*LIN_PAYLOAD_NUM_BYTES) 
    {
        warnExceedPayloadSize("VsiLinSlaveGateway::readLinPayloadBits",
            __LINE__, __FILE__ );
    }
    // Reading more bits than the payload size
    if (startBit + bitSize > 8*LIN_PAYLOAD_NUM_BYTES) 
    {
        bitSize = 8*LIN_PAYLOAD_NUM_BYTES - startBit;
        warnExceedPayloadSize("VsiLinSlaveGateway::readLinPayloadBits",
            __LINE__, __FILE__);
    }
    
    readString(dataToRead, payloadPointer, startBit, bitSize);
}

#endif // _VsiLinSlaveGateway_h
