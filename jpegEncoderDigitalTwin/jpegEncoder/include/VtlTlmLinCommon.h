//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2025 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//                                                                          //
// This material (reprints of pages, PDFs, complete code examples) may not  //
// be copied, distributed, or otherwise disclosed outside of the Customer’s //
// facilities without the express written permission of SISW, and may not   //
// be used in any way not expressly authorized by SISW.                     //
//--------------------------------------------------------------------------//

#ifndef _VtlTlmLinCommon_h
#define _VtlTlmLinCommon_h

#include "VtlLinCommon.h"

#define CHECKSUM_SIZE 1

namespace VtlTlmLinCommon {
    using namespace VtlLinCommon;


    // ---------------------------------------------------------
    // Method: getFrameChecksum()
    // This method gets the checksum of the frame.
    // ---------------------------------------------------------
    inline uint8_t getFrameChecksum( tlm_generic_payload &trans )
    {
        uint8_t frameChecksum = 0;
        uint8_t dataLength = trans.get_data_length();
        unsigned char* dataPointer = trans.get_data_ptr();
        memcpy( &frameChecksum, 
            dataPointer + dataLength - XL_LIN_CHECKSUM_SIZE, 
            XL_LIN_CHECKSUM_SIZE );

        return frameChecksum;
    }


    // ---------------------------------------------------------
    // Method: verifyChecksum()
    // This method verifies the checksum of the frame.
    // ---------------------------------------------------------
    inline bool verifyChecksum( tlm_generic_payload &trans )
    {
        uint8_t frameId = trans.get_address();
        unsigned char* frameData = trans.get_data_ptr();
        uint8_t frameLength = trans.get_data_length() - XL_LIN_CHECKSUM_SIZE;

        uint8_t frameChecksum = getFrameChecksum( trans );
        uint8_t calculatedChecksum = calculateChecksum( frameId, 
            frameData, 
            frameLength );

        return (frameChecksum == calculatedChecksum);
    }

    template<typename T>
    static void extractVectorFromTlmGp(
        tlm_generic_payload &trans,
        std::vector<T> &frameFilterVector) {

            unsigned char* tlmGpDataPtr = trans.get_data_ptr();
            size_t tlmGpDataLength = trans.get_data_length();
            size_t sizeOfFrameFilterVec = tlmGpDataLength / sizeof( T );
        
            T* frameFilter = reinterpret_cast<T*>( tlmGpDataPtr );
            frameFilterVector.assign( frameFilter, 
                frameFilter + sizeOfFrameFilterVec );
    }

    template<typename T>
    static void putVectorinTlmGp(
        tlm_generic_payload &trans,
        std::vector<T> &frameFilterVector) {

            size_t tlmGpDataLength = frameFilterVector.size() * sizeof( T );
            unsigned char* tlmGpDataPtr = new unsigned char[tlmGpDataLength];

            memcpy( tlmGpDataPtr, 
                frameFilterVector.data(), 
                tlmGpDataLength );

            trans.set_data_ptr( tlmGpDataPtr );
            trans.set_data_length( tlmGpDataLength );
            trans.set_streaming_width( tlmGpDataLength );
            trans.set_byte_enable_ptr( nullptr );
    }

    static inline void print(char* messageBuffer, const tlm_generic_payload &trans) 
    {
        unsigned char* data = trans.get_data_ptr();
        uint8_t dataLength  = (uint8_t)(trans.get_data_length() - CHECKSUM_SIZE);
        uint8_t linId = (uint8_t)trans.get_address();
        linId &= 0x3F;
        
        uint64_t messageCounter = sprintf(messageBuffer,
                "frameId=%d(0x%x) "
                "dataLength=%u",
                linId,
                linId,
                dataLength);

        if(data != nullptr && dataLength != 0) 
        {
            uint8_t checksum = 0;
            memcpy((unsigned char*)&checksum, data + dataLength, 1);

            messageCounter += sprintf(messageBuffer + messageCounter, " data=[");
            for (int i = 0; i < dataLength - 1; i++)
                messageCounter += sprintf(messageBuffer + messageCounter, "0x%x ",  data[i]);
            messageCounter += sprintf(messageBuffer + messageCounter, "0x%x], checksum=0x%x", data[dataLength - 1], checksum);
        }
    }
}

#endif // _VtlTlmLinCommon_h