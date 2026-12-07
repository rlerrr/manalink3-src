# -*- makefile-gmake -*-

include ../Makefile-common

# Input files
SUBDIRS = src
LIBS = gdiplus
ifndef NO_BOOST
LIBS += boost_filesystem-$(BOOST_SUFFIX) boost_system-$(BOOST_SUFFIX)
endif

# Output files
OUTPUT = CardArtLib.dll

include ../Makefile-targets
