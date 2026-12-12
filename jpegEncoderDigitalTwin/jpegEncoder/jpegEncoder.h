//---------------------------------------------------------------------------//
// Unpublished work. Copyright 2023 Siemens                                  //
//                                                                           //
// This material contains trade secrets or otherwise confidential            //
// information owned by Siemens Industry Software Inc. or its affiliates     //
// (collectively, "SISW"), or its licensors. Access to and use of this       //
// information is strictly limited as set forth in the Customer's applicable //
// agreements with SISW.                                                     //
//---------------------------------------------------------------------------//


#ifndef _jpegEncoder_h
#define _jpegEncoder_h
#include "VsiGenericPayloadGateway.h"
#include "VsiPortConfigGateway.h"
#include <cstdio>
#include <algorithm> // For std::find
#include <cstddef>   // For std::size_t
#include <cstring>
#include <string>
#include <cmath>
#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>

using std::cout;
using std::cerr;
using std::endl;
using std::string;

#pragma pack(push, 1)

struct MySignals {
	uint8_t videoFrame[460800];
	int encodedVideoFrameSize;
	uint8_t encodedVideoFrame[460800];
};

#pragma pack(pop)
// Start of user custom code region. Please apply edits only within these regions:  Global Variables & Definitions


// End of user custom code region. Please don't edit beyond this point.

// ---------------------------------------------------------------------------
// Class JpegEncoder
// ---------------------------------------------------------------------------
class JpegEncoder  
{
	private:
		RawcTlmApiThreaded * dSession = nullptr;

		std::thread mainThreadHandle;
		std::mutex syncMutex;
		std::condition_variable readyForNextIterationEvent;
		std::condition_variable simulationStepEvent;
		bool isOperationsComplete;
		bool isReadyForNextIteration;
		bool isComponentTerminated;
		bool isFirstStep;

		MySignals mySignals;

		// Start of user custom code region. Please apply edits only within these regions:  Private class members


		// End of user custom code region. Please don't edit beyond this point.

	public:
		VsiGenericPayloadGateway * genericPayloadGateway;
		// Start of user custom code region. Please apply edits only within these regions:  Public class members


		// End of user custom code region. Please don't edit beyond this point.
		JpegEncoder(RawcTlmApiThreaded *session );
		~JpegEncoder();
		void executeMainThreadStep ();
		void mainThread ();
		void handleReceivedGenericPayloadPacket(tlm_generic_payload &genericPayloadPacket);
		void sendGenericPayloadPacketToComponentDashboard();

};
#endif