//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiSignalDataLogger_h
#define _VsiSignalDataLogger_h

#include <iostream>
#include <stdio.h>
#include <sstream>
#include <unistd.h>
#include <fcntl.h>      // for open()
#include <vector>

#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>

#include "stdint.h"

#include "VsiCommon.h"
#include "VsiLoggerHelperFunctions.h"
//___________________________                                  ________________
// class VsiSignalDataLogger \________________________________/ markma 10Aug22
//
// The ~class VsiSignalDataLogger~ is a pure C++ class for logging signal
// values with their timestamps in a csv file to be used in Codebench Sourcery
// Analyzer for a graphical display to each signal.
//
// The created csv file has a special structure accepted by a certain agent
// that can plot the signal values vs timestamp.
//----------------------------------------------------------------------------
const std::unordered_map<uint8_t, std::string> signalDirectionMap = {
  {1, "in"},
  {0, "out"},
  {2, "inout"}
};

class VsiSignalDataLogger
{
  private:
    VsiPipe* _pipe;

    bool _isLoggerEnabled;
    bool _isInitCalled;

    std::string _signalName;
    std::string _componentName;
    std::string _logFileName;
    std::vector<std::string> _signalHeadersString;
    std::string _dataType;
    std::string _valueSize;

    uint8_t _sigDirection;

    // Static members for shared resources
    // These are mainly used for logging multiple signals to a common CSV file
    // Since the current class is instantiated for each signal, we need to
    // share these resources among all instances of this class
    static bool _isCommonHeaderWritten;
  

  private:
    void _setupLogFile(std::string& dataType);
    void _setupTemporaryFiles(std::string& dataType);
    std::string _getGeneralEventHeaderString();
    std::string _getSignalEventString(std::string& dataType);
    std::string _getSignalEventHeaderForCommonSignalsCsv();
    template <typename DATA_TYPE> std::string _getSignalStringForCommonCsv(
        DATA_TYPE& value, uint64_t& timeStamp);

    std::vector<std::string> _getSignalHeaderStrings();
    template <typename DATA_TYPE> std::string _getSignalString(
        DATA_TYPE& value, uint64_t& timeStamp );
    template <typename DATA_TYPE> void _logSignal(
        DATA_TYPE& value, uint64_t& timeStamp );

  public:
    // -------------------------------------------------------------
    // Constructors/Destructors
    VsiSignalDataLogger ();
    ~VsiSignalDataLogger ();

    void enableLogger(bool flag);
    bool isLoggerEnabled();

    bool initLoggerFs(
        std::string& componentName,
        std::string& signalName,
        uint8_t& direction,
        std::string& dataType,
        unsigned valueSize);

    void closeLoggerFs();

    // Templates were not used here as these functions are called from another
    // class/file, and due to the separate compilation, the compiler doesn't
    // generate the actual code for a specific data type until it's needed,
    // resulting in an undefined symbols in the object file.
    void logSignal( int& value,      uint64_t& timeStamp );
    void logSignal( uint8_t& value,  uint64_t& timeStamp );
    void logSignal( int8_t& value,   uint64_t& timeStamp );
    void logSignal( uint16_t& value, uint64_t& timeStamp );
    void logSignal( int16_t& value,  uint64_t& timeStamp );
    void logSignal( uint32_t& value, uint64_t& timeStamp );
    void logSignal( uint64_t& value, uint64_t& timeStamp );
    void logSignal( int64_t& value,  uint64_t& timeStamp );
    void logSignal( double& value,   uint64_t& timeStamp );
    void logSignal( float& value,    uint64_t& timeStamp );
    void logSignal( bool& value,     uint64_t& timeStamp );
    void logSignal( std::string& value,     uint64_t& timeStamp );

  private:
    // Error handling
    void errorCannotLogSignal(
        const char* msg,
        const char* componentName,
        const char* signalName )
    {
        char messageBuffer[1024];
        sprintf(messageBuffer,
            "Cannot log signal '%s.%s'; %s",
            componentName, signalName, msg);
        VSI_ERROR(MSG_VSI_LOG, messageBuffer);
    }

};

#endif // _VsiSignalDataLogger_h

