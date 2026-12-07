#!/bin/env perl

# Updates Magic.exe in-place.
# Removes instruction to check the "Banding while attacking" keyword that has been otherwise depreciated

use strict;
use warnings;
use lib '.';
use Manalink::Patch;

################################
# In ai_opinion_of_gamestate() #
################################
# Previous contents:
# 43C44F A9 40 00 20 00		#test	eax, 200040h

patch("Magic.exe", 0x43c44f,
      "a9 40 00 00 00");		# test	eax, 40h
