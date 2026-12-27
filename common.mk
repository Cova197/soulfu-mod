.PHONY: data

# If a recipe below fails partway through writing its target, delete the target
# instead of leaving a half-written file that looks valid.
.DELETE_ON_ERROR:

SDP = sdp/sdp
SLC = slc/slc
SSC = ssc/ssc

DATAFILE = datafile.sdf
DATADIR = datadir

LANTXT = $(wildcard language/*.txt)
LANFILES = $(patsubst language/%.txt,$(DATADIR)/%.LAN, $(LANTXT))

SCRIPTSRC = $(wildcard $(DATADIR)/*.SRC)
SCRIPTRUN = $(SCRIPTSRC:.SRC=.RUN)

DATAEXT = DAT DDD JPG MUS OGG PCX SRC SRF TXT
DATADEP = $(foreach ext,$(DATAEXT),$(wildcard $(DATADIR)/*.$(ext))) $(LANFILES) $(SCRIPTRUN)

data: $(DATAFILE)

clean:
	rm -rf $(TARGET) $(TARGET).exe $(DATAFILE) $(LANFILES) $(SCRIPTRUN) resource.res

# TBD: ssc should compile only things that changed since last build
$(DATAFILE): $(DATADEP) | $(SDP)
	$(SDP) -p -n -i $(DATADIR) -o $(DATAFILE)

$(DATADIR)/%.LAN: language/%.txt | $(SLC)
	$(SLC) --to-lan $< -o $@

# ssc compiles every script in one go: "&:" tells make that one run makes all the .RUN files,
# so "make -j" starts ssc once instead of once per file (which made parallel builds fail at random).
$(SCRIPTRUN) &: $(SCRIPTSRC) $(SSC)
	@out="$$($(SSC) -c -i $(DATADIR) 2>&1)"; \
	echo "$$out"; \
	if echo "$$out" | grep -qE "Error:|failed for"; then \
		echo "FATAL: ssc reported a compile error (see above) -- datafile.sdf was NOT rebuilt from this change."; \
		exit 1; \
	fi

$(SDP): | sdp
	make -C sdp

$(SLC): | slc
	make -C slc

# ssc lives in this repository since 27/12 (it was a submodule): rebuild it, and so every script, when it changes.
$(SSC): $(wildcard ssc/*.c ssc/*.h)
	make -C ssc
