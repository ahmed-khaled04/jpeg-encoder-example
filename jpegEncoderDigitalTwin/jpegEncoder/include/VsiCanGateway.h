//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiCanGateway_h
#define _VsiCanGateway_h

#include "VsiBitBasedGateway.h"
#include "VsiCanPacketTraits.h"
#include "VsiCanTransportAdapterTraits.h"
#include "VsiCanTransportAdapter.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

#define CAN_PAYLOAD_NUM_BYTES 8

class VsiCanGateway: public VsiBitBasedGateway
{
    private:
        std::unique_ptr<VsiCanTransportAdapter> dTransportAdapter;
        uint64_t dTxPayload;
        uint64_t dRxPayload;

        using TransportRxCallback = std::function<void(const void* rawPacket)>;
        template <typename TPacket>
        using ApplicationRxCallback = void (*)(TPacket& packet, void* context);
        TransportRxCallback dApplicationRxCallback;
        
        static void transportRxCallback(const void* packet, uint64_t payload, void* context);

    public:
        template <typename TSession>
        VsiCanGateway(TSession* session, const char* txConduitId = "", const char* rxConduitId = "")
            : dTransportAdapter(VsiCanTransportAdapterTraits<TSession>::create(session, txConduitId, rxConduitId))
        {
            dTxPayload = 0;
            dRxPayload = 0;
            dApplicationRxCallback = nullptr;
            
            dTransportAdapter->registerRxCallback(this, &VsiCanGateway::transportRxCallback);
        }

        virtual ~VsiCanGateway();

        // Methods for configuring and sending CAN packets.
        void enableFireAndForget(bool enable);
        void setCanId(uint32_t canId, bool isExtendedFrameId = false);
        void setCanPayload(uint64_t payload);
        void setDataLengthInBits(uint16_t dataLengthInBits);
        void sendCanPacket();

        template <typename TPacket>
        void registerRxCallback(void* context, ApplicationRxCallback<TPacket> callback)
        {
            // The transport uses void* because it supports different packet types.
            // This lambda connects that generic callback to the typed application callback:
            // it keeps the callback and its context, checks the received packet,
            // restores its TPacket type, and then calls the application code.
            dApplicationRxCallback = [context, callback](const void* packet)
            {
                if (packet == nullptr || callback == nullptr)
                    return;

                // The application callback expects a mutable TPacket reference.
                TPacket& typedPacket = *const_cast<TPacket*>(static_cast<const TPacket*>(packet));
                callback(typedPacket, context);
            };
        }

        template <typename TPacket>
        uint32_t getCanId(const TPacket& packet) const
        {
            return VsiCanPacketTraits<TPacket>::getCanId(packet);
        }

        template <typename TPacket>
        bool isExtendedFrame(const TPacket& packet) const
        {
            return VsiCanPacketTraits<TPacket>::isExtendedFrame(packet);
        }

        template <typename TPacket>
        uint8_t getDataLength(const TPacket& packet) const
        {
            return VsiCanPacketTraits<TPacket>::getDataLength(packet);
        }

        template <typename TPacket>
        uint8_t getFrameType(const TPacket& packet) const
        {
            return VsiCanPacketTraits<TPacket>::getFrameType(packet);
        }
        //---------------------------------------------------------
        // Method: setCanPayloadBits()
        // This method is a template specialization for the string datatype
        // of the setCanPayloadBits() method. It sets the payload of the
        // the current payload to the string starting at the bit number "startBit"
        // argument to the bit number "startBit+bitSize" argument
        //---------------------------------------------------------
        template<typename T> void setCanPayloadBits(T& dataToSet, uint8_t startBit, uint8_t bitSize)
        {
            unsigned char payloadPointer[CAN_PAYLOAD_NUM_BYTES];
            unsigned char* payloadData = reinterpret_cast<unsigned char*>(&dTxPayload);
            for (int i = 0; i < CAN_PAYLOAD_NUM_BYTES; i++)
            {
                payloadPointer[i] = payloadData[i];
            }

            if (startBit + bitSize > 8*CAN_PAYLOAD_NUM_BYTES)
            {
                bitSize = static_cast<uint8_t>(8*CAN_PAYLOAD_NUM_BYTES - startBit);
                warnExceedPayloadSize("VsiCanGateway::setCanPayloadBits", __LINE__, __FILE__);
            }

            unsigned char* dataPointer = reinterpret_cast<unsigned char*>(getDataPointer(dataToSet));
            copyBitsFromPtrToPtr(dataPointer, payloadPointer, startBit, bitSize, 0, startBit);
            dTxPayload = 0;
            for (int i = 0; i < CAN_PAYLOAD_NUM_BYTES; i++) 
            {
                dTxPayload |= static_cast<uint64_t>(payloadPointer[i]) << (i * 8);
            }

            if (dTransportAdapter.get() != nullptr)
            {
                dTransportAdapter->setCanPayload(dTxPayload);
            }
        }

        //---------------------------------------------------------
        // Method: readCanPayloadBits()
        // This method reads from the received payload starting at bit
        // number *startBit* argument to bit number *startBit+bitSize* argument
        // and then it stores the result in the passed argument *dataToRead*.
        // This method gives control over the payload at the bit level.
        // dataToRead: The read data will be copied into the dataToReadVariable.
        // startBit: The bit number at which we will start copying data from the
        // CAN packet payload into the dataToRead variable.
        // bitSize: The number of bits that will be copied from the CAN packet
        // payload into the dataToRead variable.
        //---------------------------------------------------------
        template<typename T> void readCanPayloadBits(T &dataToRead, uint8_t startBit, uint8_t bitSize, uint8_t arraySize = 1)
        {
            unsigned char payloadPointer[CAN_PAYLOAD_NUM_BYTES];
            unsigned char* payloadData = reinterpret_cast<unsigned char*>(&dRxPayload);
            for (int i = 0; i < CAN_PAYLOAD_NUM_BYTES; i++)
            {
                payloadPointer[i] = payloadData[i];
            }

            // Reading more bits than the dataToRead object can hold
            if(bitSize > sizeof(*getDataPointer(dataToRead))*8*arraySize)
            {
                bitSize = sizeof(*getDataPointer(dataToRead))*8*arraySize;
                warnExceedPayloadSize("VsiCanGateway::readCanPayloadBits",
                    __LINE__, __FILE__ );
            }

            // Reading more bits than the payload size
            if (startBit + bitSize > 8*CAN_PAYLOAD_NUM_BYTES)
            {
                bitSize = 8*CAN_PAYLOAD_NUM_BYTES - startBit;
                warnExceedPayloadSize("VsiCanGateway::readCanPayloadBits",
                    __LINE__, __FILE__ );
            }

            unsigned char* dataPointer = reinterpret_cast<unsigned char*>(getDataPointer(dataToRead));
            copyBitsFromPtrToPtr(payloadPointer, dataPointer, startBit, bitSize, startBit, 0);
        }

        void setCanPayloadBitsForStringArray(std::string* stringArray, uint16_t arraySize, uint16_t startBit, uint16_t bitSize);
        void readCanPayloadBitsForStringArray(std::string* stringArray, uint16_t arraySize, uint16_t startBit, uint16_t bitSize);
};

//---------------------------------------------------------
// Method: setCanPayloadBits()
// This method is a template specialization for the string datatype
// of the setCanPayloadBits() method. It sets the payload of the
// "dTxCanPacket" to the string starting at the bit number "startBit"
// argument to the bit number "startBit+bitSize" argument
//---------------------------------------------------------
template <> inline void VsiCanGateway::setCanPayloadBits<std::string>(std::string &dataToSet, uint8_t startBit, uint8_t bitSize)
{
    // If the payload startBit is larger than the payload size then return
    if (startBit >= 8*CAN_PAYLOAD_NUM_BYTES)
    {
        warnExceedPayloadSize("VsiCanGateway::setCanPayloadBits",
            __LINE__, __FILE__);
        return;
    }

    // If the startBit + bitSize is larger than the payload size then set the
    // bitSize to the remaining bits
    if (startBit + bitSize > 8*CAN_PAYLOAD_NUM_BYTES)
    {
        bitSize = static_cast<uint8_t>(8 * CAN_PAYLOAD_NUM_BYTES - startBit);
        warnExceedPayloadSize("VsiCanGateway::setCanPayloadBits",
            __LINE__, __FILE__ );
    }

    // if the bitSize is larger than the payload size then set the bitSize to 
    // the payload size
    if (bitSize > (dataToSet.length() + 1) * 8)
    {
        bitSize = static_cast<uint8_t>((dataToSet.length() + 1) * 8);
    }
    unsigned char payloadPointer[CAN_PAYLOAD_NUM_BYTES];
    unsigned char* payloadData = reinterpret_cast<unsigned char*>(&dTxPayload);
    for (int i = 0; i < CAN_PAYLOAD_NUM_BYTES; i++) 
    {
        payloadPointer[i] = payloadData[i];
    }

    uint16_t maxBits = 8*CAN_PAYLOAD_NUM_BYTES;
    setStringPayloadValue(dataToSet, payloadPointer, startBit, bitSize, maxBits);

    dTxPayload = 0;
    for (int i = 0; i < CAN_PAYLOAD_NUM_BYTES; i++) 
    {
        dTxPayload |= static_cast<uint64_t>(payloadPointer[i]) << (i * 8);
    }

    if (dTransportAdapter.get() != nullptr)
    {
        dTransportAdapter->setCanPayload(dTxPayload);
    }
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
template <> inline void VsiCanGateway::readCanPayloadBits<std::string>(std::string &dataToRead, uint8_t startBit, uint8_t bitSize, uint8_t arraySize)
{
    // Clear the destination string
    dataToRead.clear();
    
    // Start bit exceeds the payload size
    if (startBit >= 8*CAN_PAYLOAD_NUM_BYTES) 
    {
        warnExceedPayloadSize("VsiCanGateway::readCanPayloadBits",
            __LINE__, __FILE__ );
    }
    // Reading more bits than the payload size
    if (startBit + bitSize > 8*CAN_PAYLOAD_NUM_BYTES) 
    {
        bitSize = static_cast<uint8_t>(8 * CAN_PAYLOAD_NUM_BYTES - startBit);
        warnExceedPayloadSize("VsiCanGateway::readCanPayloadBits",
            __LINE__, __FILE__);
    }

    unsigned char payloadPointer[CAN_PAYLOAD_NUM_BYTES];
    unsigned char* payloadData = reinterpret_cast<unsigned char*>(&dRxPayload);
    for (int i = 0; i < CAN_PAYLOAD_NUM_BYTES; ++i)
    {
        payloadPointer[i] = payloadData[i];
    }

    readString(dataToRead, payloadPointer, startBit, bitSize);
}
#endif

