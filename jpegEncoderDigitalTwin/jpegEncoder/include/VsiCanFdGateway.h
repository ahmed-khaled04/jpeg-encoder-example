//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiCanFdGateway_h
#define _VsiCanFdGateway_h

#include "VsiBitBasedGateway.h"
#include "VsiCommon.h"
#include "VsiCanFdPacketTraits.h"
#include "VsiCanFdTransportAdapter.h"
#include "VsiCanFdTransportAdapterTraits.h"
#include <functional>
#include <memory>

class VsiCanFdGateway: public VsiBitBasedGateway
{
    private:
        std::unique_ptr<VsiCanFdTransportAdapter> dTransportAdapter;
        
        std::function<void(const void*)> dApplicationRxCallback;
        static void transportRxCallback(const void* packet, void* context);

    public:
        template <typename TSession>
        VsiCanFdGateway(TSession* session, const char* txConduitId, const char* rxConduitId)
            : dTransportAdapter(VsiCanFdTransportAdapterTraits<TSession>::create(session, txConduitId, rxConduitId)),
              dApplicationRxCallback()
        {
            if (dTransportAdapter.get() != nullptr)
            {
                dTransportAdapter->registerRxCallback(this, &VsiCanFdGateway::transportRxCallback);
            }
        }
        ~VsiCanFdGateway();

        void enableFireAndForget(bool enable);

        template <typename TPacket>
        void registerRxCallback(void* context, void (*callback)(TPacket& packet, void* context))
        {
            dApplicationRxCallback = [context, callback](const void* packet)
            {
                if (packet != nullptr && callback != nullptr)
                {
                    callback(*const_cast<TPacket*>(static_cast<const TPacket*>(packet)), context);
                }
            };
        }

        void setDataLengthInBits(uint16_t dataLengthInBits);
        void sendCanPacket();
        void clearCanPayload();

        void setCanId(uint32_t canId, bool isExtendedFrameId = false);
        template <typename TPacket>
        uint32_t getCanId(const TPacket& packet) const
        {
            return VsiCanFdPacketTraits<TPacket>::getCanId(packet);
        }

        void setCanPayloadBitsForStringArray(std::string *stringArray, uint16_t arraySize, uint16_t startBit, uint16_t bitSize);
        void readCanPayloadBitsForStringArray(std::string *stringArray, uint16_t arraySize, uint16_t startBit, uint16_t bitSize);

        //---------------------------------------------------------
        // Method: setCanPayloadBits()
        // This method receives a variable with any datatype and then it sets
        // the payload of the "dTxCanPacket" to that variable starting at the 
        // bit number "startBit" argument to the bit number "startBit+bitSize"
        // This method gives control over the payload at the bit level.
        // dataToSet: The variable that we will copy from it into the CAN packet
        // payload.
        // startBit: The bit number at the CAN packet payload at which we we want
        // to copy the data from the dataToSet variable into the CAN packet payload.
        // bitSize: The number of bits that will be copied from the dataToSet Variable.
        //---------------------------------------------------------
        template<typename T> void setCanPayloadBits(T& dataToSet, uint16_t startBit, uint16_t bitSize)
        {
            // Access the transport-owned payload.
            unsigned char* payloadPointer = dTransportAdapter->getTxDataPointer();
           
            if (startBit + bitSize > 8*CAN_FD_PAYLOAD_NUM_BYTES)
            {
                bitSize = 8*CAN_FD_PAYLOAD_NUM_BYTES - startBit;
                warnExceedPayloadSize("VsiCanFdGateway::setCanPayloadBits",
                        __LINE__, __FILE__ );
            }
        
            unsigned char* dataPointer = reinterpret_cast<unsigned char*>(getDataPointer(dataToSet));
            copyBitsFromPtrToPtr(dataPointer, payloadPointer, startBit, bitSize, 0, startBit);
        }

        //---------------------------------------------------------
        // Method: readCanPayloadBits()
        // This method reads from the "dTxCanTrans" payload starting at bit
        // number "startBit" argument to bit number "startBit+bitSize" argument
        // and then it stores the result in the passed argument "dataToRead".
        // The arraySize argument is used only in case of sending a
        // dynamically-allocated arrays, because in that case, the size of 
        // dataToRead is equal to the size of the data type the pointer is
        // pointing to, so we pass the size of the array to get the correct
        // size of the data to read. In case of static arrays, sizeof(dataToRead)
        // will return the correct size of the array in bytes.
        //---------------------------------------------------------
        template<typename T> void readCanPayloadBits(T &dataToRead, uint16_t startBit, uint16_t bitSize, uint16_t arraySize = 1)
        {
            // Access the transport-owned payload.
            unsigned char* payloadPointer = dTransportAdapter->getRxDataPointer();
            
            // Reading more bits than the dataToRead object can hold
            if(bitSize > sizeof(*getDataPointer(dataToRead))*8*arraySize)
            {
                bitSize = sizeof(*getDataPointer(dataToRead))*8*arraySize;
                warnExceedDataSize("VsiCanFdGateway::readCanPayloadBits",
                    __LINE__, __FILE__ );
            }
            
            // Reading more bits than the payload size
            if (startBit + bitSize > 8*CAN_FD_PAYLOAD_NUM_BYTES)
            {
                bitSize = 8*CAN_FD_PAYLOAD_NUM_BYTES - startBit;
                warnExceedPayloadSize("VsiCanFdGateway::readCanPayloadBits",
                    __LINE__, __FILE__ );
            }

            // Access the received payload length.
            unsigned int canPayloadDlc = dTransportAdapter->getRxDataLength();
            
            // Reading more data than the received DLC
            if (canPayloadDlc < ceil((startBit+bitSize)/8))
            {
                warnExceedDlc("VsiCanFdGateway::readCanPayloadBits",
                    __LINE__, __FILE__ );
            }

            unsigned char* dataPointer = reinterpret_cast<unsigned char*>(getDataPointer(dataToRead));
            copyBitsFromPtrToPtr(payloadPointer, dataPointer, startBit, bitSize, startBit, 0);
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
            VSI_WARN(MSG_VSI_CAN_GATEWAY, messageBuffer);
        }

        void warnExceedDlc(
            const char *functionName,
            int line,
            const char *file)
        {
            char messageBuffer[1024];
            sprintf(messageBuffer,
            "%s: attempting to access bits exceeding the size of the CAN packet's DLC field. "
            "Possible corruption in read data. [line #%d of '%s']. "
            "\n", functionName, line, file);
            VSI_WARN(MSG_VSI_CAN_GATEWAY, messageBuffer);
        }

};

//---------------------------------------------------------
// Method: setCanPayloadBits()
// This method is a template specialization for the string datatype
// of the setCanPayloadBits() method. It sets the payload of the
// "dTxCanPacket" to the string starting at the bit number "startBit"
// argument to the bit number "startBit+bitSize" argument
//---------------------------------------------------------
template <> inline void VsiCanFdGateway::setCanPayloadBits<std::string>(std::string &dataToSet, uint16_t startBit, uint16_t bitSize)
{ 
    // If the payload startBit is larger than the payload size then return
    if (startBit >= 8*CAN_FD_PAYLOAD_NUM_BYTES)
    {
        return;
    }
    // If the startBit + bitSize is larger than the payload size then set the
    // bitSize to the remaining bits
    if (startBit + bitSize > 8*CAN_FD_PAYLOAD_NUM_BYTES)
    {
        bitSize = 8*CAN_FD_PAYLOAD_NUM_BYTES - startBit;
        warnExceedPayloadSize("VsiCanFdGateway::setCanPayloadBits",
            __LINE__, __FILE__ );
    }
    // if the bitSize is larger than the payload size then set the bitSize to 
    // the payload size + 1 (to include the null terminator)
    if (bitSize > (dataToSet.length() + 1) * 8)
    {
        bitSize = (dataToSet.length() + 1) * 8;
    }

    // The theoretical max number bits we can write is the payload size in bits
    uint16_t maxBits = CAN_FD_PAYLOAD_NUM_BYTES * 8;
    
    unsigned char* payloadPointer = dTransportAdapter->getTxDataPointer();
    setStringPayloadValue(dataToSet, payloadPointer, startBit, bitSize, maxBits);
}

//---------------------------------------------------------
// Method: readCanPayloadBits()
// This method is a template specialization for the string datatype
// of the readCanPayloadBits() method. It reads the payload of the
// "dTxCanTrans" starting at the bit number "startBit" argument to the
// bit number "startBit+bitSize" argument and then it stores the result
// in the passed argument "dataToRead".
// The arraySize argument is used only in case of sending a
// dynamically-allocated arrays, because in that case, the size of 
// dataToRead is equal to the size of the data type the pointer is
// pointing to, so we pass the size of the array to get the correct
// size of the data to read. In case of static arrays, sizeof(dataToRead)
// will return the correct size of the array in bytes.
//---------------------------------------------------------
template <> inline void VsiCanFdGateway::readCanPayloadBits<std::string>(std::string &dataToRead, uint16_t startBit, uint16_t bitSize, uint16_t arraySize)
{
    // Clear the destination string
    dataToRead.clear();
    
    // Access the received payload length.
    unsigned int canPayloadDlc = dTransportAdapter->getRxDataLength();
    // Reading more data than the received DLC
    if (canPayloadDlc < ceil((startBit+bitSize)/8))
    {
        warnExceedDlc("VsiCanFdGateway::readCanPayloadBits",
            __LINE__, __FILE__);
    }
    // Start bit exceeds the payload size
    if (startBit >= 8*CAN_FD_PAYLOAD_NUM_BYTES) 
    {
        warnExceedPayloadSize("VsiCanFdGateway::readCanPayloadBits",
            __LINE__, __FILE__ );
    }
    // Reading more bits than the payload size
    if (startBit + bitSize > 8*CAN_FD_PAYLOAD_NUM_BYTES) 
    {
        bitSize = 8*CAN_FD_PAYLOAD_NUM_BYTES - startBit;
        warnExceedPayloadSize("VsiCanFdGateway::readCanPayloadBits",
            __LINE__, __FILE__);
    }
    
    unsigned char* payloadPointer = dTransportAdapter->getRxDataPointer();
    readString(dataToRead, payloadPointer, startBit, bitSize);
}
#endif
