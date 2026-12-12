//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiCommonPythonApi_h
#define _VsiCommonPythonApi_h

#include <Python.h>

#include <memory>

//----------------------------------------------------------------------------
// Class VsiCommonPythonApi
// Abstract strategy behind the Python module "VsiCommonPythonApi". The module
// (VsiCommonPythonApi.cxx) exposes the same Python functions for every
// transport and delegates each of them to the strategy installed with
// setInstance(): VsiCommonTlmPythonApi (TLM FabricServer) or
// VsiCommonSilkitPythonApi (SIL Kit). Python components therefore stay
// transport-agnostic:
//   connectToServer() -> waitForReset() ->
//   { waitForNextSimulationStep() -> application work ->
//     completeSimulationStep() }*
//   TLM keeps its existing advanceSimulation() behavior; its
//   waitForNextSimulationStep() implementation is a compatibility no-op.
//
// Every method is called from Python with the GIL held and returns a new
// Python object, or NULL with a Python exception set.
//----------------------------------------------------------------------------
class VsiCommonPythonApi
{
    public:
        virtual ~VsiCommonPythonApi() {}

        // Name of the transport ("tlm" or "silkit"), exposed to Python as
        // the "transport" attribute of the module.
        virtual const char* getTransportName() const = 0;

        // Connects to the transport. "args" are the arguments of the Python call,
        // which are transport-specific. Returns a capsule holding the session
        // that is passed to the protocol gateways' initialize().
        virtual PyObject* connectToServer(PyObject* args) = 0;

        // Waits until the simulation is ready to run. Returns 1 on success.
        virtual PyObject* waitForReset() = 0;

        // Starts the transport lifecycle without waiting for its starting
        // callback. Use waitForApplicationStart() when an async component
        // needs to wait for that callback.
        virtual PyObject* startLifecycle() = 0;

        // Waits for an asynchronous component's starting callback.
        virtual PyObject* waitForApplicationStart() = 0;

        // Waits for the next SIL Kit simulation-step grant. This is a
        // compatibility no-op for TLM.
        virtual PyObject* waitForNextSimulationStep() = 0;

        // Advances TLM transport time or sleeps for the requested duration
        // when using SIL Kit. Returns 1 on success.
        virtual PyObject* advanceSimulation(PyObject* args) = 0;

        // Completes the current SIL Kit simulation step. This is a no-op for
        // TLM, which has no explicit step-completion operation.
        virtual PyObject* completeSimulationStep() = 0;

        virtual PyObject* getSimulationTimeInNs() = 0;
        virtual PyObject* getTotalSimulationTime() = 0;
        virtual PyObject* getSimulationStep() = 0;
        virtual PyObject* isStopRequested() = 0;

        // Terminates the connection and frees the transport's objects.
        // Returns 1 on success.
        virtual PyObject* terminate() = 0;

        // The strategy used by the Python module. The module owns the
        // installed strategy and releases it when it is deallocated.
        static void setInstance(std::unique_ptr<VsiCommonPythonApi> instance);
        static VsiCommonPythonApi* getInstance();
        static void releaseInstance();
};

#endif // _VsiCommonPythonApi_h
