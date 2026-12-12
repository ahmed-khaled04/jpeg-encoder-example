all: clean build sim

TB = carla_agent.py

SOURCE_DIR = $(INNEXIS_VSI_LIBS)/pythonGateways
BUILD_DIR = vsi.build/_src
PYTHON_GATEWAYS_FILES = VsiCommonPythonApi.cxx VsiCommonTlmPythonApi.cxx VsiPythonGateways.cxx setup.py

PYTHON_GATEWAYS_FILES += VsiGenericPayloadPythonGateway.cxx

PYTHON_GATEWAYS_LIBS = $(abspath vsi.build/_objs/pythonGateways0)

# Start of user custom code region. Please apply edits only within these regions:  Generic variables

# End of user custom code region. Please don't edit beyond this point.

#-----------------------------------------------------------------------------
build: 
# Start of user custom code region. Please apply edits only within these regions:  build target

# End of user custom code region. Please don't edit beyond this point.

	cp $(addprefix $(SOURCE_DIR)/, $(PYTHON_GATEWAYS_FILES)) $(BUILD_DIR)

	cd $(BUILD_DIR) && PYTHON_GATEWAYS_LIBS=$(PYTHON_GATEWAYS_LIBS) python3 setup.py  --generic-payload-gateway build
	rm -rf $(BUILD_DIR)/build
#-----------------------------------------------------------------------------
sim: 
# Start of user custom code region. Please apply edits only within these regions:  sim target

# End of user custom code region. Please don't edit beyond this point.

	 $(CHECKPOINT_LAUNCH_COMMAND)./$(TB) --domain=AF_UNIX --server-url="localhost" 
#-----------------------------------------------------------------------------
sim_debug: 
# Start of user custom code region. Please apply edits only within these regions:  sim debug target

# End of user custom code region. Please don't edit beyond this point.

	 $(CHECKPOINT_LAUNCH_COMMAND)./$(TB) --domain=AF_UNIX --server-url="localhost" --enable-debug
#-----------------------------------------------------------------------------
record: 
	XL_TLM_ENABLE_IPC_RECORD=yes; export XL_TLM_ENABLE_IPC_RECORD;\
	 python3 $(abspath $(TB))\
		--domain=AF_UNIX --server-url="localhost" 

#-----------------------------------------------------------------------------
replay: 
	 RemoteClientPlayer\
		--domain=AF_UNIX --server-url="localhost" \
		--playbackFile=/tmp/recordings/REC_remoteSession0.dat \
		--client-id=:remoteSession0 \
		--port-num=50101

#-----------------------------------------------------------------------------
clean: 
	\rm -rf vsi.sim/_logs/check.carla_agent.log vsi.sim/_logs/check.carla_agent.gdb vsi.sim/_logs/check.carla_agent.strace vsi.sim/_logs/check.carla_agent.ltrace
	\rm -rf $(BUILD_DIR)/build $(addprefix vsi.build/_src/, $(PYTHON_GATEWAYS_FILES)) vsi.build/_objs/pythonGateways0 

# Start of user custom code region. Please apply edits only within these regions:  clean target

# End of user custom code region. Please don't edit beyond this point.
