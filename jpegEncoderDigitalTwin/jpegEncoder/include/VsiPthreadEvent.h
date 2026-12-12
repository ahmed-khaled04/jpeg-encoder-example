//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiPthreadEvent_h
#define _VsiPthreadEvent_h

#include <pthread.h>
#include <stdio.h>

class VsiPthreadEvent
{
  private:
    bool dFlag;
    pthread_mutex_t dMutex;
    pthread_cond_t dCond;

  public:
    VsiPthreadEvent() : dFlag(false), dMutex(PTHREAD_MUTEX_INITIALIZER), dCond(PTHREAD_COND_INITIALIZER) {
        pthread_mutex_init(&dMutex, NULL);
        pthread_cond_init(&dCond, NULL);
    }
    ~VsiPthreadEvent() {
        pthread_mutex_destroy(&dMutex);
        pthread_cond_destroy(&dCond);
    }
    void wait();
    void notify();
};

#endif // _VsiPthreadEvent_h

