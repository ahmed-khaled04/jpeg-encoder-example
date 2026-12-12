//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors.                                 //
//----------------------------------------------------------------------------//

#ifndef VSI_SIMULATION_BACKEND_H
#define VSI_SIMULATION_BACKEND_H

struct VsiSimCtrlParsedCommand;

class VsiSimulationBackend
{
public:
    virtual ~VsiSimulationBackend() = default;

    virtual bool executeCommand(VsiSimCtrlParsedCommand command) = 0;
};

#endif // VSI_SIMULATION_BACKEND_H
