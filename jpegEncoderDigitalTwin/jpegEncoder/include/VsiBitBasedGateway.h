//----------------------------------------------------------------------------//
// Unpublished work. Copyright 2021 Siemens                                   //
//                                                                            //
// This material contains trade secrets or otherwise confidential             //
// information owned by Siemens Industry Software Inc. or its affiliates      //
// (collectively, "SISW"), or its licensors. Access to and use of this        //
// information is strictly limited as set forth in the Customer's applicable  //
// agreements with SISW.                                                      //
//----------------------------------------------------------------------------//

#ifndef _VsiBitBasedGateway_h
#define _VsiBitBasedGateway_h

#include <cstdint>
#include <cstdio>
#include <string>
#include <algorithm>
#include <cmath>

class VsiBitBasedGateway
{
    public:
        VsiBitBasedGateway() {};
        ~VsiBitBasedGateway(){};

        template<typename T> T * getDataPointer(T & obj) {return &obj;}
        template<typename T> T * getDataPointer(T * obj) {return obj;}

        //---------------------------------------------------------
        // Method: readString()
        // This method copies the bits pointed at by payloadPointer
        // into the dataToRead string variable
        //---------------------------------------------------------
        void readString(std::string& dataToRead, unsigned char* payloadPointer, uint16_t startBit, uint16_t bitSize)
        {;
            // Calculate number of full bytes to copy
            uint16_t fullBytes = bitSize / 8;
            // We will be copying the bytes one by one
            // The iterator i represents the current byte we are copying
            for (uint16_t i = 0; i < fullBytes; i++) 
            {
                // Populate the byte one bit at a time
                uint8_t byte = 0;
                for (int bit = 0; bit < 8; bit++) 
                {
                    // The sourceByte is calculated by the following:
                    // 1. startBit: This is the start bit of the payload
                    // 2. i * 8: This is to take into consideration the previous bytes we have copied
                    // 3. bit: This is the current bit we are copying
                    uint8_t sourceByte = (startBit + i * 8 + bit) / 8;
                    // The sourceBit is calculated the same way but instead of dividing by 8 we take the remainder
                    uint8_t sourceBit = (startBit + i * 8 + bit) % 8;
                    // The bitValue is the anding of the source byte shifted to the right by the source bit
                    // (i.e the bit we want to copy is shifted to the rightmost bit) and 1
                    uint8_t bitValue = (payloadPointer[sourceByte] >> sourceBit) & 1;
                    // We update the byte by OR-ing the bitValue shifted to the left by the current bit
                    byte |= (bitValue << bit);
                }
                // If the current byte is a null terminating character, stop copying
                if (byte == '\0') {break;}
                // Append the byte to the string
                dataToRead += byte;
            }
        }

        //---------------------------------------------------------
        // Method: setStringPayloadValue()
        // This method copies the bits of the dataToSet string
        // variable into the pointer payloadPointer
        //---------------------------------------------------------
        void setStringPayloadValue(std::string& dataToSet, unsigned char* payloadPointer, uint16_t startBit, uint16_t bitSize, uint16_t maxBits)
        {    
            // Number of bits that will be copied is the min. between the bitSize and 
            // the remaining bits starting at startBit to the end of the payload
            uint16_t numBitsToBeCopied = std::min(static_cast<uint16_t>(bitSize), 
                                         static_cast<uint16_t>(maxBits - startBit));

            // To ensure that we will be adding a null terminating character at the end
            // we would like to have at least 8 bits available
            if (numBitsToBeCopied < 8)
            {
                errorStringTooShort("setStringPayloadValue",
                    __LINE__, __FILE__ );
                return;
            }

            numBitsToBeCopied -= 8;
            
            // Get total bits needed for string (excluding null terminator)
            uint16_t stringBitsNeeded = dataToSet.length() * 8;
            
            // Determine how many bits we'll actually copy (excluding null terminator)
            // We will copy the max number of bits that can be copied until we reach
            // the numBitsToBeCopied
            uint16_t bitsToWrite = std::min(numBitsToBeCopied, stringBitsNeeded);
            
            // We will be copying from the start of the string and we will have a nested loops
            // as we will be copying the bits of characters one by one
            uint16_t currentBit = 0;
            uint16_t stringStartingIndex = 0;
            // Process string characters
            while (currentBit < bitsToWrite) 
            {
                char currentChar = dataToSet[stringStartingIndex];
                // Process each bit of current character
                for (int charBit = 0; charBit < 8 && currentBit < bitsToWrite; charBit++) 
                {
                    // Calculate target byte and bit position
                    uint8_t targetByte = (startBit + currentBit) / 8;
                    uint8_t targetBit = (startBit + currentBit) % 8;
                    
                    // Get the bit from current character
                    uint8_t bit = (currentChar >> charBit) & 1;
                    // Clear the target bit and set it to our value
                    payloadPointer[targetByte] &= ~(1 << targetBit);  // Clear bit
                    payloadPointer[targetByte] |= (bit << targetBit);  // Set bit
                    currentBit++;
                }
                stringStartingIndex++;
            }
            // After copying the string we need to add a null terminator
            // we will be starting at where we finished copying the string
            // (currentBit) and we will be adding the null terminator one by one
            // because the currentBit is not always at the start of a byte
            for (int nullBit = 0; nullBit < 8; nullBit++) 
            {
                uint8_t targetByte = (startBit + currentBit) / 8;
                uint8_t targetBit = (startBit + currentBit) % 8;
                
                // Clear the target bit (setting null terminator)
                payloadPointer[targetByte] &= ~(1 << targetBit);
                
                currentBit++;
            }
        }

        //---------------------------------------------------------
        // Method: copyBitsFromPtrToPtr()
        // This method copies bits from the source pointer to
        // the target pointer. It takes the startBit, bitSize which
        // indicates the number of bits we want to copy.
        // sourcePtrIndex is the index of the bit in the source
        // pointer that we want to copy from.
        // targetPtrIndex is the index of the bit in the target
        // pointer that we want to copy to.
        //---------------------------------------------------------
        void copyBitsFromPtrToPtr(unsigned char* sourcePointer, unsigned char* targetPointer, uint16_t startBit, uint16_t bitSize, uint16_t sourcePtrIndex, uint16_t targetPtrIndex)
        {
            uint16_t indexInSource = sourcePtrIndex;
            uint16_t indexInTarget = targetPtrIndex;
            uint16_t index = std::max(sourcePtrIndex, targetPtrIndex);

            // Handle bits one by one until aligned to byte boundaries
            while ((indexInSource % 8 != 0 || indexInTarget % 8 != 0) && index < startBit + bitSize)
            {
                uint8_t sourceByteIndex = indexInSource / 8;
                uint8_t sourceBitIndex = indexInSource % 8;

                uint8_t targetByteIndex = indexInTarget / 8;
                uint8_t targetBitIndex = indexInTarget % 8;

                uint8_t sourceMask = 1 << sourceBitIndex;
                uint8_t targetMask = 1 << targetBitIndex;

                if (sourcePointer[sourceByteIndex] & sourceMask) 
                {
                    targetPointer[targetByteIndex] |= targetMask;
                } else 
                {
                    targetPointer[targetByteIndex] &= ~targetMask;
                }

                indexInSource++;
                indexInTarget++;
                index++;
            }
                                                                                                                                                                                                                                               
            // Handle bytes one by one
            while (index + 8 <= startBit + bitSize)
            {
                uint8_t sourceByteIndex = indexInSource / 8;
                uint8_t targetByteIndex = indexInTarget / 8;
                targetPointer[targetByteIndex] = sourcePointer[sourceByteIndex];
                indexInSource += 8;
                indexInTarget += 8;
                index += 8;
            }

            // Handle remaining bits one by one
            while (index < startBit + bitSize)
            {
                uint8_t sourceByteIndex = indexInSource / 8;
                uint8_t sourceBitIndex = indexInSource % 8;

                uint8_t targetByteIndex = indexInTarget / 8;
                uint8_t targetBitIndex = indexInTarget % 8;

                uint8_t sourceMask = 1 << sourceBitIndex;
                uint8_t targetMask = 1 << targetBitIndex;

                if (sourcePointer[sourceByteIndex] & sourceMask) 
                {
                    targetPointer[targetByteIndex] |= targetMask;
                } 
                else 
                {
                    targetPointer[targetByteIndex] &= ~targetMask;
                }

                indexInSource++;
                indexInTarget++;
                index++;
            }
        }

        void warnExceedPayloadSize(
            const char *functionName,
            int line,
            const char *file)
        {
            std::fprintf(stderr,
                "%s: attempting to access bits exceeding the payload size. "
                "Access is limited to the payload size. [line #%d of '%s'].\n",
                functionName, line, file);
        }

        void errorStringTooShort(
            const char *functionName,
            int line,
            const char *file)
        {
            std::fprintf(stderr,
                "%s: attempting to write a string that is too short. "
                "The minimum string size is one byte. [line #%d of '%s'].\n",
                functionName, line, file);
        }
};

#endif