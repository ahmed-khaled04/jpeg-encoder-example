//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiProtocolLogger_h
#define _VsiProtocolLogger_h

#include <string>
#include <cstdio>
#include "VsiCommon.h"
#include "VsiLoggerHelperFunctions.h"

class VsiProtocolLogger {
protected:
    std::string _logFileName;
    std::string _protocolName;
    VsiPipe* _pipe;
    bool _isLoggingEnabled;

public:
    VsiProtocolLogger(const std::string& logFileName, const std::string& protocolName);
    virtual ~VsiProtocolLogger();

    // Enable or disable logging
    virtual void enableLogging(bool enable);
    
    // Generate schema for protocol analyzer
    virtual void generateSchema() = 0;

protected:
    // Common utility functions
    bool openNitPipe();
    void closeNitPipe();
    bool isNitPipeOpen() const { return _pipe != nullptr && _pipe->getHandle() != INVALID_HANDLE_VALUE; }
    
    // Error reporting
    void errorCannotOpenLogFile() const;
};

#endif // _VsiProtocolLogger_h
