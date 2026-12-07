# -*- makefile-gmake -*-

# Must precede Makefile-common
INSTALLDIR ?= ../../magic_updater

include ../Makefile-common

# Output files.
OUTPUT_CSV2DAT = csv2dat.exe
OUTPUT_CT2EXE = ct2exe.exe
MULTIOUTPUT = $(OUTPUT_CSV2DAT) $(OUTPUT_CT2EXE)

# Input files and flags
LFLAGS += -mconsole
LINK = $(CC)

CFILES_CSV2DAT = csv2dat.c utils.c
CFILES_CT2EXE = ct2exe.c utils.c

ifndef OUTPUT
all: $(MULTIOUTPUT)

install:: $(MULTIOUTPUT)
	@OUTPUT=$(OUTPUT_CSV2DAT) ONE_FILE_ONLY=1 CFILES='$(CFILES_CSV2DAT)' $(MAKE) install
	@OUTPUT=$(OUTPUT_CT2EXE) ONE_FILE_ONLY=1 CFILES='$(CFILES_CT2EXE)' $(MAKE) install

$(OUTPUT_CSV2DAT): $(CFILES_CSV2DAT) $(HFILES)
	@OUTPUT=$@ ONE_FILE_ONLY=1 CFILES='$(CFILES_CSV2DAT)' $(MAKE) $@

$(OUTPUT_CT2EXE): $(CFILES_CT2EXE) $(HFILES)
	@OUTPUT=$@ ONE_FILE_ONLY=1 CFILES='$(CFILES_CT2EXE)' $(MAKE) $@

clean::
	-$(RM) $(MULTIOUTPUT) $(MULTIOUTPUT:.exe=.dbg)
else
all: $(OUTPUT)
endif

include ../Makefile-targets
