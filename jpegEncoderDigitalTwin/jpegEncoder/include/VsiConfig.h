//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2023 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//--------------------------------------------------------------------------//
#ifndef _VsiConfig_h_
#define _VsiConfig_h_

#define CUSTOM_DATA_TYPE_MAX_SIZE 128

#define SIMULATION_STEP_COMMAND 0
#define TOTAL_SIMULATION_TIME_COMMAND 1
#define CUSTOM_DATA_TYPE_COMMAND 2
#define TERMINATE_COMMAND 3
#define CONFIGURATION_DONE_COMMAND 4
#define CLIENT_STEP_RATIO_COMMAND 5

struct ExchangedConfiguration {
  uint8_t command;
  enum Type { UINT64, DOUBLE } type;

  union
  {
      uint64_t intValue;
      double doubleValue;
  };
  // double value;
  char extraArg[CUSTOM_DATA_TYPE_MAX_SIZE] ;
};

#endif //_VsiConfig_h_