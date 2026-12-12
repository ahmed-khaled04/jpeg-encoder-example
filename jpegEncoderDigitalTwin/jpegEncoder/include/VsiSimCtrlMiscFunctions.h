//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2024 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//--------------------------------------------------------------------------//
#ifndef _VSI_SIMULATION_CONTROL_MISC_FUNCTIONS_H_
#define _VSI_SIMULATION_CONTROL_MISC_FUNCTIONS_H_

#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "VsiCommon.h"

#define DEFAULT_STEP_NS 1000
#define DEFAULT_VSI_ROUTE_INTERFACE_PORT_NUMBER 5000

void displayCopyrightMessage();
bool checkEnvVar(const char* envVar);
void displayReleaseVersion();
void parseComponentSigName(std::string &sInputValue, std::string &sComponentName, std::string &sSigName);
void warningVsiRouteSyncDisabled(const char *msg, int line, const char *file);
void warningUnknownConfigurationPacketReceived();
void warningNoInitializedMonitors();
void warningVsiRouteNotEnabled(const char* msg);
uint64_t stringToUint64( std::string sValue );
std::string getStringListFromVector(const std::vector<std::string>& stringVector);
void readPrefFile(const char* fileName, uint64_t& step, uint64_t& totalSimulationTime);
#endif // VSI_SIMULATION_CONTROL_MISC_FUNCTIONS_H