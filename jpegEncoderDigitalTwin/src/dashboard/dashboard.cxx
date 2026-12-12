//---------------------------------------------------------------------------//
// Unpublished work. Copyright 2023 Siemens                                  //
//                                                                           //
// This material contains trade secrets or otherwise confidential            //
// information owned by Siemens Industry Software Inc. or its affiliates     //
// (collectively, "SISW"), or its licensors. Access to and use of this       //
// information is strictly limited as set forth in the Customer's applicable //
// agreements with SISW.                                                     //
//---------------------------------------------------------------------------//

#include "dashboard.h"

#define MAX_STRING_SIZE 100000
// Start of user custom code region. Please apply edits only within these regions:  Global Variables & Definitions


// End of user custom code region. Please don't edit beyond this point.

//----------------------------------------------------------------------------
// Method: genericPayloadRxFrameHandler
// This is a callback method which will be called upon receiving new packets.
// it casts the context to the Dashboard object that will handle
// the incoming packet
//----------------------------------------------------------------------------
static void genericPayloadRxFrameHandler (tlm_generic_payload &genericPayloadPacket, void *context)
{
	Dashboard *me = reinterpret_cast<Dashboard*>(context);
	return me->handleReceivedGenericPayloadPacket(genericPayloadPacket);
}

//----------------------------------------------------------------------------
// Method: Dashboard() constructor
//----------------------------------------------------------------------------
Dashboard::Dashboard (RawcTlmApiThreaded*session ) 
	: dSession(session)
{
	// Start of user custom code region. Please apply edits only within these regions:  Constructor


	// End of user custom code region. Please don't edit beyond this point.

	// Threading initialization
	isFirstStep = true;
	isOperationsComplete = false;
	isReadyForNextIteration = false;
	isComponentTerminated = false;

	mainThreadHandle = std::thread(&Dashboard::mainThread, this);

	genericPayloadGateway = new VsiGenericPayloadGateway(dSession, ":txGenericPayloadFrameConduit2", ":rxGenericPayloadFrameConduit2");

	genericPayloadGateway->registerRxCallback(this, genericPayloadRxFrameHandler);
	mySignals = {};
	// Start of user custom code region. Please apply edits only within these regions:  Constructor End


	// End of user custom code region. Please don't edit beyond this point.
}

// ---------------------------------------------------------------------------
// Destructor 
// ---------------------------------------------------------------------------
Dashboard::~Dashboard() 
{

	// Signal the operations thread to terminate
	{
		std::lock_guard<std::mutex> mutexLock(syncMutex);
		isComponentTerminated = true;
	}
	simulationStepEvent.notify_all();

	// Wait for the operations thread to finish
	if (mainThreadHandle.joinable()) {
		mainThreadHandle.join();
	}
	delete genericPayloadGateway;
	// Start of user custom code region. Please apply edits only within these regions:  Destructor


	// End of user custom code region. Please don't edit beyond this point.
}

//----------------------------------------------------------------------------
// Method:: executeMainThreadStep()
// This function is called every simulation step (RTOS interrupt). It triggers
// a new iteration of the main thread, and then exchanges data with other VSI
// clients 
//----------------------------------------------------------------------------
void Dashboard::executeMainThreadStep()
{
	// Start of user custom code region. Please apply edits only within these regions:  Start of main thread step


	// End of user custom code region. Please don't edit beyond this point.

	std::unique_lock<std::mutex> mutexLock(syncMutex);
	// If this is the first step, we want the mainThread to run its first iteration
	// before proceeding with the rest of the operations
	if (isFirstStep) {
		isReadyForNextIteration = true;
		isOperationsComplete = false;
		simulationStepEvent.notify_one();
		isFirstStep = false;
	}

	// Wait for the mainThread to finish it's current iteration
	readyForNextIterationEvent.wait(mutexLock, [this] { return isOperationsComplete; });

	mutexLock.unlock();
	// Start of user custom code region. Please apply edits only within these regions:  Before sending the packet


	// End of user custom code region. Please don't edit beyond this point.

	cout<<"\n+=dashboard+=";
	cout<<"\n  VSI time: " << convert.timeInNs() << " ns";

	cout<<"\n  Inputs:";
	cout << "\n\tencodedVideoFrameSize = " << (mySignals.encodedVideoFrameSize);
	cout << "\n\tencodedVideoFrame: [ ";
	for (int i = 0; i < 10; i++) 
	{
		cout<< static_cast<int16_t>(mySignals.encodedVideoFrame[i]) <<" ";
	}
	cout<<"... ";
	for (int i = 460800-10; i < 460800; i++)
	{
		cout<< static_cast<int16_t>(mySignals.encodedVideoFrame[i]) <<" ";
	}                         
	cout<<"]";
	cout<<"\n\n";
	// Start of user custom code region. Please apply edits only within these regions:  After sending the packet


	// End of user custom code region. Please don't edit beyond this point.

	// Signal the mainThread that we're ready for the next iteration
	{
		std::lock_guard<std::mutex> mutexLock(syncMutex);
		isReadyForNextIteration = true;
		isOperationsComplete = false;
	}
	simulationStepEvent.notify_one();

}


//----------------------------------------------------------------------------
// Method:: mainThread()
// This method contains the operations that should be executed every simulation
// step. This function executes one iteration every step and then waits for the
// executeMainThreadStep function to trigger a new iteration when the next
// simulation step occurs.
//----------------------------------------------------------------------------
void Dashboard::mainThread()
{
	while (!isComponentTerminated) {
		// Wait for a new simulation step to start a new iteration
        std::unique_lock<std::mutex> mutexLock(syncMutex);
		simulationStepEvent.wait(mutexLock, [this] { return isReadyForNextIteration || isComponentTerminated; });
		isReadyForNextIteration = false;
        mutexLock.unlock();
		if (isComponentTerminated) {
			break;
		}

		// Start of user custom code region. Please apply edits only within these regions:  Start of main thread iteration


		// End of user custom code region. Please don't edit beyond this point.


        // Signal that we are done with the current iteration
        {
		    std::lock_guard<std::mutex> mutexLock(syncMutex);
		    isOperationsComplete = true;
        }
		readyForNextIterationEvent.notify_one();
	}
}


// ---------------------------------------------------------------------------
// Method:: handleReceivedGenericPayloadPacket
// This method does the actual handling of the received packets from other 
// clients.
//----------------------------------------------------------------------------
void Dashboard::handleReceivedGenericPayloadPacket(tlm_generic_payload &genericPayloadPacket)
{
	// Start of user custom code region. Please apply edits only within these regions:  Protocol's callback function


	// End of user custom code region. Please don't edit beyond this point.

    uint32_t srcComponentId = genericPayloadGateway->getSrcComponentId(genericPayloadPacket);

    uint32_t destComponentId = genericPayloadGateway->getDestComponentId(genericPayloadPacket);

    if (srcComponentId == 1 && destComponentId == 2)
    {
        // Received packet from jpegEncoder
		unsigned numBytes = genericPayloadPacket.get_data_length();
		unsigned char* payload = genericPayloadPacket.get_data_ptr();

		uint64_t bytes;
		bytes = (numBytes < sizeof(mySignals.encodedVideoFrameSize)) ? numBytes : (unsigned)sizeof(mySignals.encodedVideoFrameSize);
		memcpy((unsigned char*) &mySignals.encodedVideoFrameSize, payload, bytes);
		payload += bytes;
		numBytes -= bytes;


		
		bytes = (numBytes < sizeof(mySignals.encodedVideoFrame)) ? numBytes : (unsigned)sizeof(mySignals.encodedVideoFrame);
		memcpy((unsigned char*) &mySignals.encodedVideoFrame, payload, bytes);
		payload += bytes;
		numBytes -= bytes;

	}
}
