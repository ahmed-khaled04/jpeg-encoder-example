all: clean compile build sim

SOCKET_DOMAIN = AF_INET
CC = gcc
CXX = g++

OPT=-O3
TB = vsi.build/_objs/VsiClient1
TB_DEBUG = vsi.build/_objs/VsiClient1Debug
TSRCS = $(notdir $(TB:%.exe=%)).cxx
SRCS = \
	jpegEncoder.cxx \
	
CDEFINES += \

CFLAGS = \
	-Wno-unused-function\
	$(OPT) -fPIC -Wall $(CDEFINES)\

OBJDIR = vsi.build/_objs

COBJS=$(addprefix $(OBJDIR)/,$(notdir $(CSRCS:%.c=%.o)))
OBJS=$(addprefix $(OBJDIR)/,$(notdir $(SRCS:%.cxx=%.o)))
TOBJS=$(addprefix $(OBJDIR)/,$(notdir $(TSRCS:%.cxx=%.o)))

COBJS_DEBUG=$(addprefix $(OBJDIR)/,$(notdir $(CSRCS:%.c=%Debug.o)))
OBJS_DEBUG=$(addprefix $(OBJDIR)/,$(notdir $(SRCS:%.cxx=%Debug.o)))
TOBJS_DEBUG=$(addprefix $(OBJDIR)/,$(notdir $(TSRCS:%.cxx=%Debug.o)))

vpath %.cxx $(sort $(dir $(SRCS) $(TSRCS)))
vpath %.c $(sort $(dir $(CSRCS)))

$(OBJDIR)/%.o: %.c
	$(SOURCE_ENV) $(CC) $(CFLAGS) $(INCL) -c $< -o $@

$(OBJDIR)/%.o: %.cxx
	$(SOURCE_ENV) $(CXX) $(CFLAGS) $(INCL) -c $< -o $@

$(OBJDIR)/%Debug.o: %.c
	$(SOURCE_ENV) $(CC) $(CFLAGS_DEBUG) $(INCL) -c $< -o $@

$(OBJDIR)/%Debug.o: %.cxx
	$(SOURCE_ENV) $(CXX) $(CFLAGS_DEBUG) $(INCL) -c $< -o $@


XL_VIP_OBJ = lib/xlVip
XL_VIP_LIBS = \
	$(XL_VIP_OBJ)/xl_vip_open_kit.so \
	$(XL_VIP_OBJ)/xl_vip_tlm_xactors.so \
	$(XL_VIP_OBJ)/xl_vip_open_kit_stubs.so \
	$(XL_VIP_OBJ)/xl_vip_open_kit_extras.so \

XL_VIP_LIBS_DEBUG = \
	$(XL_VIP_OBJ)/xl_vip_open_kit_debug.so \
	$(XL_VIP_OBJ)/xl_vip_tlm_xactors_debug.so \
	$(XL_VIP_OBJ)/xl_vip_open_kit_stubs.so \
	$(XL_VIP_OBJ)/xl_vip_open_kit_extras_debug.so \

UVMC_LIB_OBJ = lib/uvmc

UVMC_LIB_SO = \
	$(UVMC_LIB_OBJ)/uvmc_tlm_fabric.so \

UVMC_LIB_SO_DEBUG = \
	$(UVMC_LIB_OBJ)/uvmc_tlm_fabric_debug.so \


VSI_LIB_OBJ = lib/vsi/rawc
VSI_LIB = $(VSI_LIB_OBJ)/libVsiGateways.so

VSI_LIB_DEBUG = $(VSI_LIB_OBJ)/libVsiGatewaysDebug.so

LDFLAGS += \
	-ldl -Wl,-rpath,$(VSI_LIB_OBJ) -lpthread \

INCL += \
	-Iinclude \
	-Iinclude/tlm_rawc \

# Start of user custom code region. Please apply edits only within these regions:  Generic variables

# End of user custom code region. Please don't edit beyond this point.
SOURCE_ENV=. ./env_vsi.bash &&
SERVER_URL?=10.10.8.162
execOpts=--domain=AF_INET --server-url=$(SERVER_URL)
execCmd=$(SOURCE_ENV)  $(CHECKPOINT_LAUNCH_COMMAND)$(abspath $(TB)) $(execOpts)
execCmdDebug=$(SOURCE_ENV)  $(CHECKPOINT_LAUNCH_COMMAND)$(abspath $(TB_DEBUG)) $(execOpts)
logFile=vsi.sim/_logs/check.jpegEncoder.log

ENABLE_XTERM?=1
replayCmd=$(SOURCE_ENV) bin/RemoteClientPlayer $(execOpts) --playbackFile=vsi.sim/_rec/REC_remoteSession1.dat --client-id=:remoteSession1 --port-num=50102

#-----------------------------------------------------------------------------
compile: 
# Start of user custom code region. Please apply edits only within these regions:  compile target

# End of user custom code region. Please don't edit beyond this point.


#-----------------------------------------------------------------------------
build:  $(TB) $(TB_DEBUG)

$(TB): $(OBJS) $(TOBJS) $(VSI_LIB) $(UVMC_LIB_SO) $(XL_VIP_LIBS) 
# Start of user custom code region. Please apply edits only within these regions:  build target

# End of user custom code region. Please don't edit beyond this point.
	$(SOURCE_ENV) $(CXX) -o $@ $^ $(LDFLAGS)
# Start of user custom code region. Please apply edits only within these regions:  build debug target

# End of user custom code region. Please don't edit beyond this point.

$(TB_DEBUG): $(OBJS_DEBUG) $(TOBJS_DEBUG) $(VSI_LIB_DEBUG) $(UVMC_LIB_SO_DEBUG) $(XL_VIP_LIBS_DEBUG) 
	$(SOURCE_ENV) $(CXX) -o $@ $^ $(LDFLAGS)

#-----------------------------------------------------------------------------
sim: 
# Start of user custom code region. Please apply edits only within these regions:  sim target

# End of user custom code region. Please don't edit beyond this point.
ifeq ($(ENABLE_XTERM),1)
	xterm -T "VSI Remote Client 1" -e bash -c '$(execCmd) 2>&1 | tee $(logFile) '
else
	$(execCmd)
endif

#-----------------------------------------------------------------------------
sim_debug: 
# Start of user custom code region. Please apply edits only within these regions:  sim debug target

# End of user custom code region. Please don't edit beyond this point.
ifeq ($(ENABLE_XTERM),1)
	xterm -T "VSI Remote Client 1" -e bash -c '$(execCmdDebug) 2>&1 | tee $(logFile) '
else
	$(execCmdDebug)
endif



#-----------------------------------------------------------------------------
record: 
ifeq ($(ENABLE_XTERM),1)
	xterm -T "RECORD | VSI Remote Client 1" -e bash -c 'XL_TLM_ENABLE_IPC_RECORD=yes; export XL_TLM_ENABLE_IPC_RECORD; XL_TLM_IPC_RECORD_DIR=vsi.sim/_rec; export XL_TLM_IPC_RECORD_DIR; $(execCmd) 2>&1 | tee $(logFile)'
else
	XL_TLM_ENABLE_IPC_RECORD=yes; export XL_TLM_ENABLE_IPC_RECORD; XL_TLM_IPC_RECORD_DIR=vsi.sim/_rec; export XL_TLM_IPC_RECORD_DIR; $(execCmd)
endif



#-----------------------------------------------------------------------------
replay: 
ifeq ($(ENABLE_XTERM),1)
	xterm -T "REPLAY | VSI Remote Client 1" -e bash -c '$(replayCmd) 2>&1 | tee $(logFile)'
else
	$(replayCmd)
endif

#-----------------------------------------------------------------------------
clean: 
# Start of user custom code region. Please apply edits only within these regions:  clean target

# End of user custom code region. Please don't edit beyond this point.

	\rm -f $(TOBJS) $(OBJS) $(TOBJS_DEBUG) $(OBJS_DEBUG)
	\rm -f $(TB) $(TB_DEBUG)
	\rm -f vsi.sim/_logs/check.jpegEncoder.log vsi.sim/_logs/check.jpegEncoder.gdb vsi.sim/_logs/check.jpegEncoder.strace vsi.sim/_logs/check.jpegEncoder.ltrace
