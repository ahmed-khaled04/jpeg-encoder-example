//============================================================================
// @(#) $Id: XlVipUtilityClasses.h 2001 2021-12-10 23:05:04Z jstickle $
//============================================================================

//--------------------------------------------------------------------------//
// Siemens EDA                                                              //
// Unpublished work. (C) Copyright 2021 Siemens                             //
//                                                                          //
// This material contains trade secrets or otherwise confidential           //
// information owned by Siemens Industry Software Inc. or its affiliates    //
// (collectively, "SISW"), or its licensors. Access to and use of this      //
// information is strictly limited as set forth in the Customer's           //
// applicable agreements with SISW.                                         //
//                                                                          //
// This material (reprints of pages, PDFs, complete code examples) may not  //
// be copied, distributed, or otherwise disclosed outside of the Customer’s //
// facilities without the express written permission of SISW, and may not   //
// be used in any way not expressly authorized by SISW.                     //
//--------------------------------------------------------------------------//

#ifndef _XlUtilityClasses_h
#define _XlUtilityClasses_h

#include <stdio.h>
#include <string>
#include <map>

using std::string;
using std::map;

#if defined(_WIN32) && !defined(__MINGW32__)
// Put this in for MSFT DLL import/export support
#ifdef XL_VIP_MS_DLL_EXPORTS
#define XL_VIP_MS_DECLSPEC __declspec(dllexport)
#else
#define XL_VIP_MS_DECLSPEC __declspec(dllimport)
#endif // XL_VIP_MS_DLL_EXPORTS

#else // _WIN32
#define XL_VIP_MS_DECLSPEC
#endif // _WIN32

namespace XlVip {

//______________                                               _______________
// class PinMap \_____________________________________________/ johnS 3-1-2010
//
// This is a utility class to load a pin map file which is used with
// transactor proxy classes, XlGpioTransactor, XlEdgeDetector.
//
// The pin map file is an externally created configuration file that can be
// read by the XlGpioTransactor and XlEdgeDetector transactor proxy model
// constructors to provide a mapping of pin name aliases to specific indices
// or index ranges of the set and get vector ports of the HDL XlGpioTransactor
// instance and the edge vector ports of the HDL XlEdgeDetector instance.
//
// This file could also be used by a simple utility program which could
// automatically generate the module instantiation code fragment shown in
// section 3.3.1.2 above that could, in turn, be “cut and pasted” into the
// Top module adjacent to the DUT.  
//
//     # signal               dir   alias      width
//     dutPrimaryBusInput     input primInBus    32
//     dut.u0.deepBus[7:0]    input deepInBus     8
//     dutPrimaryPinInput     input primInPin     1
//     dut.u0.deepPin         input deepInPin     1
//     
//     dutPrimaryBusOutput    output primOutBus  32
//     dut.u1.deepBus[7:0]    output deepOutBus   8
//     dutPrimaryPinOutput    output primOutPin   1
//     dut.u1.deepPin         output deepOutPin   1
//
// Each entry of the file lists a signal name, direction, alias name, and
// signal width. The signal name can be any legal Verilog name denoting a
// signal or bus. It can also be signal cross reference. The direction
// indicates if that signal is part of the setValueVector (input) or the
// getValueVector (output). The width indicates the number of pins in that
// signal.
//
// The order of the appearance of entries in the pinmap.txt file will dictate
// the order of index assignment in the setValueVector and getValueVector
// ports. For example first entry will map to setValueVector[31:0],
// the second to setValueVector[39:32], etc.
//
// Similarly, for the outputs, the first entry will map to getValueVector[31:0],
// the next to getValueVector[39:32], etc.
//
// Any line in the pin map file whose first non-white character is a # is
// considered a comment and ignored.
//
// It shall be an error if total number of individual pins in the pin map file
// exceeds the parameterization sizes of the setValueVector and getValueVector
// ports.  
//---------------------------------------------------------------------------

class PinMapEntry {
    private:
        string dSignalName;
        unsigned dDir;
        string dAlias;
        unsigned dPinId;
        unsigned dIndex;
        unsigned dWidth;

        PinMapEntry(
              const char *signalName,
              unsigned dir,
              const char *alias,
              unsigned edgeId,
              unsigned index,
              unsigned width )
          : dSignalName(signalName), dDir(dir), dAlias(alias),
            dPinId(edgeId), dIndex(index), dWidth(width) {}

    friend class PinMap;
};

class PinMap {
  private: 
    map<string, PinMapEntry *> dPinMap;
    unsigned dTotalInputWidth;
    unsigned dTotalOutputWidth;
    unsigned dMaxInputWidth;
    unsigned dMaxOutputWidth;

  public:

    PinMap( const char *fileName );
    ~PinMap();

    void lookup( const char *alias,
        unsigned &edgeId, unsigned &index, unsigned &width );

    unsigned totalInputWidth() const { return dTotalInputWidth; }
    unsigned totalOutputWidth() const { return dTotalOutputWidth; }
    unsigned maxInputWidth() const { return dMaxInputWidth; }
    unsigned maxOutputWidth() const { return dMaxOutputWidth; }
    unsigned numPinBundles() const { return dPinMap.size(); }
};

//______________________                                         _____________
// class PayloadPrinter \_______________________________________/ johnS 1-1-11
//
// Print a formated HEX dump of an arbitrary payload array of unsigned char's
//---------------------------------------------------------------------------

class XL_VIP_MS_DECLSPEC PayloadPrinter {

  private:
    FILE *dOfp;
    unsigned dPrintWordWidthInBytes;
    unsigned dPrintBytesPerLine;
    unsigned dInitialByteOffset;
    unsigned dInitialAddress;

  public:
    //---------------------------------------------------------
    // Constuctor/destructor                      johnS 1-1-11
    //---------------------------------------------------------

    PayloadPrinter(
        FILE *ofp = stdout,
        unsigned printWordWidthInBytes = 1,
        unsigned printBytesPerLine = 16,
        unsigned initialByteOffset = 0 );

    //---------------------------------------------------------
    // ::printIndent()                             johnS 1-1-11
    //---------------------------------------------------------

    void printIndent( unsigned indentLevel = 0 ) const;

    //---------------------------------------------------------
    // ::printBeginBlock()                         johnS 1-1-11
    // ::printEndBlock()
    //
    // Print begin/end of a packet block.
    //---------------------------------------------------------

    void printBeginBlock( const char *label,
        const char *description, unsigned indentLevel = 0 ) const;
    void printEndBlock( const char *label, unsigned indentLevel = 0 ) const;

    //---------------------------------------------------------
    // ::printString()                           johnS 10-12-12
    //
    // Print a string within a packet block.
    //---------------------------------------------------------

    void printString(
        const char *label, const char *value, unsigned indentLevel ) const;

    //---------------------------------------------------------
    // ::printField()                              johnS 1-1-11
    //
    // Print a field within a packet block.
    //---------------------------------------------------------

    void printField(
        const char *label, const char *value,
        unsigned bitWidth, const char *description,
        unsigned indentLevel = 0 ) const;

    //---------------------------------------------------------
    // ::print()                                 johnS 10-29-14
    //
    // Hexdump print function for data payload.
    // Payload data dumping utility that nicely formats dumped data
    // in hexadecimal and ASCII alongside the hexadecimal dump.
    //
    // Second variation allows control over which initial address
    // is display. It rounds the initial address down to the
    // nearest print word boundary causing print to show leading
    // 'xx's up to the data of interest. Nice for dumping data
    // at non-aligned addresses.
    //---------------------------------------------------------

    void print(
        unsigned numBytes, const unsigned char payload[],
        unsigned indentLevel = 0 ) const;

    void print(
            unsigned numBytes, unsigned initialAddress,
            const unsigned char payload[],
            unsigned indentLevel = 0 )
    {
        unsigned savedInitialByteOffset = dInitialByteOffset;
        dInitialByteOffset = initialAddress & (dPrintWordWidthInBytes-1);
        dInitialAddress = initialAddress & ~(dPrintWordWidthInBytes-1);
        
        print( numBytes, payload, indentLevel );

        dInitialAddress = 0; // Restore to defaults.
        dInitialByteOffset = savedInitialByteOffset; // Restore to defaults.
    }
};

}

#endif // _XlUtilityClasses_h
