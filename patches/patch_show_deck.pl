#!/bin/env perl

# Updates Magic.exe in-place.
# At the start of dlgproc_showdeck()'s WM_NCPAINT handler, replace
#   DefWindowProc(hwnd, WM_NCPAINT, wparam, lparam);
# with
#   DefWindowProc(hwnd, WM_NCPAINT, NULL, lparam);
#
# The wparam parameter for WM_NCPAINT is defined as "A handle to the update
# region of the window. The update region is clipped to the window frame."
# Except sometimes it's not a handle, it's 1.  And sometimes the default proc
# deletes the region, and sometimes not.  And it's all undocumented.  And this
# worked just fine pre-aero, and now our custom border is being clipped out.
# Or maybe overdrawn.  But sending NULL to DefWindowProc seems to work, and it
# even still draws the scrollbar for us.  Hooray?

use strict;
use warnings;
use lib '.';
use Manalink::Patch;

##############################################
# Skip the last section of untap_phase_exe() #
##############################################
# Previous contents:
# 46cfb0:	8b 45 10		mov	eax, DWORD PTR [ebp+0x10]
# 46cfb3:	50			push	eax

patch("Magic.exe", 0x46cfb0,
      "6a 00",		# push 0	; function argument: NULL
      (0x90) x 2);	# nop		; overwrite remainder of instruction, and the push of eax
