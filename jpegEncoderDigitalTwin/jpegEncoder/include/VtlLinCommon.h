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

#ifndef _VtlLinCommon_h
#define _VtlLinCommon_h

#define XL_LIN_CHECKSUM_SIZE 1
#define XL_LIN_MAX_DATA_SIZE 9

enum vtl_lin_errors {
    LIN_CHECKSUM_ERROR = 0,
    LIN_LENGTH_ERROR = 1,
    LIN_NO_RESPONSE = 2,
    LIN_BIT_ERROR = 3,
    LIN_UNSUPPORTED_ERROR = 4
};

namespace VtlLinCommon {
    // ---------------------------------------------------------
    // Method: calculateChecksum()
    // This method calculates the LIN checksum. The "isEnhanced"
    // flag switches between two methods of calculating the 
    // checksum. The first one is just the sum of the data bytes
    // and the second one is the sum of the data bytes and the
    // frame ID.
    // ---------------------------------------------------------
    inline uint8_t calculateChecksum( uint8_t id, unsigned char* data,
        uint8_t length, bool isEnhanced=true )
    {
        uint32_t sum = 0;

        for ( int i=0; i<length; i++ ) {
            sum += data[i];
        }

        if (isEnhanced) {
            sum += id;
        }
        
        while (sum > 0xFF) {
            sum = (sum & 0xFF) + (sum >> 8);
        }

        return static_cast<uint8_t>(~(sum & 0xFF));
    }


    // ---------------------------------------------------------
    // Method: getFramePidFromFrameId()
    // This method gets the PID from the frame ID.
    // ---------------------------------------------------------
    inline uint8_t getFramePidFromFrameId( uint8_t frameId ){
        // Extract ID bits
        uint8_t id0 = (frameId >> 0) & 1;
        uint8_t id1 = (frameId >> 1) & 1;
        uint8_t id2 = (frameId >> 2) & 1;
        uint8_t id3 = (frameId >> 3) & 1;
        uint8_t id4 = (frameId >> 4) & 1;
        uint8_t id5 = (frameId >> 5) & 1;

        // Compute parity bits
        uint8_t p0 = id0 ^ id1 ^ id2 ^ id4;
        uint8_t p1 = ~(id1 ^ id3 ^ id4 ^ id5) & 1;

        // Construct PID: P1 P0 ID5 ID4 ID3 ID2 ID1 ID0
        uint8_t pid = (p1 << 7) | (p0 << 6) | frameId;
        return pid;
    }


    inline uint8_t checkSubFrameError( unsigned char errorNumber ) {

        if( errorNumber & ( 0x1 << LIN_CHECKSUM_ERROR) ) {
            return LIN_CHECKSUM_ERROR;

         } else if( errorNumber & ( 0x1 << LIN_NO_RESPONSE) ) {
            return LIN_NO_RESPONSE;

        } else if( errorNumber & ( 0x1 << LIN_LENGTH_ERROR) ) {
            return LIN_LENGTH_ERROR;

        } else if( errorNumber & ( 0x1 << LIN_BIT_ERROR) ) {
            return LIN_BIT_ERROR;
        }
        return LIN_UNSUPPORTED_ERROR;
    }

    inline void printLinFrame(
        char* messageBuffer,
        unsigned frameId,
        uint8_t frameLength,
        unsigned char* dataPtr=nullptr ) {

        uint64_t messageCounter = 0;
        uint8_t dataLength = frameLength - XL_LIN_CHECKSUM_SIZE;

        messageCounter += sprintf( messageBuffer + messageCounter,
            "frameId=%d(0x%x) frameLength=%d(with checksum) ",
            frameId, frameId, frameLength );

        if( dataPtr != nullptr && dataLength > 1 ) {

            messageCounter += sprintf( messageBuffer + messageCounter,
                "checksum=%d(0x%x) data=[ ",
                dataPtr[dataLength], dataPtr[dataLength] );  
            
            size_t i;
            for( i=0; i<dataLength; i++) {
                messageCounter += sprintf( messageBuffer + messageCounter,
                    "%02d ", dataPtr[i] );
            }
            
            messageCounter += sprintf( messageBuffer + messageCounter, "]" );
        }
    }
}

#endif // _VtlLinCommon_h