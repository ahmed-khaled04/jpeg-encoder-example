//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiMonitor_h
#define _VsiMonitor_h


#include "VsiDatabase.h"

// ----------------------------------------------------------------------------                                     
// class VsiMonitor
// This is a parent class that defines the interface for a monitor that
// captures transactions that's fed into the analysis port, and sends them 
// to the VsiDatabase for processing to be updated with values and time stamps 
// accordingly to be printed out using specific commands from the VsiSimCtrl.
//----------------------------------------------------------------------------

class VsiMonitor
{
  protected:

    // Flag to enable or disable printing out information
    bool dDisplayPacket;

    bool dEnableLogging;

  public:
    //---------------------------------------------------------
    // Constructors/Destructors

    VsiMonitor( std::string protocolName );

    ~VsiMonitor();

    virtual void write(unsigned char* payload) ;

    // Enables or disables printing out information
    void enableSnooping( bool displayPacket );

    virtual void enableLogging(bool enable);
    virtual void generateSourceryAnalyzerSchema();
    std::string dProtocolName;

    bool isLoggingEnabled() const { return dEnableLogging;}

};

#endif // _VsiMonitor_h
