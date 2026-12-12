SOCKET_DOMAIN = AF_UNIX
CC = gcc
CXX = g++
OPT=-O3

CDEFINES += \

CFLAGS += \
	$(OPT) -fPIC -Wall $(CDEFINES)


CFLAGS_DEBUG += \
	$(CFLAGS) \
	-g -O0 -fPIC -Wall $(CDEFINES) -DDEBUG

INCL = \
	-I$(XL_VIP)\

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

LDFLAGS += \
	-ldl -Wl,-rpath,$(VSI_LIB_OBJ)

UVMC_LIB_SO = \
	$(UVMC_LIB_OBJ)/uvmc_tlm_fabric.so \

UVMC_LIB_SO_DEBUG = \
	$(UVMC_LIB_OBJ)/uvmc_tlm_fabric_debug.so \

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
	@mkdir -p $(OBJDIR)
	$(CC) $(CFLAGS) $(INCL) -c $< -o $@

$(OBJDIR)/%.o: %.cxx
	@mkdir -p $(OBJDIR)
	$(CXX) $(CFLAGS) $(INCL) -c $< -o $@

$(OBJDIR)/%Debug.o: %.c
	@mkdir -p $(OBJDIR)
	$(CC) $(CFLAGS_DEBUG) $(INCL) -c $< -o $@

$(OBJDIR)/%Debug.o: %.cxx
	@mkdir -p $(OBJDIR)
	$(CXX) $(CFLAGS_DEBUG) $(INCL) -c $< -o $@


