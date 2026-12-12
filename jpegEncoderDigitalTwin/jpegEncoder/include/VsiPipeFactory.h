//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//
#ifndef VSI_PIPE_FACTORY_H
#define VSI_PIPE_FACTORY_H

#include "VsiPipe.h"

//___________________                                         __________________
// class VsiPipeFactory \_____________________________________/ loaali78 24-11-25
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiPipeFactory: Factory for creating platform-specific pipes
// ---------------------------------------------------------------------------
//
// The ~class VsiPipeFactory~ provides a factory method to create the 
// appropriate pipe implementation based on the platform (Unix/Linux or Windows).
//----------------------------------------------------------------------------
class VsiPipeFactory {
public:
    // ---------------------------------------------------------------------------
    // Method: createPipe
    // Factory method to create a platform-specific pipe instance
    // Returns a pointer to VsiPipe (either VsiUnixPipe or VsiWinPipe)
    // The caller is responsible for deleting the returned pointer
    //----------------------------------------------------------------------------
    static VsiPipe* createPipe(const char* pipeName);
};

#endif // VSI_PIPE_FACTORY_H
