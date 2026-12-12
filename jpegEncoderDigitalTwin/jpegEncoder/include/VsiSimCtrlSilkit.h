//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//
#ifndef _VsiSimCtrlSilkit_h
#define _VsiSimCtrlSilkit_h
#include "VsiSilkitSession.h"
#include "VsiSimCtrlSilkitCmdExec.h"
#include "VsiSimCtrlInputParser.h"
#include "VsiSimulationBackend.h"
#include "VsiCanMonitor.h"
#include "VsiCanFdMonitor.h"
#include "VsiEthMonitor.h"
#include <chrono>
#include <cstdint>
#include <string>
#include <vector>
// Forward declarations for SilKit frame events
namespace SilKit {
namespace Services {
namespace Can {
    struct CanFrameEvent;
}
namespace Ethernet {
    struct EthernetFrameEvent;
}}}

class VsiDatabase;
//----------------------------------------------------------------------------
// Class VsiSimCtrlSilkit
// This class acts as the simulation orchestrator and centralized monitor
// for the Vector SIL Kit transport layer. It coordinates participant lifecycles,
// controls virtual time advancement, captures network traffic traces,
// and interfaces with VsiSimCtrlInputParser to provide the interactive
// VSISim> prompt.
//
// The main control flow is:
// 1. Create the SilKit session and register the simulation-step callback.
// 2. Start the input loop, which turns run, step, and exit commands into
//    execution-state updates.
// 3. Let the SilKit callback advance one granted step at a time. It pauses at
//    the requested target and wakes the command thread when that target is met.
// 4. Complete each step so SilKit can advance, or stop the lifecycle on exit.
//----------------------------------------------------------------------------
class VsiSimCtrlSilkit : public VsiSimulationBackend
{
    private:
        VsiDatabase* dVsiDatabase;
        VsiCanMonitor* dCanMonitor;
        VsiCanFdMonitor* dCanFdMonitor;
        VsiEthMonitor* dEthernetMonitor;
        VsiSilKitSession* dSession;
        VsiSimCtrlSilkitCmdExec* dCmdExec;
        VsiSimCtrlInputParser* dInputParser;
        std::string dCmdFilePath;
        uint64_t dStep;
        uint64_t dTotalSimulationTime;
        bool dLifecycleStarted;
    public:
        //---------------------------------------------------------------------
        // Constructor & Destructor
        // Creates the session, initializes execution state, and registers the
        // callback used to drive simulation time.
        //---------------------------------------------------------------------
        VsiSimCtrlSilkit(const char* registryUri,
                            const std::string& cmdFilePath,
                            const std::string& signalFilePath,
                            const char* prefFilePath = "pref.cvsi",
                            bool hasSynchronizedParticipants = true);
        virtual ~VsiSimCtrlSilkit();

        //---------------------------------------------------------------------
        // Orchestration & Monitoring Setup
        // Configures the participants that must be ready before coordinated
        // time advancement is allowed.
        //---------------------------------------------------------------------
        void setupOrchestration(const std::vector<std::string>& requiredParticipants);
        // Creates passive CAN and Ethernet controllers for the requested networks.
        void setupStaticMonitoring(const std::vector<std::string>& canNetworks,
                                   const std::vector<std::string>& ethernetNetworks);
        //---------------------------------------------------------------------
        // Simulation Execution Commands
        // Starts or advances simulation time and waits for the requested
        // operation to finish.
        //---------------------------------------------------------------------
        bool executeCommand(VsiSimCtrlParsedCommand command) override;

        // Returns the latest virtual time reported by SilKit.
        std::uint64_t getCurrentTimeNs() const;
        // Reports whether any configured participant uses synchronized time.
        bool hasSynchronizedParticipants() const;

        // Runs the command parser and dispatches user commands.
        void startInteractiveLoop();

        // Handles a granted SilKit simulation step on the controller instance.
        void onSimulationStep(std::chrono::nanoseconds now,
                      std::chrono::nanoseconds duration);

        // Converts the callback context back to the controller instance.
        static void stepHandlerCallback(void* context, std::chrono::nanoseconds now, std::chrono::nanoseconds duration);
        // Forwards a received CAN frame together with its network name.
        static void canFrameCallback(void* context, const std::string& networkName, const SilKit::Services::Can::CanFrameEvent& event);
        // Forwards a received Ethernet frame to the Ethernet monitor.
        static void ethernetFrameCallback(void* context, const std::string& networkName,
                                          const SilKit::Services::Ethernet::EthernetFrameEvent& event);

    private:
        void enableSnooping(bool enable);
        void enableLogging(bool enable, const VsiSimCtrlParsedCommand& command);
        bool isLoggingEnabled() const;
};
#endif // _VsiSimCtrlSilkit_h