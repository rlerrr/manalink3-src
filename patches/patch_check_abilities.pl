#!/bin/env perl

# Updates Magic.exe in-place.
# 1. In setup_ai_combat_data(), sends EVENT_CHECK_ABILITIES to both players' creatures, not just player 0's.

use strict;
use warnings;
use lib '.';
use Manalink::Patch;

#######################
# Potential attackers #
#######################
# Previous contents:
# 4af387:	83 7d 08 00		cmp	dword [ebp+0x8], 0x0	; if (player - 0
# 4af38b:	75 13			jne	0x4af3a0		;     != 0) goto 0x4af3a0;
# (continuing on, for context:)
# 4af38d:	68 8c 00 00 00		push	0x8c			; 3rd arg: EVENT_CHECK_ABILITIES
# 4af392:	ff 75 f0		push	dword [ebp-0x10]	; 2nd arg: local var ebp-0x10 (card)
# 4af395:	ff 75 08		push	dword [ebp+0x8]		; 1st arg: first function arg (player)
# 4af398:	e8 13 66 f8 ff		call	0x4359b0		; dispatch_event()
# 4af39d:	83 c4 0c		add	esp, 0xc		; pop the 3 args off the stack
# 4af3a0:	...

patch("Magic.exe", 0x4af387,
      (0x90) x 6);	# nop	; remove the cmp and jne instructions

######################
# Potential blockers #
######################

# Previous contents:
# 4af601:	83 7d e8 00		cmp	dword [ebp-0x18], 0x0	; if (opponent - 0
# 4af605:	75 13			jne	0x4af61a		;     != 0) goto 0x4af61a;
# (continuing on, for context:)
# 4af607:	68 8c 00 00 00		push	0x8c			; 3rd arg: EVENT_CHECK_ABILITIES
# 4af60c:	ff 75 f0		push	dword [ebp-0x10]	; 2nd arg: local var ebp-0x10 (card)
# 4af60f:	ff 75 e8		push	dword [ebp-0x18]	; 1st arg: local var ebp-0x18 (opponent)
# 4af612:	e8 99 63 f8 ff		call	0x4359b0		; dispatch_event()
# 4af617:	83 c4 0c		add	esp,0xc			; pop the 3 args off the stack
# 4af61a:	...

patch(0x4af601,
      (0x90) x 6);	# nop	; remove the cmp and jne instructions
