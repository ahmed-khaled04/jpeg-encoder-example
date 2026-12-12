//===========================================================================
// ConvertWallClockTime.h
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
 
#ifndef _ConvertWallClockTime_h
#define _ConvertWallClockTime_h

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/time.h>
#endif
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

//________________________                                     ______________
// ConvertWallClockTime() \___________________________________/ johnS 2-21-11
//
// This is a utility function that can capture the current wall clock time
// in seconds. This function is also has a wrapper declared
// as an ANSI C function and uses SV DPI C data types so that it can called
// directly from SystemVerilog to obtain the wall clock time since no
// such utility exists in the DPI standard.
//
// This function is useful for writing testbenches with builtin benchmark
// metrics that need to snapshot wall clock time at different phases
// of the simulation.
//---------------------------------------------------------------------------

uint64_t ConvertWallClockTime(void);

#ifdef __cplusplus
};
#endif

//_______________________                                       ______________
// class ConvertWallTime \_____________________________________/ johnS 12-1-23
//
// This is a class that controls utility function that returns a precision
// (chronograph) represention of wall clock time that is accurate down to ns.
// It parallels the user of ConvertVpiSimTime's 'convert' object used for 
// returning current simulated time in ns. This one returns current wall clock
// time with a high precision result.
//---------------------------------------------------------------------------

class ConvertWallTime {
    // CPU clock handle and resolution for wall clock benchmarking.
    double dOriginTime;

  public:
    //---------------------------------------------------------
    // Constructor
    ConvertWallTime();

    //---------------------------------------------------------
    // Initializor - to be called at appropriate time at beginning of sim.
    void initialize();

    //---------------------------------------------------------
    // Current time accessors: return current sim time in seconds as a double
    // precision quantity that is accurated down to ns.

    double timeInSecs() {
#ifdef _WIN32
        LARGE_INTEGER frequency;
        LARGE_INTEGER counter;

        QueryPerformanceFrequency(&frequency);
        QueryPerformanceCounter(&counter);

        return (double)counter.QuadPart / (double)frequency.QuadPart - dOriginTime;
#else
        struct timeval wallClockTime;

        int status = gettimeofday( &wallClockTime, NULL );

        if( status != 0 )
            errorOnSysCall( "::timeInSecs()",
                "gettimeofday()", "getting wall clock time",
                errno, __LINE__, __FILE__ );

        return (double)(wallClockTime.tv_sec)
            + (double)(wallClockTime.tv_usec)/1e6 - dOriginTime;
#endif
    }

  private:
    //---------------------------------------------------------
    // Error handlers
    //---------------------------------------------------------

    void errorOnSysCall(
        const char *functionName, const char *sysCallName, const char *reason,
        int errnoCode, int line, const char *file ) const
    {   
        fprintf( stdout, "XLVIP-FATAL %s: Error on sys call, '%s': '%s' "
            "[errno=%d perror()='%s' line #%d of '%s']\n",
            functionName, sysCallName, reason,
            errnoCode, strerror(errnoCode), line, file );
        exit( -1 );
    }
};

extern ConvertWallTime convertWallClock;

#endif // _ConvertWallClockTime_h_
