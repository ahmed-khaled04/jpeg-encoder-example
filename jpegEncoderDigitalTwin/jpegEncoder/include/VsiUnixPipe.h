//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//
#ifndef VSI_UNIX_PIPE_H
#define VSI_UNIX_PIPE_H

#include "VsiPipe.h"


//___________________                                         __________________
// class VsiUnixPipe \_______________________________________/ loaali78 24-11-25
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiUnixPipe: Unix/Linux pipe implementation
// ---------------------------------------------------------------------------
//
// The ~class VsiUnixPipe~ provides Unix/Linux-specific implementation for
// pipe communication using FIFOs (named pipes).
//----------------------------------------------------------------------------
class VsiUnixPipe : public VsiPipe {
public:
    VsiUnixPipe(const char* pipeName);
    virtual ~VsiUnixPipe();

    virtual bool openClient(OpenMode mode, bool blocking = true) override;
    virtual bool openServer(OpenMode mode, bool blocking = true, bool allowMultipleInstances = false) override;
    virtual bool waitForConnection() override;
    virtual ssize_t read(void* buffer, size_t size, PIPE_HANDLE specificPipe = INVALID_HANDLE_VALUE) override;
    virtual ssize_t write(const void* buffer, size_t size) override;
    virtual void close() override;
    virtual PIPE_HANDLE isDataAvailable() override;
    virtual bool setNonBlocking() override;
    virtual std::string getCurrentWorkingDir() override;
};


#endif // VSI_UNIX_PIPE_H
