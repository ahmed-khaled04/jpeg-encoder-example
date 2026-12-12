all: clean compile build sim

# Start of user custom code region. Please apply edits only within these regions:  Generic variables

# End of user custom code region. Please don't edit beyond this point.
compile:
# Start of user custom code region. Please apply edits only within these regions:  compile target

# End of user custom code region. Please don't edit beyond this point.

	$(MAKE) -f Makefile.server $@
build:
	$(MAKE) -j build_sequential

build_sequential:
# Start of user custom code region. Please apply edits only within these regions:  build target

# End of user custom code region. Please don't edit beyond this point.

	$(MAKE) -f Makefile.server build
	$(MAKE) -f Makefile.client0 build
	$(MAKE) -f Makefile.client2 build
sim:
# Start of user custom code region. Please apply edits only within these regions:  sim target

# End of user custom code region. Please don't edit beyond this point.

	vsiSim jpegEncoderDigitalTwin.dt 
sim_debug:
# Start of user custom code region. Please apply edits only within these regions:  sim debug target

# End of user custom code region. Please don't edit beyond this point.

	vsiSim jpegEncoderDigitalTwin.dt --debug
clean:
# Start of user custom code region. Please apply edits only within these regions:  clean target

# End of user custom code region. Please don't edit beyond this point.

	$(MAKE) -f Makefile.server $@
	$(MAKE) -f Makefile.client0 $@
	$(MAKE) -f Makefile.client2 $@


