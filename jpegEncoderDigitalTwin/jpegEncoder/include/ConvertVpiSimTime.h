//===========================================================================
// ConvertVpiSimTime.h
//===========================================================================

//-----------------------------------------------------------//
//   Copyright 2021 Siemens EDA                              //
//                                                           //
//   Licensed under the Apache License, Version 2.0 (the     //
//   "License"); you may not use this file except in         //
//   compliance with the License.  You may obtain a copy of  //
//   the License at                                          //
//                                                           //
//       http://www.apache.org/licenses/LICENSE-2.0          //
//                                                           //
//   Unless required by applicable law or agreed to in       //
//   writing, software distributed under the License is      //
//   distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR  //
//   CONDITIONS OF ANY KIND, either express or implied.      //
//   See the License for the specific language governing     //
//   permissions and limitations under the License.          //
//-----------------------------------------------------------//
 
#ifndef _ConvertVpiSimTime_h
#define _ConvertVpiSimTime_h

#ifdef _WIN32
#include "stdint.h"
#else
#include "inttypes.h"
#endif

//_________________________                                    ______________
// class ConvertVpiSimTime \__________________________________/ johnS 1-23-08
//
// This class uses standard vpi_get_time() and vpi_get(vpiTimePrecision,NULL)
// calls to obtain current simulation "time in NS" or "time in PS" in 
// accordance with traditional VPI usage from C++ testbench apps.
//
// By using these two VPI calls, this code is fully P1800 compliant in
// its manner of obtaining current time in either NS or PS. It also happens
// to be SCE-MI 2 compliant since SCE-MI 2 stipulates that these calls
// must be supported only for purposes of getting current simulation time
// and precision.
//---------------------------------------------------------------------------

class ConvertVpiSimTime {

  private:

    static unsigned isInitialized;
    static unsigned long long precisionConverterForNs[];
    static unsigned long long precisionConverterForPs[];

    unsigned long long timescaleFactorForNs;
    unsigned long long timescaleFactorForPs;

    bool useMultiplyForNs;
    bool useMultiplyForPs;

  public:
    // Current time accessor: return current sim time in
    // simulation units. 
    unsigned long long getTime() const;
    unsigned long long getHdlTime() const;

    //---------------------------------------------------------
    // Constructor
    ConvertVpiSimTime();

    //---------------------------------------------------------
    // Initializor - to be called at appropriate time at beginning of sim.
    void initialize();

    //---------------------------------------------------------
    // Current time accessors: return current sim time in
    // indicated units.

    unsigned long long timeInNs() {
        if( !isInitialized ) initialize();
        return useMultiplyForNs == true ?
            getTime() * timescaleFactorForNs :
            getTime() / timescaleFactorForNs ; 
    }

    unsigned long long timeInPs() {
        if( !isInitialized ) initialize();
        return useMultiplyForPs == true ?
            getTime() * timescaleFactorForPs :
            getTime() / timescaleFactorForPs ; 
    }

    unsigned long long hdlTimeInNs() {
        if( !isInitialized ) initialize();
        return useMultiplyForNs == true ?
            getHdlTime() * timescaleFactorForNs :
            getHdlTime() / timescaleFactorForNs ; 
    }

    unsigned long long hdlTimeInPs() {
        if( !isInitialized ) initialize();
        return useMultiplyForPs == true ?
            getHdlTime() * timescaleFactorForPs :
            getHdlTime() / timescaleFactorForPs ; 
    }
};

extern ConvertVpiSimTime convert;

#endif // _ConvertVpiSimTime_h_
