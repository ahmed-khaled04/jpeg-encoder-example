//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiPwmMonitor_h
#define _VsiPwmMonitor_h

#include "VsiTlmMonitor.h"
#include "systemc.h"
#include "tlm.h"

#define PWM_FRAME_LENGTH 9
#define DUTY_CYCLE_INDEX 0
#define PERIOD_INDEX 1

struct ParsedSignalInfo 
{
    std::string componentName;
    std::string signalName;
    std::string subSignalName;
    
    bool isArrayElement;
    unsigned int arrayIndex;
};

//_____________________                                         _________________
// class VsiPwmMonitor \_______________________________________/ satarek July2025
//
// This class is responsible for capturing the PWM packet that propagates on 
// the PWM bus, update the signals in the database according to the read PWM
// packet, and display info about the PWM packet in case snooping is enabled.
//----------------------------------------------------------------------------

class VsiPwmMonitor: public VsiTlmMonitor
{
  private:
    uint8_t connectionId;
    VsiSignal* srcPeriodSignal = nullptr;
    VsiSignal* srcDutyCycleSignal = nullptr;
    VsiSignal* destPeriodSignal = nullptr;
    VsiSignal* destDutyCycleSignal = nullptr;
    bool initialized = false;
    
    // Helper functions
    ParsedSignalInfo parseSignalInfo(std::string componentSignal);
    VsiSignal* extractSignalInstance(ParsedSignalInfo parsedSignal);
    void initializePeriodAndDutyCycleSignals();
    bool isArrayElement(std::string signalName);
    std::string getSignalNameFromArrayElement(std::string signalName);
    unsigned int getArrayIndexFromArrayElement(std::string signalName);

  public:
    //---------------------------------------------------------
    // Constructors/Destructors
    VsiPwmMonitor(sc_module_name name, uint8_t connectionId);
    ~VsiPwmMonitor();

    // registered to the TLM Analysis component of the TLM PWM bus to capture
    // all the packets propagating on the bus.
    void write(const tlm::tlm_generic_payload &trans) override;

};

#endif // VsiPwmMonitor
