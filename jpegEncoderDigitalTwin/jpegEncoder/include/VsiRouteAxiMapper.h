
//---------------------------------------------------------------------------//
// Unpublished work. Copyright 2023 Siemens                                  //
//                                                                           //
// This material contains trade secrets or otherwise confidential            //
// information owned by Siemens Industry Software Inc. or its affiliates     //
// (collectively, "SISW"), or its licensors. Access to and use of this       //
// information is strictly limited as set forth in the Customer's applicable //
// agreements with SISW.                                                     //
//---------------------------------------------------------------------------//

#ifndef _VsiRouteAxiMapper_h
#define _VsiRouteAxiMapper_h

#include <stdio.h>

#define AXI_ADDRESS_SIZE 8
#define AXI_ADDRESS_BYTE 0
#define AXI_DATA_BYTE 8

enum VsiCommandType {
    VSI_COMMAND_READ = 1,
    VSI_COMMAND_WRITE = 0
};

enum VsiPortType {
    VSI_PORT_MASTER = 1,
    VSI_PORT_SLAVE = 0
};

enum VsiProtocolType {
    VSI_PROTOCOL_AXI = 0,
    VSI_PROTOCOL_INTERRUPT = 1,
    VSI_PROTOCOL_AHB = 2
};

struct VsiRouteHeaderBits{
    unsigned int reserved         : 3;
    unsigned int isTerminate      : 1;
    unsigned int aid              : 10;
    unsigned int isRead           : 1;
    unsigned int isMaster         : 1;
    unsigned int protocol         : 4;
    unsigned int rtlPortId        : 8;
    unsigned int rtlDtComponentId : 4;  
};

union VsiRouteHeader{
    VsiRouteHeaderBits headerStruct;
    unsigned int headerInt;
};

//_______________________                                      _______________
// class VsiRouteAxiMapper \____________________________________/ markma 7-11-23
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiRouteAxiMapper: Header mapper for AXI protocol
// ---------------------------------------------------------------------------
//
// This class is responsible for setting up the AXI header with the correct
// values to be sent over X_Protocol in the Address field.
//
// The AXI header is divided as follows:
// - 4 bits  - RTL DtComp (Digital Twin Component)
//               Represents the RTL DUT instance ID and is set in the VP side.
// - 8 bits  - RTL Port ID:
//               Represents the RTL port number of the DUT and is set in the
//               VP side.
// - 4 bits  - Protocol:
//               Holds the protocol type (i.e. AXI = 0, Interrupt = 1, AHB = 2)
// - 1 bit   - Master/Slave:
//               Sender is Master/Slave (i.e. Slave = 0, Master = 1)
// - 1 bit   - Read/Write:
//               Read or Write. (i.e. Write = 0, Read = 1)
// - 14 bits - Reserved:
//               Extra bits that we don't currently use but could be usefull
//               in the future.
//----------------------------------------------------------------------------

class VsiRouteAxiMapper
{
  private:
    VsiRouteHeader fullHeader;

  public:
    //-------------------------------------------
    // Constructors/Destructors

    VsiRouteAxiMapper();
    ~VsiRouteAxiMapper();

    //-------------------------------------------
    // Setters and getters to the AXI header fields in "fullHeader"

    void setRtlDtComp( int value );
    void setRtlPortId( int value );
    void setProtocol( int value );
    void setMasterOrSlave( int value );
    void setReadOrWrite( int value );
    void setAddressId( int value );
    void setTerminate( int value );

    void setFullHeader( unsigned int value );
    void setFullHeader(
        int rtlDtComp,
        int rtlPortId,
        int protocol,
        int masterOrSlave,
        int readOrWrite );

    int getRtlDtComp();
    int getRtlPortId();
    int getProtocol();
    int getMasterOrSlave();
    int getReadOrWrite();
    int getAddressId();
    int getTerminate();

    unsigned int getFullHeader();

    //-------------------------------------------
    // Prints out all AXI header fields in "fullHeader"

    void print( char headerContent[] );
};

#endif // _VsiRouteAxiMapper_h
