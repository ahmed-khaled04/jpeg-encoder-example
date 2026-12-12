//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiSignal_h
#define _VsiSignal_h

#include <iostream>
#include <iomanip>
#include <stdio.h>
#include <vector>
#include <map>
#include <unordered_map>
#include <cstring>
#include <cstdlib>
#include <limits>

#include "VsiSignalDataLogger.h"
#include "stdint.h"

#include "VsiCommon.h"

struct CustomDataType {
    std::string _name;
    std::unordered_map<std::string, std::string> _signals;
    std::vector<std::string> _insertionOrder;

    void setName(const std::string& name) {
        _name = name;
    }

    const std::string& getName() const {
        return _name;
    }
    
    void addSubSignal(const std::string& name, const std::string& type) {
        _insertionOrder.push_back(name);
        _signals[name] = type;
    }

    void getSubSignals(std::unordered_map<std::string, std::string>& signals) const {
        signals = _signals;
    }

    std::vector<std::string> getInsertionOrder() const {
        return _insertionOrder;
    }
    
    void printSignals() const {
        for (const auto& signalName: _insertionOrder)
        {
            auto it = _signals.find(signalName);
            if (it != _signals.end()) {
                std::cout << "\tSignal: " << it->first << ", Type: " << it->second << "\n";
            } else {
                std::cout << "\tSignal: " << signalName << " not found in custom data type.\n";
            }
        }
    }
};

// Declare the external vector
extern std::vector<CustomDataType> customDataTypes;


//_________________                                           ________________
// class VsiSignal \_________________________________________/ markma 10Aug22
//
// The ~class VsiSignal~ is a pure C++ class for storing all signal details 
// along with its latest value and time stamp.
//
// Using this class you can add a signal with its value and time stamp, modify
// or checkout the value and time stamp of an existing signal, search, print,
// or remove a certain signal entry, and you can also print out all the signal
// entries with their latest values and time stamps.
//----------------------------------------------------------------------------

enum vsiDataType {
    VSI_U8, VSI_U16, VSI_U32, VSI_U64,
    VSI_D8, VSI_D16, VSI_D32, VSI_D64,
    VSI_DOUBLE, VSI_FLOAT, VSI_BOOL,
    VSI_STRING, VSI_CHAR, VSI_CUSTOM_DATA_TYPE
};


class VsiSignal : public VsiSignalDataLogger
{
  private:
    uint8_t _componentNumber;
    std::string _componentName;

    std::string _name;
    std::string _type;
    vsiDataType _typeEnum;
    uint8_t _direction;
    uint8_t _destSigCount;
    std::vector <VsiSignal*> _destSigVector;

    unsigned char* _value;
    unsigned _valueSize;
    unsigned _arraySize;
    uint64_t _timeStamp;

    // vector of sub-signals for custom data types
    std::vector<VsiSignal*> _subSignals;

  private:
    void _printValue(VsiSignal *vsiSig);
    template <typename DATA_TYPE>
    void _printDataType(VsiSignal *vsiSig);

    template <typename DATA_TYPE>
    inline void _logSignalTemplate();

  public:
    // -------------------------------------------------------------
    // Constructors/Destructors
    VsiSignal();
    ~VsiSignal();

    // Getters
    uint8_t getComponentNumber();
    std::string getComponentName();
    std::string getName();
    std::string getType();
    vsiDataType getTypeEnum();
    bool getDirection();
    uint8_t getDestSigCount();
    VsiSignal* getDestSig( int id );
    unsigned char* getValue(bool isPointer);
    template <typename DATA_TYPE> DATA_TYPE getValue();
    unsigned getValueSize();
    unsigned getArraySize();
    uint64_t getTimeStamp();
    
    // Setters
    void setComponentNumber (uint8_t componentNumber);
    void setComponentName (std::string componentName);
    void setName (std::string name);
    void setType (std::string type);
    void setDir (uint8_t dir);
    void setDestSigCount (uint8_t destSigCount);
    void setDestSig (VsiSignal* vsiSignal);
    void setValue (const unsigned char* value, uint64_t timeStamp,
        unsigned size=0, unsigned offset=0);
    void setValueSize (unsigned valueSize);
    void setArraySize (unsigned arraySize);

    // Prints signals' details
    void print(bool full);

    void printSubSignal(bool full);
    // Enables/disables VSI signal logging to csv file to be plotted on
    // Sourcery Analyzer Codebench special agent.
    void enableSignalLogger (bool enableFlag);

    // methods to handle subSignals 
    void addSubSignal(VsiSignal* subSignal);
    int getSubSignalsSize();
    void getSubSignals(std::vector<VsiSignal*>& subSignals);
    bool findSubSignal(const std::string& subSignalName);
    VsiSignal* getSubSignal(const std::string& subSignalName);
};

#endif // _VsiSignal_h
