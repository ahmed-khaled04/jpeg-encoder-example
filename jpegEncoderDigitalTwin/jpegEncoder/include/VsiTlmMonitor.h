//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiTlmMonitor_h
#define _VsiTlmMonitor_h

#include "uvmc.h"
#include "ConvertVpiSimTime.h"
#include "XlVipUtilityClasses.h"

#include "VsiDatabase.h"

// ----------------------------------------------------------------------------                                     
// class VsiTlmMonitor 
// This is a parent class that defines the interface for a monitor that
// captures transactions that's fed into the analysis port, and sends them 
// to the VsiDatabase for processing to be updated with values and time stamps 
// accordingly to be printed out using specific commands from the VsiSimCtrl.
//----------------------------------------------------------------------------

class VsiTlmMonitor: 
        public sc_module,
        public virtual tlm::tlm_analysis_if<tlm::tlm_generic_payload>
{
  protected:

    // Flag to enable or disable printing out information
    bool dDisplayPacket;

    bool dEnableLogging;

  public:
    //---------------------------------------------------------
    // Constructors/Destructors

    VsiTlmMonitor( sc_module_name name, std::string protocolName );

    ~VsiTlmMonitor();

    virtual void write( const tlm::tlm_generic_payload &trans ) ;

    // Enables or disables printing out information
    void enableSnooping( bool displayPacket );

    virtual void enableLogging(bool enable);
    virtual void generateSourceryAnalyzerSchema();
    std::string dProtocolName;

    bool isLoggingEnabled() const { return dEnableLogging;}

};

#endif // _VsiTlmMonitor_h
