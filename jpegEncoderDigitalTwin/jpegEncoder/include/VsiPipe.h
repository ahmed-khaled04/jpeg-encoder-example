//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//
#ifndef VSI_PIPE_H
#define VSI_PIPE_H

#include <string>
#include <cstddef>
#include <vector>
#include <pthread.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
typedef HANDLE PIPE_HANDLE;
#else
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#define INVALID_HANDLE_VALUE -1
typedef int PIPE_HANDLE;
#endif

// Helper function to sleep for a given number of microseconds
inline void vsiSleep(unsigned int microseconds) {
#ifdef _WIN32
    Sleep(microseconds / 1000);
#else
    usleep(microseconds);
#endif
}
//___________________                                         __________________
// class VsiPipe     \_______________________________________/ loaali78 23-11-25
//----------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Title: class VsiPipe: VSI pipe wrapper base class for IPC communication
// ---------------------------------------------------------------------------
//
// The ~class VsiPipe~ is an abstract base class for handling the pipe
// communication between VSI components. Platform-specific implementations
// are provided through VsiUnixPipe and VsiWinPipe derived classes.
//----------------------------------------------------------------------------
class VsiPipe {
public:
    enum class OpenMode {
        READ_ONLY,
        WRITE_ONLY,
        READ_WRITE
    };

    VsiPipe(const char* pipeName);
    virtual ~VsiPipe();
    
    // Virtual Functions should be implemented based on platform
    virtual bool openClient(OpenMode mode, bool blocking = true) = 0;
    virtual bool openServer(OpenMode mode, bool blocking = true, bool allowMultipleInstances = false) = 0;
    virtual bool waitForConnection() = 0;
    virtual ssize_t read(void* buffer, size_t size, PIPE_HANDLE specificPipe = INVALID_HANDLE_VALUE) = 0;
    virtual ssize_t write(const void* buffer, size_t size) = 0;
    virtual void close() = 0;
    virtual PIPE_HANDLE isDataAvailable() = 0;
    virtual bool setNonBlocking() = 0;
    virtual std::string getCurrentWorkingDir() = 0;
    
    // Common utility methods
    bool isValid();
    PIPE_HANDLE getHandle() const;
    static std::string sanitizePathForPipeName(const std::string& fullPath);
    std::string getPipeName() const { return dPipeName; }
    ssize_t writeToPipeWithRetry(const void* buffer, size_t size, int maxRetries = 50);

protected:
    std::string dPipeName;
    bool dIsServer;
    PIPE_HANDLE dPipeFd;
};

#endif // VSI_PIPE_H