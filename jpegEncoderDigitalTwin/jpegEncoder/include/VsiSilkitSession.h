//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2026 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiSilKitSession_h
#define _VsiSilKitSession_h

#include "silkit/SilKit.hpp"
#include "silkit/services/orchestration/all.hpp"
#include "silkit/services/can/all.hpp"
#include "silkit/services/ethernet/all.hpp"

#include <string>
#include <map>
#include <future>
#include <chrono>
#include <functional>

//----------------------------------------------------------------------------
// Enum: VsiSilkitStepHandlerMode
// Implicit completion occurs when the step handler returns. Explicit completion
// allows the handler to signal completion separately.
//----------------------------------------------------------------------------
enum class VsiSilkitStepHandlerMode 
{ 
    Implicit,
    Explicit
};

//----------------------------------------------------------------------------
// Class VsiSilKitSession
// This class manages the process-level connection of a VSI participant to the
// Vector SIL Kit network registry. It encapsulates participant creation,
// network controller caching (CAN and Ethernet), lifecycle services,
// time synchronization, and orchestrator instantiation.
//----------------------------------------------------------------------------
class VsiSilKitSession
{
    private:
        // The session owns the participant; the participant owns its services.
        SilKit::IParticipant* dParticipant;
        SilKit::Services::Orchestration::ILifecycleService* dLifecycleService;
        SilKit::Services::Orchestration::ITimeSyncService* dTimeSyncService;

        // The participant owns these controllers; the maps avoid duplicate creation.
        std::map<std::string, SilKit::Services::Can::ICanController*> dCanControllers;
        std::map<std::string, SilKit::Services::Ethernet::IEthernetController*> dEthernetControllers;

        std::future<SilKit::Services::Orchestration::ParticipantState> dFinalStateFuture;
        VsiSilkitStepHandlerMode dStepHandlerMode;
        bool dLifecycleStarted;

    public:
        //---------------------------------------------------------------------
        // Constructor & Destructor
        //---------------------------------------------------------------------
        VsiSilKitSession(const char* participantName,
                         const char* registryUri,
                         const char* configFilePath,
                         SilKit::Services::Orchestration::OperationMode lifecycleMode,
                         VsiSilkitStepHandlerMode stepHandlerMode);

        virtual ~VsiSilKitSession();

        //---------------------------------------------------------------------
        // Participant & Orchestration Accessors
        //---------------------------------------------------------------------
        SilKit::IParticipant* getParticipant() { return dParticipant; }
        VsiSilkitStepHandlerMode getStepHandlerMode() const { return dStepHandlerMode; }

        //---------------------------------------------------------------------
        // Method: createSystemController()
        // Encapsulates the experimental SilKit SystemController instantiation,
        // shielding the rest of the VSI codebase from experimental header changes.
        //---------------------------------------------------------------------
        SilKit::Experimental::Services::Orchestration::ISystemController* createSystemController();

        //---------------------------------------------------------------------
        // Network Controller Management
        //---------------------------------------------------------------------
        SilKit::Services::Can::ICanController* getOrCreateCanController(const char* controllerName, const char* networkName);
        SilKit::Services::Ethernet::IEthernetController* getOrCreateEthernetController(const char* controllerName, const char* networkName);

        //---------------------------------------------------------------------
        // Lifecycle & Time Synchronization Methods
        //---------------------------------------------------------------------
        void registerSimulationStepHandler(SilKit::Services::Orchestration::ITimeSyncService::SimulationStepHandler task,
                                           std::chrono::nanoseconds stepPeriod);

        void completeSimulationStep();
        void setStartingHandler(std::function<void()> handler);
        void setStopHandler(std::function<void()> handler);
        void startLifecycle();
        void waitForLifecycleToFinish();
        void stopLifecycle(const char* reason);
};

#endif // _VsiSilKitSession_h
