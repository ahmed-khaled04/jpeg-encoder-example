//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiComponent_h
#define _VsiComponent_h

#include <iostream>
#include <stdio.h>
#include <map>

#include "stdint.h"
#include "VsiSignal.h"

const std::vector<std::string> SUPPORTED_VSI_ROUTE_NODE_TYPES = {"virtualplatform", "vsensor", "fmimaster", "hil", "canoe", "veos"};
const std::vector<std::string> SUPPORTED_VSI_ROUTE_NODE_FOR_SYNC_RATIO = {"virtualplatform", "vsensor", "fmimaster", "hil", "veos"};

//_______________                                             ________________
// class VsiComponent \___________________________________________/ markma 10Aug22
//
// The ~class VsiComponent~ is a pure C++ class that represents a VSI component with its
// specific name and id and stores all the component signals in a signal map.
//
// Using this class you can access and print any signal connected on the component
// you can also add, remove or find a specific signal using the signal name.
//----------------------------------------------------------------------------

class VsiComponent
{
  private:
    uint8_t _id;
    std::string _name;
    std::string _type;
    bool _isConnectedToFabricServer;

    // A map that stores all the signal entries with their name as a key and
    // SignalStat struct as the value
    std::map<std::string, VsiSignal*> _signalMap;

  public:
    // -------------------------------------------------------------
    // Constructors/Destructors
    VsiComponent();
    ~VsiComponent();

    // Setters and Getters to component name, component ID, type, and isConnectedToFabricServer flag
    std::string getName();
    uint8_t getId();
    std::string getType();
    bool getIsConnectedToFabricServer();
    void setName( std::string name );
    void setId( uint8_t id );
    void setType( std::string type );
    void setIsConnectedToFabricServer(bool isConnectedToFabricServer);

    // Adds new signal to the signal map
    void addSignal(std::string sigName, VsiSignal* vsiSignal);

    // Searches for the provided signal name in the signal map, and returns
    // a pointer to it.
    VsiSignal* getSignal (std::string sigName);

    // Searches for the provided signal name in the signal map and returns
    // true if the signal name exists and false if it doesn't exist
    bool find(std::string sigName);

    // Removes a specific signal or clears the signal map
    void remove(std::string sigName);
    void clear();

    // Prints the details of a specific signal in the component
    void printSignal(bool full, std::string sigName);

    // Prints the details of all signals in the component
    void printComponent(bool full);
    void enableComponentLogger(bool enableFlag);

    // Checks if any signal in the component has logging enabled
    bool isLoggingEnabled();

};

#endif // _VsiComponent_h
