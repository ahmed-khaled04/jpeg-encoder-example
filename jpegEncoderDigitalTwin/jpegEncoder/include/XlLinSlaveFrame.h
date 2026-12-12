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

#ifndef _XlLinSlaveFrame_h
#define _XlLinSlaveFrame_h

#include <stdio.h>
#include <stdint.h>
#include <cstring>
#include <map>
#include "VtlLinCommon.h"

#define CHECKSUM_SIZE 1

//_______________________                                    ________________
// class XlLinSlaveFrame \__________________________________/ markma Jan-25
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class XlLinSlaveFrame: LIN Slave Frame Config
// ---------------------------------------------------------------------------
//
// The ~class XlLinSlaveFrame~ is a LIN protocol specific configuration
// responsible for storing and managing the configuration of LIN Slave frame.
// It encapsulates the setup of basic Slave Frame parameters, including:
//  - Frame ID
//  - Frame Checksum
//  - Data Length
//  - Data Array
// It also stores other parameters that can be used while implementing the
// logic of the LIN Master node, including:
//  - isPublisher:
//      - A flag that describes whether this frame is a publisher or subscriber
//  - isUpdated:
//      - A flag that can be set when data is updated by Slave node.
//  - isSendUpdate:
//      - A flag that can be set when response is sent by Slave node.
//  - Callback function:
//      - A pointer to function that can be set through the class constructor
//        to be called when a Master request is received on the Slave node.
//
// Multiple instances of this class can be created and stored in a
// frame acceptance filter table to be transmitted as a response on a LIN bus
// when a Master request is received with a frame ID matching the instance
// frame id.

// (begin inline source)

class XlLinSlaveFrame {

// (end inline source)

  public:
    uint8_t dData[8];
    uint8_t dChecksum;
    typedef void (*XlLinSlaveRxCallbackType) (XlLinSlaveFrame* xlLinSlaveFrame, void *context);
    XlLinSlaveRxCallbackType dCallback;
    void *xlLinSlaveFrameCallbackContext;

  private:
    uint8_t dFrameId;
    uint8_t dDataLength;
    bool    dIsPublisher;
    bool    dIsUpdated;
    bool    dIsSendUpdate;

  public:
    XlLinSlaveFrame( 
      uint8_t frameId, 
      bool isPublisher, 
      uint8_t dataLength, 
      XlLinSlaveRxCallbackType=nullptr, 
      void *context=nullptr );
    ~XlLinSlaveFrame();

    // Setter functions
    //-----------------
    // This function takes a checksum value as argument and calculates
    // the checksum again internally, and a warning message is printed out
    // if the 2 values didn't match.
    void updateData( 
      uint8_t *data, 
      bool isSend=false );
    void setSendUpdate( uint8_t isSendUpdate );

    // Getter functions
    //-----------------
    uint8_t getFrameId()    { return dFrameId; }
    uint8_t getDataLength() { return dDataLength; }

    bool isUpdated()    { return dIsUpdated; }
    bool isSendUpdate() { return dIsSendUpdate; }
    bool isPublisher()  { return dIsPublisher; }

    // An empty buffer is passed to this function to be filled
    // with Slave frame configurations.
    void print( char* messageBuffer );

  private:
    void warningChecksumNoMatch(
        uint8_t providedCs, uint8_t calculatedCs )
    {
        char messageBuffer[1024];
        sprintf( messageBuffer, "LIN-WARN: "
            "Checksum provided [0x%x] doesn't match calculated [0x%x], "
            "provided checksum will be used!\n",
            providedCs, calculatedCs );
        printf( messageBuffer );
    }
    void errorFrameId(
        uint8_t id, const char *functionName, int line, const char *file)
    {
        char messageBuffer[1024];
        sprintf( messageBuffer, "LIN-ERROR: Error in function '%s', "
            "frame ID '%d' doesn't exist in the stored map "
            "[line #%d of '%s'].\n", functionName, id, line, file );
    }

};


#endif // _XlLinSlaveFrame_h
