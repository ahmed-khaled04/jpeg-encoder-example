//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiBusProtocolPacketId_h
#define _VsiBusProtocolPacketId_h

#include <iostream>
#include <stdio.h>
#include <sstream>
#include <map>
#include <vector>

#include "stdint.h"

#include "VsiCommon.h"

//_____________________________                                         _______________
// struct VsiBusProtocolPacket \_______________________________________/ markma 22Nov22
//
// This struct represents each signal portion of a bus protocol packet, storing the name
// of the signal, its start bit and its size in the packet.
//----------------------------------------------------------------------------

struct VsiBusProtocolPacket {
    std::string sigName;
    uint16_t sigStartBit;
    uint16_t sigSize;
};

//______________________________                                              _______________
// class VsiBusProtocolPacketId \____________________________________________/ markma 22Nov22
//
// This class represents a specific a specific bus protocol packet
// (i.e. CAN/CAN-FD/LIN) ID, where each packet has a source component
// that generated this packet (here we call them outputComponents), and has
// multiple destination components that are waiting for this ID (here we call
// them inputComponents).
//
// The input and output components are represented as maps, where the key of the map
// is the component number and the value is a vector pointer that holds a bunch of
// VsiBusProtocolPacket pointers.
//
// Special functions for adding an input component or an output component is defined here
// in this class, and are mainly used in the VsiFileParser class.
//----------------------------------------------------------------------------

class VsiBusProtocolPacketId {

  public:
    uint32_t id;
    // The inputComponents represents the VSI components waiting to receive this ID
    // from the (CAN/CAN-FD/LIN) bus.
    std::map < uint32_t, std::vector<VsiBusProtocolPacket*>* > inputComponents;
    // The outputComponent represents the VSI component that put this bus 
    // protocol pakcet(CAN/LIN/...) ID on the the (CAN/LIN/...) bus.
    std::vector<VsiBusProtocolPacket*>* outputComponent;
    // The outputComponentNumber represents the componentId of the component that will put this 
    // bus protocol packet (CAN/LIN/...) ID on the (CAN/LIN/...) bus.
    int outputComponentNumber;

  private:
    // This function splits the signals string array that's read from the
    // signals file into a vector of signal strings.
    bool splitSignalsFromStringArray(
        std::string signalStringInput,
        std::vector <std::string> &signalStringVector );

    // This function converts a signal string into a VsiBusProtocolPacket struct
    void extractBusProtocolPacket(
        std::string inputSignalString,
        VsiBusProtocolPacket *vsiBusProtocolPacket );

    // This function fills the passed vector with the VsiBusProtocolPacket struct
    // after converting it from signal string array
    bool fillVsiBusProtocolPacketVector(
        std::string &signalString,
        std::vector <VsiBusProtocolPacket*> *vsiBusProtocolPacketVector );

    // Helper function that converts a number from string format to a value
    // with data type as passed in the template
    template <typename DATA_TYPE>
    DATA_TYPE stringToValue( std::string sValue );

  public:
    VsiBusProtocolPacketId( uint32_t busProtocolPacketId );
    ~VsiBusProtocolPacketId();

    // This function fills the inputComponents and outputComponents map with 
    // the VsiBusProtocolPacket struct after converting it from signal string array
    bool addComponent(
        uint8_t dir,
        int componentNumber,
        std::string signalString );

};

#endif // _VsiBusProtocolPacketId_h
