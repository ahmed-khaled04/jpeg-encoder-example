//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _GenericFmi3Master_h
#define _GenericFmi3Master_h

#include <iostream>
#include <fstream>
#include <vector>
#include <map>
#include <string>
#include <cstring>
#include <algorithm>
#include "fmilib.h"
#define FMI3_FUNCTION_PREFIX fmiTap
#include "FMI3/fmi3Functions.h"

#include "fmiTransport.h"
#include "rapidxml.hpp"

#include "VsiCommon.h"

using namespace rapidxml;

struct FmuParameterValue {
    enum Type { 
        BOOLEAN, DOUBLE, 
        FLOAT, STRING,
        UINT8_T, UINT16_T,
        UINT32_T, UINT64_T,
        INT8_T, INT16_T,
        INT32_T, INT64_T } type;
    union {
        bool boolValue;
        double doubleValue;
        float floatValue;
        int8_t int8Value;
        int16_t int16Value;
        int32_t int32Value;
        int64_t int64Value;
        uint8_t uint8Value;
        uint16_t uint16Value;
        uint32_t uint32Value;
        uint64_t uint64Value;
        std::string* stringValue;
    };
    unsigned int arraySize;

    /*************************************************************************/
    // Constructors
    /*************************************************************************/
    // Default constructor
    FmuParameterValue() : type(INT64_T), int64Value(0) {}

    // Constructor for boolean value
    FmuParameterValue(bool value) : type(BOOLEAN), boolValue(value) {}
    // Constructor for double value
    FmuParameterValue(double value) : type(DOUBLE), doubleValue(value) {}
    // Constructor for float value
    FmuParameterValue(float value) : type(FLOAT), floatValue(value) {}
    // Constructor for int8_t value
    FmuParameterValue(int8_t value) : type(INT8_T), int8Value(value) {}
    // Constructor for int16_t value
    FmuParameterValue(int16_t value) : type(INT16_T), int16Value(value) {}
    // Constructor for int32_t value
    FmuParameterValue(int32_t value) : type(INT32_T), int32Value(value) {}
    // Constructor for int64_t value
    FmuParameterValue(int64_t value) : type(INT64_T), int64Value(value) {}
    // Constructor for uint8_t value
    FmuParameterValue(uint8_t value) : type(UINT8_T), uint8Value(value) {}
    // Constructor for uint16_t value
    FmuParameterValue(uint16_t value) : type(UINT16_T), uint16Value(value) {}
    // Constructor for uint32_t value
    FmuParameterValue(uint32_t value) : type(UINT32_T), uint32Value(value) {}
    // Constructor for uint64_t value
    FmuParameterValue(uint64_t value) : type(UINT64_T), uint64Value(value) {}
    // Constructor for string value
    FmuParameterValue(std::string value) : type(STRING) {
        stringValue = new std::string(value);
    }

    /*************************************************************************/
    // Destructor
    /*************************************************************************/
    ~FmuParameterValue() {
        if (type == STRING) {
            delete stringValue;
        }
    }
};


class VsiFmi3Master
{
    private:
        void *fmiChannel;
        void *fmiSession;
        void *fmu;

        fmi3String fmuInstanceName;
        fmi3String fmuGuid;
        fmi3String fmiVersion;
        fmi3String fmiPlatformType;
        fmi3String fmuResourcesUri;
        fmi3Boolean visible;
        fmi3Boolean loggingOn;

        fmi3Instance fmuInstance;
        fmi3Float64 startTime;
        fmi3Float64 endTime;
        fmi3Float64 currentTime;
        fmi3Boolean isStopTimeDefined;
        fmi3Float64 relativeTolerance;

        xml_document<> modelDescriptionXml;
        xml_node<> * rootNode = NULL;

        std::map<std::string, unsigned int> valueReference;
        std::map<std::string, std::string> scalarVariableType;
        std::map<std::string, std::string> causality;
        std::map<std::string, double> minValue;
        std::map<std::string, double> maxValue;

        std::vector<std::string> inputs;
        std::vector<std::string> outputs;
        std::vector<std::string> parameters; 

        std::map<std::string, FmuParameterValue> fmuParameters;

        void parseXmlFile(std::string tmpPath);
        void createInputsOutputsAndParametersLists();

        void initializeFmuParameters();
        
        void errorCallFailed(
            const char *functionName,
            const char *callName,
            int line, const char *file ) const
        {   
            char messageBuffer[1024];
            sprintf( messageBuffer, 
                "%s: call to '%s' failed [line #%d of '%s'].\n",
                functionName, callName, line, file );
            VSI_RT_ERROR( MSG_VSI_FMI, messageBuffer );
        }

        void errorVarNotFound(
            const char *functionName,
            const char *variableName,
            int line, const char *file ) const
        {
            VSI_ERROR( MSG_VSI_FMI,
                "%s: Couldn't set/get variable '%s'; variable name not found "
                "[line #%d of '%s'].\n",
                functionName, variableName, line, file );
        }

        void errorOutOfRange(
            const char *functionName,
            const char *variableName,
            double max, double min,
            int line, const char *file ) const
        {
            VSI_ERROR( MSG_VSI_FMI,
                "%s: Variable name '%s' is out of the specified range "
                "of values [line #%d of '%s'].\n",
                functionName, variableName, line, file );
            VSI_ERROR( MSG_VSI_FMI, "The maximum value specified = %f\n", max );
            VSI_ERROR( MSG_VSI_FMI, "The minimum Value specified = %f\n", min );
        }

        void errorVarType(
            const char *functionName,
            const char *variableName,
            const char *expectedType,
            const char *actualType,
            int line, const char *file ) const
        {
            VSI_ERROR( MSG_VSI_FMI,
                "%s: Variable name '%s' is of type '%s' while the provided "
                "value is of type '%s' [line #%d of '%s'].\n",
                functionName, variableName,
                expectedType, actualType, line, file );
        }

    public:
    
        VsiFmi3Master(std::string fmuPath, std::string tmpPath, void *fmiSession = NULL, void *fmiChannel = NULL);
        ~VsiFmi3Master();

        void initialize();

        void setFmuResourcesUri(fmi3String fmuResourcesUri);
        void setFmuInstanceName(fmi3String fmuInstanceName);
        void setFmuVisible(fmi3Boolean visible);
        void setFmuLoggingOn(fmi3Boolean loggingOn);
        void setIsStopTimeDefined(fmi3Boolean isStopTimeDefined);
        void setStartTime(fmi3Float64 startTime);
        void setEndTime(fmi3Float64 endTime);
        void setRelativeTolerance(fmi3Float64 relativeTolerance);

        int getNumberOfInputs();
        int getNumberOfOutputs();
        int getNumberOfParameters();
        std::vector <std::string> getInputsNamesList();
        std::vector <std::string> getOutputsNamesList();
        std::vector <std::string> getParametersNamesList();
        
        void setFmuVariable (std::string variableName, bool value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, bool* value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, double value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, double* value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, float value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, float* value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, int64_t value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, int64_t* value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, int32_t value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, int32_t* value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, int16_t value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, int16_t* value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, int8_t value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, int8_t* value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, uint64_t value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, uint64_t* value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, uint32_t value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, uint32_t* value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, uint16_t value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, uint16_t* value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, uint8_t value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, uint8_t* value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, std::string* value, unsigned int arraySize = 1);
        void setFmuVariable (std::string variableName, std::string value, unsigned int arraySize = 1);


        
        void setFmuParameter (std::string variableName, bool value, unsigned int arraySize = 1);
        void setFmuParameter (std::string variableName, double value, unsigned int arraySize = 1);
        void setFmuParameter (std::string variableName, float value, unsigned int arraySize = 1);
        void setFmuParameter (std::string variableName, int8_t value, unsigned int arraySize = 1);
        void setFmuParameter (std::string variableName, int16_t value, unsigned int arraySize = 1);
        void setFmuParameter (std::string variableName, int32_t value, unsigned int arraySize = 1);
        void setFmuParameter (std::string variableName, int64_t value, unsigned int arraySize = 1);
        void setFmuParameter (std::string variableName, uint8_t value, unsigned int arraySize = 1);
        void setFmuParameter (std::string variableName, uint16_t value, unsigned int arraySize = 1);
        void setFmuParameter (std::string variableName, uint32_t value, unsigned int arraySize = 1);
        void setFmuParameter (std::string variableName, uint64_t value, unsigned int arraySize = 1);
        void setFmuParameter (std::string variableName, std::string value, unsigned int arraySize = 1);
        
        std::string getVariableType (std::string variableName);
        fmi3Float64 getCurrentTime ();

        template <class T>
        T  getFmuVariable(std::string variableName, unsigned int arraySize = 1);

        template<class T>
        T* getFmuVariableArray(std::string variableName, unsigned int arraySize);
        void advanceSimulationStep (const fmi3Float64 step);
};

// Marking the following functions as 'unused' to avoid warning messages
// during compilation
static void jm_log_debug_v(jm_callbacks* cb,
    const char* module, const char* fmt, va_list ap)             __attribute__((unused));
const char* jm_get_last_error(jm_callbacks*)                     __attribute__((unused));
const char* fmi3_get_types_platform()                            __attribute__((unused));
const char* fmi1_get_platform()                                  __attribute__((unused));
void jm_log_debug(jm_callbacks*, const char*, const char*, ...)  __attribute__((unused));
void jm_clear_last_error(jm_callbacks*)                          __attribute__((unused));
const char* fmi3_get_types_platform()                            __attribute__((unused));

#endif
