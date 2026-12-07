#!/bin/env perl

# Updates Magic.exe in-place.
# 1. Replaces a for-loop over rogues[], starting at a random location and looking for the first with difficulty equal
#    to opponent_skill, with a call to random_rogue().

use strict;
use warnings;
use lib '.';
use Manalink::Patch;

##############################################
# dlgproc_SingleDuelPage(): Replace for-loop #
##############################################
#
# As a whole, the replaced instructions decompile to:
# for (i = random_24_bits() % num_rogues;
#      rogues[i].difficulty != opponent_skill;
#      i = (i + 1) % num_rogues)
#   {}
#
# Previous contents:
#4461ea:	e8 dd bc fb ff		call	0x401ecc			; random_24_bits()
#4461ef:	99			cdq					; sign-extend eax into edx
#4461f0:	f7 3d b8 70 73 00	idiv	dword ds:0x7370b8		; eax = edx:eax / num_rogues; edx = edx:eax % num_rogues
#4461f6:	89 55 a0		mov	dword [ebp-0x60], edx		; i = edx
#4461f9:	8b 45 a0		mov	eax, dword [ebp-0x60]		; eax = i
#4461fc:	8b c8			mov	ecx, eax			; ecx = eax
#4461fe:	8d 04 c0		lea	eax, [eax+eax*8]		; eax = eax + eax * 8 // == i*9
#446201:	8d 04 81		lea	eax, [ecx+eax*4]		; eax = ecx + eax * 4 // == i*37
#446204:	8d 04 81		lea	eax, [ecx+eax*4]		; eax = ecx + eax * 4 // == i*149
#446207:	8d 04 81		lea	eax, [ecx+eax*4]		; eax = ecx + eax * 4 // == i*597
#										; // and eax*8 below is i*4776
#44620a:	8b 0d 30 a4 60 00	mov	ecx, dword ds:0x60a430		; ecx = opponent_skill
#446210:	39 0c c5 c0 c6 62 00 	cmp	dword [eax*8+0x62c6c0], ecx	; if (byte_62c6c0[eax*8] - ecx
#446217:	74 10			je	0x446229			;     == 0) goto 0x446229
#446219:	8b 45 a0		mov	eax, dword [ebp-0x60]		; eax = i
#44621c:	40			inc	eax				; ++eax
#44621d:	99			cdq					; sign-extend eax into edx
#44621e:	f7 3d b8 70 73 00	idiv	dword ds:0x7370b8		; eax = edx:eax / num_rogues; edx = edx:eax % num_rogues
#446224:	89 55 a0		mov	dword [ebp-0x60], edx		; i = edx
#446227:	eb d0			jmp	0x4461f9			; goto 0x4461f9
#446229:	...

call_to("Magic.exe",
	0x4461ea => 0x2011799);		#call	0x2011799			; eax = random_rogue()
patch(0x4461ea + 5,
      "89 45 a0");			#mov	dword [ebp-0x60], eax		; i = eax
jmp_to((0x4461ea + 8) => 0x446229);	#jmp	0x446229			; goto 0x446229
patch(0x4461ea + 13,
      "90 90");				#noop, noop				; aligns next instruction
