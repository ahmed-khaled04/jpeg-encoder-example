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

#ifndef _XlLinMasterFrame_h
#define _XlLinMasterFrame_h

#include <stdio.h>
#include <stdint.h>
#include <cstring>
#include <deque>
#include <map>

enum class XlLinFrameType
{
    LIN_UCF  = 0,
    LIN_ETF  = 1,
    LIN_SF   = 2,
    LIN_DF   = 3,
    LIN_USRF = 4,
    LIN_RES  = 5
};

//________________________                                    ________________
// class XlLinMasterFrame \__________________________________/ markma Jan-25
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class XlLinMasterFrame: LIN Master Frame Config
// ---------------------------------------------------------------------------
//
// The ~class XlLinMasterFrame~ is a LIN protocol specific configuration
// responsible for storing and managing the configuration of LIN Master frame.
// It encapsulates the setup of basic Master Frame parameters, including:
//  - Frame ID
//  - Frame Type
//  - Frame Time
//  - Frame Jitter
// It also stores other parameters that can be used while implementing the
// logic of the LIN Master node, including:
//  - isResponseReceived:
//      - A flag that can be set when a response is received on LIN bus.
//
// Multiple instances of this class can be created and stored in a schedule
// table to be transmitted on a LIN bus as LIN Master requests. 

// (begin inline source)

class XlLinMasterFrame {

// (end inline source)

  private:
    uint8_t dFrameId;
    XlLinFrameType dFrameType;
    bool dIsResponseReceived;

  public:
    uint64_t dFrameTime;
    uint64_t dFrameJitter;
    uint64_t dEtfCounter;

  public:
    XlLinMasterFrame(
        uint8_t frameId,
        XlLinFrameType frameType,
        uint64_t dFrameTime=1000,
        uint64_t dFrameJitter=0);

    ~XlLinMasterFrame();

    // Helper functions
    void print( char* messageBuffer );

    void setResponseReceived( bool flag ) { dIsResponseReceived = flag; }

    uint8_t getFrameId() { return dFrameId; }
    XlLinFrameType getFrameType() { return dFrameType; }
    bool isResponseReceived() { return dIsResponseReceived; }
    uint64_t getEtfCounter() { return dEtfCounter; }
    void setEtfCounter( uint64_t counter ) { dEtfCounter = counter; }
    void incrementEtfCounter() { dEtfCounter++; }
};

#endif // _XlLinMasterFrame_h
