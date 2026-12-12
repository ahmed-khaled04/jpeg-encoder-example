#!/usr/bin/env python3
from __future__ import print_function
import struct
import sys
import argparse
import math
import os
import time
import threading

PythonGateways = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'vsi.build/_objs/pythonGateways0')
sys.path.append(PythonGateways)

isDebugDefined = '--enable-debug' in sys.argv
if isDebugDefined:
	import VsiPythonGatewaysDebug
	vsiCommonPythonApi = VsiPythonGatewaysDebug.VsiCommonDebugPythonApi
	vsiGenericPayloadPythonGateway = VsiPythonGatewaysDebug.VsiGenericPayloadDebugPythonGateway

	sys.argv.remove('--enable-debug')
else:
	import VsiPythonGateways
	vsiCommonPythonApi = VsiPythonGateways.VsiCommonPythonApi
	vsiGenericPayloadPythonGateway = VsiPythonGateways.VsiGenericPayloadPythonGateway



class MySignals:
	def __init__(self):

		# Outputs
		self.videoFrame = [0] * 460800




# Start of user custom code region. Please apply edits only within these regions:  Global Variables & Definitions
import pave_automatic_control as carlaAgent

# End of user custom code region. Please don't edit beyond this point.
class Carla_agent:

	def __init__(self, args):
		self.componentId = 0
		self.localHost = args.server_url
		self.domain = args.domain
		self.portNum = 50101
        
		self.simulationStep = 0
		self.stopRequested = False
		self.totalSimulationTime = 0


		self.isFirstStep = True
		self.isReadyForNextIteration = False
		self.isOperationsComplete = False
		self.isComponentTerminated = False

		self.syncMutex = threading.Lock()
		self.readyForNextIterationEvent = threading.Condition(self.syncMutex)
		self.simulationStepEvent = threading.Condition(self.syncMutex)
		self.mainThreadHandle = threading.Thread(target=self.mainThread)


		self.mySignals = MySignals()

		# Start of user custom code region. Please apply edits only within these regions:  Constructor
		self.args = args
		self.paveCarla = carlaAgent.PaveCarla(args)

		# End of user custom code region. Please don't edit beyond this point.



	def run(self):
		try:
			dSession = vsiCommonPythonApi.connectToServer(self.localHost, self.domain, self.portNum, self.componentId)
			vsiGenericPayloadPythonGateway.initialize(dSession, self.componentId, False)
			vsiGenericPayloadPythonGateway.pythonGenericPayloadRxFrameHandler(self.handleReceivedGenericPayloadPacket)
			vsiCommonPythonApi.waitForReset()

			# Start of user custom code region. Please apply edits only within these regions:  After Reset

			# End of user custom code region. Please don't edit beyond this point.
			self.updateInternalVariables()

			if(vsiCommonPythonApi.isStopRequested()):
				raise Exception("stopRequested")
			nextExpectedTime = vsiCommonPythonApi.getSimulationTimeInNs()

			self.mainThreadHandle.start()
			while(vsiCommonPythonApi.getSimulationTimeInNs() < self.totalSimulationTime):

				# Start of user custom code region. Please apply edits only within these regions:  Inside the while loop
				self.mySignals.videoFrame = self.paveCarla.game_step(self.args, vsiCommonPythonApi.getSimulationTimeInNs(), 0, 1, 2)

				# End of user custom code region. Please don't edit beyond this point.

				self.updateInternalVariables()

				if(vsiCommonPythonApi.isStopRequested()):
					raise Exception("stopRequested")

				self.executeMainThreadStep()

				self.updateInternalVariables()

				if(vsiCommonPythonApi.isStopRequested()):
					raise Exception("stopRequested")

				nextExpectedTime += self.simulationStep

				if(vsiCommonPythonApi.getSimulationTimeInNs() >= nextExpectedTime):
					continue

				if(nextExpectedTime > self.totalSimulationTime):
					remainingTime = self.totalSimulationTime - vsiCommonPythonApi.getSimulationTimeInNs()
					vsiCommonPythonApi.advanceSimulation(remainingTime)
					break

				vsiCommonPythonApi.advanceSimulation(nextExpectedTime - vsiCommonPythonApi.getSimulationTimeInNs())
		except Exception as e:
			if str(e) == "stopRequested":
				print("A termination signal has been received.")

				# Advance time with a step that is equal to "simulationStep + 1" so that all other clients
				# receive the terminate packet before terminating this client
				vsiCommonPythonApi.advanceSimulation(self.simulationStep + 1)

			elif str(e) == "exit":
				return None
			else:
				print(f"An error occurred: {str(e)}")
		except BaseException as e:
			print(f"An unexpected error occurred: {str(e)}")

			# Advance time with a step that is equal to "simulationStep + 1" so that all other clients
			# receive the terminate packet before terminating this client
			vsiCommonPythonApi.advanceSimulation(self.simulationStep + 1)


		finally:

			# Deregister the callback function
			vsiGenericPayloadPythonGateway.pythonGenericPayloadRxFrameHandler(None)

			with self.syncMutex:
				self.isComponentTerminated = True
				self.simulationStepEvent.notify_all()

			if self.mainThreadHandle and self.mainThreadHandle.is_alive():
				self.mainThreadHandle.join()

			vsiCommonPythonApi.terminate()





	# Method:: executeMainThreadStep()
	# This function is called every simulation step. It triggers a new iteration
	# of the main thread, and then exchanges data with other VSI clients 
	def executeMainThreadStep(self):

		# Start of user custom code region. Please apply edits only within these regions:  Start of main thread step

		# End of user custom code region. Please don't edit beyond this point.

		with self.syncMutex:
			if self.isFirstStep:
				self.isReadyForNextIteration = True
				self.isOperationsComplete = False
				self.simulationStepEvent.notify()
				self.isFirstStep = False

			self.readyForNextIterationEvent.wait_for(lambda: self.isOperationsComplete == True)

		# Start of user custom code region. Please apply edits only within these regions:  Before sending the packet

		# End of user custom code region. Please don't edit beyond this point.

		#Send generic payload packet to jpegEncoder
		self.sendGenericPayloadPacketTojpegEncoder()

		print("\n+=carla_agent+=")
		print("  VSI time:", end = " ")
		print(vsiCommonPythonApi.getSimulationTimeInNs(), end = " ")
		print("ns")

		print("  Outputs:")
		print("\tvideoFrame =", end = " ")
		print("[", *self.mySignals.videoFrame[:10], "...", *self.mySignals.videoFrame[-10:], "]")
		print("\n\n")

		# Start of user custom code region. Please apply edits only within these regions:  After sending the packet

		# End of user custom code region. Please don't edit beyond this point.

		with self.syncMutex:
			self.isOperationsComplete = False
			self.isReadyForNextIteration = True
			self.simulationStepEvent.notify()

	# Method:: mainThread()
	# This method contains the operations that should be executed every simulation
	# step. This function executes one iteration every step and then waits for the
	# executeMainThreadStep function to trigger a new iteration when the next
	# simulation step occurs.
	def mainThread(self):
		while not self.isComponentTerminated:
			with self.syncMutex:
				self.simulationStepEvent.wait_for(lambda: self.isReadyForNextIteration == True or self.isComponentTerminated == True)
				self.isReadyForNextIteration = False

			if self.isComponentTerminated == True:
				break


			# Start of user custom code region. Please apply edits only within these regions:  Start of main thread iteration

			# End of user custom code region. Please don't edit beyond this point.

			with self.syncMutex:
				self.isOperationsComplete = True
				self.readyForNextIterationEvent.notify()




	def sendGenericPayloadPacketTojpegEncoder(self):
		bytesToSend = bytes()

		bytesToSend += self.packBytes('B', self.mySignals.videoFrame)

		vsiGenericPayloadPythonGateway.setSrcComponentId(0)
		vsiGenericPayloadPythonGateway.setDestComponentId(1)
		vsiGenericPayloadPythonGateway.setPayload(bytes(bytesToSend), len(bytesToSend))
		vsiGenericPayloadPythonGateway.sendPacket()


	def handleReceivedGenericPayloadPacket(self, receivedData, srcComponentId, destComponentId, memoryAddress, memoryOperation, memoryLearn):
		pass

		# Start of user custom code region. Please apply edits only within these regions:  Protocol's send function

		# End of user custom code region. Please don't edit beyond this point.

		# Start of user custom code region. Please apply edits only within these regions:  Protocol's callback function

		# End of user custom code region. Please don't edit beyond this point.



	def packBytes(self, signalType, signal):
		if isinstance(signal, list):
			if signalType == 's':
				packedData = b''
				for str in signal:
					str += '\0'
					str = str.encode('utf-8')
					packedData += struct.pack(f'={len(str)}s', str)
				return packedData
			else:
				return struct.pack(f'={len(signal)}{signalType}', *signal)
		else:
			if signalType == 's':
				signal += '\0'
				signal = signal.encode('utf-8')
				return struct.pack(f'={len(signal)}s', signal)
			else:
				return struct.pack(f'={signalType}', signal)


	def unpackBytes(self, signalType, packedBytes, signal = ""):
		if isinstance(signal, list):
			if signalType == 's':
				unpackedStrings = [''] * len(signal)
				for i in range(len(signal)):
					nullCharacterIndex = packedBytes.find(b'\0')
					if nullCharacterIndex != -1:
						unpackedString = struct.unpack(f'={nullCharacterIndex}s', packedBytes[:nullCharacterIndex])[0].decode('utf-8')
						unpackedStrings[i] = unpackedString
						packedBytes = packedBytes[nullCharacterIndex + 1:]
					else:
						# Null terminator not found, use all remaining bytes
						print('Warning: Null terminator not found in payload for string unpacking, treating all remaining bytes as the string.')
						unpackedString = struct.unpack(f'={len(packedBytes)}s', packedBytes)[0].decode('utf-8')
						unpackedStrings[i] = unpackedString
						packedBytes = b''
				return unpackedStrings, packedBytes
			else:
				unpackedVariable = struct.unpack(f'={len(signal)}{signalType}', packedBytes[:len(signal)*struct.calcsize(f'={signalType}')])
				packedBytes = packedBytes[len(unpackedVariable)*struct.calcsize(f'={signalType}'):]
				return list(unpackedVariable), packedBytes
		elif signalType == 's':
			nullCharacterIndex = packedBytes.find(b'\0')
			if nullCharacterIndex != -1:
				# Null terminator found, extract the string up to the null character
				unpackedVariable = struct.unpack(f'={nullCharacterIndex}s', packedBytes[:nullCharacterIndex])[0].decode('utf-8')
				packedBytes = packedBytes[nullCharacterIndex + 1:]
			else:
				# Null terminator not found, use all remaining bytes
				print('Warning: Null terminator not found in payload for string unpacking, treating all remaining bytes as the string.')
				unpackedVariable = struct.unpack(f'={len(packedBytes)}s', packedBytes)[0].decode('utf-8')
				packedBytes = b''
			return unpackedVariable, packedBytes
		else:
			numBytes = 0
			if signalType in ['?', 'b', 'B']:
				numBytes = 1
			elif signalType in ['h', 'H']:
				numBytes = 2
			elif signalType in ['f', 'i', 'I', 'L', 'l']:
				numBytes = 4
			elif signalType in ['q', 'Q', 'd']:
				numBytes = 8
			else:
				raise Exception('received an invalid signal type in unpackBytes()')
			unpackedVariable = struct.unpack(f'={signalType}', packedBytes[0:numBytes])[0]
			packedBytes = packedBytes[numBytes:]
			return unpackedVariable, packedBytes


	def updateInternalVariables(self):
		self.totalSimulationTime = vsiCommonPythonApi.getTotalSimulationTime()
		self.stopRequested = vsiCommonPythonApi.isStopRequested()
		self.simulationStep = vsiCommonPythonApi.getSimulationStep()



def main():
	inputArgs = argparse.ArgumentParser(" ")
	inputArgs.add_argument('--domain', metavar='D', default='AF_UNIX', help='Socket domain for connection with the VSI TLM fabric server')
	inputArgs.add_argument('--server-url', metavar='CO', default='localhost', help='server URL of the VSI TLM Fabric Server')

	# Start of user custom code region. Please apply edits only within these regions:  Main method
	carlaAgent.add_arguments(inputArgs)

	# End of user custom code region. Please don't edit beyond this point.

	args, _ = inputArgs.parse_known_args()
	args.width, args.height = [int(x) for x in args.res.split('x')]
                      
	carla_agent = Carla_agent(args)
	carla_agent.run()


if __name__ == '__main__':
    main()
