# -*- makefile-gmake -*-

# Must precede Makefile-common
INSTALLDIR ?= .

include ../Makefile-common

# Input files and flags
LFLAGS += -mconsole
LINK = $(CC)
NO_DBG = 1

# Output files.  Unusually, we compile each .c file into its own .exe.
MULTIOUTPUT = $(patsubst %.c,%.exe,$(wildcard *.c))

ifndef OUTPUT
all: $(MULTIOUTPUT)

$(MULTIOUTPUT): $(patsubst %.exe,%.c,$@) $(HFILES)
	OUTPUT=$@ ONE_FILE_ONLY=1 CFILES=$(patsubst %.exe,%.c,$@) $(MAKE) $@

clean::
	-$(RM) $(MULTIOUTPUT)

endif

include ../Makefile-targets
