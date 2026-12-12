//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiFileParser_h
#define _VsiFileParser_h

#include <iostream>
#include <fstream>
#include <algorithm>

#include "VsiSignal.h"
#include "VsiComponent.h"
#include "VsiBusProtocolPacketId.h"

#include "VsiCommon.h"

typedef std::vector<std::pair<std::string, std::string>> PwmComponentPairsVector;
typedef std::map< std::pair<int, std::string>, std::vector <VsiSignal*>> SpiConnectionMap;
//_____________________                                        _______________
// class VsiFileParser \______________________________________/ markma 16Nov22
//
// This class parses the signals file and sets the database according to what's
// defined in this file, including the components name and signals of each component
// as well as the connections between each signal and another.
//
// It's called from within the VsiDatabase class at the constructor, to set up
// the database before filling it with the signal values.
//----------------------------------------------------------------------------

class VsiFileParser
{
  private:
    // These pointers are set by the Database class, and are modified by this
    // class during file parsing.
    std::map <uint8_t, VsiComponent*> *_vsiComponentMap;
    std::map< uint64_t, std::vector <VsiSignal*> > *_vsiEthernetConnectionMap;
    std::map< uint64_t, std::vector <VsiSignal*> > *_vsiGenericConnectionMap;
    // map of communication island ID to map of SPI slave selector and signal type pair keys to vector of signals
    std::map <uint8_t, SpiConnectionMap> *_vsiSpiConnectionMaps; 
    std::map< std::string, uint8_t> *_vsiComponentMacMap;
    std::map <uint32_t, VsiBusProtocolPacketId*> *_vsiCanIdMap;
    std::map <uint32_t, VsiBusProtocolPacketId*> *_vsiCanFdIdMap;
    std::map <uint32_t, VsiBusProtocolPacketId*> *_vsiLinIdMap;
    std::map< uint8_t, PwmComponentPairsVector> *_vsiPwmConnectionsMap;

    // map to hold the step ratio for each vsiFabricServer component,
    // key is the component ID and value is the step ratio
    std::map<uint8_t, double> *_vsiFabricServerComponentStepRatioMap; 

    // multicast ethernet support map pointers
    std::map<uint8_t, std::string> *_vsiMulticastGroupIps;
    std::map<uint8_t, std::map<uint8_t, std::vector<VsiSignal*>>> *_vsiMulticastGroupSignals;

  private:
    //---------------------------------------------------------
    // Parser functions used to parse the VSI signal file and generate the 
    // database dynamically according to this file.
    bool parseVsiSignal( VsiSignal *vsiSignal, VsiComponent* vsiComponent, std::ifstream *filePointer);
    bool parseVsiComponent( VsiComponent *vsiComponent, std::ifstream *filePointer);
    bool parseVsiConnection( std::ifstream *filePointer, std::map< uint64_t, std::vector <VsiSignal*> > *vsiConnectionMap);
    bool parseVsiSpiConnection( std::ifstream *filePointer );
    bool isValidSignalsConnected(int srcComponentNum, std::string &srcSigName, std::string &srcSubSigName, 
                                int destComponentNum, std::string &destSigName, std::string &destSubSigName);
    bool updateConnectedSignals(VsiSignal *srcSignal, std::string srcSigName, std::string srcSubSigName,
                                VsiSignal *destSignal, std::string destSigName, std::string destSubSigName);

    bool parseVsiCustomDataType(std::ifstream *filePointer);
    bool parseVsiEthProtocol( std::ifstream *filePointer );
    bool parseVsiMulticastGroup(std::ifstream *filePointer);
    bool parseVsiMulticastGroupMembership(std::ifstream *filePointer);
    bool parseVsiBusProtocol( std::ifstream *filePointer, std::map <uint32_t, VsiBusProtocolPacketId*> *busProtocolMap );
    bool parseVsiPwmProtocol( std::ifstream *filePointer );
    int  parseVsiSignalDataType( std::string &str );

    bool parseMulticastGroupSignal(VsiComponent* component, const std::string& signalName, VsiSignal*& outSignal);
    //---------------------------------------------------------
    // Helper functions used internally
    bool isNextLineDelimiter(std::ifstream *filePointer);
    uint64_t getConnectionId( uint32_t srcId, uint32_t dstId);
    bool isBusPacketIdExistInMap( uint32_t busProtocolId, std::map <uint32_t, VsiBusProtocolPacketId*> *busProtocolMap );

  public:
    //---------------------------------------------------------
    // Currently the Constructor does nothing
    VsiFileParser();
    ~VsiFileParser();

    //---------------------------------------------------------
    // Setters for the MAP pointers, in order to pass the MAPs from
    // the Database class to be set using this class.
    void setComponentMapPtr( std::map <uint8_t, VsiComponent*> *vsiComponentMap );
    void setEthernetConnectionMapPtr( std::map< uint64_t, std::vector <VsiSignal*> > *vsiEthernetConnectionMap );
    void setGenericConnectionMapPtr( std::map< uint64_t, std::vector <VsiSignal*> > *vsiGenericConnectionMap );
    void setComponentMacMapPtr( std::map< std::string, uint8_t> *vsiComponentMacMap );
    void setCanIdMapPtr( std::map<uint32_t, VsiBusProtocolPacketId*> *vsiCanIdMap );
    void setCanFdIdMapPtr( std::map<uint32_t, VsiBusProtocolPacketId*> *vsiCanFdIdMap );
    void setLinIdMapPtr( std::map<uint32_t, VsiBusProtocolPacketId*> *vsiLinIdMap );
    void setSpiConnectionMapPtr( std::map <uint8_t, SpiConnectionMap> *vsiSpiConnectionMaps );
    void setPwmConnectionsMapPtr( std::map< uint8_t, PwmComponentPairsVector> *vsiPwmConnectionsMap );

    void setVsiFabricServerComponentStepRatioMapPtr( std::map<uint8_t, double> *vsiFabricServerComponentStepRatioMap );
    
    void setMulticastGroupIpsMapPtr(std::map<uint8_t, std::string> *vsiMulticastGroupIps);
    void setMulticastGroupSignalsMapPtr(std::map<uint8_t, std::map<uint8_t, std::vector<VsiSignal*>>> *vsiMulticastGroupSignals);
    //---------------------------------------------------------
    // This function is called from the Database class constructor
    // after setting the MAP pointers, and is used to parse the file
    // passed as argument and extract from it all info about the components
    // and signals in the digital twin to set the component and signal MAPs.
    bool parseVsiSignalFile( std::string fileName);

    void errorParsingSignalFile( std::string errorMsg ) {
        VSI_ERROR( MSG_VSI_DB,
            "'signals' file has invalid format, %s\n", errorMsg.c_str());
    }
};

#endif // _VsiFileParser_h
