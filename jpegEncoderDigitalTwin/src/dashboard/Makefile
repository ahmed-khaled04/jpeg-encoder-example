all: clean compile build sim

CC = gcc
CXX = g++

OPT=-O3
TB = vsi.build/_objs/VsiClient2
TB_DEBUG = vsi.build/_objs/VsiClient2Debug
TSRCS = $(notdir $(TB:%.exe=%)).cxx
SRCS = \
	dashboard.cxx \
	
CDEFINES += \

CFLAGS = \
	-Wno-unused-function\
	$(OPT) -fPIC -Wall $(CDEFINES)\


CFLAGS_DEBUG += \
	$(CFLAGS) \
	-g -O0 -fPIC -Wall $(CDEFINES) -DDEBUG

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
	$(CC) $(CFLAGS) $(INCL) -c $< -o $@

$(OBJDIR)/%.o: %.cxx
	$(CXX) $(CFLAGS) $(INCL) -c $< -o $@

$(OBJDIR)/%Debug.o: %.c
	$(CC) $(CFLAGS_DEBUG) $(INCL) -c $< -o $@

$(OBJDIR)/%Debug.o: %.cxx
	$(CXX) $(CFLAGS_DEBUG) $(INCL) -c $< -o $@

XL_VIP = $(XL_VIP_HOME)/lib/lib_rawc_tlm
XL_VIP_OBJ = $(XL_VIP)/$(XL_BUILD_PLATFORM)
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

UVMC_LIB_OBJ = $(UVMC_HOME)/lib/rawc_tlm/client/$(UVMC_BUILD_PLATFORM)

UVMC_LIB_SO = \
	$(UVMC_LIB_OBJ)/uvmc_tlm_fabric.so \

UVMC_LIB_SO_DEBUG = \
	$(UVMC_LIB_OBJ)/uvmc_tlm_fabric_debug.so \


VSI_LIB_OBJ = $(INNEXIS_VSI_LIBS)/$(XL_BUILD_PLATFORM)/remote/rawc
VSI_LIB = $(VSI_LIB_OBJ)/libVsiGateways.so

VSI_LIB_DEBUG = $(VSI_LIB_OBJ)/libVsiGatewaysDebug.so

LDFLAGS += \
	-ldl -Wl,-rpath,$(VSI_LIB_OBJ) -lpthread \

INCL += \
	-I$(XL_VIP)\
	-I$(INNEXIS_VSI_HOME)/include \
	-I$(XL_VIP_HOME)/lib/lib_rawc_tlm \
	-I$(UVMC_HOME)/src/connect/rawc_tlm \
	-I$(UVMC_HOME)/src/connect/rawc_tlm/tlm_rawc \

# Start of user custom code region. Please apply edits only within these regions:  Generic variables

# End of user custom code region. Please don't edit beyond this point.

#-----------------------------------------------------------------------------
compile: 
# Start of user custom code region. Please apply edits only within these regions:  compile target

# End of user custom code region. Please don't edit beyond this point.


#-----------------------------------------------------------------------------
build:  $(TB) $(TB_DEBUG)

$(TB): $(OBJS) $(TOBJS) $(VSI_LIB) $(UVMC_LIB_SO) $(XL_VIP_LIBS) 
# Start of user custom code region. Please apply edits only within these regions:  build target

# End of user custom code region. Please don't edit beyond this point.
	$(CXX) -o $@ $^ $(LDFLAGS)
# Start of user custom code region. Please apply edits only within these regions:  build debug target

# End of user custom code region. Please don't edit beyond this point.

$(TB_DEBUG): $(OBJS_DEBUG) $(TOBJS_DEBUG) $(VSI_LIB_DEBUG) $(UVMC_LIB_SO_DEBUG) $(XL_VIP_LIBS_DEBUG) 
	$(CXX) -o $@ $^ $(LDFLAGS)

#-----------------------------------------------------------------------------
sim: 
# Start of user custom code region. Please apply edits only within these regions:  sim target

# End of user custom code region. Please don't edit beyond this point.

	cd vsi.sim/_logs && $(CHECKPOINT_LAUNCH_COMMAND)$(abspath ./$(TB)) --domain="AF_UNIX" --server-url="localhost" 

#-----------------------------------------------------------------------------
sim_debug: 
# Start of user custom code region. Please apply edits only within these regions:  sim debug target

# End of user custom code region. Please don't edit beyond this point.

	cd vsi.sim/_logs && $(CHECKPOINT_LAUNCH_COMMAND)$(abspath ./$(TB_DEBUG)) --domain="AF_UNIX" --server-url="localhost" 



#-----------------------------------------------------------------------------
record: 
	XL_TLM_ENABLE_IPC_RECORD=yes; export XL_TLM_ENABLE_IPC_RECORD;\
	$(CHECKPOINT_LAUNCH_COMMAND)$(abspath $(TB)) --domain="AF_UNIX" --server-url="localhost" 


#-----------------------------------------------------------------------------
replay: 
	RemoteClientPlayer --domain="AF_UNIX" --server-url="localhost" --playbackFile=/tmp/recordings/REC_remoteSession2.dat --client-id=:remoteSession2 --port-num=50103 
#-----------------------------------------------------------------------------
clean: 
# Start of user custom code region. Please apply edits only within these regions:  clean target

# End of user custom code region. Please don't edit beyond this point.

	\rm -f $(TOBJS) $(OBJS) $(TOBJS_DEBUG) $(OBJS_DEBUG)
	\rm -f $(TB) $(TB_DEBUG)
	\rm -f vsi.sim/_logs/check.dashboard.log vsi.sim/_logs/check.dashboard.gdb vsi.sim/_logs/check.dashboard.strace vsi.sim/_logs/check.dashboard.ltrace
