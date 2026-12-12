//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiGenericPayloadMonitor_h
#define _VsiGenericPayloadMonitor_h

#include "VsiTlmMonitor.h"
#include "XlTlmGenericPayloadConfig.h"
#include "VsiPointToPointProtocolMonitor.h"

#include <set>

#define BASE_MESSAGE_BUFFER_SIZE 256
#define CHARS_PER_BYTE 5

//________________________________                            _________________
// class VsiGenericPayloadMonitor \__________________________/ aelashry Oct25
//
// This class is responsible for capturing the packets that propagates through
// the switch, updates the signals in the database according to the monitored 
// packet and its source and destination component IDs, and display the packet
// info in case snooping is enabled.
//----------------------------------------------------------------------------

class VsiGenericPayloadMonitor : public VsiTlmMonitor
{
  private:
    uint32_t connectionId;
    VsiPointToPointProtocolMonitor* pointToPointProtocolMonitor;
    std::set<uint32_t> dIgnoredComponentIds;

  public:
    //---------------------------------------------------------
    // Constructors/Destructors
    VsiGenericPayloadMonitor(sc_module_name name);
    ~VsiGenericPayloadMonitor();

    void write(const tlm::tlm_generic_payload &trans) override;
    void print(XlTlmGenericPayloadConfig* genericPayloadConfig, 
                char* messageBuffer, 
                const tlm::tlm_generic_payload &trans);
    bool isConnectionIdExistInMap(uint64_t connectionId);
    void addIgnoredComponentId(uint32_t componentId);
    bool hasIgnoredComponents() const;

};

#endif // _VsiGenericPayloadMonitor_h

