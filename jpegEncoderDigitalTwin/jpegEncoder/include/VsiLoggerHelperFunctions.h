//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2025 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//
#ifndef VSI_LOGGER_HELPER_FUNCTIONS_H
#define VSI_LOGGER_HELPER_FUNCTIONS_H

#include <string>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <cstdio>
#include <queue>
#include <cstring>
#include <pthread.h>

#include "VsiPipeFactory.h"

// Exit request flag for NIT writer threads (defined in VsiNitWriter.cxx)
extern bool isWriterExitRequested;

#define VSI_LOGGER_EXIT_VALUE 0xFF

inline int numberOfWriterPipes = 0;
typedef struct {
    VsiPipe* pipe;
    std::string fileName;
    std::string logLine;
} WriterThreadArgs;

// Queue of WriterThreadArgs for the writer thread
inline std::queue<WriterThreadArgs> writerQueue;

inline pthread_t writerThread = 0;
inline pthread_mutex_t writerQueueMutex = PTHREAD_MUTEX_INITIALIZER;

inline void* writerThreadFunction(void* args);

// Creates the directory that would store all the created csv files.
inline void createDir (std::string& dirName)
{
    int tmpResult;
#ifdef _WIN32
    tmpResult = _mkdir(dirName.c_str());
#else
    tmpResult = mkdir(dirName.c_str(),0777);
#endif
    if (tmpResult < 0) {
        if (errno == EEXIST)
            return;
        else if (errno == EACCES) {
            VSI_ERROR(MSG_VSI_LOG,
                "Couldn't create directory \'%s\': "
                "Access permission denied\n", dirName.c_str());
        } else {
            VSI_ERROR(MSG_VSI_LOG,
                "Couldn't create directory \'%s\': "
                "Error number %d\n", dirName.c_str(), errno);
        }
    }
}

// Checks if file exists by trying to open a file stream and if opened then
// the file exists and returns true, the file stream is closed after that.
inline bool isFileExist (const std::string& name) {
#ifdef _WIN32
        DWORD fileAttr = GetFileAttributesA(name.c_str());
        return (fileAttr != INVALID_FILE_ATTRIBUTES && !(fileAttr & FILE_ATTRIBUTE_DIRECTORY));
#else
        if (FILE *tmpFile = fopen(name.c_str(), "r")) {
            fclose(tmpFile);
            return true;
        } else {
            return false;
        }
#endif
}

// Checks if directory exists.
inline bool isDirExist(const std::string& dirName)
{
#ifdef _WIN32
    DWORD fileAttr = GetFileAttributesA(dirName.c_str());
    return (fileAttr != INVALID_FILE_ATTRIBUTES && (fileAttr & FILE_ATTRIBUTE_DIRECTORY));
#else
    struct stat tmpInfo;
    int tmpStatRC = stat(dirName.c_str(), &tmpInfo);
    return (tmpStatRC == 0 && S_ISDIR(tmpInfo.st_mode));
#endif
}

// Sends log message through the named pipe using the defined protocol.
// The overrideExistingFile parameter is needed. the reason for that
// we usually open the CSV files in append mode, so we would like to
// differntiate between the first write to the file and the subsequent writes, 
// so that we can override the existing file on the first write if needed.
inline void sendLogMessage(VsiPipe* pipe, const std::string& fileName, const std::string& logLine, bool overrideExistingFile = false) {
    if (pipe == nullptr || pipe->getHandle() == INVALID_HANDLE_VALUE) {
        VSI_ERROR(MSG_VSI_LOG, "Pipe not initialized for IPC logging\n");
        return;
    }
    
    if (overrideExistingFile && isFileExist(fileName)){
        // Remove existing file
        if (remove(fileName.c_str()) != 0) {
            VSI_ERROR(MSG_VSI_LOG, "Failed to remove existing log file: %s\n", fileName.c_str());
        } else {
            VSI_DEBUG(MSG_VSI_LOG, "Existing log file removed: %s\n", fileName.c_str());
        }
    }
    // Create WriterThreadArgs
    WriterThreadArgs args;
    args.pipe = pipe;
    args.fileName = fileName;
    args.logLine = logLine;
    
    // Push the log message to the writer queue
    pthread_mutex_lock(&writerQueueMutex);
    writerQueue.push(args);
    pthread_mutex_unlock(&writerQueueMutex);
    return;
}


// Sets up the named pipe for IPC logging and returns the file descriptor.
inline VsiPipe* setupIpcLogging()
{
    // Check if directory exists, if not create it
    std::string dirName = "vsi.sim/_logs/vsi_analysis";
    if (!isDirExist(dirName)) {
        createDir(dirName);
    }
    // Create pipe instance
    VsiPipe* pipe = VsiPipeFactory::createPipe("vsiLoggerPipe");
    // Create the openMode
    VsiPipe::OpenMode openMode = VsiPipe::OpenMode::WRITE_ONLY;
    // Try to connect to the named pipe, retry if not available yet
    pipe->openClient(openMode, false);

    VSI_DEBUG(MSG_VSI_LOG, "IPC logging setup complete\n");
    numberOfWriterPipes++;
    // Start the PIPE writer thread only on the first writer pipe
    if (numberOfWriterPipes == 1) {
        if (pthread_create(&writerThread, NULL, writerThreadFunction, NULL) != 0) {
            VSI_ERROR(MSG_VSI_LOG, "Failed to create PIPE writer thread\n");

            delete pipe;
            return nullptr;
        }
    }
    return pipe;
}

// Sends logger exit message through the named pipe to signal termination.
inline void sendLoggerExitMessage(VsiPipe* pipe) {
    if (pipe == nullptr || pipe->getHandle() == INVALID_HANDLE_VALUE) {
        VSI_ERROR(MSG_VSI_LOG, "Pipe not initialized for IPC logging\n");
        return;
    }

    // Note: We do not close the pipe here because the writer thread 
    // may still have pending messages to send using this pipe. 
    // Instead, the pipe will be closed by the writer thread after it 
    // processes the EXIT message, ensuring that all log messages are sent 
    // before the pipe is closed and this is the last message handled.

    // Push the log message to the writer queue
    WriterThreadArgs args;
    args.pipe = pipe;
    args.fileName = "EXIT";
    args.logLine = "";

    pthread_mutex_lock(&writerQueueMutex);
    writerQueue.push(args);
    pthread_mutex_unlock(&writerQueueMutex);

    VSI_DEBUG(MSG_VSI_LOG, "All PIPE writer threads have exited\n");
    return;
}

void* writerThreadFunction(void* arg){
    VSI_DEBUG(MSG_VSI_LOG, "PIPE writer thread started\n");
    // Process log messages from the queue
#ifdef _WIN32
    while(!isWriterExitRequested)
#else
    while (true)
#endif
    {
       while(!writerQueue.empty()) {
            pthread_mutex_lock(&writerQueueMutex);
            WriterThreadArgs args = writerQueue.front();
            VsiPipe* pipe = args.pipe;
            writerQueue.pop();
            pthread_mutex_unlock(&writerQueueMutex);
            if (pipe == nullptr || pipe->getHandle() == INVALID_HANDLE_VALUE) {
                VSI_ERROR(MSG_VSI_LOG, "Pipe not initialized for IPC logging in writer thread\n");
                continue;
            }
            
            // if the fileName is "EXIT"
            // Then send exit message and close the pipe
            if (strcmp(args.fileName.c_str(), "EXIT") == 0) {
                numberOfWriterPipes--;
                uint16_t exitValue = VSI_LOGGER_EXIT_VALUE;
                // If last pipe send the exit message, close the pipe and close the thread
                if (numberOfWriterPipes == 0) {
                    VSI_DEBUG(MSG_VSI_LOG, "Last PIPE writer pipe in writer thread, Sending Exit Message\n");
                    if (pipe -> writeToPipeWithRetry(&exitValue, sizeof(exitValue)) != sizeof(exitValue)) {
                        VSI_ERROR(MSG_VSI_LOG, "Failed to send logger exit message through pipe\n");
                    } else {
                        VSI_DEBUG(MSG_VSI_LOG, "Logger exit message sent\n");
                    }
                    delete pipe;
                    return nullptr;
                }
                else {
                    VSI_DEBUG(MSG_VSI_LOG, "Not the last PIPE writer pipe in writer thread, closing this pipe and continuing\n");
                    // Close the pipe and decrement the number of writer pipes
                    delete pipe;
                }
            } else {
                // Calculate the size of the log message && size of file name
                uint16_t file_name_len = args.fileName.length();
                uint16_t line_len = args.logLine.length();

                // Send protocol fields in order
                ssize_t result1 = pipe->writeToPipeWithRetry(&file_name_len, sizeof(file_name_len));
                ssize_t result2 = pipe->writeToPipeWithRetry(&line_len, sizeof(line_len));
                ssize_t result3 = pipe->writeToPipeWithRetry(args.fileName.c_str(), file_name_len);
                ssize_t result4 = pipe->writeToPipeWithRetry(args.logLine.c_str(), line_len);
                
                if (result1 != sizeof(file_name_len) || result2 != sizeof(line_len) ||
                    result3 != (ssize_t)file_name_len || result4 != (ssize_t)line_len) {
                    VSI_ERROR(MSG_VSI_LOG, "Failed to send log message through pipe\n");
                }
            }
        }
        vsiSleep(1000); // Sleep briefly to avoid busy-waiting
    }
}
#endif // VSI_LOGGER_HELPER_FUNCTIONS_H