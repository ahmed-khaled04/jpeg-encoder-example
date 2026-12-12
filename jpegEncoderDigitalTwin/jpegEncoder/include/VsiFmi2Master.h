//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _GenericFmi2Master_h
#define _GenericFmi2Master_h

#include <iostream>
#include <fstream>
#include <vector>
#include <map>
#include <string>
#include <cstring>
#include <algorithm>
#include "fmilib.h"
#define FMI2_FUNCTION_PREFIX fmiTap
#include "FMI2/fmi2Functions.h"
#include "fmiTransport.h"
#include "rapidxml.hpp"

#include "VsiCommon.h"

using namespace rapidxml;


struct FmuParameterValue {
    enum Type { BOOLEAN, INT, DOUBLE, STRING } type;
    union {
        bool boolValue;
        int intValue;
        double doubleValue;
        const char* stringValue;
    };

    /*************************************************************************/
    // Constructors
    /*************************************************************************/
    // Default constructor
    FmuParameterValue() : type(INT), intValue(0) {}

    // Constructor for boolean value
    FmuParameterValue(bool value) : type(BOOLEAN), boolValue(value) {}
    // Constructor for integer value
    FmuParameterValue(int value) : type(INT), intValue(value) {}
    // Constructor for double value
    FmuParameterValue(double value) : type(DOUBLE), doubleValue(value) {}
    // Constructor for string value
    FmuParameterValue(const char* value) : type(STRING), stringValue(value) {
        stringValue = new char[strlen(value) + 1];
        strcpy(const_cast<char*>(stringValue), value);
    }

    /*************************************************************************/
    // Destructor
    /*************************************************************************/
    ~FmuParameterValue() {
        if (type == STRING) {
            delete[] stringValue;
        }
    }
};


class VsiFmi2Master
{
    private:
        void *fmiChannel;
        void *fmiSession;
        void *fmu;

        fmi2String fmuInstanceName;
        fmi2String fmuGuid;
        fmi2String fmiVersion;
        fmi2String fmiPlatformType;
        fmi2String fmuResourcesUri;
        fmi2Boolean visible;
        fmi2Boolean loggingOn;

        fmi2Component fmuInstance;
        fmi2Real startTime;
        fmi2Real endTime;
        fmi2Real currentTime;
        fmi2Boolean isStopTimeDefined;
        fmi2Real relativeTolerance;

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
    
        VsiFmi2Master(std::string fmuPath, std::string tmpPath, void *fmiSession = NULL, void *fmiChannel = NULL);
        ~VsiFmi2Master();

        void initialize();

        void setFmuResourcesUri(fmi2String fmuResourcesUri);
        void setFmuInstanceName(fmi2String fmuInstanceName);
        void setFmuVisible(fmi2Boolean visible);
        void setFmuLoggingOn(fmi2Boolean loggingOn);
        void setIsStopTimeDefined(fmi2Boolean isStopTimeDefined);
        void setStartTime(fmi2Real startTime);
        void setEndTime(fmi2Real endTime);
        void setRelativeTolerance(fmi2Real relativeTolerance);

        int getNumberOfInputs();
        int getNumberOfOutputs();
        int getNumberOfParameters();
        std::vector <std::string> getInputsNamesList();
        std::vector <std::string> getOutputsNamesList();
        std::vector <std::string> getParametersNamesList();
        
        void setFmuVariable (std::string variableName, bool value);
        void setFmuVariable (std::string variableName, double value);
        void setFmuVariable (std::string variableName, int value);
        void setFmuVariable (std::string variableName, const char* value);
        
        void setFmuParameter (std::string variableName, bool value);
        void setFmuParameter (std::string variableName, double value);
        void setFmuParameter (std::string variableName, int value);
        void setFmuParameter (std::string variableName, const char* value);
        
        std::string getVariableType (std::string variableName);
        fmi2Real getCurrentTime ();

        template <class T>
        T  getFmuVariable(std::string variableName);
        
        void advanceSimulationStep (const fmi2Real step);
};

// Marking the following functions as 'unused' to avoid warning messages
// during compilation
static void jm_log_debug_v(jm_callbacks* cb,
    const char* module, const char* fmt, va_list ap)             __attribute__((unused));
const char* jm_get_last_error(jm_callbacks*)                     __attribute__((unused));
const char* fmi2_get_types_platform()                            __attribute__((unused));
const char* fmi1_get_platform()                                  __attribute__((unused));
void jm_log_debug(jm_callbacks*, const char*, const char*, ...)  __attribute__((unused));
void jm_clear_last_error(jm_callbacks*)                          __attribute__((unused));
const char* fmi2_get_types_platform()                            __attribute__((unused));

#endif
