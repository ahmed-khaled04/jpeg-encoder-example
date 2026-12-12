
//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2021 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//                                                                          //
// This material (reprints of pages, PDFs, complete code examples) may not  //
// be copied, distributed, or otherwise disclosed outside of the Customer’s //
// facilities without the express written permission of SISW, and may not   //
// be used in any way not expressly authorized by SISW.                     //
//--------------------------------------------------------------------------//

#ifndef _XlTimeAnalysis_h_
#define _XlTimeAnalysis_h_

#include <pthread.h>
#include <string.h>
#include <unistd.h>

#include "ConvertWallClockTime.h"

class XlTimeAnalysis {

  private:
    std::string dName;

    double dAccumulatedWallClockTime;
    double dTimeBeforeSendingToRtl;
    double dStartTime;
    bool dIsExit;
    bool dIsExcludedTime;

  public:
    bool dIsEnabled;
    bool dIsEnabledToFile;

  public:
    XlTimeAnalysis(const std::string name, bool isExcludedTime = false)
    : dName( name ),
      dAccumulatedWallClockTime( 0 ),
      dTimeBeforeSendingToRtl( 0 ),
      dStartTime( 0 ),
      dIsExit( false ),
      dIsExcludedTime( isExcludedTime ),
      dIsEnabled( false ),
      dIsEnabledToFile( false )
    {
        if( getenv("XL_TIME_ANALYSIS") ) dIsEnabled = true;

        if( getenv("XL_TIME_ANALYSIS_TO_FILE")) {
            dIsEnabled = true;
            pthread_t pthread;
            if (pthread_create(&pthread, NULL, writeAccumulatedTimeToFile, this) != 0) {
                fprintf (stdout, "=+= XLVIP-WARN: %s: Failed to create pthread\n",
                    dName.c_str()); 
                return;
            }
        }
    }

    ~XlTimeAnalysis() {
        dIsExit = true;
        print();
    }

    static void* writeAccumulatedTimeToFile(void* arg) {
        const char* timeAnalysisEnv = std::getenv("XL_TIME_ANALYSIS_TO_FILE");
        if( timeAnalysisEnv == NULL ) return NULL;

        XlTimeAnalysis* thisClass = static_cast<XlTimeAnalysis*>(arg);


        std::string timeAnalysisFileName =
            std::string(timeAnalysisEnv) + thisClass->dName + ".stats";
        fprintf(stdout, "+=+ XLVIP-INFO: %s: "
            "Redirecting accumulated wall clock time to file '%s'!\n",
            thisClass->dName.c_str(), timeAnalysisFileName.c_str());

        FILE* filePtr = fopen(timeAnalysisFileName.c_str(), "w");
            
        // Check if the file was opened successfully
        if (filePtr == NULL) {
            fprintf(stdout, "+=+ XLVIP-WARN: "
                "XlTimeAnalysis::writeAccumulatedTimeToFile(): "
                "Couldn't open file for write '%s'!\n",
                timeAnalysisFileName.c_str());
            return NULL;
        }

        double prevTime = 0;
        thisClass->dIsEnabledToFile = true;
        while(!thisClass->dIsExit) {
#ifdef _WIN32
            Sleep(1000);
#else
            sleep(1);
#endif
            if (thisClass->dAccumulatedWallClockTime == prevTime) continue;
            fprintf(filePtr, "Accumulated wall clock time = %f\n",
                thisClass->dAccumulatedWallClockTime); fflush(filePtr);
            prevTime = thisClass->dAccumulatedWallClockTime;
        }

        fprintf(filePtr,
            "Ending simulation at time %f\n",convertWallClock.timeInSecs());

        fclose(filePtr);
#ifdef DEBUG
        fprintf(stdout,
            "+=+ XLVIP-DEBUG: File '%s' has been closed successfully\n",
            timeAnalysisFileName.c_str());
#endif
        return NULL;
    }

    inline void capture() {
        if (!dIsEnabled) return;
        dTimeBeforeSendingToRtl = convertWallClock.timeInSecs();
    }

    inline void accumulate() {
        if (!dIsEnabled) return;
        dAccumulatedWallClockTime +=
            (convertWallClock.timeInSecs() - dTimeBeforeSendingToRtl);
    }

    double getAccumulatedWallClockTime() {
        return dAccumulatedWallClockTime;
    }

    inline void setStartTime() {
        dStartTime = convertWallClock.timeInSecs();
    }

    inline double getStartTime() {
        return dStartTime;
    }

    inline void print() {
        if (dIsEnabled && !dIsEnabledToFile) {
            if (dIsExcludedTime) {
                fprintf (stdout, "=+= XLVIP-INFO: %s: "
                    "Total time = %f, init time = %f, external time = %f, execution time = %f\n",
                    dName.c_str(), convertWallClock.timeInSecs(), dStartTime, dAccumulatedWallClockTime,
                    convertWallClock.timeInSecs() - dStartTime - dAccumulatedWallClockTime );
            } else {
                fprintf (stdout, "=+= XLVIP-INFO: %s: "
                    "Current wall clock time = %f, accumulated time = %f, start time = %f\n",
                    dName.c_str(), convertWallClock.timeInSecs(), 
                    dAccumulatedWallClockTime, dStartTime);
            }
        }
    }
};

#endif // _XlTimeAnalysis_h_

