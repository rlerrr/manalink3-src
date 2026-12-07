# -*- makefile-gmake -*-

include Makefile-common

# Flags
LFLAGS += -Wl,-Tmanalink.lds -Wl,--no-dynamicbase --entry _DllEntry
CFLAGS += -Wno-error=nonnull-compare
CxxFLAGS += -Wno-error=nonnull-compare

# Input files
SUBDIRS = cards functions
AFILES += ManalinkEh.asm
LIBS = gdi32 msimg32
LOCAL_LIBS = capturestackbacktrace Drawcardlib

# Output files
OUTPUT = ManalinkEh.dll
BASEDIR = .

all: $(OUTPUT) test

include Makefile-targets

clean::
	-$(RM) ManalinkEh.ao

#test:: $(OUTPUT)
#	@! git grep -nHIP --color=always --max-depth=0 '[^ -~\t\n\r]' . cards/ functions/ || { echo "Non-ascii character."; false; }

.PHONY:	test
