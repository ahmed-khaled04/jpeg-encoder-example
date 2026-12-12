//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiRoutePortalDefs_h
#define _VsiRoutePortalDefs_h

#define vsiPrintError(...)   printf("=+= VSIROUTE-ERROR: "); printf(__VA_ARGS__); fflush(stdout);
#define vsiPrintInfo(...)    printf("=+= VSIROUTE-INFO: ");  printf(__VA_ARGS__); fflush(stdout);
#define vsiPrintWarning(...) printf("=+= VSIROUTE-WARN: ");  printf(__VA_ARGS__); fflush(stdout);
#define vsiPrintDebug(...)   printf("=+= VSIROUTE-DEBUG: "); printf(__VA_ARGS__); fflush(stdout);

#endif //_VsiRoutePortalDefs_h