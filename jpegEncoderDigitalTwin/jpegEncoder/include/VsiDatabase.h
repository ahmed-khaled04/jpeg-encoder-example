//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiDatabase_h
#define _VsiDatabase_h

#include <iostream>
#include <vector>
#include <map>
#include <fstream>

#include "VsiFileParser.h"
#include "VsiSignal.h"
#include "VsiComponent.h"
#include "VsiBusProtocolPacketId.h"

//___________________                                           _______________
// class VsiDatabase \_________________________________________/ markma 30Aug22
//
// This class holds the full database for all VSI signals propagating within 
// the VSI in the form of a vector of VSI ports where each port has a map to
// all VSI signals connected to this specific port.
//
// There is also a map that holds the connections between the ports using 
// special ID and is used to link port signals together.
//
// A parser first parses the VSI signals file, creates the database dynamically
// and then this database is updated throughout the simulation.
//----------------------------------------------------------------------------

class VsiDatabase
{
  private:
    VsiFileParser *_vsiFileParser;
    static bool _isSuccessParsing;

  public:
    static std::map <uint8_t, VsiComponent*> _vsiComponentMap;

    static std::map< uint64_t, std::vector <VsiSignal*> > _vsiEthernetConnectionMap;
    static std::map< std::string, uint8_t> _vsiComponentMacMap;

    static std::map <uint32_t, VsiBusProtocolPacketId*> _vsiCanIdMap;    // the int represents the CAN ID
    static std::map <uint32_t, VsiBusProtocolPacketId*> _vsiCanFdIdMap;    // the int represents the CAN-FD ID
    static std::map <uint32_t, VsiBusProtocolPacketId*> _vsiLinIdMap;    // the int represents the LIN ID
    // map of communication island ID to map of SPI slave selector keys to vector of signals 
    static std::map <uint8_t, SpiConnectionMap> _vsiSpiConnectionMaps; 

    // the uint8_t represents the connectionId
    // each connectionId shall have a vector of pairs - typically the vector size should be 2,
    // one pair for representing the period signal and another pair for representing the dutyCycle signal
    // the pair consists of two strings that have the notation: componentName.signalName
    static std::map< uint8_t, PwmComponentPairsVector> _vsiPwmConnectionsMap;

    // map for generic connections
    static std::map< uint64_t, std::vector <VsiSignal*> > _vsiGenericConnectionMap;

    // map to hold the step ratio for each vsiFabricServer component,
    // key is the component ID and value is the step ratio
    static std::map<uint8_t, double> _vsiComponentStepRatioMap;

    // map to hold the simulation step for each vsiFabricServer component,
    // key is the component ID and value is the simulation step in ns
    static std::map<uint8_t, uint64_t> _vsiComponentSimulationStepMap;

    // multicast ethernet support maps
    // maps group ID to multicast IP address string
    static std::map<uint8_t, std::string> _vsiMulticastGroupIps;
    // maps group ID to map of component ID to vector of signals subscribed to that group
    static std::map<uint8_t, std::map<uint8_t, std::vector<VsiSignal*>>> _vsiMulticastGroupSignals;

  private:

  public:
    //---------------------------------------------------------
    // The Constructor takes the name of the signals file as argument
    // which is an intermediate file created by the VSI builder and contains
    // the VSI signal database structure to be created by this class.
    VsiDatabase( std::string fileName );

    ~VsiDatabase();

    static bool findComponent(std::string portName, bool connectedToFabricServerOnly= false);
    static int getComponentId(std::string componentName, bool connectedToFabricServerOnly= false);
    static VsiComponent* getComponentById(uint8_t componentId);
    static uint64_t getConnectionId( uint32_t srcId, uint32_t dstId);

    static void updateComponentStepRatio(uint8_t componentId, double stepRatio);
    static double getComponentStepRatio(uint8_t componentId);

    static void updateComponentSimulationStep(uint8_t componentId, uint64_t simulationStep);
    static uint64_t getComponentSimulationStep(uint8_t componentId, uint64_t defaultSimulationStep = 0);
    //---------------------------------------------------------
    // This function is used to print out all the signals in the database,
    // if called without arguments, it will print all ports and signals with
    // with their current values.
    // if the first argument is set to true, it will print out all the signal
    // details including the timeStamp and the value of the signals.
    // if the second argument is set, it will print out the signals of the
    // specified port.
    // if the third argument is set, it will print out the specified signal
    // of the specified port.
    static void printDb(
        bool full=false,
        std::string portName="",
        std::string signalName="");
    
    static std::vector<std::string> getAllFabricServerClientsNames();

    static void enableLogging(
        bool enableFlag,
        std::string portName,
        std::string signalName );
    
    // check if any component has any signal logging enabled  
    static bool isLoggingSignalsEnabled();
};

#endif // _VsiDatabase_h
