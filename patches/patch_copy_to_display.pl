#!/bin/env perl

# Updates Magic.exe and ManalinkEx.dll in-place.
# 1. Inject a call to copy_to_display_start() within copy_to_display().
# 2. Replace the final call to LeaveCriticalSection() in copy_to_display() with a call to copy_to_display_end().

use strict;
use warnings;
use lib '.';
use Manalink::Patch;

###################################
# Inject within copy_to_display() #
###################################
# Previous contents:
#(40b928:	68 88 02 62 00		push	0x620288	; arg1 = &critical_section_for_display)
# 40b92d:	e8 ea a4 0c 00		call	0x4d5e1c	; EnterCriticalSection(&critical_section_for_display)
# 40b932:	...
patch("Magic.exe", 0x40b928,
      "68 88 02 62 00",			# push	0x620288	; (unchanged)
      "e9 61 77 ff ff");		# jmp	0x403093

#########################################
# Make C_generic_legend() just return 0 #
#########################################
# On the off chance it's still called from somewhere that I can't find.
# We'll be overwriting its corpse as injection endpoints.

# Previous contents:
# 403090	55			push	ebp
# 403091	8b ec			mov	ebp, esp
# 403093	...
patch(0x403090,
      "33 c0",				# xor	eax, eax
      "c3");				# ret

###############
# Call into C #
###############
patch(0x403093,
      "e8 84 2d 0d 00",			# call	0x4d5e1c	; EnterCriticalSection(&critical_section_for_display)
      "e8 51 83 c0 01",			# call	0x200b3ee	; copy_to_display_start()
      "e9 90 88 00 00");		# jmp	0x40b932	; return whence we came
#last used: 4030a1

########################################################################################################
# Replace LeaveCriticalSection(&critical_section_for_display); and rval = any_changes with call into C #
########################################################################################################
# 40bc92:	68 88 02 62 00		push	0x620288		; arg1 = &critical_section_for_display
# 40bc97:	e8 de a0 0c 00		call	0x4d5d7a		; LeaveCriticalSection(arg1)
# 40bc9c:	8b 45 fc		mov	eax,DWORD PTR [ebp-0x4]	; rval = any_changes
patch(0x40bc92,
      "ff 75 fc",			# push	DWORD PTR [ebp-0x4]	; arg1 = any_changes
      "e8 26 61 c0 01",			# call	0x2011dc0		; copy_to_display_end(arg1)
      "83 c4 04",			# add	esp, 0x4		; pop arg1 off of stack
      "90 90");				# nop, nop			; overwrite rest of overwritten instruction
