//============================================================================
// @(#) $Id: XlQueue.h 1985 2021-09-13 03:45:17Z jstickle $
//============================================================================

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

#ifndef _XlQueue_h
#define _XlQueue_h

#include <assert.h>

namespace XlVip {

//_______________                                             ________________
// class XlQueue \___________________________________________/ johnS 4-12-2010
// class XlQueueContainer
//
// Simple base class for anything to be managed in a FIFO queue.
// It is assumed in this implementation of a queue that the 1st
// entry in the queue is a dummy entry whose 'next' points to the queue
// and whose 'tail' points to the last entry in the queue.
//
// XlQueueContainer is an XlQueue parametrized to any data type T which it
// contains.
//----------------------------------------------------------------------------

class XlQueue {

  protected:

    XlQueue *dQueue;
    XlQueue *dNext;
    XlQueue *dTail;

  public:

    XlQueue() : dQueue(NULL), dNext(NULL), dTail(NULL) { }
    virtual ~XlQueue(){}

    void setNext( XlQueue *next ){ dNext = next; }
    void setTail( XlQueue *tail ){ dTail = tail; }
    XlQueue *next() const{ return dNext; }
    XlQueue *tail(){ return dTail; }

    void enqueue( XlQueue *queue, XlQueue *pred=NULL ) {

        // By default, use queue tail itself as predecessor.
        if( pred == NULL ){
            pred = queue->tail();
            if( pred == NULL )
                pred = queue;
        }

        // if( I'm not already enqueued ... )
        if( dQueue == NULL ){
            dQueue = queue;

            setNext( pred->next() );
            pred->setNext( this );

            if( next() == NULL ) queue->setTail( this );
        }

        // I'd better not be part of another queue ...
        else assert( dQueue == queue );
    }

    void dequeue(){
        // I'd better already be enqueued ...
        assert( dQueue );

        // Furthermore, I'd better at the head ...
        assert( dQueue->next() == this );

        dQueue->setNext( next() );
        if( next() == NULL ) dQueue->setTail( NULL );
        dQueue = NULL;
    }

    void init() {
        dQueue = NULL;
        dNext = NULL;
        dTail = NULL;
    }

    int size() const {
        XlQueue *entry;
        int numEntries = 0;
        for( entry=dNext; entry; entry = entry->dNext, ++numEntries );
        return numEntries;
    }
};

template< typename T >
class XlQueueContainer : public XlQueue {
  public:
    T object;

    XlQueueContainer() {};
    ~XlQueueContainer() {};
};

};

#endif // _XlQueue_h
