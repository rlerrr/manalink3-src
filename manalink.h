#ifndef MANALINK_H
#define MANALINK_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#include "defs.h"
#include "card_ext.h"

#if defined(_INC_WINDOWS) || defined(_WINDOWS_) || defined(_WINDOWS_H)
#  define WINDOWS_H_INCLUDED 1	// enable declarations dependent on it
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
  int internal_card_id;	// internal_card_id of the milled card
  int position;			// position of the milled card in graveyard; not necessarily still accurate
  int source;			// graveyard_source[] value of the milled card; always accurate
} milled_t;

/* Modes for new_global_tutor(), reveal_top_cards_of_library_and_choose() */
typedef enum
{
  TUTOR_0    = 0,
  TUTOR_HAND    = 1,
  TUTOR_DECK    = 2,
  TUTOR_GRAVE   = 3,
  TUTOR_PLAY    = 4,	// Not valid for destination_rest parameter of reveal_top_cards_of_library_and_choose()
  TUTOR_PLAY_TAPPED		= 5,	// Not valid for destination_rest parameter of reveal_top_cards_of_library_and_choose()
  TUTOR_RFG				= 6,
  TUTOR_EXILE			= TUTOR_RFG,
  TUTOR_GET_ID			= 7,	// Not valid for destination_rest parameter of reveal_top_cards_of_library_and_choose()
  TUTOR_PLAY_ATTACKING  = 8,	// Not valid for destination_rest parameter of reveal_top_cards_of_library_and_choose()
  TUTOR_GET_POSITION    = 9,	// Not valid for destination_rest parameter of reveal_top_cards_of_library_and_choose()
  TUTOR_BOTTOM_OF_DECK  = 10,
  TUTOR_TPLAYER_HAND	= 11,
  TUTOR_BOTTOM_OF_DECK_RANDOM  = 12,	// Only valid for the destination_rest parameter of reveal_top_cards_of_library_and_choose()
  TUTOR_HAND_AND_MARK   = 13, // Add a "STATE_TARGETTED" to each card tutored, to be removed lately. See Dwarven Recruiter.
  TUTOR_OPPOSITION_AGENT   = 14 // Exile the card found and opponent can play it.
} tutor_t;

typedef enum
{
  TUTOR_FROM_DECK	= 1,
  TUTOR_FROM_GRAVE	= 2,
  TUTOR_FROM_RFG	= 3,
  TUTOR_FROM_HAND	= 4,
  TUTOR_FROM_GRAVE_NOTARGET	= 5,	// just like TUTOR_FROM_GRAVE, but not affected by graveyard_has_shroud
  TUTOR_FROM_DECK_AUTO		= 6, 	// ONLY TESTED FOR DESTINATION TUTOR_PLAY (see Doubling Chant)! Search the deck for the first card that passes the supplied test and return that card.
} tutor_from_t;

/* Flags for boost_subtype(), boost_creature_type(), and boost_creature_by_color() */
typedef enum
{
  BCT_CONTROLLER_ONLY	= (1 << 0),
  BCT_INCLUDE_SELF		= (1 << 1),
  BCT_OPPONENT_ONLY		= (1 << 2),
  BCT_NO_SLEIGHT		= (1 << 3),	// don't sleight color choice in boost_creature_by_color()
} bct_t;

// Special abilities
typedef enum
{
  SP_KEYWORD_0				 = 0,
  SP_KEYWORD_FEAR            = 1<<0,
  SP_KEYWORD_LIFELINK        = 1<<1,
  SP_KEYWORD_HASTE           = 1<<2,
  SP_KEYWORD_VIGILANCE       = 1<<3,
  SP_KEYWORD_UNBLOCKABLE     = 1<<4,
  SP_KEYWORD_CANNOT_BLOCK    = 1<<5,
  SP_KEYWORD_RAMPAGE		 = 1<<6,	// Only used for EVENT_QUERY_AFF for ai combat
  //SP_KEYWORD_CANNOT_ATTACK   = 1<<7,	// unused
  SP_KEYWORD_SHADOW          = 1<<8,
  SP_KEYWORD_DEATHTOUCH      = 1<<9,
  SP_KEYWORD_MUST_ATTACK	 = 1<<10,	// must be called continuously
  SP_KEYWORD_INDESTRUCTIBLE	 = 1<<11,	// can't be added by bit; must be called continuously
  SP_KEYWORD_MUST_BE_BLOCKED = 1<<12,	// must be called continuously
  SP_KEYWORD_FLANKING		 = 1<<13,	// must be called continuously
  SP_KEYWORD_WITHER			 = 1<<14,
  SP_KEYWORD_BUSHIDO		 = 1<<15,	// can't be added by bit; must be called continuously
  SP_KEYWORD_MENACE			 = 1<<16,	// can't be added by bit; must be called continuously
  SP_KEYWORD_SKULK			 = 1<<17,	// can't be added by bit; must be called continuously
  SP_KEYWORD_TRAMPLE_OVER_PWS	 = 1<<18,
  SP_KEYWORD_MINBLOCKERS_3				= 1<<19,
  SP_KEYWORD_RFG_WHEN_DAMAGE			= 1<<20,	// can't be added by bit
  SP_KEYWORD_MAXBLOCKERS_1				= 1<<21,
  SP_KEYWORD_LURE						= 1<<22,	// must be called continuously
  SP_KEYWORD_HEXPROOF					= 1<<23,
  SP_KEYWORD_FREEZE_WHEN_DAMAGE			= 1<<24,	// can't be added by bit; must be called continuously
  SP_KEYWORD_INTIMIDATE					= 1<<25,
  SP_KEYWORD_MUST_BLOCK					= 1<<26,	// must be called continuously
  SP_KEYWORD_SHADOW_HOSER				= 1<<27,
  SP_KEYWORD_DIE_AT_EOT					= 1<<28,	// doesn't belong here
  SP_KEYWORD_SQUIRRELLINK				= 1<<29,	// it's on exactly one unset card, but do it right, because squirrels are awesome
  SP_KEYWORD_HORSEMANSHIP				= 1<<30,
  SP_KEYWORD_DOES_NOT_END_AT_EOT		= 1<<31,
  SP_KEYWORD_REAL_KEYWORDS = (SP_KEYWORD_FEAR | SP_KEYWORD_LIFELINK | SP_KEYWORD_HASTE | SP_KEYWORD_VIGILANCE
							  | SP_KEYWORD_SHADOW | SP_KEYWORD_DEATHTOUCH | SP_KEYWORD_INDESTRUCTIBLE
							  | SP_KEYWORD_FLANKING | SP_KEYWORD_WITHER | SP_KEYWORD_BUSHIDO | SP_KEYWORD_MENACE
							  | SP_KEYWORD_SKULK | SP_KEYWORD_SQUIRRELLINK | SP_KEYWORD_HEXPROOF
							  | SP_KEYWORD_INTIMIDATE | SP_KEYWORD_HORSEMANSHIP),
  SP_KEYWORD_NOT_SIMPLE_BITS = (SP_KEYWORD_RAMPAGE | SP_KEYWORD_MUST_ATTACK | SP_KEYWORD_INDESTRUCTIBLE
								| SP_KEYWORD_MUST_BE_BLOCKED | SP_KEYWORD_FLANKING | SP_KEYWORD_BUSHIDO
								| SP_KEYWORD_MENACE | SP_KEYWORD_SKULK
								| SP_KEYWORD_RFG_WHEN_DAMAGE | SP_KEYWORD_LURE | SP_KEYWORD_FREEZE_WHEN_DAMAGE
								| SP_KEYWORD_MUST_BLOCK | SP_KEYWORD_DIE_AT_EOT)
} sp_keyword_t;

typedef enum
{
  SP_KEYWORD2_0					= 0,
  SP_KEYWORD2_PROT_MISC			= 1 << 0,
  SP_KEYWORD2_GRANTED_PROT_MISC	= 1 << 1,
  SP_KEYWORD2_HEXPROOF_MISC		= 1 << 2,
  SP_KEYWORD2_CANNON_FODDER		= 1 << 3,
} sp_keyword2_t;

/* Parameters and enumerator for "global_tutor" and similar functions */
typedef struct
{
	char message[100];
	unsigned int type;
	unsigned int subtype;
	unsigned short int type_flag;
	unsigned short int subtype_flag;
	unsigned int color;
	int id;
	int id2;
	unsigned short int color_flag;
	unsigned short int id_flag;
	int cmc;
	unsigned int keyword;
	unsigned short int cmc_flag;
	unsigned short int keyword_flag;
	unsigned int sp_keyword;
	unsigned short int sp_keyword_flag;
	int power;
	int toughness;
	unsigned short int power_flag;
	unsigned short int toughness_flag;
	unsigned int state;
	unsigned int zone;
	unsigned short int state_flag;
	unsigned short int not_me;
	unsigned short int ai_selection_mode;
	unsigned short int qty;
	unsigned int sub2;
	unsigned int sub3;
	unsigned int sub4;
	unsigned int sub5;
	unsigned short int no_shuffle;
	unsigned short int create_minideck;
	int (*special_selection_function)(int iid, int value, int player, int card);// Internal id to parse, value to check contained in "value_for_special_selection_function", player, card (-1 if not a card in play/in hand/on the stack).  Return nonzero to pass, zero to fail.
	int value_for_special_selection_function;
	int16_t painters_servant_hack[2];
	unsigned char has_mana_to_pay_cmc;
	unsigned char can_legally_play;
	unsigned char owner;
	int storage; //If > -1, when used in "new_global_tutor", will store the result of the tutor on (player, card) targeting part, beginning with "get_card_instance(player, storage)->targets[0].card". Will store internal_card_id or csv_id depening on the type of tutor
} test_definition_t;

typedef enum
{
	ACT_KILL_BURY			= 1,	// mirrors kill_t
	ACT_KILL_DESTROY		= 2,	// mirrors kill_t
	ACT_KILL_SACRIFICE		= 3,	// mirrors kill_t
	ACT_KILL_EXILE			= 4,	// mirrors kill_t
	ACT_BOUNCE				= 5,
	ACT_TAP					= 6,
	ACT_UNTAP				= 7,
	ACT_RFG_UNTIL_EOT		= 16,
	ACT_KILL_STATE_BASED_ACTION	= 17,	// mirrors kill_t
	ACT_PUT_ON_TOP			= 40,
	ACT_PUT_ON_BOTTOM		= 41,
	ACT_DISABLE_NONMANA_ACTIVATED_ABILITIES	= 42,
	ACT_ENABLE_NONMANA_ACTIVATED_ABILITIES	= 43,
	ACT_HUMILIATE			= 44,
	ACT_DE_HUMILIATE		= 45, // This one remove the effect of ACT_HUMILIATE
	ACT_MAKE_UNTARGETTABLE	= 46,
	ACT_REMOVE_UNTARGETTABLE= 47,
	//	ACT_RESET_ADDED_SUBTYPE	= 48, // No longer necessary
	ACT_DISABLE_ALL_ACTIVATED_ABILITIES	= 49,
	ACT_ENABLE_ALL_ACTIVATED_ABILITIES	= 50,
	ACT_GET_COUNT			= 51,
	ACT_GAIN_CONTROL		= 52,
	ACT_DOES_NOT_UNTAP		= 53,
	ACT_PHASE_OUT			= 54,
	ACT_OF_TREASON			= 55,
	ACT_DETAIN				= 56,

	ACT_PARAMETERIZED_ACTIONS_MASK = 0xFF000000,

	ACT_ADD_COUNTERS_BASE	= 0x01000000,
#define ACT_ADD_COUNTERS(counter_type, num)		(ACT_ADD_COUNTERS_BASE | (((counter_type) & 0xFF) << 16) | ((num) & 0xFFFF))
	ACT_REMOVE_COUNTERS_BASE= 0x02000000,
#define ACT_REMOVE_COUNTERS(counter_type, num)	(ACT_REMOVE_COUNTERS_BASE | (((counter_type) & 0xFF) << 16) | ((num) & 0xFFFF))
} actions_t;

// Flags shared by Manipulate All, Global Tutor, New Global Tutor, Damage All, New Damage all
typedef enum
{
	// good for all fields
	MATCH = 0,
	DOESNT_MATCH = 1,

	// ai selection mode flags
	AI_MAX_VALUE = 1,
	AI_MAX_CMC = 2,
	AI_MIN_VALUE = 3,
	AI_MIN_CMC = 4,
	AI_FIRST_FOUND = 5,
	AI_GOOD_TO_PUT_IN_GRAVE = 6,//If there isn't a suitable card (choosen via the "good_to_put_in_grave" function), it's the same as AI_MAX_CMC
	AI_RANDOM = 7,

	// The following must be summed to Ai selection mode in order to activate the appropriate flags
	DOES_NOT_SHUFFLE = 10,

	// Type specific flags
	F1_NO_CREATURE = 2,
	F1_NO_TOKEN = 3,
	F1_NO_PWALKER = 4,
	// F1_IS_LEGENDARY = 5,
	F1_IS_TOKEN = 6,
	// F1_HAS_FLASHBACK = 7,
	// F1_ARTIFACT_CREATURE = 8,
	F1_NONARTIFACT_CREATURE = 9,
	F1_MATCH_OR_FLASH = 10,
	F1_MATCH_ALL = 11,	/* The examined card must have every type specified in test_definition_t::type, e.g. TYPE_ARTIFACT|TYPE_CREATURE would pass only for
						 * artifact creatures (as opposed to passing for everything that's an artifact or a creature, which is what MATCH does).  It would also
						 * still pass for enchantment artifact creatures (like the enchantment golems Hammer of Purphoros makes) and land artifact creatures
						 * (like animated Mishra's Factories), of course. */

	// Subtype specific flags
	F2_MULTISUBTYPE = 3,		// must have any of ->subtype, sub2, sub3, sub4, or sub5 that are set
	F2_MULTISUBTYPE_ALL = 4,	// must have all of ->subtype, sub2, sub3, sub4, or sub5 that are set

	// Colors specific flags
	F3_MULTICOLORED = 2,
	F3_MONOCOLORED = 3,

	// ID specific flags
	F4_TOKEN_W_SPECIAL_INFOS = 3,
	F4_DOUBLE_ID_TUTOR = 4,

	// CMC/power/toughness specific flags
	F5_CMC_GREATER_THAN_VALUE = 2,
	F5_POWER_GREATER_THAN_VALUE = 2,
	F5_TOUGHNESS_GREATER_THAN_VALUE = 2,
	F5_CMC_LESSER_THAN_VALUE = 3,
	F5_POWER_LESSER_THAN_VALUE = 3,
	F5_TOUGHNESS_LESSER_THAN_VALUE = 3,

	// For power only
	F5_POWER_1_1_COUNTERS_GREATER_THAN_VALUE = 4,

	// Keyword flags
	F0_HAS_SP_KEYWORD = 2,			// Check keyword against sp_keyword_t instead of keyword_t.  Only works for cards in play.
	F0_DOESNT_HAVE_SP_KEYWORD = 3,	// Check keyword against sp_keyword_t instead of keyword_t.  Only works for cards in play.
} test_flags_t;

// Flags specific for New Damage All "mode".
typedef enum
{
	NDA_ALL_CREATURES	= 0x1,
	NDA_PLAYER_TOO		= 0x2,
	NDA_NOT_TO_ME		= 0x4,
	NDA_EXILE_IF_FATALLY_DAMAGED	= 0x8,
	NDA_CANT_REGENERATE_IF_DEALT_DAMAGE_THIS_WAY	= 0x10,
	NDA_ALL_PWS		= 0x20,
} nda_mode_flags_t;

// Flags for (damage card instance)->targets[3].card
typedef enum
{
	DMG_CANT_REGENERATE_IF_DEALT_DAMAGE_THIS_WAY	= 1<<5,
	DMG_TAP_IF_DEALT_DAMAGE_THIS_WAY				= 1<<6,
	DMG_EXILE_IF_LETHALLY_DAMAGED_THIS_WAY			= 1<<7,
	DMG_MUST_ATTACK_IF_DEALT_DAMAGE_THIS_WAY		= 1<<8,
} dmg_t;

/* Flags for damage_dealt_by_me(), subtype_deals_damage(), and damage_dealt_to_me_arbitrary().  New values must be either handled or asserted by all three. */
typedef enum
{
	DDBM_0							= 0,
	DDBM_TRIGGER_OPTIONAL			= (1<<0),
	DDBM_MUST_BE_COMBAT_DAMAGE		= (1<<2),
	DDBM_REPORT_DAMAGE_DEALT		= (1<<3),

	// These four may be combined freely - if any are present, damage must be dealt to one of the named categories
	DDBM_MUST_DAMAGE_PLAYER			= (1<<4),
	DDBM_MUST_DAMAGE_CREATURE		= (1<<5),
	DDBM_MUST_DAMAGE_OPPONENT		= (1<<1),
	DDBM_MUST_DAMAGE_TRIGGERING_PLAYER	= (1<<12),

	DDBM_MAY_DAMAGE_PLANESWALKER	= (1<<6),
	DDBM_NOT_ME						= (1<<7),
	DDBM_TRACE_DAMAGED_CREATURES	= (1<<8),
	DDBM_TRACE_DAMAGED_PLAYERS		= (1<<9),
	DDBM_STORE_IN_TARGETS_9			= (1<<10),	// Instead of the default targets[8].player, which, brilliantly, is the same place as equipment.
	DDBM_TRACE_DAMAGING_SOURCES		= (1<<11),	// "card" must be "-1". Uses "info_slot" and from "targets[0].card" to "targets[9].card" to storage. Tracks only permanents.
} ddbm_flags_t;

/* Trap conditions  */
typedef enum {
	// Some of these are always recorded, so long as a Rules Engine card is controlled by the appropriate player.
	// Some only if REF_TRAP_CONDITIONS is set.  STORM_[color] ones only if REF_STORM_COUNT is.

	// Values 0x000-0x003: One short of storage for each, cleared at the start of each turn.
#define TRAP_MIN_SHORTS_PER_TURN		0x000
	TRAP_DAMAGE_TAKEN					= 0x000,	// Always recorded.
	TRAP_LIFE_GAINED					= 0x001,	// Always recorded.
	TRAP_LIFE_LOST						= 0x002,	// Always recorded.
	TRAP_ARTIFACT_DAMAGE_TAKEN			= 0x003,	// Always recorded.
#define TRAP_MAX_SHORTS_PER_TURN		0x003
#define TRAP_NUMSHORTS_SHORTS_PER_TURN	(TRAP_MAX_SHORTS_PER_TURN - TRAP_MIN_SHORTS_PER_TURN + 1)

	// Values 0x100 through 0x100: One byte of storage for each, not cleared.
#define TRAP_MIN_SHORTS_PERSISTENT	0x100
#define TRAP_MAX_SHORTS_PERSISTENT	0x100
#define TRAP_NUMSHORTS_SHORTS_PERSISTENT	(TRAP_MAX_SHORTS_PERSISTENT - TRAP_MIN_SHORTS_PERSISTENT + 1)

	// Values 0x200-0x21F: One byte of storage for each, cleared at the start of each turn.
#define TRAP_MIN_BYTES_PER_TURN		0x200
	TRAP_DEAD_ZUBERA_COUNT				= 0x200,
	TRAP_CLUES_SACRIFICED				= 0x201,
	TRAP_CARDS_TO_GY_FROM_ANYWHERE		= 0x202,
	TRAP_DISCARDED_CARDS				= 0x203,
	TRAP_UNBLOCKED_CREATURES			= 0x204,
	TRAP_MAX_DAMAGE_DEALT				= 0x205,
	TRAP_TOKENS_CREATED					= 0x206,
#define TRAP_MAX_BYTES_PER_TURN		0x20F
#define TRAP_NUMBYTES_BYTES_PER_TURN	(TRAP_MAX_BYTES_PER_TURN - TRAP_MIN_BYTES_PER_TURN + 1)

	// Values 0x300 through 0x301: One byte of storage for each, not cleared.
#define TRAP_MIN_BYTES_PERSISTENT	0x300
	TRAP_TURN_COUNT						= 0x300,
	TRAP_SPELL_COUNT					= 0x301,	// Total spells cast this game; currently only used for Once Upon a Time. Could be moved to shorts persistent if something needs to check a higher value
#define TRAP_MAX_BYTES_PERSISTENT	0x301
#define TRAP_NUMBYTES_BYTES_PERSISTENT	(TRAP_MAX_BYTES_PERSISTENT - TRAP_MIN_BYTES_PERSISTENT + 1)

	// Values 0x400 through 0x40F: Four bits of storage for each (so can store 0-15), cleared at the start of each turn.
#define TRAP_MIN_NYBBLES_PER_TURN	0x400
	TRAP_ARTIFACTS_PLAYED				= 0x400,	// Number of artifacts that entered the battlefield.
	TRAP_CREATURES_PLAYED				= 0x401,	// As above.  For creature spells cast this turn, use get_stormcreature_count().
	TRAP_LANDS_PLAYED					= 0x402,	// As above.  For lands actually played this turn (by anyone), use lands_played.
	TRAP_STORM_BLACK					= 0x403,	// Relies on these being in the same order as color_t.
	TRAP_STORM_BLUE						= 0x404,
	TRAP_STORM_GREEN					= 0x405,
	TRAP_STORM_RED						= 0x406,
	TRAP_STORM_WHITE					= 0x407,
	TRAP_NONCREATURES_PLAYED			= 0x408,
	TRAP_PLANESWALKERS_PLAYED			= 0x409,
	TRAP_PROWL_PIRATE					= 0x40A,	// Combat damage dealt to a player by a Pirate creature; always recorded; in this section because it needs more than one bit to track number of times triggered
	TRAP_COT_FLAG						= 0x40B,	//Chancellor of the Tangle
#define TRAP_MAX_NYBBLES_PER_TURN	0x40F
#if ((TRAP_MAX_NYBBLES_PER_TURN - TRAP_MIN_NYBBLES_PER_TURN + 1) % 2) != 0
#  error "Number of nybbles per turn must be a multiple of 2"
#endif
#define TRAP_NUMBYTES_NYBBLES_PER_TURN	((TRAP_MAX_NYBBLES_PER_TURN - TRAP_MIN_NYBBLES_PER_TURN + 1) / 2)

	/* Values 0x500 would be persistent nybbles, but they seem unlikely to be useful - anything worth keeping longer than a turn probably either needs a higher
	 * max or is ok with a bit.) */

	// Values 0x600 through 0x60F: One bit of storage for each, cleared at the start of each turn.
#define TRAP_MIN_BITS_PER_TURN		0x600
	TRAP_DECK_WAS_SEARCHED				= 0x600,
	TRAP_PROWL_ROGUE					= 0x601,	// Combat damage dealt to a player by a Rogue creature; always recorded
	TRAP_PROWL_GOBLIN					= 0x602,	// Combat damage dealt to a player by a Goblin creature; always recorded
	TRAP_CHANDRAS_PHOENIX				= 0x603,	// Dealt damage to an opponent with a red instant, sorcery, or planeswalker; always recorded
	TRAP_PERMAFROST_TRAP				= 0x604,
	TRAP_DAMAGED_BY_CREATURE			= 0x605,	// Combat damage taken from any creature; always recorded
	TRAP_RAID							= 0x606,
	TRAP_P1_P1_COUNTER_PLACED			= 0x607,
	TRAP_SUMMONING_TRAP					= 0x608,
	TRAP_PROWL_FAERIE					= 0x609,	// Combat damage dealt to a player by a Faerie creature; always recorded
	TRAP_PEER_THROUGH_DEPTHS			= 0x60A,
	TRAP_REACH_THROUGH_MISTS			= 0x60B,
	TRAP_REVOLT							= 0x60C,	// "If a permanent you controlled left the battlefield this turn..."
	TRAP_ATTACKED_ROGUE					= 0x60D,
#define TRAP_MAX_BITS_PER_TURN		0x61F
#if ((TRAP_MAX_BITS_PER_TURN - TRAP_MIN_BITS_PER_TURN + 1) % 8) != 0
#  error "Number of bits per turn must be a multiple of 8"
#endif
#define TRAP_NUMBYTES_BITS_PER_TURN	((TRAP_MAX_BITS_PER_TURN - TRAP_MIN_BITS_PER_TURN + 1) / 8)

	// Values 0x700 through 0x707: One bit of storage for each, not cleared.
#define TRAP_MIN_BITS_PERSISTENT		0x700
	//									= 0x700, Unused
	//									= 0x701, Unused
	TRAP_HOMING_SLIVER					= 0x702,
	TRAP_CHALLENGE_EPIC					= 0x703,
	TRAP_FIRST_TURN_UPKEEP				= 0x704,
	TRAP_TURN_IS_EXTRA					= 0x705,
#define TRAP_MAX_BITS_PERSISTENT		0x707
#if ((TRAP_MAX_BITS_PERSISTENT - TRAP_MIN_BITS_PERSISTENT + 1) % 8) != 0
#  error "Number of bits per turn must be a multiple of 8"
#endif
#define TRAP_NUMBYTES_BITS_PERSISTENT	((TRAP_MAX_BITS_PERSISTENT - TRAP_MIN_BITS_PERSISTENT + 1) / 8)
} traps_t;

/* flags for "generic_activated_ability" mode  */
typedef enum
{
	GAA_NONE					= 0,
	GAA_UNTAPPED				= 1<<0,
	GAA_NONSICK					= 0,	// Always assumed if GAA_TAPPED or GAA_UNTAPPED is set
	GAA_LITERAL_PROMPT			= 1<<1,	// Don't load_text for prompt in GAA_CAN_TARGET
	GAA_CAN_TARGET				= 1<<2,
	GAA_SACRIFICE_ME			= 1<<3,
	GAA_CAN_SORCERY_BE_PLAYED	= 1<<4,
	GAA_DISCARD					= 1<<5,
	GAA_1_1_COUNTER				= 1<<6,
	GAA_MINUS1_MINUS1_COUNTER	= 1<<7,
	GAA_EQUIPMENT				= 1<<8,
	GAA_SACRIFICE_CREATURE		= 1<<9,
	GAA_SPELL_ON_STACK			= 1<<10,
	GAA_DO_NOT_RECALCULATE_ACTIVATION_COST = 1<<11, // Used by activation cost with mana hybrid
	GAA_DURING_COMBAT					= 1<<12,
	GAA_ONCE_PER_TURN					= 1<<13,
	GAA_RFG_ME							= 1<<14,
	GAA_ONLY_ON_UPKEEP					= 1<<15,
	GAA_IN_YOUR_TURN					= 1<<16,
	GAA_BOUNCE_ME						= 1<<17,
	GAA_NOT_ME_AS_TARGET				= 1<<18,
	GAA_TAPPED							= 1<<19,
	GAA_DECK_SEARCHER					= 1<<20,
	GAA_MANA_ABILITY					= 1<<21,	// Caller's responsibility to set tapped_for_mana_color and tapped_for_mana[]
	GAA_CAN_ONLY_TARGET_OPPONENT		= 1<<22,
	GAA_REGENERATION					= 1<<23,
	GAA_DAMAGE_PREVENTION				= 1<<24,
	GAA_DAMAGE_PREVENTION_PLAYER		= 1<<25,
	GAA_DAMAGE_PREVENTION_CREATURE		= 1<<26,
	GAA_DAMAGE_PREVENTION_ME			= 1<<27,
	GAA_BEFORE_ATTACKERS				= 1<<28,
	GAA_DISCARD_RANDOM					= 1<<29,
	GAA_IN_OPPONENT_TURN				= 1<<30,
	GAA_TYPE_CHANGE						= 1<<31,

	// This must be set in the variable_costs parameter, not mode.
#define GVC_NONE	0
#define GVC_COUNTERS(counter_type, number)	(0x01000000 | (((counter_type) & 0xFF) << 16) | (((number) & 0xFF) << 8))
#define GVC_PLAYER_COUNTERS(counter_type, number)	(0x02000000 | (((counter_type) & 0xFF) << 16) | (((number) & 0xFF) << 8))
#define GVC_COUNTER(counter_type)			GVC_COUNTERS(counter_type, 1)
	// And this version also sets an amount of life to pay.
#define GVC_COUNTERS_AND_LIFE(counter_type, number, life)	(GVC_COUNTERS(counter_type, number) | ((life) & 0xFF))
#define GVC_PLAYER_COUNTERS_AND_LIFE(counter_type, number, life)	(GVC_PLAYER_COUNTERS(counter_type, number) | ((life) & 0xFF))

} generic_activated_ability_flags_t;

/* flags for "generic_spell" */
typedef enum
{
	GS_CAN_TARGET					= 1<<0,
	GS_COUNTERSPELL					= 1<<1,
	GS_X_SPELL						= 1<<2,
	GS_GRAVE_RECYCLER				= 1<<3,
	GS_REGENERATION					= 1<<4,
	GS_OPTIONAL_TARGET				= 1<<5,
	GS_CAN_ONLY_TARGET_OPPONENT		= 1<<6,
	GS_LITERAL_PROMPT				= 1<<7,	// Don't load_text for prompt in GS_CAN_TARGET or GS_GRAVE_RECYCLER
	GS_DAMAGE_PREVENTION			= 1<<8,
	GS_AURA							= 1<<9,
	GS_SAC_CREATURE_AS_COST			= 1<<10,
	GS_GRAVE_RECYCLER_OPP_GRAVE		= 1<<11,
	GS_GRAVE_RECYCLER_BOTH_GRAVES 	= 1<<12,
	GS_GRAVE_RECYCLER_FROM_GRAVEYARDS	= 1<<13,	//For cases where multiple cards can be selected from either grave, and they don't necessarily need to be all from the same grave. So named because the cards will read exile some number of cards "from graveyards" Only implemented for generic_activated_ability_with_target_in_grave() at this time, and only for "up to" test->qty cards.
	GS_ONE_OR_MULTIPLE_TARGETS	 	= 1<<14, //For cards like "Fire // Ice"
	GS_SAC_PERMANENT_AS_COST		= 1<<15,
} generic_spell_flags_t;

// Parameters for token_generation_t::action
typedef enum
{
	TOKEN_ACTION_TAPPED		= 1<<0,	// Token is put into play tapped
	TOKEN_ACTION_ATTACKING_UNTAPPED	= 1<<1,	// Token is put into play attacking but not tapped
	TOKEN_ACTION_ATTACKING	= TOKEN_ACTION_TAPPED|TOKEN_ACTION_ATTACKING_UNTAPPED,	// Token is put into play tapped and attacking
	TOKEN_ACTION_EQUIP		= 1<<2,	// Equip source player/card to the (first) generated token.
	TOKEN_ACTION_EQUIP_ANY	= 1<<3, //"You may attach an Equipment you control to [the token]."
	TOKEN_ACTION_HASTE		= 1<<4,	// Token gets haste until end of turn.  s_key_plus can set it permanently, but only on token-only cards.
	TOKEN_ACTION_DONT_COPY_TOKEN_SOURCE	= 1<<5,	// If this token is copied, don't set the copy's source
	TOKEN_ACTION_CONVERT_INTO_ARTIFACT	= 1<<6,	// Used by Feldon of the Third Way
	TOKEN_ACTION_RECORD_SOURCE_ID		= 1<<7,	//Record the csvid of the card creating the token to the tokens instance->damage_target__card
	TOKEN_ACTION_ISNT_LEGENDARY			= 1<<8,

	// The following all use action_argument, so are incompatible with each other (except for TOKEN_ACTION_PUMP_POWER, which can combine with TOKEN_ACTION_PUMP_TOUGHNESS)
	TOKEN_ACTION_BLOCKING	= 1<<16,	// Token is put into play blocking action_argument.
	TOKEN_ACTION_PUMP_POWER	= 1<<17,	// Token gets +X/+0 until end of turn.  X is action_argument.  (Not actually used by anything.)
	TOKEN_ACTION_PUMP_TOUGHNESS	= 1<<18,	// Token gets +0/+X until end of turn.  X is action_argument.  (Not actually used by anything.)
	TOKEN_ACTION_ADD_SUBTYPE= 1<<19,	// Add subtype in action_argument to token.
	TOKEN_ACTION_ADD_COUNTERS= 1<<20,	// Add counters - number stored in LOWORD of action_argument, type stored in the HIWORD, or +1/+1 counters if HIWORD is not set
	// end
	TOKEN_ACTION_SKIP_ATTACK_CHECK		= 1<<21, //Used by cards that generates token attaking only players. Only checked if TOKEN_ACTION_ATTACKING is set
} token_action_t;

/* Parameters for "generate_token" and such */
typedef struct struct_token_generation_t	// struct name only for forward declaration
{
	// Most of these are only safe with token-only cards (e.g., CARD_ID_SOLDIER).  Exceptions noted below.
	int id;	// A csvid.  Usable with nontokens (though it's already set by default_token_definition() for you)
	int s_player;	// Player/card that originally created this token, or the token this was copied from.  Should not be set directly.
	int s_card;		// (part of above)
	int eff_player;	// Player/card currently creating this token.  Should not be set directly.
	int eff_card;	// (part of above)
	int t_player;	// Player currently receiving this token.  Should not be set directly.
	int pow;
	int tou;
	unsigned int key_plus;
	unsigned int s_key_plus;
	unsigned char color_forced;
	unsigned char no_sleight;
	unsigned char legacy;	// Usable with nontokens
	unsigned char qty;
	unsigned int special_infos;
	token_action_t action;	// Usable with nontokens
	int action_argument;	// Usable with nontokens
	unsigned int keep_track_of_tokens_generated;	// Usable with nontokens.  Set to the maximum number of targets in s_player/s_card to set (e.g. setting to 19 will use targets[0]-targets[18]); after generate_token() is called, this will have been set to the actual number used.  Be aware that the returned tokens may no longer be valid due to come-into-play effects.  Avoid using if at all possible.
	int (*special_code_for_legacy)(int, int, event_t);	// Usable with nontokens
	void (*special_code_on_generation)(struct struct_token_generation_t*, int, int);	// If set, this is called for each token before it's put in play.  It gets passed the token_generation_t structure, the idx of the card_added, and which number token this is (starting from 0).
	int special_flags2;
	int special_flags3;
} token_generation_t;

/* Flags for "check_battlefield_for_special_card */
typedef enum
{
	CBFSC_CHECK_ONLY	= 0,	//Only one of this parameters could be used when calling the function
	CBFSC_AI_MAX_VALUE	= 1<<0, //Only one of this parameters could be used when calling the function
	CBFSC_AI_MIN_VALUE	= 1<<1,	//Only one of this parameters could be used when calling the function
	CBFSC_GET_COUNT		= 1<<2,	//Only one of this parameters could be used when calling the function
	CBFSC_LEGAL_TARGET	= 1<<3,	//Deprecated
	CBFSC_GET_TOTAL_TOU	= 1<<4,	//Only one of this parameters could be used when calling the function
	CBFSC_EXCLUDE_ME	= 1<<5,	//Deprecated
	CBFSC_GET_TOTAL_POW	= 1<<6,	//Only one of this parameters could be used when calling the function
	CBFSC_GET_MAX_POW	= 1<<7,	//Only one of this parameters could be used when calling the function
	CBFSC_GET_MAX_TOU	= 1<<8,	//Only one of this parameters could be used when calling the function
	CBFSC_GET_MAX_CMC	= 1<<9,	//Only one of this parameters could be used when calling the function
	CBFSC_GET_MIN_CMC	= 1<<10,//Only one of this parameters could be used when calling the function
	CBFSC_GET_TOTAL_CMC	= 1<<11,//Only one of this parameters could be used when calling the function

} cbfsc_flags_t;

/* Modes for "get_dead_count" */
typedef enum
{
	// for the other values, just use the TYPE_ definitions - TYPE_LAND through TYPE_ARTIFACT, TARGET_TYPE_PLANESWALKER, and TARGET_TYPE_TOKEN.
	GDC_NONPLANESWALKER	= 1<<30,	// reject if a planeswalker, even if all of TYPE_LAND, TYPE_CREATURE, TYPE_ENCHANTMENT, and TYPE_ARTIFACT are set
	GDC_NONTOKEN		= 1<<31,	// reject if TARGET_TYPE_TOKEN is set
} gdc_flags_t;

/* Flags for Rules Engine */
typedef enum
{
	REF_LEYLINES						= 1<<0, // Also enables 'get_turn_count'
	REF_TRAP_CONDITIONS					= 1<<1,
	REF_STORM_COUNT						= 1<<2,
	REF_GAUNTLET						= 1<<3,
	REF_DREDGE							= 1<<4,
	REF_UPKEEP_ABILITY_IN_GRAVE			= 1<<5,
	REF_CONT_AND_TRIG_ABILITY_IN_GRAVE	= 1<<6,
	REF_BRIDGE_FROM_BELOW				= 1<<7,
	REF_GAIN_LIFE_TRIGGER				= 1<<8,
	REF_KROVIKAN_HORROR					= 1<<9,
	REF_DISCARD_TRIGGER_MADNESS			= 1<<10,
	//1<<11 unused
	REF_ACTIVATED_ABILITIES_HAND_GRAVE	= 1<<12,
	REF_DEADBOX							= 1<<13,
	REF_VENGEFUL_PHARAOH				= 1<<14,
	REF_MIRACLES						= 1<<15,
	REF_FORECAST						= 1<<16,
	REF_SCAVENGE						= 1<<17,
	REF_AURA_RETURNING_FROM_GRAVE		= 1<<18,
	REF_CONSPIRE						= 1<<19,
	REF_RECOVER							= 1<<20,
	REF_EOT_ABILITY_IN_GRAVE			= 1<<21,
	REF_BEGINNING_OF_COMBAT_EFFECTS		= 1<<22,
} re_flags_t;

/* Flags for ec_definition_t::effect */
typedef enum
{
	EC_DISCARD					= 1,
	EC_RFG						= 2,
	EC_KARN_LIBERATED			= 4,
	EC_SELECT_CARD				= 8,
	EC_DESPISE					= 16,
	EC_PUT_ON_TOP				= 32,
	EC_GERRARDS_VERDICT			= 64,
	EC_ALL_WHICH_MATCH_CRITERIA	= 128,
	EC_PUT_ON_BOTTOM			= 256,
} coercion_flags_t;

/* Parameters and enumerator for "new_effect_coercion" */
typedef struct
{
	int target_player;
	int who_choses;
	unsigned int effect;
	int cards_to_reveal;
	int qty;
	unsigned int ai_selection_mode;
	int (*special_selection_function)(int, int, int);//target_player, who_chooses, internal_id to parse
} ec_definition_t;

/* Flags for "effect_does_not_untap" */
typedef enum
{
	EDNT_REMAIN_TAPPED_UNTIL_SOURCE_LEAVES_PLAY	= 1<<0,
	EDNT_TAP_AT_END_OF_COMBAT					= 1<<1,
	EDNT_WONT_UNTAP_ANYMORE						= 1<<2,
	EDNT_TAP_TARGET								= 1<<3,
	EDNT_CHECK_ORIGINAL_CONTROLLER				= 1<<3,
} ednt_flags_t;

typedef enum {
  STORM_BLACK = COLOR_TEST_BLACK,
  STORM_BLUE = COLOR_TEST_BLUE,
  STORM_GREEN = COLOR_TEST_GREEN,
  STORM_RED = COLOR_TEST_RED,
  STORM_WHITE = COLOR_TEST_WHITE,
  STORM_CREATURE	= (1<<6),
  STORM_ENCHANTMENT	= (1<<7),
  STORM_INSTANT_SORCERY = (1<<8),
} storm_mode_t;

typedef enum{ // results from EVENT_GRAVEYARD_ABILITY or EVENT_CAN_ACTIVATE_FROM_HAND
	GA_EXTRA_ACTIVATE_FROM_HAND		= 1<<0, // reserved for cards that could be activated from hand
	GA_PLAYABLE_FROM_GRAVE			= 1<<1, // the default case, used by almost all the cards with Flashback
	GA_RETURN_TO_HAND				= 1<<2,
	GA_RETURN_TO_PLAY				= 1<<3,
	GA_UNEARTH						= 1<<4,
	GA_BASIC						= 1<<5, // a standard GAA ability, that could be used multiple times when the card is in grave
	GA_SCAVENGE						= GA_BASIC | (1<<6),
	GA_RETURN_TO_PLAY_MODIFIED		= GA_RETURN_TO_PLAY | (1<<7),
	GA_RETURN_TO_PLAY_WITH_EFFECT	= GA_RETURN_TO_PLAY | (1<<8),
	GA_PUT_ON_TOP_OF_DECK			= 1<<9,
	GA_INTERRUPT_ABILITY			= 1<<10,
	GA_EMBALM						= 1<<11,
	GA_ETERNALIZE					= 1<<12,
	GA_ESCAPE						= 1<<13,
	GA_GRAVE_ABILITY_MASK = GA_PLAYABLE_FROM_GRAVE | GA_RETURN_TO_HAND | GA_RETURN_TO_PLAY | GA_UNEARTH | GA_BASIC | GA_SCAVENGE |
							GA_RETURN_TO_PLAY_MODIFIED | GA_RETURN_TO_PLAY_WITH_EFFECT | GA_PUT_ON_TOP_OF_DECK | GA_EMBALM | GA_ETERNALIZE | GA_ESCAPE,
} graveyard_ability_type_t;

typedef enum{ // results from EVENT_PAY_FLASHBACK_COST
	GAPAID_REMOVE			= 1<<0, // Used for cards with Retrace and so : they go to the stack and the return to grave
	GAPAID_EXILE			= 1<<1, // Used for Flashback and cards that have "exile this from grave:"
	GAPAID_REMAIN_IN_GRAVE	= 1<<2, //The card has an activated ability that could be used when in grave
} graveyard_ability_paid_t;

typedef enum {
	// 8 bits only.
	MANADRAIN_AMT_MASK = 0x3F,			// A specific amount of mana (up to 63) that doesn't drain until end of turn.  Takes precedence over MANADRAIN_BECOMES_COLORLESS.
	MANADRAIN_BECOMES_COLORLESS = 0x40,	// Mana of this color becomes colorless at end of phase instead of draining.  Don't set for mana_doesnt_drain_from_pool[*][COLOR_COLORLESS].
	MANADRAIN_DOESNT_DRAIN = 0x80,		// Mana of this color doesn't drain at end of phase - takes precedence over MANADRAIN_BECOMES_COLORLESS.
} mana_doesnt_drain_t;

typedef enum
{
	SETTING_AUTO_MILL = 0,
	SETTING_UNLIMITED_MANA,
	SETTING_AUTO_HASTE,
	SETTING_QUICK_START,
	SETTING_CRIPPLE_AI,
	SETTING_CHECK_DECK_LEGALITY,
	SETTING_CHALLENGE_MODE,
	SETTING_SMART_TARGET,
	SETTING_GAMESTART_SETTINGS_APPLIED,
	SETTING_SETTING_FILE_READ,
	SETTING_ALPHABETIZE_DECK,
	SETTING_DUH_MODE,
	SETTING_TOURNAMENT_MODE,
	SETTING_AI_DECISION_TIME,
	SETTING_DEBUG,
	SETTING_RULES_ENGINE,
	SETTING_ATTACH_EQUIPMENT,
	SETTING_AUTOTAP_ARTIFACTS,
	SETTING_AUTOTAP_CREATURES,
	SETTING_VERIFY_HAND_COUNT,
	SETTING_ARCHENEMY,
	SETTING_MIN_PICS_TO_RANDOMIZE,
	SETTING_MANA_BURN,
	SETTING_AI_USES_RULES_ENGINE,
	SETTING_SMALLCARD_SIZE,
	SETTING_HAND_SIZE,
	SETTING_ABILITY_ICON_MAX,
	SETTING_ABILITY_ICON_SIZE,
	SETTING_ABILITY_ICON_FILE,
	SETTING_OLD_PW_RULES,
	SETTING_OPPONENT_SKILL,

	SETTING_MAX_PLUS_1
} settings_t;

typedef enum
{
	TARGET_FLAG0		= 0,
	TARGET_FLAG_IGNORE_SHROUD 		= 1<<0,
	TARGET_FLAG_FROM_AURA			= 1<<1,
	TARGET_FLAG_FROM_EQUIP			= 1<<2,	// Or fortification
	TARGET_FLAG_FROM_ACTIVATION		= 1<<3,
	TARGET_FLAG_FROM_SPELL			= 1<<4,
} target_flags_t;

/* Targeting system */
typedef struct
{
  int32_t who_chooses;
  int32_t allowed_controller;
  int32_t preferred_controller;
  int32_t zone;
  int32_t required_type;
  int32_t illegal_type;
  int32_t required_abilities;
  int32_t illegal_abilities;
  int32_t required_color;
  int32_t illegal_color;
  int32_t extra;
  int32_t required_subtype;
  int32_t power_requirement;
  int32_t toughness_requirement;
  int32_t special;
  int32_t required_state;
  int32_t illegal_state;
  int32_t allow_cancel;	// 0: no cancel.  1: cancel button.  2: done button.  3: both done and cancel buttons.  If done is chosen, select_target returns 0 and sets target.card to -2.
  int32_t player;
  int32_t card;
  int32_t flags;
} target_definition_t;

typedef enum
{
	DISC_RANDOM = 1<<0,
	DISC_CAUSED = 1<<1,
	DISC_OPTIONAL = 1<<2,//As with a cost for an activated ability - if no card selected, sets cancel & spell_fizzled = 1
	DISC_JUST_MARK = 1<<3//For internal use
} discard_flags_t;

typedef struct
{
	target_t from, to;
} HackForceEffectChangeSource;

typedef enum
{
	CECT_HUMAN_CAN_CANCEL	= 1<<0,	// Human can choose to cancel.
	CECT_AI_CAN_CANCEL		= 1<<1,	// AI can choose to cancel.  Implies CECT_HUMAN_CAN_CANCEL.  Doesn't set cancel=1 if the cancel option is chosen.
	CECT_AI_NO_DIALOG		= 1<<2,	// Passes DLG_NO_DISPLAY_FOR_AI to the dialog.
	CECT_AUTOCHOOSE_BEST	= 1<<3,	// Automatically chooses the best-rated counter type, even for a human player, and doesn't display a dialog.
	CECT_CONSIDER_ALL		= 1<<4,	// AI considers adding even detrimental counters, or removing even beneficial ones.

	// Only one of CECT_REMOVE, CECT_ADD_OR_REMOVE, or CECT_MOVE shuld be set.  If none are, it's assumed to be adding counters.
	CECT_REMOVE				= 1<<5,	// Picks AI (and CECT_AUTOCHOOSE_BEST) priorities as if the chosen counter type is to be removed, not added.
	CECT_ADD_OR_REMOVE		= 1<<6,	// Picks priorities based on the greater of the add and remove scores.  Sets bit 1<<9 in return value if the chosen counter type should be removed.
	CECT_MOVE				= 1<<7,	// Picks priorities based on removing from {t_player,t_card} and adding to {smallcard_player, smallcard_card}, which must be given.
	//CECT_ADD				= 1<<8,	// For internal use in choose_existing_counter_type.  Don't use directly; but don't set a value here, either.
} cect_t;

typedef enum {
	PAUE_ENABLE_NONMANA_ACTIVATED_ABILITIES_AT_EOT	= 1<<0,
	PAUE_ENABLE_ALL_ACTIVATED_ABILITIES_AT_EOT		= 1<<1,
	PAUE_DE_HUMILIATE_AT_EOT						= 1<<2,
	PAUE_KILL_TARGET_IF_SOURCE_LEAVES_BATTLEFIELD   = 1<<3,// if damage_source_player/card leaves the battlefield, then kill damage_target_player/card with kill code in targets[3].card.
	PAUE_CANT_ATTACK								= 1<<4,
	PAUE_KILL_SOURCE_IF_LEAVES_BATTLEFIELD			= 1<<5,	// if damage_target_player/card leaves the battlefield, then kill damage_source_player/card with kill code in targets[3].card
	PAUE_END_AT_END_OF_COMBAT						= 1<<6,	// Remove effect at end of combat (in addition to at end of turn)
	PAUE_END_IF_SOURCE_UNTAP						= 1<<7,
	PAUE_END_IF_SOURCE_LEAVES_PLAY					= 1<<8,
	PAUE_END_AT_EOT									= 1<<9,
	PAUE_SPIRIT_LINK_PLAYER0						= 1<<10,
	PAUE_SPIRIT_LINK_PLAYER1						= 1<<11,
	PAUE_SPIRIT_LINK_TARGET_CONTROLLER				= 1<<12,
	PAUE_REMOVE_ABILITIES							= 1<<13,
	PAUE_REMOVE_TARGET_AT_EOT						= 1<<14, // Uses "eot_removal_method"
	PAUE_END_AT_THE_BEGINNING_OF_YOUR_NEXT_TURN		= 1<<15,
	PAUE_UNTAP										= 1<<16,
	PAUE_FORCE_COLOR								= 1<<17,
	PAUE_FORCE_SUBTYPE								= 1<<18,
	PAUE_ADD_SUBTYPE								= 1<<19,
	PAUE_FORCE_PT									= 1<<20,
} paue_3player_t;

typedef enum {
	RS_RESET_FORCED = 	1<<0,
	RS_RESET_ADDED = 	1<<1,
} reset_subtype_mode_t;

typedef struct pump_ability_until_eot_arguments_t
{
	int source_p;
	int source_c;
	int pow_mod;
	int tou_mod;
	keyword_t key_mod;
	sp_keyword_t skey_mod;
	int paue_flags;
	int can_block_additional_creatures;
	int eot_removal_method;
	subtype_t subtype;	//subtype, color, disabling_mode and their corresponding flags, are implemented only for auras at this time
	color_test_t color;
	int disabling_mode;
} pump_ability_t;

typedef enum {
	// seek_grave_for_id_to_reanimate compares >= 0

	// Lots of these aren't meaningfully combineable.
	REANIMATE_DEFAULT					= 0,
	REANIMATE_TAP						= (1<<0),	// Tap the reanimated permanent
	REANIMATE_NO_CONTROL_LEGACY			= (1<<1),	// Don't create a visible legacy if the permanent isn't owned by its new controller
	REANIMATE_UNEARTH					= (1<<2),	// Exile the reanimated permanent at end of turn of if it would leave play
	REANIMATE_ADD_BLACK_ZOMBIE			= (1<<3),	// Add color black and subtype Zombie to the reanimated permanent
	REANIMATE_HASTE_AND_EXILE_AT_EOT	= (1<<4),	// Give the reanimated permanent haste and exile it at end of turn
	REANIMATE_PLUS1_PLUS1_COUNTER		= (1<<5),	// Give the reanimated permanent a +1/+1 counter
	REANIMATE_MINUS1_MINUS1_COUNTER		= (1<<6),	// Give the reanimated permanent a -1/-1 counter
	REANIMATE_HASTE_UNTIL_EOT			= (1<<7),	// Give the reanimated permanent haste until end of turn
	REANIMATE_ATTACH_AS_AURA			= (1<<8),	// Attach (player/card) to the animated card instead of creating an effect card
	REANIMATE_RETURN_TO_HAND			= (1<<9),	// Problematic.  Still tests for Grafdigger's Cage, etc., with the idea that the calling function will put the card onto the battlefield; but that's only true for a couple cases.  Not meaningfully combineable with any other mode.
	REANIMATE_ALL_UNDER_CASTERS_CONTROL	= (1<<10),	// For reanimate_all(), all creatures come under control of player, not the player whose graveyard they're from.
	REANIMATE_UNDER_OWNER_CONTROL		= (1<<11),	// For special cases like Gift of Immortality
	REANIMATE_SPECIAL_R_ALL				= (1<<12),	// Used only internally by reanimate all: tells 'reanimate_permanent' that the card to put in play is actually on targ_player hand. Prevents messy effects when stuff like Gravedigger is reanimated.
	REANIMATE_HASTE_AND_EXILE_AT_YOUR_UPKEEP	= (1<<13),
	REANIMATE_SPECIAL_LIVING_DEAD				= (1<<14), // Will be recognized only if is used in "reanimate_all".
	REANIMATE_RETURN_TO_PLAY_TRANSFORMED		= (1<<15),
	REANIMATE_ATTACH_AURA_TO_REANIMATOR			= (1<<16), // Attach the animated card to (player/card) - constrast with REANIMATE_ATTACH_AS_AURA. Hakim Loreweaver & Iridescent Drake implementation
	// These two valid only for seek_grave_for_id_to_reanimate.  Can't be combined with any of the modes above.
	REANIMATEXTRA_RETURN_TO_HAND2 = -1,	// Doesn't have the problems REANIMATE_RETURN_TO_HAND does, though only valid in seek_grave_for_id_to_reanimate
	REANIMATEXTRA_LEAVE_IN_GRAVEYARD = -2,
	REANIMATEXTRA_EXILE_FROM_GRAVEYARD = -3,
} reanimate_mode_t;

typedef enum
{
	SHAPESHIFT_UNTIL_EOT			= 0x01,	// Effect ends at end of turn; otherwise permanent, unless SHAPESHIFT_COUNTER_FLAG is set.
	SHAPESHIFT_EFFECT_WHEN_REMOVE	= 0x02,	// When this effect removes itself (via SHAPESHIFT_UNTIL_EOT or SHAPESHIFT_COUNTER), add an activateable legacy effect to the permanent, with function stored in targets[2].player.  (The latter must be set manually; if left unset, this has no effect.)
	SHAPESHIFT_ADD_ARTIFACT			= 0x04,	//Add artifact type to clone; careful - if used in shapeshift_all(), will quickly run out of added card types
	SHAPESHIFT_RESET_DLR_AT_EOE		= 0x08, // Remove SF3_LEGEND_RULE_DISABLED when the effects end.
#define SHAPESHIFT_COUNTER(counter_type)	(SHAPESHIFT_IMPL_COUNTER_FLAG | ((counter_type & 0xFF) << 24))	// Effect ends if permanent doesn't have a counter of type counter_type on it.

	// The following bits are reserved for the implementation; don't set directly.
	SHAPESHIFT_IMPL_COPYING_TOKEN	= 0x00400000,	// Turned into a token with characteristic-setting effects.
	SHAPESHIFT_IMPL_COUNTER_FLAG	= 0x00800000,	// Effect ends if permanent doesn't have an appropriate counter on it.  Shouldn't be set directly; use the SHAPESHIFT_COUNTER() macro.
	SHAPESHIFT_IMPL_COUNTER_MASK	= 0xFF000000,	// Storage for counter_type
} shapeshift_t;

typedef enum {
	PREVENT_ADD_1_1_COUNTER = (1<<0),	// add a +1+1 counter for each 1 damage prevented
	PREVENT_GAIN_LIFE = (1<<1),			// gain life equal to the damage prevented
	PREVENT_REDIRECT = (1<<2),			// deal damage to redir_to_player/redir_to_card equal to the damage prevented
	PREVENT_INFINITE = (1<<3),			// no limit to damage prevented
} prevent_t;

typedef enum {
	IPF_DAMAGE = 1,
	IPF_ATTACH_AURA,
	IPF_ATTACH_EQUIPMENT,	// or fortification
	IPF_BLOCK,
	IPF_TARGET,
	IPF_QUERY,
} is_protected_from_mode_t;

typedef enum
{
	FOG_COLORLESS_CREATURES_ONLY	= 1<<0,
	FOG_BLACK_CREATURES_ONLY		= 1<<1,
	FOG_BLUE_CREATURES_ONLY			= 1<<2,
	FOG_GREEN_CREATURES_ONLY		= 1<<3,
	FOG_RED_CREATURES_ONLY			= 1<<4,
	FOG_WHITE_CREATURES_ONLY		= 1<<5,
	FOG_COLOR_MASK					= FOG_COLORLESS_CREATURES_ONLY | FOG_BLACK_CREATURES_ONLY | FOG_BLUE_CREATURES_ONLY | FOG_GREEN_CREATURES_ONLY | FOG_RED_CREATURES_ONLY | FOG_WHITE_CREATURES_ONLY,
	FOG_INVERSE_COLOR_CHECK			= 1<<7, // AKA "Prevent all damage done by creatures that aren't of the color specified by FOG flags"
	FOG_COMBAT_DAMAGE_ONLY			= 1<<8,
	FOG_UNBLOCKED_CREATURES_ONLY	= 1<<9,
	FOG_CREATURES_WITHOUT_TRAMPLE	= 1<<10,
	FOG_BY_CONTROLLED_BY_PLAYER		= 1<<11,	// prevents damage by creatures controlled by t_player, not damage to them
	FOG_BY_NON_SUBTYPE				= 1<<12,	// prevent damage only by non-[subtype] creatures.  subtype is given as param to fog_special2().
	FOG_BY_ANY_TYPE					= 1<<13,	// prevent damage by any type of source, not just creatures
	FOG_ONLY_DAMAGE_TO_T_PLAYER		= 1<<14,
} fog_special_flags_t;

typedef enum {
	CHANGE_COLOR_ADD		= 1 << 0,
	CHANGE_COLOR_SET		= 1 << 1,
	CHANGE_COLOR_END_AT_EOT	= 1 << 2,
	CHANGE_COLOR_NO_SOUND	= 1 << 3,	// Don't play WAV_CHANGEC (e.g., this is being added to the affected card as it's being created)
	CHANGE_COLOR_NO_SLEIGHT	= 1 << 4,	// Don't apply player/card's sleight status
} change_color_t;

typedef enum {
	GA_FORBID_NONMANA_ACTIVATED_ABILITIES	= 1<<0,
	GA_FORBID_HUMILIATE						= 1<<1,
	GA_FORBID_ALL_ACTIVATED_ABILITIES		= 1<<2,
	GA_ADD_SUBTYPE							= 1<<3,
	GA_FORCE_SUBTYPE						= 1<<4,
	GA_FORCE_COLOR							= 1<<5,
} generic_aura_flags_t;

typedef enum {
	EATM_CHECK			= 0,
	EATM_REPORT_TOTAL	= 1<<0,
	EATM_UNATTACH		= 1<<1,
	EATM_DESTROY		= 1<<2,
} equipments_attached_to_me_mode_t;

typedef enum {
	RIFG_REMOVE_ALL = (1<<0),
	RIFG_OBLITERATE = (1<<1),
} remove_id_from_grave_t;

typedef enum
{
	FC_HEAD		= 0,
	FC_TAILS	= 1
} flip_a_coin_values;

typedef enum
{
	/* These values are chosen to all fall within KEYWORD_RECALC_ALL's bits: 1<<24 ... 1<<28 (i.e. 1<<24 to 31<<24)
	 * Pass them in the keyword parameter to either vanilla_pump or vanilla_instant_pump.
	 * They can be combined with normal keywords, but not each other.
	 * Since there's only 31 values available, prefer VANILLA_PUMP_DONT_KILL_CARD to adding a new effect unless you expect to use it many cards.  See
	 * battle_for_zendikar.c:card_swell_of_growth() for an example. */
	VANILLA_PUMP_DRAW_A_CARD = 1<<24,
	VANILLA_PUMP_SCRY_1 = 2<<24,
	VANILLA_PUMP_CANTRIP = 3<<24,	// Normal pumping effect text should be in |#1, cantrip effect in |#2
	VANILLA_PUMP_DONT_KILL_CARD = 4<<24,	// If the target validates during EVENT_RESOLVE_SPELL, instead wrap the legacy in alternate_text |#1 and return 1 instead of putting this card in the graveyard, which becomes the caller's responsibility.  (If the target doesn't validate, puts the card in the graveyard and returns 0.)
	VANILLA_PUMP_REGENERATE = 5<<25,	// Regenerate the targeted creature (or create a regeneration shield) in addition to other effects.  |#1 should be the other effects, |#2 the regeneration shield.
	VANILLA_PUMP_REGENERATE_DONT_KILL_CARD = 6<<26,	// Effects of both VANILLA_PUMP_REGENERATE and VANILLA_PUMP_DONT_KILL_CARD.
} vanilla_pump_side_effects;

typedef enum {
	// Bits 0..3 reserved to mirror resolve_trigger_t.  If none are set, then defaults to RESOLVE_TRIGGER_MANDATORY as a convenience.
	DAT_RESOLVE_TRIGGER_OPTIONAL	= (1<<0),
	DAT_RESOLVE_TRIGGER_MANDATORY	= (1<<1),
	DAT_RESOLVE_TRIGGER_DUH			= ((1<<0)|(1<<1)),
#define DAT_RESOLVE_TRIGGER_AI(p_)						((declare_attackers_trigger_t)(RESOLVE_TRIGGER_AI(p_)))
#define DAT_RESOLVE_TRIGGER_CHECK_DECK_COUNT(p_, v_)	((declare_attackers_trigger_t)(RESOLVE_TRIGGER_CHECK_DECK_COUNT(p_, v_)))

	DAT_ATTACKS_PLAYER		= (1<<4),	// only triggers if attacking a player, not a planeswalker
	DAT_ATTACKS_PLANESWALKER= (1<<5),	// only triggers if attacking a planewalker, not a player

	DAT_TRACK				= (1<<6),	// Store the first 64 attackers starting at (player,card)->targets[2].player, one unsigned char per attacker.  Will overwrite targets[2] to targets[9].
	DAT_SEPARATE_TRIGGERS	= (1<<7),	// Each time it triggers can be activated separately.  Only meaningful for the human player and only if trigger mode isn't mandatory.  Not exactly incompatible with DAT_TRACK, but it's probably a bad idea.

	DAT_ATTACKS_ALONE		= (1<<8),	// only triggers if exactly one attacker was declared
	DAT_ATTACKS_WITH_3_OR_MORE = (1<<9),// only triggers if three or more attackers were declared.  (The count could be gotten from the return value, yes, but only after it had triggered.)

	DAT_STORE_IN_TARGETS_3	= (1<<10),	// Store internal data in targets[3].player instead of targets[1].player, since there aren't really any slots guaranteed free even amongst just the cards that call this.
	DAT_STORE_IN_INFO_SLOT	= (1<<11),	// Store internal data in info_slot instead of targets[1].player, since there aren't really any slots guaranteed free even amongst just the cards that call this.
	// (1<<12),	// Unused
	DAT_DONT_REPORT_VALUE	= (1<<13),
	DAT_BATTALION			= (1<<14), // [this] and at least other 2 creatures are attacking
	DAT_ATTACKS_WITH_2_OR_MORE	= (1<<15), // [this] and at least another creature are attacking
} declare_attackers_trigger_t;

typedef enum
{
	SAC_NO_CANCEL			= 1<<0,	// Don't show a cancel button.  Needs to stay at 1.
	SAC_DONE				= 1<<1,	// Show a done button.  Needs to stay at 2.
	SAC_JUST_MARK			= 1<<2,	// Don't actually sacrifice the chosen permanent or permanents, just set STATE_CANNOT_TARGET.  Will also be available in marked_for_sacrificed[] if called via mark_sacrifice().
	SAC_ALL_OR_NONE			= 1<<3,	// Unless all targets are chosen, don't sacrifice any of them.
	SAC_AS_COST				= 1<<4,	// Disallow sacrifice of creatures if there's an Angel of Jubilation in play.
	SAC_CAUSED				= 1<<5,	// Disallow all sacrifices if player != t_player and t_player controls Tajuru Preserver or Sigarda, Host of Herons.
	SAC_RETURN_CHOICE		= 1<<6,	// Returns the sacrificed {player,card} in {BYTE2,BYTE3} of the return value.  If sacrificing more than one, then only returns the last.
	SAC_OPTIONAL			= 1<<7, 
	SAC_SET_TARGETS			= 1<<8,	// Sets a bunch of values in {player,card}'s targets[0] - targets[4], for backwards compatibility with the old sacrifice() interface.  Avoid.
} sacrifice_t;

typedef enum
{
	SARV_0					= 0,
	SARV_REPORT_POWER		= 1<<0,		// Use only one of these or you'll get messed result
	SARV_REPORT_TOUGHNESS	= 1<<1,		// Use only one of these or you'll get messed result
	SARV_REPORT_COLORS		= 1<<2,		// Use only one of these or you'll get messed result
	SARV_REPORT_COUNT		= 1<<3,		// Use only one of these or you'll get messed result
	SARV_REPORT_CMC			= 1<<4,		// Use only one of these or you'll get messed result
	SARV_EXTRA_IMPOSE_SACRIFICE	= 1<<31 // Can be mixed with the other parameters
} sacrifice_and_report_value_flags_t;

typedef enum
{
	SFG_0					= 0,
	SFG_CANNOT_CANCEL		= 1,
	SFG_NOTARGET			= 2,	// unaffected by graveyard_has_shroud
	SFG_NO_SPELL_FIZZLED	= 4,	// Does not set "cancel" to "1" if no target is selected, see "Pull from the Deep"
} select_grave_t;

typedef enum {
	DISCARD_NO_NORMAL		= 1<<0,	// don't trigger during discard/cleanup phases
	DISCARD_STILL_IN_HAND	= 1<<1,	// don't trigger unless card being discarded is still in hand (and so hasn't already been moved elsewhere)
} discard_trigger_t;

typedef enum {
	GFPC_STORE_POWER			= 1<<0,	//Only one of this parameters should be used at once
	GFPC_STORE_TOUGHNESS		= 1<<1,	//Only one of this parameters should be used at once
	GFPC_STORE_CMC				= 1<<2,	//Only one of this parameters should be used at once
	GFPC_STORE_COLORS			= 1<<3,	//Only one of this parameters should be used at once
	GFPC_TRACK_DEAD_CREATURES	= 1<<4,	//Only one of this parameters should be used at once. Will store the "internal_card_id" of the dead creatures from "targets[storage_locatio].player" to a maximum of "targets[9].player". Caller's responsibility to honor Teysa Karlov with this mode, if applicable.
	GFPC_INTO_WHOSE_GRAVE		= 1<<5, //Only one of this parameters should be used at once. ie. t_player is the owner of the affected_card, as with Shirei, Shizo's Caretaker; also tracks dead creatures
	GFPC_EXTRA_SKIP_TOKENS		= 1<<6, //Can be combined with the previous values.
	GFPC_STORE_OWNER			= 1<<7, //Can be combined with the previous values. If not used, if t_player != ANYBODY, "owner" won't be stored and the extra space will be used for "iids"
	GFPC_TRACK_OWNER			= 1<<8, //Can be combined with the previous values, except for GFPC_TRACK_DEAD_CREATURES and GFPC_STORE_OWNER
	GFPC_TRACK_CONTROLLER		= 1<<9, //Can be combined with the previous values, except for GFPC_TRACK_DEAD_CREATURES and GFPC_STORE_OWNER
	GFPC_EXTRA_ONLY_TOKENS		= 1<<10,
	GFPC_STORE_COUNTERS			= 1<<11, //Only one of this parameters should be used at once
	GFPC_HOFRI_GHOSTFORGE		= 1<<12, // He needs to store the owner, original iid & current iid
} count_for_gfp_ability_and_store_values_flags_t;

typedef enum {
	GCUS_UNTIL_EOT = 	1<<0,	// Effect ends at eot (Act of Treason, etc.)
	GCUS_CONTROLLED = 	1<<1,	// lose control if lose control of source; notably, control will not revert if source leaves play with this tag alone, only if the source is stolen; "gain control of x for as long as you control ~" effects will require both this and GCUS_SOURCE_IN_PLAY
	GCUS_TAPPED = 		1<<2,	// lose control if source isn't tapped
	GCUS_BURY_IF_TAPPED_OR_LEAVE_PLAY = 1<<3,	// bury controlled permanent if source leaves play or becomes untapped (but not if controlled)
	GCUS_CHECK_POWER =	1<<4,	// lose control if power of stolen creature is greater than the one of the stealing creature (Old Man of the Sea)
	GCUS_ENCHANTED =	1<<5,	// lose control if is not enchanted (Rootwater Matriarch)
	GCUS_SOURCE_IN_PLAY = 1<<6,	// lose control if source of effect is no more in play
	GCUS_EO_YOUR_T =	1<<7,	//Effect ends at the end of player's next turn
} gcus_t;

typedef enum {
	// Commands. Exactly one should be set.
	EXBY_CHOOSE			= 0,	// Choose a card, and return an int* (cast to an int) to a value encoding the internal_card_id as (*rval & ~0x80000000) and owner as (*rval & 0x80000000).  Returns NULL if cancelled or no cards match the given test.  Can then unremember the card by setting *rval = -1.
	EXBY_MAX_VALUE		= 1,	// Returns the value of the highest value card (by my_base_value_by_id) matching the given test, or INT_MIN if none match.  (Number chosen to match AI_MAX_VALUE.)
	EXBY_CAN_CAST		= 2,	// Returns 99 if any card matching tests can be cast and its EVENT_CAN_CAST handler returns 99; or 1 if any card matching tests can be cast; or 0.  Should also set EXBY_TEST_CAN_CAST.
	EXBY_FIRST_FOUND	= 5,	// Returns an int* (as for EXBY_CHOOSE) to the first card found matching the given tests.  (Number chosen to match AI_FIRST_FOUND.)

	EXBY_MODE_MASK		= (1<<16)-1,

	// Tests.  Only mutually compatible if their testarg specifications don't conflict.
	EXBY_TEST_CMC_LE	= 1<<16,	// Only cards with cmc <= testarg are legal choices.  If exactly match cmc, then halve value in EXBY_HIGHEST_VALUE and for AI in EXBY_CHOOSE.
	EXBY_TEST_IID		= 1<<17,	// Only cards with iid == testarg, or the same csvid as iid's, are legal choices.
	EXBY_TEST_CAN_CAST	= 1<<18,	// Only cards that player could cast.  testarg is the current event.
	EXBY_TEST_HAS_MANA_TO_CAST	= 1<<19,	// Only cards that player has the mana to cast.  testarg is the current event.
	EXBY_TEST_HAS_GENERIC_MANA_TO_PAY_CMC	= 1<<20,	// See Elite Arcanist
} exiledby_choose_mode_t;

typedef enum {
	FBL_NO_MANA_COST = 1 << 0,
	FBL_PLAYING_PERMANENT_CARD = 1<<1,
} flashback_legacy_t;

typedef enum
{
  MPCFE_0			= 0,
  MPCFE_FOR_FREE	= 1<<0,	// no mana cost
  MPCFE_FOR_CMC		= 1<<1,	// may spend mana as thought it were mana of any color to cast that spell
  MPCFE_FACE_DOWN	= 1<<2,	// card was exiled face-down; player may look at it.
  MPCFE_UNTIL_EOT	= 1<<3,	// can only play until end of turn
  MPCFE_ATTACH		= 1<<4,	// attach effect to {player,card}, so can only play so long as its source is on the battlefield
  MPCFE_UNTIL_END_OF_YOUR_NEXT_TURN =	1<<5,	// can only play until the end of your next turn
  MPCFE_UNTIL_YOUR_NEXT_UPKEEP =		1<<6,	//actually until beginning of your next turn; apparently if you kill an activatable legacy on upkeep, the exe thinks it's a Naf's Asp legacy and hits you for one life
  MPCFE_EXILE_ON_RESOLUTION =			1<<7,
  MPCFE_ATTACK_WITH_ROGUE =				1<<8,	//attacked with a rogue this turn - Robber of the Rich implementation
  MPCFE_LUKKA =							1<<9,	//If you control a Lukka PW - Lukka, Coppercoat Outcast implementation
  MPCFE_DURING_YOUR_NEXT_TURN =			1<<10,
} mpcfe_mode_t;

typedef enum
{
  EPAAC_STORE_AURAS_RETURN_EOT						= 1<<0,	// store exiled auras on a separate legacy, as they will be returned in play at eot
  EPAAC_STORE_COUNTERS_RETURN_EOT					= 1<<1,	// store counters from exiled permanent on a separate legacy, as they will be returned in play at eot
  EPAAC_STORE_AURAS_RETURN_IF_SOURCE_LEAVES_PLAY	= 1<<2,	// store exiled auras on a separate legacy, as they will be returned in play at eot
  EPAAC_STORE_COUNTERS_RETURN_IF_SOURCE_LEAVES_PLAY	= 1<<3,	// store counters from exiled permanent on a separate legacy, as they will be returned in play at eot
  EPAAC_RETURN_TO_PLAY_TAPPED						= 1<<4,	// the exiled permanent will return into play tapped
  EPAAC_TAWNOSS_COFFIN								= 1<<5,	// store auras + counters, return them if source leaves play or untap
} exile_permanent_and_auras_attached_mode_t;

typedef enum
{
  NSLA_EXILE_FROM_PLAYERS_DECK				= 1<<0,
  NSLA_EXILE_FROM_DAMAGED_PLAYER_DECK		= 1<<1,
  NSLA_REMOVE_STORED_CARDS_AT_EOT			= 1<<2,
  NSLA_MUST_PAY_MANACOST_OF_EXILED_CARDS	= 1<<3,
  NSLA_EXILE_ONLY_WITH_COMBAT_DAMAGE		= 1<<4,
  NSLA_EXILE_ONLY_WHEN_DAMAGING_PLAYER		= 1<<5,
} nightveil_specter_like_ability_flags_t;

typedef enum
{
	SE_END_AT_EOT					= 1<<0,
	SE_CSVID_CANT_BE_PLAYED			= 1<<1,
	SE_TYPE_CANT_BE_PLAYED			= 1<<2,
	SE_CREATURES_CANT_ATTACK		= 1<<3,
	SE_EPIC							= 1<<4,
	SE_UNTIL_YOUR_NEXT_TURN			= 1<<5,
	SE_MODIFY_NEXT_SPELL_COST		= 1<<6,
} card_special_effect_modes_t;

typedef enum
{
	PCOUNTER_POISON				= 0,
	PCOUNTER_EXPERIENCE			= 1,
	PCOUNTER_ENERGY				= 2,
	PCOUNTER_MAX_PCOUNTERS		= 2,
	PCOUNTER_invalid			= -1,
} player_counter_names_t;

typedef enum
{
	LOBOTOMY_MUST_FIND_ALL_COPIES			= 1<<0,
	LOBOTOMY_NO_SHUFFLE						= 1<<1,
	LOBOTOMY_REPORT_ONLY_EXILED_FROM_HAND	= 1<<2, //See "Thought Hemorrhage"
} lobotomy_flags_t;

typedef enum
{
	RCUYRT_MILL_REST 					= 1<<0,
	RCUYRT_PUT_REST_ON_BOTTOM 			= 1<<1,
	RCUYRT_PUT_REST_ON_BOTTOM_RANDOM 	= 1<<2,
	RCUYRT_EXILE_REST					= 1<<3,
	RCUYRT_SHUFFLE_REST	 				= 1<<4,
	RCUYRT_ADD_TEST_TO_HAND		 		= 1<<5,
	RCUYRT_PUT_TEST_INTO_PLAY 			= 1<<6,
	RCUYRT_PUT_TEST_INTO_PLAY_TAPPED 	= 1<<7,
	RCUYRT_TPLAYER_GET_TEST 			= 1<<8,
	RCUYRT_RETURN_ADDED_CARD 			= 1<<9,
	RCUYRT_RETURN_REVEALED_CARDS 		= 1<<10,
	RCUYRT_EXILE_TEST			 		= 1<<11,
	RCUYRT_REVEAL_UP_TO_X			 	= 1<<12, //Will use BYTE1(test.qty) as max cards to reveal.
	RCUYRT_PLAY_SPELL_FOR_FREE			= 1<<13,
	RCUYRT_OPPONENT_REVEAL              = 1<<14, //so that one who reveals can be different than the one who gets test see: Telemin Performance
} reveal_card_until_you_reveal_test_flags_t;

typedef enum
{
	NM_AB_DISABLE	= 1,
	NM_AB_ENABLE	= 0,
	ALL_AB_DISABLE	= 1,
	ALL_AB_ENABLE	= 0,
	HUMILIATE_ON	= 1,
	HUMILIATE_OFF	= 0,
	HUMILIATE_SET_LEGACY = 1<<1,
	HUMILIATE_UNTIL_EOT = 1<<2,
} disable_abilities_and_humiliate_flags_t;

typedef enum{//max is 1<<12
	AL_UNUSED		= 1<<0,//1
	AL_TRIG			= 1<<1,
	AL_STATIC		= 1<<2,	// static abilities, not including keyword & sp_keyword abilities
	AL_NM_NL_ACT	= 1<<3,	// non-mana, non-loyalty activated abilities
	AL_MANA			= 1<<4,
	AL_LOYALTY		= 1<<5,
	AL_KEY			= 1<<6,	//(real) keyword & sp_keyword abilities
	//These add an ability back in after removing others ("Gains x and loses all other abilities") - use with another bit for the other abilities lost
	AL_INDESTRUCTIBLE	= 1<<7,
	AL_DEFENDER		= 1<<8,

	AL_NM_ACT		= AL_NM_NL_ACT | AL_LOYALTY,//non-mana activated abilities
	AL_ALL_ACT		= AL_NM_ACT | AL_MANA,
	AL_ALL_NM		= AL_NM_ACT | AL_TRIG | AL_STATIC | AL_KEY,//all non-mana abilities
	AL_NOT_KEY	= AL_ALL_ACT | AL_TRIG | AL_STATIC,//everything except keywords & sp_keywords
	AL_ALL			= AL_ALL_ACT | AL_TRIG | AL_STATIC | AL_KEY,
} ability_loss_t;

typedef enum
{
  // In Shandalar, these are iid-based queries.  player/card will usually be -1/-1. Not true in Manalink.
  QUERY_ADVENTURER = 1,		// Return 1 if this card has an adventure.
//  QUERY_CASCADE,		// Return 1 if this card has cascade, 2 if it has it twice, etc.  Note some effects can grant cascade; if looking for whether a spell on the stack has cascade, also check to see if there's an fx_granted_cascade attached to it.  has_cascade() in while_in_graveyard() does this.
  QUERY_COMPANION,		// Return 1 if player 0's starting deck meets this card's companion requirements.
//  QUERY_CYCLING,		// Return 1 if this card has cycling.
//  QUERY_EMBALM_ETERNALIZE,	// Return 1 if this card has embalm, 2 if it has eternalize, 3 if both.
//  QUERY_FLASHBACK,		// Return 1 if this card has flashback.
//  QUERY_KICKER,			// Return 1 if this card has a kicker ability.  Compare EVENT_TIMES_KICKED.
//  QUERY_PARTNER,		// Return 1 if this card has a partner ability.  fx_sakashima_of_a_thousand_faces also grants partner, so check for it.

  // instance-based queries.  player/card will be a specific card.
//  QUERY_DIVIDED_TARGETS,	// Return 1 if this spell's targets represent a divided damage or counter effect, with each target_t representing a unit of that effect instead of different target.  (Example: Pyrotechnics targeting a Benalish Hero, your opponent, your opponent, and your opponent really has two targets, but number_of_targets == 4 and targets[0..3] == e.g. { {1,12}, {1,-1}, {1,-1}, {1,-1} }.)  Return 2 if it should be treated as one target even if it has multiple *differing* targets, to deal with e.g. Healing Salve incorrectly targeting multiple damage cards instead of one player or creature.
  QUERY_IS_PLAIN_MANA_PRODUCER,	// Return 1 if this card does nothing on the bf except tap for 1 mana of its mana colors, and those mana colors are nonvarying - i.e., it loses nothing by being changed to a basic land type of the same color.  In particular, creatures and things that become creatures don't qualify, but this shouldn't be called for things that are currently creatures anyway.  Return 2 if the same, except its mana colors can vary, it can do other things that don't involve tapping, or it also does other beneficial things when tapped for mana (e.g. Pristine Talisman) - i.e., it should be considered as a basic land when choosing what mana sources to tap.
//  QUERY_MODULAR,		// Return number of modular this card has.  (Modular-Sunburst returns 5.)
	QUERY_STORM,
	QUERY_GRAVESTORM,
}  event_query_t;
#define NUM_SUBTYPES 26
typedef struct
{
	unsigned int reported_subtypes[NUM_SUBTYPES];
} reported_subtypes_t;
#undef NUM_SUBTYPES
typedef enum
{
	SET_PT_END_AT_EOT 					= 1<<0,
	SET_PT_END_IF_SOURCE_LEAVES_PLAY 	= 1<<1,
	SET_PT_END_AT_OWNERS_UPKEEP 		= 1<<2,
	SET_PT_CULL_OTHERS_FROM_SAME_SOURCE = 1<<3,
} set_pt_legacy_modes_t;

typedef enum
{
	GBC_RETURN_ONLY					= 0,
	GBC_PLAYER_GET_ALL_CARDS 		= 1<<0,
	GBC_PUT_PERMANENTS_INTO_BF 		= 1<<1,
} get_back_cards_stored_in_exiledby_mode;

typedef enum
{
	SPM_NONE = 0,
	SPM_MOMIR = 1,
	SPM_DRAFT = 2,
	SPM_TESTING = 3,
} singleplayer_mode_t;
extern singleplayer_mode_t singleplayer_mode;

typedef enum
{
	OGM_NONE = 0,
	OGM_EDH = 1<<0,
	OGM_PLANECHASE = 1<<1,	//not checked, but value reserved here
	OGM_RANDOM_SINGLETON = 1<<2,	//not checked, but value reserved here
	OGM_SPAT = 1<<3,	//not checked, but value reserved here
} other_game_mode_t;
extern other_game_mode_t other_game_mode;

typedef enum
{
	CCOUNTS_ANCIENT_GREENWARDEN		= 1,
	CCOUNTS_PANHARMONICON			= 2,
	CCOUNTS_NABAN_ITERATION			= 3,
	CCOUNTS_YAROK_THE_DESECRATED	= 4,
	CCOUNTS_TEYSA_KARLOV			= 5,
	CCOUNTS_SANCTUM_OF_ALL			= 6,
} card_counts_t;
extern uint8_t card_counts[2][7];

typedef enum
{
	CFLAGS_MASAKO		= 1<<0,
	CFLAGS_KRRIK		= 1<<1,
	CFLAGS_GUILE		= 1<<2,
	CFLAGS_ARCHELOS		= 1<<3,
	CFLAGS_ARCHON_OF_CORONATION	= 1<<4,
} card_flags_t;
extern uint32_t card_flags[2];

enum{
	ADD_SUBTYPE = 1,
	FORCE_SUBTYPE = 2,
};

typedef struct{
	subtype_t subtype;
	int8_t added_forced;
}subtypes_not_in_play_t;

// Use this macro only for checking all the active cards of both players. Modifying cards via this macro is unsafe.
#define CYCLE_ALL_CARDS(playervar, cardvar, ...) do { int playervar = current_turn; int cardvar; for( cardvar = active_cards_count[playervar]-1; cardvar > -1; cardvar-- ){{__VA_ARGS__;}} playervar = 1-current_turn; for( cardvar = active_cards_count[playervar]-1; cardvar > -1; cardvar-- ){{__VA_ARGS__;}} } while (0)

extern trigger_t trigger_condition;
extern xtrigger_t xtrigger_impl_value_dont_use_directly;
static inline int xtrigger_condition(void)	// Deliberately int, so it can be compared against either a trigger_t or an xtrigger_t
{
  return trigger_condition == TRIGGER_XTRIGGER ? (int)xtrigger_impl_value_dont_use_directly : (int)trigger_condition;
}
extern enable_xtrigger_flags_t enable_xtrigger_flags;
extern int replace_milled;	// for XTRIGGER_REPLACE_MILL and XTRIGGER_REPLACE_CARD_TO_GY_FROM_ANYWHERE_BUT_LIBRARY
extern milled_t* cards_milled;	// for XTRIGGER_MILLED
extern int num_cards_milled;	// for XTRIGGER_MILLED
extern int gy_from_anywhere_pos, gy_from_anywhere_source;	// for XTRIGGER_CARD_TO_GY_FROM_ANYWHERE_BUT_LIBRARY

extern card_txt_t* cards_txt;	// indexed by csvid
extern char* counter_names[COUNTER_end + 1];

extern target_t stack_cards[32];	// player/card pairs of the cards on the stack; stack_cards[0] is the leftmost; stack_cards[stack_size - 1] should always be the same as card_on_stack_controller/card_on_stack, so long as it's an actual card (card_on_stack/_controller never gets assigned for effect cards)
extern target_t stack_damage_targets[32];
extern stack_data_t stack_data[32];	// indexing same as stack_cards[].
extern int stack_phase[32];			// trigger that put the ability or card on the stack, if there was one; else the phase when it was put there.  Indexing same as stack_cards[].
extern int stack_size;				// number of cards on the stack

/* Global variables */
extern char ability_tooltip_names_exe[17][50];
extern int active_cards_count[2];
extern int affected_card_controller;
extern int affected_card;
extern int activating_player;
extern int activating_card;

/* A rating of how much the AI wants to keep a creature untapped and blocking.  Modify it during EVENT_ATTACK_RATING and EVENT_BLOCK_RATING.  The highest values
 * set in the exe is for Time Elemental, which gets +120 in EVENT_ATTACK_RATING (so the AI keeps it untapped and not attacking) and -120 in EVENT_DEFENSE_RATING
 * (so the AI doesn't want to block with it); Ali From Cairo, which gets +24 in EVENT_ATTACK_RATING and -128 in EVENT_DEFENSE_RATING; and Backfire, which adds
 * 24*power in EVENT_ATTACK_RATING for the creature it enchants.  Royal Assassin is +48/-48.  The most combat-oriented creature whose ratings are manipulated by
 * this is Ball Lightning, at -60 in EVENT_ATTACK_RATING and +60 in EVENT_DEFENSE_RATING. */
extern int ai_defensive_modifier;

extern int ai_modifier;
extern int ante;
extern int ante_cards[2][16];
extern int artifact_count[2];
extern card_ext_t card_ext[2][150];	// raw placement of card_ext_t's
extern card_ext_t disp_card_ext[2][150];	// raw placement of displayed copy of card_ext_t's
extern int damage_card;
extern int forbid_attack;
extern int debug_mode;
extern int gauntlet_round;
extern int attacking_card;
extern int attacking_card_controller;
extern int game_number;
extern int cancel;	// alias of spell_fizzled
extern int cant_be_responded_to;	// If nonzero, then the top card or effect on the stack will resolve immediately and can't be responded to.  Should not be used on mana sources; if set while paying for mana, it'll make a non-spell effect being paid for unrespondable to, too.  See also tapped_for_mana_color.
extern card_data_t cards_data[];
extern card_data_t* cards_at_7c7000[];
extern int card_on_stack_controller;
extern int card_on_stack;
extern uint16_t cards_drawn_this_turn[2];
extern card_ptr_t *cards_ptr[]; /* need better name here */
extern int creature_count[2];
extern int current_phase;
extern int current_turn;
extern int Deck[500];	// global array for interchange with deckbuilder.  Exported as "deck".
extern int *deck_ptr[];
extern int displayed_x_value;	// The amount shown in the dialog and claimed as spent when Flags:Act_Use_X is set
extern int enchantment_count[2];
extern int event_flags;	// an event_flag_t
extern int event_param1;
extern int event_result;
extern game_type_t game_type;
extern int *graveyard_ptr_mutable[];	// only use directly in deck.c, and only when changing
static inline const int* get_grave(int player){return graveyard_ptr_mutable[player];}
extern int graveyard_source[2][500];
extern int next_graveyard_source_id;
extern int hand_count[2];
extern char hunting_subtypes[15000];
typedef struct
{
  int csvid;
  int numcards;
} csvid_and_numcards;
extern csvid_and_numcards initial_library[2][200];
extern int land_can_be_played;	// a land_can_be_played_t
extern int lands_played;
extern int ldoubleclicked;
extern int life[2];
extern int life_gained;	// Amount of life just gained during TRIGGER_GAIN_LIFE.
extern int life_to_lose_on_gain_life;
/* landsofcolor_controlled[player][color] contains the total number of all lands of the given color controlled by player.  It's possible it's meant to be the
 * total amount of mana produceable by all of player's lands, though.
 *
 * landsofcolor_controlled[player][COLOR_COLORLESS] is the total number of lands that aren't counted as a specific color, and [COLOR_ANY] keeps a count of all
 * lands.  Again, it might be intended to be colorless mana produceable and total mana produceable by lands. */
extern int landsofcolor_controlled[2][8];
/* basiclandtypes_controlled[player][color] contains the total number of lands controlled by player that are swamps/islands/forests/mountains/plains.
 * basiclandtypes_controlled[player][COLOR_COLORLESS] and [COLOR_ANY] keep a count of non-colored and total lands, respectively. */
extern int basiclandtypes_controlled[2][8];
extern int colors_of_lands_in_play[2];	// Contains a bitfield of all colors or mana at least one land that player controls can produce.  It's used only by the exe version of Fellwar Stone.
extern int raw_mana_available[2][8];	// mana declared via declare_mana_available().  Does *not* include any declared via declare_mana_available_hex(), nor any already in mana pool.
extern int raw_mana_available_hex[2][51];	// mana declared via declare_mana_available_hex().
extern int max_x_value;
extern int must_attack;
extern int needed_mana_colors;
extern char opponent_name[100];
extern int opponent_skill;
extern char option_PhaseStoppers[2][38];
extern player_bits_t player_bits[2];
extern PlayerCounters player_counters[2];	// never access directly - use POISON_COUNTERS(), poison(), raw_set_poison() or EXPERIENCE_COUNTERS(), add_experience(), raw_set_experience() instead
extern int pumpable_power[2];
extern int pumpable_toughness[2];
extern int reason_for_trigger_controller;
extern int *rfg_ptr[];
extern char strs_hunting_subtypenames[250][300];
extern int tapped_for_mana_color;	// Set to COLOR_COLORLESS..COLOR_ARTIFACT in the exe, or -1 for none.  In particular, it's cleared by tap_card() when called on a card with EA_MANA_SOURCE set.  Only ever compared to -1 except in Mana Flare.  If >= 0, then the current effect or card on the stack will resolve immediately and can't be responded to.  Should only be set >0 if a card is actually tapping to produce mana, not just producing mana in general; use -2 for non-respondable non-tapping mana production.  See also cant_be_responded_to.
extern int tapped_for_mana[COLOR_ARTIFACT + 1];	// If more than a single mana of a single color was tapped for, set tapped_for_mana_color to 0x100 and set the amounts in this.  Not an exe variable, but works closely with tapped_for_mana_color, which is.
extern char text_lines[249][300];
extern int total_power_of_creatures_by_color[2][8];	// 0x00739D60
extern int total_toughness_of_creatures_by_color[2][8];	// 0x0073A230
extern int trigger_cause;
extern int trigger_cause_controller;
extern int turn_count;
extern int types_of_cards_in_graveyard[2];
extern int types_of_cards_on_bf[2];
extern int spell_fizzled;	// alias of cancel
extern int suppress_draw;
extern int x_value;
extern int time_walk_flag;
extern int trace_mode;
extern uint8_t types_that_dont_untap;
extern int unknown62BCEC;
extern int mana_paid[7];	// Mana paid in the last successful call to charge_mana().
extern int mana_pool[2][8];
extern int available_slots;
extern char card_coded[30000/8];
extern int creatures_dead_this_turn;
extern int activation_card;
extern int ai_is_speculating;
extern int iid_draw_a_card;

extern uint8_t mana_doesnt_drain_from_pool[2][7];	// Should not be set directly, except to add bits MANADRAIN_DOESNT_DRAIN or MANADRAIN_BECOMES_COLORLESS during EVENT_MANA_POOL_DRAINING.
extern int16_t number_of_attackers_declared;	// valid only after an EVENT_DECLARE_ATTACKERS
extern int dword_4EF1B8;			// Used by "Time Walk" effects
extern char strs_words_to_hack[6][50][100]; //contains @WORDSTOHACK_BLACK etc.
extern char strs_words_hacked[6][50][100]; // As above, from @WORDSHACKED_BLACK on
extern int num_words_to_hack;
/* contains 1 + max for the second index of both strs_words_to_hack[][][] and strs_words_hacked[][][]
 * (so valid strings are at strs_words_to_hack[COLOR_BLACK][0][...] through strs_words_to_hack[COLOR_WHITE][num_words_to_hack - 1][...],
 * with strs_words_to_hack[0][...][...] left uninitialized) */
extern char strs_words_to_sleight[6][50][100]; //contains @WORDSTOSLEIGHT_BLACK etc.
extern char strs_words_sleighted[6][50][100]; // As above, from @WORDSLEIGHTED_BLACK on
extern int num_words_to_sleight; // 1 + max for the second index of both strs_words_to_sleight[][][] and strs_words_sleighted[][][]
extern int mana_colors_added[2]; //Mana colors added to lands, as with Urborg, Tomb of Yawgmoth (see all_lands_are_basiclandtype() ), or Chromatic Lantern
extern int mana_color_override[2][8]; //Mana colors changed - unimplemented so far due to complications with Mishra's Workshop
extern int mana_quantity_override[2][8]; //Mana quantity changed, as with the card Contamination - unimplemented so far
extern int multi_mana_transmutation[2][2]; //Implementation of Damping Sphere. If a land produces more than one mana for [player][], instead it produces (color_t = [player][0]), (quantity = [player][1])
extern int add_to_die_rolls[2];
extern int roll_extra_dice[2];
extern uint8_t your_spells_cant_be_countered_by_color[2];	// truncated color_test_t's, reset at beginning of turn
extern char path_DuelArt[262];
extern subtypes_not_in_play_t added_subtypes_not_in_play[2][16];

#ifdef WINDOWS_H_INCLUDED
extern CRITICAL_SECTION critical_section_for_painting;
extern HDC dblbfr_hdc;
extern HWND hwnd_MainClass;
extern HINSTANCE main_hinstance;
int blt_pic(HDC, const RECT*, HANDLE);
LRESULT handle_palette_msgs(HWND, UINT, WPARAM, LPARAM);
HGDIOBJ read_graphics_file(const char*);
void set_palette_and_stretch_mode(HDC);
#endif

/***********************************************************************************************************************************************************
 *   The first of these four globals (charge_mana_addr_of_pre_mana_pool) is NULL and the other three have the addresses of their corresponding globals     *
 * except when a card is activated from within charge_mana().  The globals they're associated with (mana_pool[player], x_value, pay_mana_xbugrw, and       *
 * max_x_value) are copied into locals and then (except for mana_pool) zeroed.                                                                             *
 *    Since the activated card needs to know which colors of mana to activate for, the pay_mana_xbugrw array is consolidated into a color_test_t value and *
 * stored in needed_colors.  Unfortunately, 1) the *amount* of each color needed is lost, and we sometimes need it (e.g., for Axebane Guardian); and       *
 * 2) before the global values are restored but after needed_colors is itself zeroed, the EVENT_TAP_CARD that Mana Flare and similar cards work through is *
 * dispatched.                                                                                                                                             *
 *    So what we do is store the addresses of the four local variables that temporarily store these globals into four *other* globals sometime before we   *
 * start calling card functions, and restore the previous values there afterwards so there's no chance they'll have stale values.  The names are           *
 * deliberately chosen to be clunky so as to discourage use except in the narrow window where they're necessary.                                           *
 ***********************************************************************************************************************************************************/
extern int (*charge_mana_addr_of_pre_mana_pool)[8];		// copy of player's mana pool before activation
extern int *charge_mana_addr_of_x_value;				// copy of x_value before activation
extern int (*charge_mana_addr_of_pay_mana_xbugrw)[8];	// copy of PAY_MANA_COLORLESS...PAY_MANA_WHITE+1 before activation
extern int *charge_mana_addr_of_max_x_value;			// copy of max_x_value before activation

extern int LEGACY_EFFECT_CUSTOM;
extern int LEGACY_EFFECT_ACTIVATED;
extern int LEGACY_EFFECT_ACTIVATED_PROTECT;
extern int LEGACY_EFFECT_PUMP;
extern int LEGACY_EFFECT_GENERIC;
extern int LEGACY_EFFECT_ITH;
extern int LEGACY_EFFECT_ALADDIN;	// iid_legacy_control
extern int LEGACY_EFFECT_ASTERISK;
extern int LEGACY_EFFECT_ASWAN;
extern int LEGACY_EFFECT_BLAZE_OF_GLORY;
extern int LEGACY_EFFECT_DISINTEGRATE;
extern int LEGACY_EFFECT_SORCERESS_QUEEN;
extern int LEGACY_EFFECT_STONING;
extern int LEGACY_EFFECT_TIME_WALK;

extern char COST_COLORLESS;
extern char COST_BLACK;
extern char COST_BLUE;
extern char COST_GREEN;
extern char COST_RED;
extern char COST_WHITE;
extern char MANA_COLORLESS;
extern char MANA_BLACK;
extern char MANA_BLUE;
extern char MANA_GREEN;
extern char MANA_RED;
extern char MANA_WHITE;
extern char MANA_ARTIFACT;
extern char MANA_UNKNOWN;
extern int PAY_MANA_COLORLESS;
extern int PAY_MANA_BLACK;
extern int PAY_MANA_BLUE;
extern int PAY_MANA_GREEN;
extern int PAY_MANA_RED;
extern int PAY_MANA_WHITE;
extern int PAY_MANA_ARTIFACT;

extern char* set_legacy_effect_name_addr;

#ifndef DLLIMPORT
#  define DLLIMPORT __attribute__((dllimport))
#endif

int pick_creature_to_regen(target_definition_t td);
int is_creature_dead(void);
void base_target_definition(int player, int card, target_definition_t *td, int type);	// Like default_target_definition, but doesn't set illegal_abilities.
void default_target_definition(int player, int card, target_definition_t *td, int type);
void counterspell_target_definition(int player, int card, target_definition_t *td, int type);
void counter_activated_target_definition(int player, int card, target_definition_t* td, int type);
void counter_triggered_target_definition(int player, int card, target_definition_t* td, int type);
void opponent_or_pw_target_definition(int player, int card, target_definition_t* td);	// Like default_target_definition_t, but sets TARGET_TYPE_PLANESWALKER, TARGET_ZONE_CREATURE_OR_PLAYER, and TARGET_SPECIAL_OPPONENT.
int can_target(target_definition_t *td);
int target_available(int player, int card, target_definition_t *td);
extern const char* hack_prepend_prompt;	// Set this to a string to prepend it (and a colon and space) to all targeting prompts.  Set to NULL when done.
int pick_target(target_definition_t *td, const char *prompt);	// Selects a target into (td->player, td->card)->targets[0].  Loads prompt from Text.res.  Sets spell_fizzled if cancelled.
int new_pick_target(target_definition_t *td, const char *prompt, int ret_location, int sp_fizzled);	// Selects a target into (td->player, td->card)->targets[ret_location], or into the next unused slot (counting by instance->number_of_targets) if ret_location is -1.  Loads prompt from Text.res.  Sets spell_fizzled if cancelled and sp_fizzled is nonzero.
int pick_next_target_noload(target_definition_t *td, const char *prompt);	// Selects a target into (td->player, td->card)'s next unused target slot (counting by instance->number_of_targets).  prompt is used literally, not loaded from Text.res.  Sets spell_fizzled if cancelled.
int pick_up_to_n_targets(target_definition_t* td, const char* prompt, int num);	// Selects up to num targets starting from (td->player, td->card)->targets[0].  Returns actual number chosen (also in number_of_targets).  Set allow_cancel to 3 to show both Done and Cancel buttons.  Sets spell_fizzled only if the Cancel button is clicked, not if the Done button is.
int pick_up_to_n_targets_noload(target_definition_t* td, const char* prompt, int num);	// Just like pick_up_to_n_targets(), but uses prompt literally instead of loading from Text.res.
int mark_up_to_n_targets_noload(target_definition_t* td, const char* prompt, int num, char (*marked)[151]);	// Just like pick_up_to_n_targets_noload(), but doesn't change (td->player,td->card)'s number_of_targets or targets array, instead marking targets in marked[][].  If the Cancel button is pushed, returns 0 and sets cancel to 1, but leaves previously-chosen targets set in marked.  marked should be a char array[2][151] initialized to 0.  Set num to -1 to allow any number of targets.  This should only be used for non-targetted things resolving immediately after chosen, since they won't track change of control or be seen by when-this-becomes-targeted triggers.
int pick_next_target_arbitrary(target_definition_t *td, const char *prompt, int player, int card);	// Selects a target into next (player, card)'s unused target slot (counting by instance->number_of_targets), while using (td->player, td->card) as the targeting source.  Sets spell_fizzled if cancelled.
int pick_next_target_noload_arbitrary(target_definition_t *td, const char *prompt, int player, int card);	// Selects a target into next (player, card)'s unused target slot (counting by instance->number_of_targets), while using (td->player, td->card) as the targeting source.  prompt is used literally, not loaded from Text.res.  Sets spell_fizzled if cancelled.
int select_target(int player, int card, target_definition_t *td, const char *prompt, target_t *ret_location);	// Selects a target into ret_location, or (player, card)->targets[0] if NULL.  Targeting source is player/card instead of td->player/td->card.  prompt is used literally, not loaded from Text.res.  Never sets spell_fizzled.
int pick_player_duh(int player, int card, int preferred_controller, int allow_cancel);	// If duh mode is on, pick preferred_controller if he's a valid target, or else cancel if that's allowed.  Otherwise, forwards to pick_target(td, "TARGET_PLAYER").
int choose_player(int player, int card, int preferred_controller, int allow_cancel);	// As pick_player_duh, but set illegal_abilities = 0, as with "Choose a player"
int target_opponent(int player, int card);	// (player/card) targets 1-player in its targets[0] and returns nonzero, else returns 0.
int opponent_is_valid_target(int player, int card);	// Returns nonzero if (player/card) can target 1-player, else 0.  The difference from target_opponent() is that it doesn't assign the target, increase number_of_targets, or set cancel.
// Should be used only when actually validating an already-chosen target, i.e. during EVENT_RESOLVE_SPELL, EVENT_RESOLVE_ACTIVATION, resolution of a trigger, etc.
int validate_target(int player, int card, target_definition_t *td, int target_number);
int validate_arbitrary_target(target_definition_t* td, int tgt_player, int tgt_card);
int valid_target(target_definition_t *td);
// Identical to validate_target(), validate_arbitrary_target(), and valid_target() respectively, but for use when choosing a target.
int would_validate_target(int player, int card, target_definition_t *td, int target_number);
int would_validate_arbitrary_target(target_definition_t* td, int tgt_player, int tgt_card);
int would_valid_target(target_definition_t *td);

/* Functions in the exe */
int another_copy_attached(int player, int card, int iid);	// returns nonzero if a card with internal_card_id iid is attached to get_card_instance(player, card)->targets[0]
void real_bounce_permanent(int, int);
int can_attack(int player, int card);
int charge_mana(int, color_t, int);
int check_hand_for_type(int, int, type_t);
void check_legend_rule(int, int, event_t);
int check_mana_multi(int);
void choose_a_card_get_last_options(color_test_t* cols /*out*/, type_t* typs /*out*/);	// Returns in cols and typs the radio buttons selected during the previous call to anything in the choose_a_card() family.  Some non-intuitive values: All (colors) is COLOR_TEST_ANY, multicolored is COLOR_TEST_ANY_COLORED, all (types) is TYPE_ANY.  Otherwise, a single bit will be set.
int choose_a_card(const char* prompt, color_test_t colors, type_t types);	// Prompt for a card name, and returns it as a csvid.  Radio buttons for colors and types not in the given arguments are disabled.  TYPE_INSTANT automatically includes interrupts, but TYPE_ENCHANTMENT does *not* include planeswalkers - include TARGET_TYPE_PLANESWALKER for those.  Aborts in multiplayer games and during AI speculation.
int choose_a_card_allow_cancel_with_defaults(const char* prompt, color_test_t allowable_colors, type_t allowable_types, color_test_t initial_color, type_t initial_type);	// as choose_a_card(), but allows cancelling (returning -1 if so); and sets the initial radio buttons to initial_color and initial_type, as returned from choose_a_card_get_last_options().
int choose_a_card_iid(const char* prompt, color_test_t colors, type_t types);	// as choose_a_card(), but converts the result to an internal_card_id.  Avoid.
int choose_a_card_test(const char* prompt, test_definition_t* constraints);	// as choose_a_card(), but doesn't even show cards that don't match constraints.  All color and type radio buttons are enabled.
int choose_a_card_test_ct(const char* prompt, test_definition_t* constraints, color_test_t colors, type_t types);	// as choose_a_card_test(), but allow color/type radio buttons to be disabled as with choose_a_card().
int choose_a_card_test_ct_allow_cancel(const char* prompt, test_definition_t* constraints, color_test_t colors, type_t types);	// as choose_a_card_test_ct(), but allows cancelling (returning -1 if so)
int choose_a_color_exe(int player, const char* prompt, int use_color_names_instead_of_land, int ai_choice, int color_tests);
int choose_a_number(int, const char *, int );
int coin_flip(int player, const char* dialog_title, int show_dialog_if_animation_is_off);	// Last parameter should always be 1 except during game startup
int damage_creature(int target_player, int target_card, int amount, int source_player, int source_card);
int damage_target0(int player, int card, int dmg);	// Convenient frontend to damage_creature().  Deals dmg damage to targets[0].player/card.  Promotes to parent if an activation card.  Does not validate.
int damage_creature_or_player(int source_player, int source_card, event_t event, int amount);	// Mostly a wrapper around damage_creature().  Also validates.  Damage is always dealt by activating_player/activating_card; the player/card given are used only in validation.  This usually isn't what you want - damage_target0 is better.  Avoid.
int damage_player(int target_player, int amount, int source_player, int source_card);	// Identical to damage_creature(target_player, -1, amount, source_player, source_card)
void deathtouch(int player, int card, event_t event);
void declare_mana_available(int player, color_t color, int amount);
void declare_mana_available_hex(int player, color_test_t colors, int amount);
void discard_exe(int player, int random, int there_isnt_actually_a_third_argument);	// Third argument used to be "this discard can be replaced by Library of Leng", which only replaces effects, not costs or end-of-turn discard (and used to be "if a card forces you to discard", so it gets the wrong value for Mind Bomb and Cursed Rack).  It gets ignored now instead of being forwarded to discard_card_exe().
void discard(int player, int flags, int player_who_controls_effect);	// flags is a discard_flags_t
void discard_card(int player, int card);
void discard_card_exe(int player, int card);
void new_discard_card(int player, int card, int player_who_controls_effect, int flags);
void multidiscard(int player, int quantity, int random);
void new_multidiscard(int player, int quantity, int flags, int player_who_controls_effect);
void new_discard_all(int player, int player_who_controls_effect);
int dispatch_event(int player, int card, event_t event);
void dispatch_event_raw(event_t event);
int do_dialog(int who_chooses, int bigcard_player, int bigcard_card, int smallcard_player, int smallcard_card, const char* options, int ai_choice);
int draw_a_card(int player);
int draw_cards_exe(int,int);
int effect_asterisk(int player, int card, event_t event);
int enchant_world(int, int, event_t);
void end_the_game(int);
int fear_exe(int, int, event_t);
void fear(int player, int card, event_t event);
int flash(int, int, event_t);
void real_gain_life(int, int);
int get_abilities(int player, int card, event_t event, int new_attacking_card);
int get_card_image_number(int csvid, int player, int card);
void get_path_base(char* outpath);	// outpath must be at least 262 chars long
int get_sleighted_color(int, int, int);
int get_internal_card_id_from_csv_id(int);
int get_random_creature_type(int);
int has_mana(int, color_t, int);
void indestructible(int player, int card, event_t event);
int internal_rand(int upperbound);	// Returns a pseudorandom number between 0 and upperbound-1 inclusive.
int remember_ai_value(int player, int value);	// What this seems to do is, during speculation, store value for later retrieval and returns it; and during actual execution, retrieve the value that was stored during the best path.  Not well understood.
int recorded_rand(int player, int upperbound);	// Like internal_rand(), but if player is the AI, stores and retrieves the choice per remember_ai_value()
int network_rand(int player, int upperbound);	// Like internal_rand(), but if this is a multiplayer game, send it over the network if htis is player 0, or receive it if this is player 1
int islandhome(int, int, event_t);
int is_legal_block(int blocking_player, int blocking_card, int blocked_player, int blocked_card);
int is_tapped(int, int);
void kill_card(int, int, kill_t);
void kill_target0(int, int, kill_t);	// Like damage_target0, a convenient frontend to kill_card().  Kills targets[0].player/card.  Promotes to parent if an activation card.  Does not validate.
void kill_card_exe(int player, int card, kill_t kill_mode);
int mana_producer_fixed_exe(int, int, event_t, int);
void obliterate_top_card_of_stack(void);
void put_card_or_activation_onto_stack(int player, int card, event_t event, int unknown1, int unknown2);	// unknown1 is almost always 0, occasionally player.  unknown2 always 0.  A reference to the card is put onto the stack for EVENT_RESOLVE_SPELL/EVENT_RESOLVE_TRIGGER, otherwise an activation card is created and put there instead.
void produce_mana(int, int, int);
void real_lose_the_game(int);
int real_put_into_play(int, int);
int raw_put_iid_on_top_of_deck(int player, int iid);	// Put a newly-created card with internal_card_id iid on top of player's library.
void redraw_libraries(void);
void redisplay_all(int unused, int bitfield_should_almost_always_be_0xff);
int regenerate(int, int, event_t, int, int);
int regenerate_target_exe(int, int);
int remove_card_from_deck(int, int);
void remove_card_from_grave(int player, int position);
int should_ai_play(int, int);	// equivalent to in_play(); has nothing to do with ai
int show_deck(int player, const int* deck, int num_cards, const char* prompt, int suppress_done_label, const char* done_label);
int show_deck_force_expansion(int player, const int* deck, int num_cards, const char* prompt, int suppress_done_label, const char* done_label, expansion_t expansion);
int signet(int, int, event_t, int, int);
int tap_card(int player, int card);
int urzatron_parts(int player);
void vigilance(int player, int card, event_t event);
int zombie_regen(int, int, event_t);
int card_argothian_enchantress(int , int, event_t);
int put_card_on_stack(int, int, int);
int put_card_on_stack2(int, int);
int put_card_on_stack3(int, int);
void apply_challenge_puzzle_upkeep(void);
void not_dying(void);
int get_protections_from(int, int);
int oubliette_effect(int, int, int, int);
int create_a_card_type(int);
int play_sound_effect(wav_t);
void display_error_message(const char*);
int set_centerwindow_txt(const char*);
int save_or_load_data(void* data, size_t size);
extern char byte_786DD4;
int dispatch_trigger_twice_once_with_each_player_as_reason(int reason_for_trig, trigger_t trig, const char *prompt, int a4);
extern char str_Cancel[20];
extern char str_Done[12];
extern char str_Draw_a_card[64];
extern char str_OK[20];
int dispatch_event_to_single_card(int player, int card, event_t event, int new_attacking_card_controller, int new_attacking_card);
void put_card_in_graveyard(int player, int card);
void call_sub_437E20_unless_ai_is_speculating(void);
extern int dword_60A4B0;
int receive_network_packet(int a1, signed int a2);
int send_network_packet(int a1, signed int a2);
extern long dword_628C10;
extern char byte_628C0C;
int network_rand_raw(int player, int upperbound);	// always use the network_rand() front end, not this
int raw_do_dialog(int bigcard_player, int bigcard_card, int smallcard_player, int smallcard_card, const char* str, int human_chooses);	// beware, no ai or network support


/* Our own functions */
/* Create, Modify, & Move Cards */
int add_card_to_hand(int player, int iid);
int add_card_to_hand_invisible(int player, int iid);
int add_card_to_hand_exe(int player, int iid);

/* Checking, Counting, Finding card or instance */
static inline int affect_me(int player, int card)	{ return card == affected_card && player == affected_card_controller; }
int get_power(int player, int card);
int get_toughness(int player, int card);
int has_creature_type(int, int, subtype_t);
int has_threshold(int player);
int get_cmc(int player, int card);
card_instance_t* get_card_instance(int player, int card);
card_instance_t* get_displayed_card_instance(int player, int card);
card_instance_t* in_play(int player, int card);	// Returns get_card_instance(player, card) if in play, else NULL.
void count_mana(void);
int count_graveyard(int);

/* Effects */
int boost_creature_type(int player, int card, event_t event, subtype_t subtype, int power, int toughness, int abilities, bct_t flags);
void boost_subtype(int player, int card, event_t event, subtype_t subtype, int power, int toughness, int abilities, int sp_abilities, bct_t flags);	// Doesn't work for special keywords that need to be active other than during EVENT_ABILITIES.
int call_card_fn(CardFunction address, card_instance_t* instance, int player, int card, event_t event);	// Puts instance into esi, then calls address(player, card, event).
int call_card_function_i(card_instance_t* instance, int player, int card, event_t event);	// A frontend for call_card_fn() where address should be computed from instance.
int call_card_function(int player, int card, event_t event);	// A frontend for call_card_fn() where both address and instance should be computed from {player,card}.
extern HackForceEffectChangeSource hack_force_effect_change_source;	// If an effect is created with source hack_force_effect_change_source.from, change it to be hack_force_effect_change_source.to before sending it to the exe.
int create_legacy_effect_exe(int player, int card, int iid, int t_player, int t_card);

/* Abilities */
int protection_from_black(int player, int card, event_t event);
int protection_from_red(int player, int card, event_t event);
int protection_from_blue(int player, int card, event_t event);
int protection_from_green(int player, int card, event_t event);
int protection_from_white(int player, int card, event_t event);
void unblockable(int player, int card, event_t event);

/* C functions */
/* Dialog & Selection */
int new_select_a_card(int player, int targ_player, int search_location, int must_select, int ai_selection_mode, int test_type, test_definition_t* this_test);
int select_card_from_zone(int player, int, const int *s_location, int, int, int, int, test_definition_t *this_test);
// Prefer select_multiple_cards_from_graveyard_to_array() if selection does not need to be stored in card instance data
int select_multiple_cards_from_graveyard(int player, int targ_player, int must_select_all /*if < 0, not enforced; but failing to select all is considered cancelling */, int ai_selection_mode, test_definition_t* this_test /*optional*/, int max_targets, target_t* ret_location);
int select_multiple_cards_from_graveyard_to_array(int player, int targ_player, int must_select_all /*if < 0, not enforced; but failing to select all is considered cancelling */, int ai_selection_mode, test_definition_t* this_test /*optional*/, int max_targets, target_t* ret_location);
int select_multiple_cards_from_either_graveyard(int player, int card, select_grave_t mode, int ai_mode_own_graveyard, int ai_mode_opponent_graveyard, test_definition_t* this_test /*optional*/, int max_targets, target_t* ret_location); // loads LOWORD(ret_location.player) = position, HIWORD(ret_location.player) = graveyard, ret_location.card = graveyard_source value; use mode & SFG_CANNOT_CANCEL instead of the must_select_all argument of select_multiple_cards_from_graveyard()
int show_bottom_of_deck(int player, int* deck, int num_cards, const char* prompt, int count_in_deck);	// count_in_deck should be count_deck(player).  It can be less (to show cards from the middle of the deck, for some reason), but never more.
int select_card_from_graveyard(int, int, int, int);
int pick_card_from_deck(int);
int select_card_from_graveyard(int, int, int, int );
int choose_a_color(int player, int ai_choice);	// Force a color choice.
int choose_a_color_and_show_legacy(int player, int card, int ai_t_player, int ret_location);
int choose_a_land(int player, int ai_choice);	// Force a basic land type choice.
int choose_a_color_from(int player, int ai_choice, color_test_t available_colors);	// Force a color choice from this bitfield of available colors.
int reveal_top_card(int player, int card, event_t event);
int select_a_color(int player);
int pick_card_from_graveyard(int player, int, const char *);
int select_a_protection(int player);
int player_reveals_x_and_discard(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
void reveal_target_player_hand(int player);
int select_a_card(int player, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
int select_a_subtype(int player, int card);
void popup(const char* title, const char* fmt, ...);
extern char always_prompt_for_color;	// If set to nonzero, then the color for a mana sources that can tap for more than one kind of color is always prompted for.
int pick_creature_for_sacrifice(int player, int card, int);
int select_one_and_mill_the_rest(int player, int, int, int);
int select_one_and_put_the_rest_on_bottom(int player, int, int);
int reveal_x_and_choose_a_card_type(int player, int card, int to_reveal, int selected_type);
int name_a_card(int player, int ai_player, test_definition_t *test, int mode);
int reveal_cards_from_your_hand(int player, int card, test_definition_t *this_test);
void reveal_card(int source_player, int source_card, int revealed_player, int revealed_card);	// source_player/source_card are the source of the effect.  If they're unknown, put the revealed player/card there and use -1,-1 for revealed_player, revealed_card.
void reveal_card_iid(int source_player, int source_card, int revealed_iid);
void look_at_iid(int source_player, int source_card, int revealed_iid, const char* prompt);	// Identical to reveal_card_iid, but arbitrary text so you can pretend it's not a reveal
int reveal_card_optional_iid(int source_player, int source_card, int revealed_iid, const char* prompt/*optional*/);	// Gives the human a choice whether to reveal a card or not.  The AI always does.  Returns 1 if revealed.
int reveal_any_number_of_cards_of_selected_color(int player, int card, int);
int reveal_cards_from_hand(int player, int card, test_definition_t *this_test);
int turn_card_in_grave_face_down(int player, int position);	// Replaces the card in player's graveyard at position position to the card back image, and returns the internal_card_id that was there.  It's the caller's responsibility to turn it back with turn_card_in_grave_face_up(), using the same iid that was returned.
void turn_card_in_grave_face_up(int player, int position, int iid);	// Changes the card in player's graveyard at position position to the internal_card_id that was there.  Aborts if the current card there isn't face-down.  Please don't abuse this function to assign arbitrary values within a player's graveyard.
void separate_into_two_piles(int who_separates, const int* source_deck, int number, void* piles);	// Separates the first number cards in source_deck[] into two piles.  AI attempts to divide evenly by base_value.  Preconditions: piles is an array of int[2][number].  Elements of source_deck[] are internal_card_ids (such as from deck_ptr[], get_grave(), or rfg_ptr[]).  Postcondition: For each i in [0..number), one of piles[0][i] and piles[1][i] will be set to source_deck[i], and the other iid_draw_a_card.
int choose_between_two_piles(int chooser, int number, void* piles, int ai_selection_mode, const char* choice_txt);	// Chooses between two piles of cards each with number cards.  Preconditions: piles is an array of int[2][number].  Elements of piles[][] are internal_card_ids.  ai_selection_mode is AI_MAX_VALUE or AI_MIN_VALUE.  choice_txt is 11 chars or less.  Returns chosen pile, 0 or 1.
int reveal_top_cards_of_library(int player, int num_cards);	// [player] reveals the top [num_cards] of his library.
int reveal_top_cards_of_library_and_choose(int src_player, int src_card, int t_player, int num_cards, int must_select, tutor_t destination_chosen, int reveal_chosen, tutor_t destination_rest, int reveal_rest, test_definition_t* test);	// [reveal_rest or Look at] the top [num_cards] of your library.  Choose a [test] card from among them, [reveal_chosen], and move it to [destination_chosen].  Move the rest to [destination_rest].
int reveal_top_cards_of_library_and_choose_fn(int src_player, int src_card, int t_player, int num_cards, int must_select, tutor_t destination_chosen, int reveal_chosen, tutor_t destination_rest, int reveal_rest, test_definition_t* test, int (*fn)(int player, int card));	// run fn() on the chosen card if it's put into play, just before it's put into play
int reveal_top_cards_of_library_and_choose_who_chooses(int src_player, int src_card, int t_player, int who_chooses, int num_cards, int must_select, tutor_t destination_chosen, int reveal_chosen, tutor_t destination_rest, int reveal_rest, test_definition_t* test);	// As above, except who_chooses selects the cards instead of src_player
int reveal_top_cards_of_library_and_choose_fn_who_chooses(int src_player, int src_card, int t_player, int who_chooses, int num_cards, int must_select, tutor_t destination_chosen, int reveal_chosen, tutor_t destination_rest, int			reveal_rest, test_definition_t* test, int (*fn)(int player, int card));
int reveal_top_cards_of_library_and_choose_type(int src_player, int src_card, int t_player, int num_cards, int must_select, tutor_t destination_chosen, int reveal_chosen, tutor_t destination_rest, int reveal_rest, type_t legal_types);	// Identical to reveal_top_cards_of_library_and_choose(), but specify a type bitfield instead of a full test_definition_t.  Constructs an appropriate prompt.
int choose_a_dead_this_turn(int player, int card, int, int, int, test_definition_t *this_test, int);
int select_card_to_play_from_zone(int player, int card, event_t event, const int *zone, test_definition_t *test, int mode);
int select_a_subtype_full_choice(int player, int card, int t_player, const int *zone, int show_legacy);
int new_card_from_list(int player, int mode, test_definition_t *test);
int reveal_card_until_you_reveal_test(int player, int t_player, test_definition_t *test, int flags);

int load_text(const char* ignored, const char* header);	// Copies up to 250 entries from Text.res after @header to text_lines[][].  Each line may be up to 300 chars long.  Prefer load_text_nocopy(), unless you need to change the returned text in-place.  (The ignored parameter was formerly filename; kept to keep the magic.exe interface intact.)
const char** load_text_nocopy(const char* header, int* num_lines /*out*/);	// As load_text, but returns a pointer to the lines array.  num_lines, if non-NULL, will be changed to the number of lines.  Undefined behavior to read past lines[num_lines - 1], or to write to lines; during AI speculation or if header isn't found, sets num_lines to 0 and points lines at an array of 250 empty strings.  Number of lines and line length aren't limited, and both the text and array pointers are static (i.e., copying the text pointers, or even the returned array pointer, is ok, so long as it's not done during AI speculation).
const char** load_text_nocopy_from_file(const char* filename, const char* header, int* num_lines /*out*/);	// As load_text_nocopy(), but from an arbitrary file instead of Text.res.  Each call will overwrite the storage used by previous calls, so it's unsafe to stash pointers if something else might call this.

/* Targeting */
int pick_target_nonbasic_land(int player, int card, int);
int pick_target_permanent(target_definition_t *td);
int new_select_target_from_grave(int player, int card, int t_player, select_grave_t mode, int ai_mode, test_definition_t *this_test, int ret_location);	// Chooses a card in t_player's graveyard that matches this_test.  Sets {player,card}->targets[ret_location].player to its location in the graveyard and {player,card}->targets[ret_location].card to its internal_card_id.  Returns the location, or -1 if not chosen.  If anything else removes a lower card in the graveyard before the selected card is acted upon, this will fail.  Prefer select_target_from_grave_source()/select_target_from_either_grave() and validate_target_from_grave_source() in new code.
int select_target_from_grave_source(int player, int card, int t_player, select_grave_t mode, int ai_mode, test_definition_t *this_test, int ret_location);	// Similar to new_select_target_from_grave(), but puts the graveyard_source[][] value in targets[ret_location].card instead of the internal_card_id, so the card can be found even if it moves within the graveyard by the time it's validated.  Returns the internal_card_id, or -1 and sets cancel if not chosen.
int select_target_from_either_grave(int player, int card, select_grave_t mode, int ai_mode_own_graveyard, int ai_mode_opponent_graveyard, test_definition_t* test, int ret_location_graveyard, int ret_location_card);	// Prompts for a graveyard (if both have a targetable card), then prompts for a card.  Returns -1 and sets cancel if cancelled or there's no targets.  Otherwise identical to select_target_from_grave_source().
int validate_target_from_grave(int player, int card, int whose_graveyard, int target_location);	// Checks to see if get_grave(whose_graveyard)[{player,card}->targets[target_location].player] is still {player,card}->targets[target_location].card.  This will fail if anything else removes a lower card in the graveyard in response, even if the selected card is still there.  Prefer select_target_from_grave_source()/select_target_from_either_grave() and validate_target_from_grave_source() in new code.
int validate_target_from_grave_source(int player, int card, int whose_graveyard, int target_location);	// Similar to validate_target_from_grave(), but uses the values set in select_target_from_grave_source()/select_target_from_either_grave() to find the selected card even if it's moved within its graveyard.  Returns the position within whose_graveyard's graveyard if the card is still there, else -1.
//int autoselect_target(int, int , int, int ,int , int , int , int ,
//    int , int , int , int ,int ,int ,int ,int ,int ,int ,int,int ,int ,int );
int can_legally_target(int targeting_player, int targeting_card, target_t* targeted);

/* Checking, Counting, Finding card or instance, except mana */
card_instance_t* in_hand(int player, int card);
card_instance_t* on_stack(int player, int card);
card_instance_t* has_activation_on_stack(int player, int card);	// Returns the first activation card currently on the stack controlled by player that was activated for {player,card}, or NULL if not found.
card_instance_t* is_equipping(int player, int card);
card_instance_t* in_play_and_attacking(int player, int card);
void default_test_definition( test_definition_t *this_test, int);
void new_default_test_definition(test_definition_t *this_test, int typ, const char* msg);
int make_test_in_play(int, int, int, int, int, int, int, int, int, int, int, int, int);
int new_make_test_in_play(int player, int to_examine, int test_type, test_definition_t *this_test);
int check_battlefield_for_special_card(int player, int card, int, int, test_definition_t *this_test);
int new_get_test_score(test_definition_t *this_test);
int new_get_test_score(test_definition_t *this_test);
int new_make_test(int player, int, int, test_definition_t *this_test);
unsigned int num_bits_set(unsigned int v);
int is_what(int player, int card, int test_type);
int is_sick(int, int);
int is_animated_and_sick(int, int);
int can_sorcery_be_played(int player, event_t event);
int count_shrines( int, int );
int count_subtype(int, int, int);
int count_domain(int, int);
int count_cards_by_id(int player, int id);
int count_graveyard_by_id(int, int);
int count_deck(int);
int count_graveyard(int);
int count_rfg(int);
int count_rfg_by_type(int player, int type);
void purge_rfg(int);
int count_graveyard_by_type(int player, int type);
int any_in_graveyard_by_type(int player, int type);	// Equivalent to count_graveyard_by_type(player, type) > 0, but stops when it finds the first qualifying card.
int is_basic_land(int, int);
int is_basic_land_by_id(int);
int can_autotap(int player, int card, autotap_t autotap_flags);
int is_creature_type(int);
int has_subtype(int, int, subtype_t);
int count_permanents_by_type(int player, type_t type);
int count_deck_by_type(int player, int type);
int can_legally_play_iid(int player, int internal_card_id);	// Can a card with this iid be played (other than mana cost and timing restrictions)?
int can_legally_play_iid_now(int player, int internal_card_id, event_t event);	// Can a card with this iid be played (other than mana cost)?
int can_legally_play_csvid(int player, int csvid);	// Can a card with this csvid be played (other than mana cost and timing restrictions)?
int can_legally_play_csvid_now(int player, int csvid, event_t event);	// Can a card with this csvid be played (other than mana cost)?
int was_card_in_hand(int, int);
int get_turn_count(void);
int count_upkeeps(int player);
int get_sum(int, type_t);
int get_hand_sum(int, type_t);
int count_graveyard_by_subtype(int player, subtype_t subtype);
int any_in_graveyard_by_subtype(int player, subtype_t subtype);
int grafdiggers_cages(int player, type_t type, tutor_from_t from);
int count_iid_in_rfg(int player, int iid);
int mana_doublers(int player, type_t type);
int is_equipment(int player, int card );
int graveyard_from_play(int player, int card, event_t event);
int is_colorless(int player, int card);
int is_target(int player, int card, int controller_of_effect);
int get_cmc_by_internal_id(int id);
int get_attack_power(int player, int card);
int dealt_damage_to_player(int player, int card, int parent_player, int parent_card, int event);
int count_graveyard_by_color(int player, int);
int count_permanents_by_color(int player, int type, int colortest);
int is_token(int player, int card);
int has_subtype_by_id(int player, int id, subtype_t subtype);
int count_subtype_in_hand(int player, subtype_t);
int count_untapped_subtype(int, int, int);
int has_combat_damage_been_inflicted_to_opponent(int player, int card, event_t event);
int has_combat_damage_been_inflicted_to_a_player(int player, int card, event_t event);
int count_snow_permanents(int what_player, int type, int must_be_untapped);
int is_subtype_in_hand(int player, int);
int is_snow_permanent(int player, int card);
int count_snow_permanents(int, int, int);
int control_a_snow_land(int player, int must_be_untapped);
int is_attacking(int player, int card);
int count_attackers(int player);
int count_attackers_non_planeswalker(int player);
int total_playable_lands(int player);
void check_playable_lands(int player);
int check_playable_lands_legacy(int player, int card, event_t event);
int is_enchanted(int player, int card);
int count_nonbasic_lands(int player);
int count_basic_lands(int player, int subtype/*optional*/);
int control_nonbasic_land(int player);
int is_planeswalker(int player, int card);
int check_battlefield_for_subtype(int player, int type, int subtype);
int count_untapped_nonsick_subtype(int, int, int);
int check_for_untapped_nonsick_subtype(int, int, int);
int get_most_common_cmc_nonland(int player);
int get_most_common_cmc_in_hand(int player, type_t type);
int get_highest_cmc(int player, type_t type);
int get_highest_cmc_nonland(int player);
int check_for_ability(int player, int card, int);
int check_for_special_ability(int player, int card, int);
int count_planeswalkers(int player, int);
int is_legendary(int player, int card);
int has_my_colors(int player, int card, int, int);
int check_for_equipment_targets(int player, int card);
int check_for_equipment_targets_custom(int player, int card, target_definition_t *td);
void nice_creature_to_sacrifice(int player, int card);
int can_use_activated_abilities(int player, int card);
int can_use_activated_abilities_by_instance(card_instance_t* instance);
int can_produce_mana(int player, int card);
int is_humiliated(int player, int card, ability_loss_t mode);
int is_humiliated_by_instance(card_instance_t* instance, ability_loss_t mode);
int has_an_activated_ability(iid_t iid);
int is_nice_creature_to_sacrifice(int player, int card);
int is_being_cast(int player, int card);
int played_for_free(int player, int card);
int is_tribal(int player, int card);
int special_count_grave(int player, int, int, int, int, int, int, int, int, int, int);
int shares_creature_subtype(int p0, int c0, int p1, int c1);	// Returns true if {p0,c0} shares at least one creature subtype with {p1,c1}.
int shares_creature_subtype_by_iid(int p0, int c0, int p1, int iid);
int equipments_attached_to_me(int player, int card, int mode);	// mode is an equipments_attached_to_me_mode_t
int check_playable_permanents(int player, int, int);
void check_for_burning_vengence(int player);
int check_battlefield_for_id(int player, int);
int check_battlefield_for_targettable_id(int player, int card, int, int, int);
int is_anyone_dead(void);
int is_id_in_grave(int player, int);
int is_id_in_hand(int player, int);
int make_test(int player, int, int, int, int, int, int, int, int, int, int, int, int);
int get_test_score(int, int, int, int, int, int, int, int, int, int);
int count_auras_enchanting_me(int player, int card);
int not_played_from_hand(int player, int card);
int generic_subtype_searcher(int player, int card, event_t event, int, int, int);
int control_basic_land(int player);
int can_draw_cards_as_cost(int player, int amount);
int is_phyrexian(int);
int count_creatures_by_power(int player, int, int);
int can_pay_life(int player, int amount);
int how_much_life_can_i_pay(int player);
int can_activate_basic_equipment(int player, int card, event_t event, int equip_cost);
int is_subtype_dead(int player, int, int, int);
int has_dead_creature(int player);
int can_block_me(int blocked_player, int blocked_card, int blocking_player, int blocking_card);
int colors_shared(int, int);
int locate_id(int player, int);
int count_creatures_by_toughness(int player, int, int);
int get_stormcolor_count(int player, color_t clr);	// Only honors COLOR_BLACK through COLOR_WHITE, and returns a maximum of 15.
int count_defenders(int player);
int get_power_sum(int player);
int get_toughness_sum(int player);
int get_highest_power(int player );
int get_base_power(int player, int card);
int get_base_power_iid(int owner, int iid);
int get_base_toughness(int player, int card);
int get_base_toughness_iid(int owner, int iid);
int is_unblocked(int player, int card);	// Returns 1 if {player,card} is attacking and unblocked.
int count_blockers(int player, int event);	// Returns the number of creatures player controls that are blocking anything.
int blocking(int player, int card, event_t event);	// Returns nonzero if {player,card} is blocking anything.
int count_creatures_this_is_blocking(int player, int card);	// Returns count of creatures being blocked by (player, card), dealing properly with both banding and multiblocker creatures.
int count_my_blockers(int player, int card);	// Returns number of creatures {player,card} is blocked by, dealing properly with banding.
int is_blocking(int blocking_card, int attack_card);	// Preconditions: attack_card is controlled by current_turn; blocking_card is controlled by 1-current_turn; in_play(current_turn, attack_card)
int is_blocking_or_blocked_by(int player1, int card1, int player2, int card2);	// player1/card1 and player2/card2 are interchangeable.
int count_permanents_by_name(int player, type_t type, int csvid);
int count_all_other_creatures_that_shares_a_creature_type_with_me(int player, int card, int t_player);
int count_zone(int player, const int* zone);
int get_average_cmc(int player);
int can_regenerate(int player, int card);
int can_be_regenerated(int player, int card);
int can_cast_creature_from_grave(int player, int mode, event_t event);
int get_updated_equip_cost(int player, int card, int);
int this_turn_is_being_skipped(void);	// Returns true if the turn about to be started will be skipped instead.  Accurate only during EVENT_CAN_SKIP_TURN (the first event of each turn).
int test_not_in_array(int iid, int arrptr, int player, int card);	// see ikoria.c::card_eerie_ultimatum for usage
int target_me(int player, int card, int, int);
int new_special_count_grave(int player, test_definition_t *this_test);
int special_count_zone(int player, const int* zone, test_definition_t *this_test);
int has_type_dead_this_turn_in_grave(int player, test_definition_t *this_test);
int good_to_put_in_grave(int player, int card);
int is_artifact_creature_by_internal_id(int iid, int unused1, int unused2, int unused3);
int can_cast_spell_from_grave(int player, int mode);
int is_stolen(int player, int card);
int is_hardcoded_card(int player, int card);
int is_plane_card(int id);
int life_total_can_change(int player);
int player_can_gain_life_as_cost(int player);
int aura_attached_to_me(int player, int card, event_t event, resolve_trigger_t trigger_mode, test_definition_t *test2);
int can_play_iid(int player, int event, int iid);
int is_equipped(int player, int card);
int calc_initial_attack_rating_by_iid(int player, int iid);
int can_block(int player, int card);
int graveyard_has_shroud(int player);
int is_x_spell(int player, int card);
int already_dead(int player, int card);
int count_types_in_grave(int player);
int can_legally_play_card_in_hand(int player, int card);
int has_same_name(int player, int card, int player2, int card2);
int is_suspend_legacy(int player, int card);
int can_ante_top_card_of_library(int player);
int is_this_dying(int player, int card);
int check_battlefield_for_name(int player, int type, int name);
int check_for_special_effect_card(int player, int csvid);
void count_colors_of_lands_in_play(void);
int damage_is_to_planeswalker(card_instance_t* damage);	// Returns nonzero if this damage card is being dealt to a planeswalker.
int is_suspend_only_card(int player, int card);
int get_total_available_lands(int player);
int count_permanents_you_control_but_you_dont_own(int player, int type);
int count_creatures_with_p1_p1_counter(int player);

const char* is_multicolored(int who_chooses, int player, int card);	// targeting lambda
const char* target_is_monocolored(int who_chooses, int player, int card);
const char* is_face_down_creature(int who_chooses, int player, int card);
const char* sliver_to_regenerate(int who_chooses, int player, int card);
const char* activating_sliver(int who_chooses, int player, int card);
const char* target_is_token_too(int who_chooses, int player, int card, int targeting_player, int targeting_card); // amonkhet.c
const char* not_indestructible(int who_chooses, int player, int card);

/* Retrieve Data */
const char* get_card_name_by_id(int csvid);
const char* get_card_name_by_instance(card_instance_t* instance);
card_data_t* get_card_data(int, int);
int get_id(int player, int card);
int get_backup_id(int player, int card);	// Probably unsafe to just fall back to backup_internal_card_id in get_id(); something might rely on it being -1 for cards not in play.
int get_original_id(int player, int card);
int get_color(int player, int card);
int get_color_by_internal_id(int player, int iid);
int get_color_by_internal_id_no_hack(int iid);
int get_color_real_or_iid(int player_or_owner, int player_or_negone, int card_or_iid);	// A shim between get_color() and get_color_by_internal_id().
int get_hacked_color(int player, int card, int);
int find_iid_in_rfg(int player, int iid);	// Return the highest position in player's exile zone with internal_card_id iid, or -1 if not found.
int check_rfg(int player, int csvid);	// Returns 1 if a card with csvid is in player's exile zone.
int get_hacked_walk(int player, int card, int orig_walk);
int get_hacked_subtype(int player, int card, int);
int get_storm_count(void);
int get_specific_storm_count(int player);
int get_stormcreature_count(int);
int get_storminstantsorcery_count(int);
int get_stormenchantment_count(int);
int get_specific_turn_count(int player);
int get_cmc_by_id(int);
event_t get_actual_event(void);
int get_discard_controller(void);
type_t get_type(int player, int card);	// Deals properly with flash permanents, enchanted evening, and planeswalkers.  In particular, this will return TARGET_TYPE_PLANESWALKER instead of TYPE_ENCHANTMENT if appropriate; make sure whatever you use it for can deal with that.
type_t get_type_with_iid(int player, int card, int iid);	// Just like get_type(), but the iid is already known (and possibly may not be easily determinable from just player/card, for instance if it's left play)
const char* get_sleighted_color_text(int player, int card, const char* fmt, int orig_color_t);	// fmt should have exactly one %s in it to receive the color text.  Returns a pointer to a static buffer.
const char* get_sleighted_color_text2(int player, int card, const char* fmt, int orig_color_t_1, int orig_color_t_2);	// As get_sleighted_color_text(), but fmt should have exactly two %s in it.
int get_sleighted_color_test(int player, int card, int orig_color_test);
int get_sleighted_protection(int player, int card, int orig_prot);
const char* get_hacked_land_text(int player, int card, const char* fmt, /*original subtypes*/...);	// fmt should have exactly one %s, %a, or %l in it to receive the land text for each subtype provided as a variable argument.  (%a will insert a "a " or "an " before the land text as approriate; %l will make unhacked land text all lowercase, appropriate for e.g. a landwalk ability rather than a type name.)  Returns a pointer to a static buffer.  Each variable argument can be a SUBTYPE_*, HARDCODED_SUBTYPE_*, or COLOR_*.
int get_dead_count(int player, int type);
int get_special_infos(int player, int card);
int get_colors_of_mana_land_could_produce_ignoring_costs(int player, int card);
int get_color_of_mana_produced_by_id(int id, int info_slot, int player);
int planeswalker_its_attacking(int player, int card);	// Returns the card number of the planeswalker that creature {player,card} is currently attacking, -1 if it's attacking a player, or -2 if it was attacking a planeswalker that's no longer on the bf or has changed control.  Precondition: {player,card} is an attacking creature.
int owner_of_obliviated_card(int player, int card);
int get_deck_color(int player, int whose_deck);	// If player == whose_deck or player is an AI (actual AI, or AI speculating for a human player), then returns a color_t of the most common color in whose_deck's library.  If player is a human and whose_deck isn't his, then always returns COLOR_BLACK.  If player is -1, then returns a color_test_t of the two most common colors in whose_deck's library.
int get_base_value(int player, int card);
void human_moon_phases(int player, int card, event_t event);
void werewolf_moon_phases(int player, int card, event_t event);
int check_state(int player, int card, int);
int get_special_abilities(int player, int card);
int get_special_abilities_by_instance(card_instance_t* instance);
int real_count_colors(int);
int count_colors(int player, int card);
int evaluate_colors(int, int);
int my_base_value_by_id(int);
int my_base_value(int player, int card);
int query(int player, int card, iid_t iid, event_query_t quer);
#define QUERYING(val)	(event == EVENT_QUERY && attacking_card == (val))
int get_owner(int player, int card);
int get_random_card_in_hand(int player);
int get_original_internal_card_id(int player, int card);
int check_status(int player, int card, int);
int get_color_from_remainder_text(int);
int get_global_color_hack(int player);
#ifndef DRAWCARDLIB
DLLIMPORT border_t get_border_color(uint32_t csvidraw);
DLLIMPORT void get_config_data(int cfgnum, int query_code, void* out);
DLLIMPORT const Rarities* get_rarity(int csvid);
DLLIMPORT const Watermark* get_watermarks(void);
#  ifdef WINDOWS_H_INCLUDED
DLLIMPORT void blt_expansion_symbol(HDC hdc, const RECT* dest_rect, expansion_t expansion, rarity_t rarity, int rarity_override_mode);
#  endif
#endif
int get_special_flags_by_instance(card_instance_t* instance);
int check_special_flags(int player, int card, int);
int get_special_flags(int player, int card, int type_of_special_flag);
int get_special_flags2_by_instance(card_instance_t* instance);
int check_special_flags2(int player, int card, int);
int get_special_flags3_by_instance(card_instance_t* instance);
int check_special_flags3(int player, int card, int);
int retrieve_stored_iids(card_instance_t* inst, int16_t generating_id, int16_t* iids);
int get_colors_to_sleight_from_text(int csvid);
int get_colors_to_hack_from_csvid(int csvid);
void fetch_ability_tooltip_name(char* destination, int i);
void get_special_counters_name(char* dest, int csvid, int num);
void get_counter_name_by_type(char* dest, counter_t counter_type, int num);
int get_counter_type_by_instance(card_instance_t* instance);
const char* get_card_or_subtype_name(int subtype_or_csvid);
int check_for_id_legacy(int player, int);
void init_subtype_text(void);
int find_in_graveyard_by_source(int player, int source, int position_hint);	// Finds the card in player's graveyard whose graveyard_source[][] value is source, and returns its position or -1 if not found.  If position_hint is given, check there first.
int get_card_name(int player, int card);
int get_conspiracys_hidden_name(int player, int card);
int get_conspiracys_hidden_name2(int player, int card);
void store_conspiracys_hidden_name(int player, int card, int csvid);
int can_pay_life_as_cost_for_spells_or_activated_abilities(int player, int amount);
void get_subtypes_by_csvid(int player, int csvid, reported_subtypes_t *my_subtypes);
void get_subtypes(int player, int card, reported_subtypes_t *my_subtypes);

int get_tutoring_denial(int player);
int check_for_guardian_beast_protection(int t_player, int t_card);
int get_cost_for_propaganda_like_effect(int player, int card);
int find_in_owners_graveyard(int player, int card, int* owner, int* position);	// Given a (player,card) pair of a card that has left the battlefield, searches its owner's graveyard for the underlying card.  If found, return nonzero and set *owner and *position.
const char* localtime_date(void);	// returns a static buffer containing the local date
int localtime_hour(void);
int localtime_hour_minute(void);	// returns hour in HIWORD(), minute in LOWORD()
int time_in_ms(void);
void sleepms(int ms);	// so we don't have to include windows.h everywhere

/* Abilities */
	// Activated Abilities
int generic_activated_ability(int player, int card, event_t event, int mode, int x, int b, int u, int g, int r, int w, uint32_t variable_costs, target_definition_t *td, const char *prompt);
int granted_generic_activated_ability(int granting_player, int granting_card, int player, int card, event_t event, int mode, int x, int b, int u, int g, int r, int w, uint32_t variable_costs, target_definition_t *td, const char *prompt);
int generic_activated_ability_with_sacrifice_as_cost(int player, int card, event_t event, generic_activated_ability_flags_t flags,
													int cless, int black, int blue, int green, int red, int white, int gvc_costs,
													target_definition_t *td, const char *prompt, type_t type, test_definition_t *test,
													sacrifice_and_report_value_flags_t sac_flags);
int generic_activated_ability_with_target_in_grave(int player, int card, event_t event, generic_activated_ability_flags_t flags,
													int cless, int black, int blue, int green, int red, int white, int gvc_costs,
													target_definition_t *td, const char *prompt, type_t type, test_definition_t *test,
													int gs_flags_for_grave_recycler);
int generic_activated_ability_with_tapsubtype_as_cost(int player, int card, event_t event, generic_activated_ability_flags_t flags,
													int cless, int black, int blue, int green, int red, int white, int gvc_costs,
													target_definition_t *td, const char *prompt, target_definition_t *td_subtype,
													int req_tap);

int attachment_granting_activated_ability(int player, int card, event_t event, int mode, int cless, int black, int blue, int green, int red, int white, uint32_t variable_costs, target_definition_t *td, const char *prompt);	// Uses targets[9] to store the player/card it was attached to at the time it was activated.  Should be called *before* the EVENT_RESOLVE_ACTIVATION handler if td is provided.
int aura_granting_activated_ability(int player, int card, event_t event, int preferred_controller, int mode, int cless, int black, int blue, int green, int red, int white, uint32_t variable_costs, target_definition_t *td, const char *prompt);	// Uses targets[9] to store the player/card it was attached to at the time it was activated.  Should be called *before* the EVENT_RESOLVE_ACTIVATION handler if td is provided.
int equipment_granting_activated_ability(int player, int card, event_t event, const char* dialog_option, int equip_cost, int mode, int cless, int black, int blue, int green, int red, int white, uint32_t variable_costs, target_definition_t *td, const char *prompt);	// Uses targets[9] to store the player/card it was attached to at the time it was activated and info_slot to store the choice made.  Returns 1 during EVENT_RESOLVE_ACTIVATION if the activated ability was selected, 0 if it was equipped.
int tapsubtype_ability(int player, int card, int tap_req, target_definition_t *td);
int shared_sliver_activated_ability(int player, int card, event_t event, int mode, int cless, int black, int blue, int green, int red, int white,
									uint32_t variable_costs, target_definition_t *td2, const char *prompt);
int can_activate_to_play_cards_from_graveyard(int player, int card, event_t event, type_t types);

int get_cost_mod_for_activated_abilities(int player, int card, int, int, int, int, int, int);
void set_cost_mod_for_activated_abilities(int player, int card, int, test_definition_t *this_test);
void remove_cost_mod_for_activated_abilities(int player, int card, int, test_definition_t *this_test);

	// Static Abilities
void cannot_lose_the_game_for_having_less_than_0_life(int player, int card, event_t event, int who_cant_lose);
void cannot_lose_the_game(int player, int card, event_t event, int who_cant_lose);
void type_uncounterable(int player, int card, event_t event, int t_player, int type, test_definition_t *this_test /*optional*/);
int can_play_cards_as_though_they_had_flash(int player, int card, event_t event, target_definition_t* td, const char* prompt, int literal);
void if_a_card_would_be_put_into_graveyard_from_play_exile_it_instead(int player, int card, int event, int t_player, test_definition_t* test /*optional*/);	// If test is NULL, then it defaults to all non-token cards.  Only needs to be called (and thus test only needs to be set) during EVENT_GRAVEYARD_FROM_PLAY.
int if_a_card_would_be_put_into_graveyard_from_library_do_something_instead(int player, int card, int event, int t_player, resolve_trigger_t trigger_mode, test_definition_t* test /*optional*/);	// Must set replace_milled as the very last thing after this returns true if anything is done with the card.  If test is NULL, then it defaults to all cards.  Only needs to be called (and thus test only needs to be set) if xtrigger_condition() == XTRIGGER_REPLACE_MILL.
int if_a_card_would_be_put_into_graveyard_from_anywhere_but_library_do_something_instead(int player, int card, int event, int t_player, resolve_trigger_t trigger_mode, test_definition_t* test /*optional*/);	// Must set replace_milled as the very last thing after this returns true if anything is done with the card.  If test is NULL, then it defaults to all cards.  Only needs to be called (and thus test only needs to be set) if xtrigger_condition() == XTRIGGER_REPLACE_CARD_TO_GY_FROM_ANYWHERE_BUT_LIBRARY.
int when_a_card_is_put_into_graveyard_from_anywhere_but_library_do_something(int player, int card, int event, int t_player, resolve_trigger_t trigger_mode, test_definition_t* test /*optional*/);	// A front end to XTRIGGER_CARD_TO_GY_FROM_ANYWHERE_BUT_LIBRARY.  trigger_cause_controller (whose graveyard), trigger_cause (iid of card), gy_from_anywhere_pos (tentative position), and gy_from_anywhere_source (canonical graveyard_source[][] value) are all still valid.  Only needs to be called (and thus test only needs to be set) if xtrigger_condition() == XTRIGGER_CARD_TO_GY_FROM_ANYWHERE_BUT_LIBRARY.
void if_a_card_would_be_put_into_graveyard_from_anywhere_exile_it_instead(int player, int card, int event, int t_player, test_definition_t* test /*optional*/);	// A fairly common case.  If test is NULL, then it defaults to all non-token cards.  Only needs to be called (and thus test only needs to be set) during EVENT_GRAVEYARD_FROM_PLAY, XTRIGGER_REPLACE_CARD_TO_GY_FROM_ANYWHERE_BUT_LIBRARY, and XTRIGGER_REPLACE_MILL.
int my_damage_cannot_be_prevented(int player, int card, event_t event);
void arbitrary_can_block_additional(event_t event, int num_additional);	// (affected_card_controller, affected_card) can block an extra num_additional creatures.  A permanent with EA_SELECT_BLOCK ("Flags: Select Block") must be in play as blockers are chosen.
void creature_can_block_additional(int player, int card, event_t event, int num_additional);	// equivalent to if (affect_me(player, card)) arbitrary_can_block_additional(event, num_additional);
void attached_creature_can_block_additional(int player, int card, event_t event, int num_additional);	// a thin wrapper around creature_can_block_additional(instance->damage_target_player, instance->damage_target_card, event, num_additional)
void all_must_attack_if_able(int player, event_t event, int subtype);
void tax_attack(int player, int card, event_t event);
int skip_your_draw_step(int player, event_t event);
int cannot_attack(int player, int card, event_t event);
void choose_to_untap(int player, int card, event_t event);	// AI leaves tapped if in_play(targets[1])
int kill_attachment_when_creature_is_targeted(int player, int card, event_t event, kill_t kill_code);	// "When enchanted creature becomes the target of a spell or ability, sacrifice/destroy/bury/exile (this aura)."
int kill_attachment_when_creature_is_targeted_by_spell(int player, int card, event_t event, kill_t kill_code);	// "When enchanted creature becomes the target of a spell, sacrifice/destroy/bury/exile (this aura)."
void untap_only_1_permanent_per_upkeep(int player, int card, event_t event, int, int);
void mana_doesnt_drain_until_eot(int player, color_t color, int amt);	// A specific amount of a specific color of mana already in player's mana pool doesn't drain until end of turn.  Unlike MANADRAIN_DOESNT_DRAIN and MANADRAIN_BECOMES_COLORLESS, this should be called immediately after adding the mana to the pool, not during EVENT_MANA_POOL_DRAINING.
void no_more_than_x_creatures_can_attack(int player, int card, event_t event, int t_player, int max_value);
void no_more_than_x_creatures_can_block(int player, int card, event_t event, int t_player, int max_value);
int target_player_cant_cast_csvid(int player, int card, int t_player, int csvid);
int target_player_cant_cast_type(int player, int card, int t_player, int type);
int target_player_cant_attack(int player, int card, int t_player);
void change_lands_into_new_land_type(int player, int card, event_t event, int orig_basic_land_type, int orig_basic_land_type_flag, int basic_land_type_to_become);
int block_if_able(int player, int card, event_t event);
void untap_only_one_permanent_type(int player, int card, event_t event, int affected_player, int type);
void permanents_enters_battlefield_tapped(int player, int card, event_t event, int t_player, int type, test_definition_t *test);
int choosing_to_untap(int player, int card, event_t event);	// Call as if (choosing_to_untap(player, card, event)) { return should_ai_untap; }.  AI will leave tapped if that return value is 0, otherwise will untap.
int land_into_new_basic_land_type(int internal_card_id_of_land_to_change, int basic_land_type_to_become);
void whenever_a_card_is_put_into_a_graveyard_from_anywhere_exile_that_card(int player, int card, event_t event, int t_player, int type, test_definition_t *this_test);
void spell_can_be_cast_as_instant_by_paying_2(int player, int card, event_t event);
void cannot_be_enchanted(int player, int card, event_t event);
void prevent_all_my_damage(int player, int card, event_t event, int flags);

	// Ability Triggers
void basic_upkeep(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white);
void basic_upkeep_arbitrary(int triggering_player, int triggering_card, int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white);	// As basic_upkeep(), but allows a different card to trigger.
int basic_upkeep_unpaid(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white);	// As basic_upkeep(), but returns true if upkeep is unpaid instead of sacrificing.
int cumulative_upkeep(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white);	// Returns 1 if upkeep is unpaid.
int cumulative_upkeep_arbitrary(int triggering_player, int triggering_card, int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white);	// As cumulative_upkeep(), but allows a different card to trigger.
int cumulative_upkeep_hybrid(int player, int card, event_t event, int amt_colored, color_t first_color, color_t second_color, int amt_colorless);	// As cumulative_upkeep(), but charges hybrid mana.
int cumulative_upkeep_general(int player, int card, event_t event, int (*can_pay_fn)(int, int, int), int (*pay_fn)(int, int, int));	// As cumulative_upkeep(), but arbitrary functions instead of mana costs.  Both can_pay_fn() and pay_fn() should have signature int fn(int player, int card, int number_of_age_counters), and return nonzero if upkeep (can be/is) paid.
int eot_trigger(int, int, event_t);
int eot_trigger_mode(int player, int card, event_t event, int t_player, resolve_trigger_t trig_mode);
int leaves_play(int player, int card, event_t event, int can_be_suppressed, int can_be_duplicated);	// Lets a card watch for itself leaving play.
int other_leaves_play(int triggering_player, int triggering_card, int t_player, int t_card, event_t event, int can_be_suppressed, int can_be_duplicated);	// As leaves_play(), but allows a card ({triggering_player,triggering_card}) to watch for a different card ({t_player,t_card}) leaving play, not itself.
int other_leaves_play_mode(int triggering_player, int triggering_card, int t_player, int t_card, event_t event, resolve_trigger_t mode, int can_be_suppressed, int can_be_duplicated);
int attached_leaves_play(int triggering_player, int triggering_card, event_t event, int can_be_suppressed, int can_be_duplicated);
int attached_leaves_play_mode(int triggering_player, int triggering_card, event_t event, resolve_trigger_t mode, int can_be_suppressed, int can_be_duplicated);
int test_leaves_play(int triggering_player, int triggering_card, event_t event, int controller, test_definition_t *test, int can_be_suppressed, int can_be_duplicated);
int test_leaves_play_mode(int triggering_player, int triggering_card, event_t event, int controller, resolve_trigger_t mode, test_definition_t *test, int can_be_suppressed, int can_be_duplicated);
int upkeep_trigger(int player, int card, event_t event);
int upkeep_trigger_mode(int player, int card, event_t event, resolve_trigger_t trigger_mode);
void landfall(int player, int card, event_t event);
void landfall_mode(int player, int card, event_t event, resolve_trigger_t trigger_mode);
int resolve_graveyard_trigger(int, int, event_t);
void ally_trigger(int player, int card, event_t event, int trigger_mode /*accepts RESOLVE_TRIGGER_DUH*/);
int specific_spell_played(int player, int card, event_t event, int t_player, int trigger_mode, int type, int flag1, int subtype, int flag2, int color, int flag3, int id, int flag4, int cc, int flag5);
int specific_cip(int player, int card, event_t event, int, int, int, int, int, int, int, int, int, int, int, int);
int store_and_trigger_graveyard_from_play(int player, int card, int event, int t_player, int trigger_mode, test_definition_t* test, int triggering_player, int triggering_card);	// Only needs to be called during EVENT_GRAVEYARD_FROM_PLAY and TRIGGER_GRAVEYARD_FROM_PLAY.  (More to the point, only need to initialize test then.)
int count_graveyard_from_play(int player, int card, int event, int, int, int, int, int, int, int, int, int, int, int);
int damage_dealt_by_me(int player, int card, event_t event, ddbm_flags_t mode);	// Overwrites instance->targets[8].player, instance->targets[16].player, and for some modes instance->targets[1].player.
void check_damage(int source_of_damage_player, int source_of_damage_card, event_t event, ddbm_flags_t mode, int triggering_player, int triggering_card);
int resolve_damage_trigger(int player, int card, event_t event, ddbm_flags_t mode, int triggering_player, int triggering_card);
int damage_dealt_by_me_arbitrary(int player, int card, event_t event, ddbm_flags_t mode, int triggering_player, int triggering_card);	// Just like damage_dealt_by_me(), except can specify a different triggering_player and triggering_card that highlights for the trigger and which gets its targets[1,8,16].player overwritten instead of player/card.
void whenever_i_deal_damage_to_a_player_he_discards_a_card(int player, int card, int event, ddbm_flags_t mode, int discard_is_random);	// A common case.  Uses targets[1], [8], [16].player, as usual.  DDBM_MUST_DAMAGE_PLAYER and DDBM_TRACE_DAMAGED_PLAYERS are added to mode.
int attached_creature_deals_damage(int player, int card, event_t event, ddbm_flags_t mode);	// A common case of damage_dealt_by_me_arbitrary(), this triggers on damage dealt by the card (not necessarily a creature) {player,card} is attached to.
int equipped_creature_deals_damage(int player, int card, event_t event, ddbm_flags_t mode);	// A common case of damage_dealt_by_me_arbitrary(), this triggers on damage dealt by the card {player,card} is equipping.
void store_attackers(int player, int card, event_t event, declare_attackers_trigger_t mode, int attacker_player, int attacker_card, test_definition_t* test);
int resolve_declare_attackers_trigger(int player, int card, event_t event, declare_attackers_trigger_t mode);
int declare_attackers_trigger(int player, int card, event_t event, declare_attackers_trigger_t mode, int attacker_player, int attacker_card);	// Stores an internal count of attackers in (player,card)->targets[1].player; returns that amount.
int declare_attackers_trigger_test(int player, int card, event_t event, declare_attackers_trigger_t mode, int attacker_player, int attacker_card, test_definition_t* test);	// As declare_attackers_trigger, but attacking cards must also pass test.
void rfg_when_damage(int player, int card, event_t event);
int end_of_combat_trigger(int player, int card, event_t event, int trigger_mode);
int trigger_gain_life(int player, int card, event_t event, int who_gains, resolve_trigger_t trigger_mode);	// Returns the amount of life gained, which will always be at least 1.  EA_LICH must be set in event_flags for the trigger to be dispatched (so a card with Flags: Lich set in ct_all.csv must have been on the battlefield this turn, or set it manually each turn during EVENT_CAN_SKIP_TURN).
int sengir_vampire_trigger(int player, int card, event_t event, int);
int subtype_deals_damage(int player, int card, event_t event, int, int, int);
int cip_lifegain(int player, int card, event_t event, int);
int damage_dealt_to_me_arbitrary(int player, int card, event_t event, ddbm_flags_t mode, int triggering_player, int triggering_card);	// Sets triggering_player/card's targets[7].player to number of times damaged and targets[7].card to total amount of damage.  Uses targets[6] internally.  Most DDBM_* flags unimplemented.
int discard_trigger(int player, int card, event_t event, int t_player, int trigger_mode, int discard_trigger_mode);	// discard_trigger_mode is a discard_trigger_t
int new_specific_cip(int player, int card, event_t event, int t_player, int trigger_mode, test_definition_t* this_test/*optional*/);
void count_for_gfp_ability_and_store_values(int player, int card, int event, int t_player, int type, test_definition_t *this_test/*optional*/, int mode, int storage_location);
void count_for_gfp_ability_and_store_values_extra(int player, int card, int event, int t_player, int type, int(*extra_check)(int player, int card), int mode, int storage_location);
void count_for_gfp_ability(int player, int card, int event, int t_player, int type, test_definition_t *this_test/*optional*/);
int resolve_gfp_ability(int player, int card, event_t event, resolve_trigger_t trig_mode);
int new_specific_spell_played(int player, int card, event_t event, int t_player, int trigger_mode, test_definition_t *this_test);
const target_t* becomes_target_of_spell(int player, int card, event_t event, int t_player, int t_card, int controlled_by, resolve_trigger_t trigger_mode);	// When {t_player,t_card} becomes targeted by a spell controlled by controlled_by, returns the spell.  {player,card} is solely the card that highlights for the trigger.  Doesn't check is_humiliated() or in_play().
const target_t* becomes_target_of_subtype_spell(int player, int card, event_t event, int t_player, int t_card, int controlled_by, resolve_trigger_t trigger_mode, int targeting_subtype); // as becomes_target_of_spell() but for spells with given subtype
const target_t* becomes_target_of_spell_or_effect(int player, int card, event_t event, int t_player, int t_card, int controlled_by);	// When {t_player,t_card} becomes targeted by a spell or ability controlled by controlled_by, returns the spell or effect (else NULL).  {player,card} is solely the card that highlights for the trigger.  Doesn't check is_humiliated() or in_play().
const target_t* any_becomes_target(int player, int card, event_t event, int controller_of_target, int or_player, type_t targeted_type, int subtype, type_t targeting_type, int controller_of_trigger, resolve_trigger_t resolve_trigger);	// The general case.  Returns array of unique targeted_types (and players, if or_player is nonzero) controlled by controller_of_target currently being targeted by a targeting_type (TYPE_EFFECT: an effect; other types: a spell of that type being cast) controlled by controller_of_trigger, ending in a {-1,-1} entry; or NULL if none.
const target_t* any_creature_becomes_target_of_spell_or_effect(int player, int card, event_t event, int controller_of_target);	// A common case of any_becomes_target().  Returns array of unique creatures controlled by controller_of_target currently being targeted, ending in a {-1,-1} entry; or NULL if none.
card_instance_t* combat_damage_being_prevented(event_t event);	// Returns a damage card during EVENT_PREVENT_DAMAGE if it's combat damage and doing more than 0.
card_instance_t* noncombat_damage_being_prevented(event_t event);	// Returns a damage card during EVENT_PREVENT_DAMAGE if it's noncombat damage and doing more than 0.
card_instance_t* damage_being_prevented(event_t event);	// Returns a damage card during EVENT_PREVENT_DAMAGE if it's doing more than 0.
card_instance_t* combat_damage_being_dealt(event_t event);	// Returns a damage card during EVENT_DEAL_DAMAGE if it's combat damage and doing more than 0.  damage->targets[16].player will hold the damage dealt if it's determinable, even in the case of wither/infect damage; this is no more robust than the previous workarounds were.
card_instance_t* noncombat_damage_being_dealt(event_t event);	// Returns a damage card during EVENT_DEAL_DAMAGE if it's noncombat damage and doing more than 0.  damage->targets[16].player will hold the damage dealt if it's determinable, even in the case of wither/infect damage; this is no more robust than the previous workarounds were.
card_instance_t* damage_being_dealt(event_t event);	// Returns a damage card during EVENT_DEAL_DAMAGE if it's doing more than 0.  damage->targets[16].player will hold the damage dealt if it's determinable, even in the case of wither/infect damage; this is no more robust than the previous workarounds were.
int this_dies_trigger(int player, int card, event_t event, resolve_trigger_t trigger_mode);
int this_dies_trigger_for_owner(int player, int card, event_t event, resolve_trigger_t trigger_mode);	// Same as this_dies_trigger(), but the card's owner, not its controller, gets the legacy effect if card is stolen as it dies.  In particular, when this returns true, player will be the owner since it's the legacy effect, not the original card, at that point.
int attached_creature_dies_trigger(int player, int card, event_t event, resolve_trigger_t trigger_mode);
int attached_creature_dies_trigger_for_controller(int player, int card, event_t event, resolve_trigger_t trigger_mode);	// controller of attached creature, not of {player,card}, gets the trigger
void for_each_creature_blocked_by_me(int player, int card, void (*fn)(int, int, int, int), int arg1, int arg2);	// Preconditions: (player,card) is blocking; fn is a function with signature void fn(int arg1, int arg2, int blocked_controller, int blocked_card).  fn() will be called with arguments arg1, arg2, blocked_controller, blocked_card for each (blocked_controller,blocked_card) blocked by (player,card). */
void mark_each_creature_blocked_by_me(int player, int card, char (*marked)[151]);	// A simple interface to for_each_creature_blocked_by_me() handling a common case.  marked should be a char array[2][151] initialized to 0; each element of marked[blocked_controller][blocked_card] will be set to 1.
void for_each_creature_blocking_me(int player, int card, void (*fn)(int, int, int, int), int arg1, int arg2);	// Preconditions: (player,card) is attacking; fn is a function with signature void fn(int arg1, int arg2, int blocking_controller, int blocking_card).  fn() will be called with arguments arg1, arg2, blocking_controller, blocking_card for each (blocking_controller,blocking_card) blocking (player,card). */
void mark_each_creature_blocking_me(int player, int card, char (*marked)[151]);	// A simple interface to for_each_creature_blocking_me() handling a common case.  marked should be a char array[2][151] initialized to 0; each element of marked[blocking_controller][blocking_card] will be set to 1.
void upkeep_trigger_ability(int player, int card, event_t event, int whose_upkeep);
void upkeep_trigger_ability_mode(int player, int card, event_t event, int whose_upkeep, resolve_trigger_t trigger_mode);
void untap_permanents_during_opponents_untap(int player, int card, type_t types, int* where_to_store);	// Untap all cards with type types controlled by player during his opponent's untap step.  Stores temporary data in where_to_store.
void etb_ability(int player, int card, event_t event, resolve_trigger_t trigger_mode); //Same as "comes_into_play", but includes the Panharmonicon case
int card_drawn_trigger(int player, int card, event_t event, int who_draws, resolve_trigger_t trigger_mode);
int beginning_of_combat(int player, int card, event_t event, int aff_player);
int whenever_a_player_sacrifices_a_permanent(int player, int card, event_t event, int who_sacs, type_t typ, resolve_trigger_t mode);	// Uses {player, card}->targets[11].player.
card_instance_t* legacy_permanents_destroyed_this_way_accumulate(int src_player, int src_card, card_instance_t* previous_effect, int tgt_player, int tgt_card);	// Call once for each target.  previous_effect should be NULL on the first call, else the return value of the previous call to this function.  When the last target is destroyed (not counting ones that stop being destroyed for whatever reason), then the original card's function will be sent EVENT_RESOLVE_GENERAL_EFFECT, with player/card set to one of the effect cards created.  The number of targets that were destroyed will be in HIWORD(effect->eot_toughness).  The number of those that were controlled by player 0 will be in LOWORD(effect->targets[10].player), and the number that were controlled by player 1 will be in HIWORD(effect->targets[10].player).
void check_damage_test(int source_of_damage_player, int source_of_damage_card, event_t event, ddbm_flags_t mode, int triggering_player, int triggering_card, int type /*optional*/, test_definition_t *test/*optional*/);
int upkeep_trigger_no_check(int player, int card, event_t event);
void for_each_creature_damaged_by_me(int player, int card, event_t event, int flags, void (*fn)(int, int, int, int), int arg1, int arg2);
void sp_ability_trigger(int controller_of_trigger, event_t event, int trigger_mode, type_t type, test_definition_t *test, int triggering_player, int triggering_card);
void magecraft_trigger(int controller_of_trigger, event_t event, int trigger_mode, type_t type, test_definition_t *test, int triggering_player, int triggering_card);
int beginning_of_phase(int player, int card, event_t event, int aff_player, int aff_card, int phase);
int new_specific_cip_global(int player, event_t event, int trigger_mode, type_t type, test_definition_t *this_test, 
							int triggering_player, int triggering_card );
int whenever_i_deal_damage_to_a_player(int player, int card, int event, ddbm_flags_t mode);
int whenever_type_is_put_into_graveyard_from_anywhere(int player, int card, event_t event, int t_player, int type, test_definition_t *test);
void if_a_creature_damaged_by_me_dies_do_something(int player, int card, event_t event, int mode);
void etb_ability_global(int controller_of_trigger, event_t event, int trigger_mode, type_t type, test_definition_t *test, 
						int triggering_player, int triggering_card);
int when_attacks_pump_self(int player, int card, event_t event, int power, int toughness);
int whenever_a_player_plays_a_land(int player, int card, event_t event, int t_player, int trig_mode);
void etb_energy(int player, int card, event_t event, int amount);
void attack_trigger_with_energy(int player, int card, event_t event, int amount);
void pump_when_blocked(int player, int card, event_t event, int pow_plus, int tou_plus, int ability);
void when_another_permanent_dies_add_counters_on_this(int player, int card, event_t event, int permanent_type, int counter_type, int number_of_counters);
void dat_ability(int player, int card, event_t event, declare_attackers_trigger_t mode, int skip_store_attackers);
int this_is_sacrificed_trigger(int player, int card, event_t event, resolve_trigger_t trigger_mode);
int this_is_exiled_trigger(int player, int card, event_t event, resolve_trigger_t trigger_mode);
int effect_put_into_a_graveyard_this_way(int player, int card, event_t event);	// See effect_werewolf_ransacker() in dark_ascension.c for intended usage.

int check_for_cip_effects_removal(int player, int card);
int check_for_death_trigger_removal(int player, int card);

	// Keywords, Semi-Keywords
void special_abilities(int player, int card, event_t event, int sp_abilities, int source_player, int source_card);
void special_abilities2(int player, int card, event_t event, sp_keyword2_t sp_keyword2);
void set_special_abilities(int player, int card, int, int);
int exalted(int, int, event_t, int, int);
void shadow(int player, int card, event_t event);
void echo(int, int, event_t, int, int, int, int, int, int);
void fading(int, int, event_t, int);
int attack_if_able(int, int, event_t);
int cycling(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white);
int cycling_hybrid(int player, int card, event_t event, int amt_colored, color_t first_color, color_t second_color, int amt_colorless);
int cycling_special_cost(int player, int card, event_t event, int mode);	// Keeps the cycling abilities with odd activation costs in close proximity to normal cycling implementation.
int us_cycling(int player, int card, event_t event); // AKA cycling(player, card, event, MANACOST_X(2))
int landcycling(int player, int card, event_t event, int colorless, int land_subtype1, int land_subtype2);
void comes_into_play_tapped(int, int, event_t);
int evoke(int, int, event_t, int, int, int, int, int, int);
int get_flashback(int player, int card);
void create_spell_has_flashback_legacy(int player, int card, int graveyard_pos, flashback_legacy_t mode);
int get_aftermath(int player, int card);
//int indes(int player, int card, event_t event);
void cascade(int player, int card, event_t event);
void do_cascade(int player, int card, int override_cmc);
void multicascade(int player, int card, event_t event, int amount);
int unearth(int player, event_t event, int colorless, int black, int blue, int green, int red, int white);
void devour(int player, int card, event_t event, int number);
int devouring(int player, int card);
void cannot_be_countered(int player, int card, event_t event);
void hexproof(int player, int card, event_t event);
int metalcraft(int player, int card);
void rampage(int player, int card, event_t event, int number);
void persist(int player, int card, event_t event);
void proliferate(int player, int card);
void proliferate_manual_single_permanent_or_player(int player, int card, int p, int c, int add_untargettable);
void proliferate_auto_single_permanent_or_player(int player, int card, int p, int c );
void minus_proliferate_auto_single_permanent_or_player(int player, int card, int p, int c );
int ninjutsu(int player, int card, event_t event, int, int, int, int, int, int, int);
int ninjutsu_custom_target(int player, int card, event_t event, int cless, int black, int blue, int green, int red, int white, target_definition_t* td, int csvid);
void lifelink(int player, int card, event_t event);
void flanking(int player, int card, event_t event);
void granted_flanking(int s_player, int s_card, int t_player, int t_card, event_t event);
int phase_out(int player, int card);
int phasing(int player, int card, event_t event);
void untap_phasing(int player, int shimmering_lands, int curse_flag);
extern is_protected_from_mode_t protection_mode;
int is_protected_from(int protected_player, int protected_card, int from_player, int from_card, is_protected_from_mode_t new_protection_mode);
int has_protection_from_impl(int protected_player, int protected_card, int from_player, int from_card, is_protected_from_mode_t new_protection_mode, keyword_t keywords);
void misc_protection(int player, int card, event_t event);
void misc_hexproof(int player, int card, event_t event);
void protection_from_type(int player, int card, event_t event, type_t type);
void protection_from_subtype(int player, int card, event_t event, subtype_t);
void protection_from_multicolored(int player, int card, event_t event);
void protection_from_monocolored(int player, int card, event_t event);
void protection_from_colorless(int player, int card, event_t event);
void protection_from_everything(int player, int card, event_t event);
void protection_from_colored_spells(int player, int card, event_t event);
void cannot_be_target_of_abilities(int player, int card, event_t event);
void intimidate(int player, int card, event_t event);
int regeneration(int player, int card, event_t event, int, int, int, int, int, int);
void wither(int, int, event_t);
int must_be_blocked(int player, int card, event_t event);
int everybody_must_block_me(int player, int card, event_t event);
void subtype_must_block_me(int player, int card, event_t event, subtype_t subtype, const char* prompt);
void ability_must_block_me(int player, int card, event_t event, int ability, const char* prompt);
int escape(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white, int num_exile);
void vanishing(int player, int card, event_t event, int);
void affinity(int player, int card, event_t event, int, int);
int miracle(int player, int card, event_t event);
int undying(int player, int card, event_t event);
int bushido(int player, int card, event_t event, int);
static inline int morbid(void){ return creatures_dead_this_turn > 0; }
int soulshift(int player, int card, event_t event, int cmc, int num);
int bloodthirst(int player, int card, event_t event, int);
int madness(int player, int card, event_t event, int, int, int, int, int, int);
int buyback(int player, int card, int, int, int, int, int, int);
void bolster(int player, int card, int num_counters);
void support(int player, int card, int max_targets);
void dash(int player, int card, event_t event, int cless, int black, int blue, int green, int red, int white);
int slivercycling(int player, int card, event_t event);
int graft(int player, int card, event_t event, int);
int do_flashback(int player, int card, event_t, int, int, int, int, int, int);
int do_kicker(int player, int card, int, int, int, int, int, int);
int suspend(int player, int card, event_t event, int turns, int colorless, int black, int blue, int green, int red, int white, target_definition_t* td, const char* prompt);
int suspend_a_card(int player, int card, int, int, int);
int kicker(int player, int card, event_t event, int, int, int, int, int, int);
int kicked(int player, int card);
int can_pay_flashback(int player, int iid, event_t event, int colorless, int black, int blue, int green, int red, int white);
int pay_flashback(int player, int iid, event_t event, int colorless, int black, int blue, int green, int red, int white);
int has_flashback(int card);
void horsemanship2(int player, int card, event_t event);
int evoked(int player, int card);
int clash(int player, int card);
int conspire(int player, int card, event_t event);
int multikicker(int player, int card, event_t event, int, int, int, int, int, int);
int do_multikicker(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white);
int unleash(int player, int card, event_t event);
int detain(int player, int card, int, int);
void battalion(int player, int card, event_t event);
void populate(int player, int card);
void cipher(int player, int card);
int bloodrush(int player, int card, event_t event, int, int, int, int, int, int, int, int, int, int);
int overload(int player, int card, event_t event, int, int, int, int, int, int);
int pay_overload(int player, int card, int, int, int, int, int, int);
void extort(int player, int card, event_t event);
int scavenge(int player, int card, event_t event, int, int, int, int, int, int);
int annihilator(int player, int card, event_t event, int);
int chroma(int player, int card, int clr1, int clr2);	// If card is supplied, counts *that card only*.  Usually you want -1.
int devotion(int player, int card, int clr1, int clr2);	// Exactly the same as chroma(player, -1, clr1, clr2), except sleights clr1 and clr2 unless card is -1.
void haste(int player, int card, event_t event);
void trample_over_planeswalkers(int, int, event_t);
void fight(int p1, int c1, int p2, int c2);
void cannot_block(int player, int card, event_t event);
int heroic(int player, int card, event_t event);
int heroic_mode(int player, int card, event_t event, resolve_trigger_t trigger_mode);	// Same as heroic, but not necessarily RESOLVE_TRIGGER_MANDATORY.
int modular(int player, int card, event_t event, int initial_counters);
int echoing_pump(int player, int card, event_t event, int p_plus, int t_plus);
int monstrosity(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white, int c_amount);
int is_monstrous(int player, int card);
void cannot_attack_alone(int player, int card, event_t event);
void cannot_block_alone(int player, int card, event_t event);
void landhome(int player, int card, event_t event, subtype_t subtype);
int liutenant(int player);	//(sic) Lieutenant mechanic from C14 et al.
void battle_cry(int player, int card, event_t event);
void squirrellink(int player, int card, event_t event);
// Ward
void ward_granted(int player, int card, event_t event, int t_player, int t_card, type_t type, subtype_t subtype, int flags, int cless, int black, int blue, int green, int red, int white, int life_to_pay); // modern_horizion_2.c
void ward(int player, int card, event_t event, int flags, int cless, int black, int blue, int green, int red, int white, int life_to_pay); // modern_horizion_2.c
void ward_mana(int player, int card, event_t event, int cless, int black, int blue, int green, int red, int white);
void ward_life(int player, int card, event_t event, int life_to_pay);
void ward_discard(int player, int card, event_t event);
void ward_multidiscard(int player, int card, event_t event, int number_to_discard);
typedef enum
{
	WARD_0						= 0,
	WARD_DISCARD				= 1<<0,	// BYTE3 of mode is reserved for number of cards to discard
	WARD_GRANTED_EXLUDE_SOURCE	= 1<<1,
} ward_modes_t;
// End
void riot(int player, int card, event_t event); // racnica_allegiance.c
int reinforce(int player, int card, event_t event, int amount_counter, int colorless, int black, int blue, int green, int red, int white); // morningtide.c
int rebound(int player, int card); // rise_of_eldrazi.c
void renown(int player, int card, event_t event, int n); // origins.c0
void surveil(int player, int number); // guild_of_ravnica.c
int jumpstart(int player, int card, event_t event, int id); // guild_of_ravnica.c
void investigate(int player, int card, int t_player); // shadows_over_innistrad.c
int suspend_only(int player, int card, event_t event, int turns, int colorless, int black, int blue, int green, int red, int white); // time_spiral.c
void converge(int player, int card, event_t event); // battle_for_zendikar.c
int outlast(int player, int card, event_t event, int cless, int black, int blue, int green, int red, int white); // khans_of_tarkir.c
void amass(int player, int card, int amount); // war_of_the_spark.c
int explore(int player, int card, event_t event); // ixalan.c
int triskelion_like_creature(int player, int card, event_t event, int amount_of_starting_counters, int c, int b, int u, int g, int r, int w); // antiquities.c0
int phase_out_target_until_source_leaves_play(int s_player, int s_card, int t_player, int t_card); // arabian_nights.c
void phase_in(int player, int card);
int exploit(int player, int card, event_t event); // dragons_of_tarkir.c
int eternalize(int player, int card, event_t event, card_id_t cid, int x, int b, int u, int g, int r, int w); // hour_of_devastation.c
int enrage(int player, int card, event_t event); // modern_horizion_2.c
void soi_need_subtype_land(int player, int card, event_t event, subtype_t subtype, subtype_t subtype2);
int adapt(int player, int card, event_t event, int number, int cl, int b, int u, int g, int r, int w);
int persist_granted(int player, int card, event_t event);
void modify_cost_for_delve(int player, int card, event_t event);
int delving(int player, int card);
int cast_spell_with_delve(int player, int card);
int delve(int player, int card, event_t event);
int minimum_blockers(int player, int card);
void menace(int player, int card, event_t event);
void minblockers_3(int player, int card, event_t event);
void maxblockers_1(int player, int card, event_t event);
int transmute(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white, int my_cmc);
void prowess_mode(int player, int card, event_t event, int mode);
void prowess(int player, int card, event_t event);
int ferocious(int player, int card);
int delirium(int player);
void skulk(int player, int card, event_t event);
int inspired(int player, int card, event_t event);
int echoing_spell(int player, int card, event_t event, target_definition_t *td, const char *prompt, int effect);
int echoing_effect(int player, int card, int t_player, int t_card, target_definition_t *td, int effect);
int improvise(int player, int card, event_t event);
int aftermath(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white, int interrupt);
int explore(int player, int card, event_t event);
int saga(int player, int card, event_t event, int chapters);
void evolve(int player, int card, event_t event);
void constellation(int player, int card, event_t event);
int will_of_the_council(int player, int card, char pos1_description[100], char pos2_description[100], int priorities[2]);

		// Arcane
void splice_onto_arcane(int player, int card);
void check_for_spliced_spells(int player, int card);
int arcane_with_splice(int player, int card, int event, int (*fn)(int,int,event_t), int x, int b, int u, int g, int r, int w);	// A handy frontend to Arcane instants and sorceries that also have Splice onto Arcane.  fn() is almost a normal card function; the only difference is that it shouldn't call kill_card(player, card, KILL_DESTROY) during EVENT_RESOLVE_SPELL.  Even handier when called via the ARCANE_WITH_SPLICE macro.  If x == -10, then send EVENT_CAN_SPLICE and EVENT_SPLICE to the supplied function; it should respond only by checking for and charging the splice cost respectively, returning 1 on success or 0 on failure.  This differs from the normal EVENT_CAN_SPLICE/EVENT_SPLICE behavior.
#define ARCANE_WITH_SPLICE(spell_fn, manacost)	static int spell_fn##_impl(int player, int card, event_t event); int spell_fn(int player, int card, event_t event) { return arcane_with_splice(player, card, event, spell_fn##_impl, manacost); } static int spell_fn##_impl(int player, int card, event_t event)
int arcane(int player, int card, int event, int (*fn)(int,int,event_t));	// As arcane_with_splice, but can't be spliced itself.
#define ARCANE(spell_fn)	static int spell_fn##_impl(int player, int card, event_t event); int spell_fn(int player, int card, event_t event) { return arcane(player, card, event, spell_fn##_impl); } static int spell_fn##_impl(int player, int card, event_t event)
void arcane_spirit_spell_trigger(int player, int card, event_t event, int);

	// Legendary
int verify_legend_rule(int player, int card, int);
int true_verify_legend_rule(int player, int card, int);
void disable_legend_rule(int player, int card, event_t event, int t_player);

	// Remove Abilities
void disable_nonmana_activated_abilities(int player, int card, int mode);
void disable_all_activated_abilities(int player, int card, int mode);
int humiliate(int src_player, int src_card, int t_player, int t_card, int mode);//must be called during EVENT_ABILITIES
int humiliate_and_set_pt_abilities(int player, int card, int t_player, int t_card, int mode, test_definition_t *hc);
void remove_abilities(int player, int card, event_t event, ability_loss_t mode);
void remove_abilities_by_test(int player, event_t event, test_definition_t *test, ability_loss_t mode);	// replaces the old player_bits[] system of ability removal to a type of permanent, and is more flexible
int negate_ability_until_eot(int player, int card, int t_player, int t_card, keyword_t keyword);	// Affects all of t_player's creatures if t_card == -1, and all creatures if t_player == 2 as well.  t_player == 2, t_card != -1 is undefined behavior.  Returns created legacy if t_player != 2 and t_card != -1 (i.e., a single creature), otherwise -1.
void set_pt_and_abilities(int player, int card, event_t event, int, int, int, int);
int set_pt_and_abilities_until_eot(int player, int card, int, int, int, int, int, int, int);
int effect_on_all_negate_ability_and_special_ability_legacy_attached_to_me(int player, int card, int effect);
int negate_ability_and_special_ability_until_eot(int player, int card, int t_player, int t_card, keyword_t keyword, int s_keyword);
void remove_special_ability(int player, int card, int sa);
int select_permanent_to_disable(int player, int card, target_definition_t *td, const char *prompt, test_definition_t *test);

/* Actions */
void bounce_permanent(int, int);
void put_on_top_of_deck(int player, int card);
void shuffle_into_library(int player, int card);
void untap_lands(int player, int card, int);
void gain_life(int player, int amount);
void gain_life_from_lifelink(int player, int amount);
int lose_life(int player, int);
void set_life_total(int player, int amount);
int copy_spell(int player, int);
int prevent_all_damage(int player, int card, event_t event);
int prevent_all_damage_to_target(int player, int card,  int, int, int );
void untap_card(int player, int card);
void untap_card_no_event(int player, int card);	// Don't send EVENT_UNTAP_CARD events.  Use only if this card is untapping only as an implementation detail, e.g. it was tapped to prevent it from tapping to generate mana for its own activation cost, and the player cancelled during mana charging.
void change_color(int player, int card, int t_player, int t_card, color_test_t new_color, change_color_t mode);
void get_back_your_permanents(int player, int card, type_t typ);
int damage_redirection(int player, int card, event_t event);
void lose_the_game(int player);
int exile_permanent_and_auras_attached(int player, int card, int t_player, int t_card, unsigned int mode);
int action_on_card(int player, int card, int p, int c, actions_t raw_action);
int action_on_target(int player, int card, unsigned int target_number, actions_t raw_action);
int manipulate_auras_enchanting_target(int player, int card, int t_player, int t_card, test_definition_t *this_test, actions_t action);
int creatures_cannot_block(int player, int card, test_definition_t *this_test, int);
void creature1_cant_block_creature2_until_eot(int src_player, int src_card, int t_player, int t_card, int unblockable_player, int unblockable_card);
int regenerate_or_shield(int player, int card, int t_player, int t_card);
int regenerate_target(int player, int card);
void give_shroud_to_player(int player, int card, event_t event);
void give_hexproof_to_player(int player, int card, event_t event);
int prevent_damage_until_eot(int player, int card, int, int, int);
void get_an_additional_combat_phase(void);
int switch_power_and_toughness_until_eot(int player, int card, int t_player, int t_card);
int exile_permanent_and_remember_it(int player, int card, int, int, int);
int can_block_additional_until_eot(int player, int card, int t_player, int t_card, int num_additional);	// Create a legacy effect attached to (t_player, t_card) letting it block an additional num_additional creatures until end of turn.  Returns the legacy card.  Can also combine into pump_ability_until_eot effects by setting targets[5].player.
int real_set_pt(int player, int card, int t_player, int t_card, int pow, int tou, int mode);
int set_pt_legacy(int player, int card, event_t event);
void set_base_pt(int);
void set_characteristic_pt(int);
void put_into_play_aura_attached_to_target(int, int, int, int);
int create_may_play_card_from_exile_effect(int player, int card, int whose_exile_zone, int csvid, mpcfe_mode_t mode);	// If MPCFE_FACE_DOWN is set, the card should be obliterated instead of being put in to exile; otherwise, it should already be in exile before calling this.
void force_activation_for_mana(int player, int card, color_test_t colors);	// Note that this doesn't check EVENT_CAN_ACTIVATE itself, or whether {player,card} has EA_MANA_SOURCE.
int ante_top_card_of_library(int player);
void life_sucking(int player, int card, int amount);
int destroy_attached_auras_and_obliterate_card(int player, int card);
void replace_all_instances_of_one_color_word_with_another(int player, int card, int t_player, int t_card);
void replace_all_instances_of_one_basic_land_type_word_with_another(int player, int card, int t_player, int t_card);
int bounce_permanent_at_upkeep(int player, int card, event_t event, target_definition_t *td);
int skip_next_turn(int player, int card, int);
int die_at_end_of_combat(int player, int card, event_t event);
void increment_storm_count(int player, int mode);
int prevent_all_damage_dealt_by_target(int player, int card, int t_player, int t_card, int ddbm_flags);
void exchange_life_totals(int player, int t_player);
int end_the_turn(int player, int card, event_t event);
int prevent_damage(int dc_player, int dc_card, int damage_to_prevent);
int damage_cannot_be_prevented_until_eot(int player, int card);

int manipulate_all(int player, int card, int p, int type, int flag1, int subtype, int flag2, int color, int flag3, int id, int flag4, int cc, int flag5, actions_t action);
int new_manipulate_all(int player, int card, int p, test_definition_t* this_test, actions_t action);
int manipulate_type(int player, int card, int p, type_t type, actions_t action);

	// Damage
void damage_all(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
int new_damage_all(int player, int card, int targ_player, int dmg, int mode, test_definition_t* this_test/*optional*/);
void damage_effects(int player, int card, event_t event);
int pick_targets_for_multidamage(int player, int card, int, int, target_definition_t *td, const char *prompt);
void multidamage(int player, int card, int, int, target_definition_t *td);
int target_and_divide_damage(int player, int card, target_definition_t* td /* if NULL, then defaults to any target */, const char* prompt /* if NULL, defaults to "TARGET_ANY" */, int total_damage);	// Selects total_damage targets, then deals 1 damage to each for each time it was targeted.  Returns number of different targets selected.
int divide_damage(int player, int card, target_definition_t* td /*optional*/);	// Deals 1 damage to each of {player,card}'s targets for each time it was damaged.  If td is non-null, validates.  Returns number of different valid targets.
void damage_target_creature_or_player(int, int, int, int, int);
void damage_creature_and_all_the_others_with_the_same_name(int player, int card, int t_player, int t_card, int dmg);


	// Reanimation
int reanimate_permanent(int player, int card, int target_graveyard, int selected, reanimate_mode_t action);
int reanimate_permanent_with_effect(int player, int card, int target_graveyard, int selected, reanimate_mode_t action, int (*effect_fn)(int, int, event_t));	// Just like reanimate_permanent(), but attach an effect with function effect_fn to the animated permanent before putting it into play.
int reanimate_permanent_with_counter_and_effect(int player, int card, int target_graveyard, int selected, reanimate_mode_t action, counter_t counter_type, int (*effect_fn)(int, int, event_t));	// Just like reanimate_permanent_with_effect(), but also add a counter to it before putting it into play.
int reanimate_permanent_with_function(int player, int card, int target_graveyard, int selected, reanimate_mode_t action, void (*before_etb)(int, int, int, int));
void reanimate_all_dead_this_turn(int player, int);
void seek_grave_to_reanimate_this_turn(int player, int t_player, int selected_type, reanimate_mode_t mode);
void reanimate_all(int player, int card, int targ_player, int type, int flag1, int subtype, int flag2, int color, int flag3, int id, int flag4, int cc, int flag5, reanimate_mode_t action);
int new_reanimate_all(int player, int card, int targ_player, test_definition_t *this_test, reanimate_mode_t action);
int seek_grave_for_id_to_reanimate(int player, int card, int t_player, int id, reanimate_mode_t mode);
int reanimate_test_from_any_graveyard(int player, int card, test_definition_t *test, int targeted, reanimate_mode_t mode);

	// Tutors
int global_tutor(int player, int targ_player, int search_location, int destination, int must_select, int ai_selection_mode, int type, int flag1, int subtype, int flag2, int color, int flag3, int id, int flag4, int cc, int flag5);
int new_global_tutor(int player, int targ_player, int search_location, int destination, int must_select, int ai_selection_mode, test_definition_t* this_test);
void tutor_lands(int player, tutor_t destination, int num);
void tutor_basic_land(int player, int put_in_play, int tap_it);
void tutor_basic_lands(int player, tutor_t destination, int num);
void cultivate(int player);	// Tutor two basic lands, one onto bf tapped, one into hand, then shuffle
int tutor_random_permanent_from_grave(int player, int card, int t_player, int tutor_type, int type, int amount, reanimate_mode_t reanimation_mode);
int tutor_from_grave_to_hand_except_for_dying_card(int player, int card, int must_select, int ai_selection_mode, test_definition_t* test);
int tutor_card_with_the_same_name(int player, int card, int who_tutors, int t_player, int tutor_from, int tutor_to, int must_tutor);
void tutor_multiple_card_from_hand(int who_chooses, int t_player, int who_gets_the_card, int destination, int must_select, int ai_selection_mode, test_definition_t *this_test);

	// Scry
void scrylike_effect(int player_choosing, int player_whose_library_is_seen, int number_of_cards);
void scry(int player, int number_of_cards);	// Only for cards that actually say "Scry"

	// Discard
void default_ec_definition(int target_player, int who_chooses, ec_definition_t *this_definition);
void discard_all(int);

	// Sacrifice
void controller_sacrifices_a_creature(int player, int card);
void player_sacrifices_a_creature(int s_player, int s_card, int t_player);
int target_player_sacrifices_a_subtype(int player, int card, int, int, int);int impose_sacrifice(int player, int card, int t_player, int amount, int type, int flag1, int subtype, int flag2, int color, int flag3, int id, int flag4, int cc, int flag5);
int can_sacrifice_this_as_cost(int player, int card);	// The simple, common case
int can_cause_sacrifice(int player, int t_player);
int new_can_sacrifice_as_cost(int player, int card, test_definition_t* test);	// Verify that "player" could sacrifice test->qty permanents matching test for paying a cost.
int max_can_sacrifice_as_cost(int player, int card, test_definition_t* test);	// Return the maximum number of permanents that player could sacrifice matching test for paying a cost.
int can_sacrifice_as_cost(int player, int amount, int type, int flag1, int subtype, int flag2, int color, int flag3, int id, int flag4, int cc, int flag5);
int can_sacrifice_type_as_cost(int player, int amount, type_t type);
int new_can_sacrifice(int player, int card, int t_player, test_definition_t* test);
int sacrifice_and_report_value(int player, int card, int t_player, int flags, test_definition_t *test);
int can_sacrifice(int player, int t_player, int amount, type_t type, subtype_t subtype);
int new_sacrifice(int player, int card, int t_player, sacrifice_t options, test_definition_t* test);
int mark_sacrifice(int player, int card, int t_player, sacrifice_t options, test_definition_t* test, char* marked_for_sacrifice);	// marked_for_sacrifice should be an array char[151].  It does not need to be initialized.  It'll get set to 1 for each permanent chosen to be sacrificed.
int controller_sacrifices_a_permanent(int player, int card, int req_type, sacrifice_t options);
int player_sacrifices_a_permanent(int src_player, int src_card, int t_player, int req_type, sacrifice_t options);
int player_sacrifices_a_hacked_land(int src_player, int src_card, int t_player, subtype_t land_subtype, sacrifice_t options);	// only usable with basic land subtypes; use player_sacrifices_a_permanent if you just want a land
int sacrifice(int player, int card, int t_player, int cannot_cancel, int type, int flag1, int subtype, int flag2, int color, int flag3, int id, int flag4, int cc, int flag5);	// The old interface.  Deprecated.
int check_battlefield_for_sacrifice(int player, int, int, int, int, int, int, int, int, int, int);
int pick_special_permanent_for_sacrifice(int player, int card, int, int, int, int, int, int, int, int, int, int, int);
int pick_permanent_for_sacrifice(int player, int card, int, int);
int player_sacrifices_the_creature_with_highest_power(int player, int card, int t_player);
int new_get_special_permanent_for_sacrifice(int player, int card, test_definition_t* test);

	// Metamagic
int pre_counterspell(int player, int card, int to_counter_player, int to_counter_card);
int counterspell(int player, int card, event_t event, target_definition_t* td /*optional*/, int target_num);
int counterspell_validate(int player, int card, target_definition_t* td /*optional*/, int target_num);
int counterspell_resolve_unless_pay_x(int player, int card, target_definition_t* td /*optional*/, int target_num, int x);	// Returns 0 if didn't validate, 1 if validated but didn't pay (so spell was countered), 2 if validated and paid (so spell wasn't countered).
void real_counter_a_spell(int player, int card, int to_counter_player, int to_counter_card);
int can_counter_activated_ability(int player, int card, event_t event, target_definition_t* td /*optional*/);
int cast_counter_activated_ability(int player, int card, int target_pos);
int validate_counter_activated_ability(int player, int card, target_definition_t* td /*optional*/, int target_pos);
void raw_counter_activated_ability(int tgt_player, int tgt_card);
int resolve_counter_activated_ability(int player, int card, target_definition_t* td /*optional*/, int target_pos);	// validate_counter_activated_ability() then raw_counter_activated_ability()
int can_counter_triggered_ability( int player, int card, event_t event, target_definition_t* td /*optional*/);
int cast_counter_triggered_ability(int player, int card, int target_pos);
int validate_counter_triggered_ability(int player, int card, target_definition_t* td, int target_pos);
int resolve_counter_triggered_ability(int player, int card, target_definition_t* td /*optional*/, int target_pos);
int twincast(int player, int card, int event, target_definition_t* td /*optional*/, int* ret_copy /*optional*/);
int activate_twincast(int player, int card, int event, target_definition_t* td /*optional*/, int* ret_copy /*optional*/);
int deflect_one_target(int player, int card, event_t event, target_definition_t* td /*optional*/);
int deflect_multi_targets(int player, int card, event_t event, target_definition_t* td /*optional*/);
int deflect_away_from_me(int player, int card, event_t event, int mode, int cless, int black, int blue, int green, int red, int white, uint32_t variable_costs, target_definition_t* td /*optional*/, int must_be_creature);
int copy_spell_from_stack_set_target0(int player, int iid, card_instance_t* copied, int target0_player, int target0_card);
int copy_spell_from_stack(int player, int t_player, int t_card);

	// Combat
void block(int player, int card, int player_to_block, int card_to_block);	// Makes player/card block player_to_block/card_to_block.  Doesn't check legality.
void remove_from_combat(int player, int card);
void select_blocker(int player, int card, int player_who_chooses_blockers);

/* Effects */
void does_not_untap(int, int, event_t);
int does_not_untap_until_im_tapped(int player, int card, int, int);
int does_not_untap_effect(int player, int card, int t_player, int t_card, int mode, int turns);
void gains_doesnt_untap_while_has_a_counter_and_remove_a_counter_at_upkeep(int src_player, int src_card, int t_player, int t_card, counter_t counter_type);
int sacrifice_at_end_of_combat(int player, int card, event_t event);
int remove_at_eot(int player, int card, event_t event);
int haste_and_remove_eot(int player, int card, event_t event);
int no_combat_damage_this_turn(int player, int card, event_t event);
int empty(int player, int card, event_t event);	// A permanent legacy effect that does nothing.
int empty_until_eot(int player, int card, event_t event);	// A legacy effect that does nothing except get removed at end of turn.
int effect_cannot_attack(int player, int card, event_t event);	// Also suitable as part of an enchantment
int effect_cannot_attack_until_eot(int player, int card, event_t event);
int effect_defender_can_attack_until_eot(int player, int card, event_t event);
int effect_lose_defender_gain_flying_until_eot(int player, int card, event_t event);
int haste_and_sacrifice_eot(int player, int card, event_t event );
void prevent_the_next_n_damage(int player, int card, int t_player, int t_card, int amount, prevent_t flags, int redir_to_player, int redir_to_card);
void return_all_dead_this_turn_to_hand(int player, int);
int prevent_damage_sacrificing_a_creature(int player, int card, event_t event, int);
void nobody_can_attack(int player, int card, event_t event, int t_player);
void nobody_can_attack_until_eot(int player, int card, int t_player, int except_player, int except_card);	// Only except_player/except_card, and creatures not controlled by t_player, can attack this turn.  t_player can be 2 for anybody, and except_player/except_card can be -1 to not provide an exception.
void nobody_can_attack_until_your_next_turn(int player, int card, int t_player);
int target_player_skips_his_next_attack_step(int player, int card, int t_player, int this_turn_only);
int fog_effect(int player, int card);
int fog_special(int player, int card, int t_player, int flags);	// flags is a fog_special_flags_t
int fog_special2(int player, int card, int t_player, fog_special_flags_t flags, int param);	// param's meaning defined by which flags are set.
// void agyrem_eot_effect(int player);
int all_lands_are_basiclandtype(int player, int card, int event, int whose_lands, int land_color, int land_subtype);	// Stores last-hacked color_test in info_slot.  No avoiding it; it's needed for get_color_of_mana_produced_by_id(), which doesn't get a card ref.
void damage_enchanted_permanent_controller_at_upkeep(int player, int card, event_t event, int dmg);
void negate_combat_damage_this_turn(int player, int card, int t_player, int t_card, int alternate_legacy_text);
void negate_combat_damage_this_turn_to(int player, int card, int t_player, int t_card, int alternate_legacy_text_number);
int effect_unearth(int player, int card, event_t event);
void phantom_effect(int player, int card, event_t event, int requires_counter);
void negate_damage_this_turn(int player, int card, int, int, int);
int indestructible_until_eot(int player, int card, event_t event);
int effect_frost_titan(int player, int card, int t_player, int t_card);
int until_eot_legacy(int player, int card, event_t event);
void meddling_mage_effect(int player, int card, event_t event);
int modular_legacy(int player, int card, event_t event);
int time_walk_effect(int player, int card);
int target_player_skips_next_untap(int player, int card, int);
int insurrection_effect(int player, int card);
int cannot_regenerate_until_eot(int player, int card, int, int);
int target_must_block_me(int player, int card, int t_player, int t_card, int mode);
int freeze_when_damage(int player, int card, event_t event);
void exile_if_would_be_put_into_graveyard(int player, int card, int, int, int);
int epic_legacy(int player, int card, event_t event);
int fx_menace(int player, int card, event_t event);
int haste_and_remove_at_beginning_of_next_end_step(int player, int card, int t_player, int t_card, int kill_mode);
void haste_and_sacrifice_token_at_end_of_next_turn(token_generation_t* token, int beast, int number);
void haste_and_remove_token_at_end_of_next_turn(token_generation_t* token, int beast, int number);
int humility_legacy(int player, int card, event_t event);
int effect_act_of_treason_and_modify_pt_or_abilities(int player, int card, int t_player, int t_card, int pow, int tou, int key, int s_key);
int generic_suspend_legacy(int player, int card, event_t event);
int exile_at_end_of_combat(int player, int card, event_t event);
int bounce_at_eot(int player, int card, event_t event);
int reanimate_csvids_at_eot_legacy(int player, int card, event_t event);
int uvilda_legacy(int player, int card, event_t event);
int effect_flame_fusillade(int player, int card, event_t event); // ravnica.c
int effect_must_attack(int player, int card, event_t event);
int effect_must_attack_on_next_combat(int player, int card, event_t event);
int fx_change_landtype(int player, int card, event_t event);

	// Simple Pump
int pump_until_eot(int player, int card, int t_player, int t_card, int power, int toughness);
int pump_until_eot_merge_previous(int player, int card, int t_player, int t_card, int power, int toughness);	// If there's another pump_until_eot effect card originating from player/card attached to t_player/t_card, controlled by player, then add the power/toughness specified here to that effect and return it.  (If you've manually fiddled with the effect's other target settings, you're on your own; they're not checked for.)  Otherwise, create a new effect and return that instead.  In either case, set the effect's counter_power and counter_toughness so they can be seen by |n in the effect text - which must specifically have |n's in it or this'll be hopelessly confusing.
int pump_until_eot_merge_previous_alt(int player, int card, int t_player, int t_card, int power, int toughness, int alternate_txt);
int pump_ability_until_eot(int player, int card, int t_player, int t_card, int power, int toughness, int ability, int sp_ability);
int pump_ability_until_eot_no_repeat(int player, int card, int t_player, int t_card, int ability, int sp_ability);	//Just like pump_ability_until_eot(), but can't pump power or toughness, and if the creature already has an effect card from {player,card} and has all the named keywords set, only gives the existing effect a new timestamp instead of making a new one.
int pump_ability_until_eot_no_repeat_alt(int player, int card, int t_player, int t_card, int ability, int sp_ability, int alternate_legacy_text_number);
void default_pump_ability_definition(int player, int card, pump_ability_t *pump, int pow, int tou, int key, int skey);
int pump_ability(int player, int card, int t_player, int t_card, pump_ability_t *pump);
int pump_until_source_is_in_play_and_tapped(int player, int card, int t_player, int t_card, int pow, int tou, int key, int s_key, int mode);
int pump_subtype_until_eot(int player, int card, int t_player, int subtype, int power, int toughness, int ability, int sp_ability);
void pump_color_until_eot(int player, int card, int, int, int, int, int, int);
int boost_creature_by_color(int player, int card, event_t event, int, int, int, int, bct_t flags);
void modify_pt_and_abilities(int player, int card, event_t event, int, int, int);
int deathtouch_until_eot(int player, int card, event_t event);
void pump_creatures_until_eot(int player, int card, int t_player, int alternate_legacy_text_number, int power, int toughness, int ability, int sp_ability, test_definition_t *this_test /* optional */);
void pump_creatures_until_eot_no_repeat(int player, int card, int t_player, int alternate_legacy_text_number, int ability, int sp_ability, test_definition_t *this_test /* optional */);	// Just like pump_creatures_until_eot(), but can't pump power or toughness, and if the creature already has an effect card from {player,card} and has all the named keywords set, only gives the existing effect a new timestamp instead of making a new one.
void pump_creatures_until_eot_merge_pt(int player, int card, int t_player, int power, int toughness, test_definition_t *this_test /* optional */);	// Just like pump_creatures_until_eot(), but can't pump abilities, and sends its effect through pump_until_eot_merge_previous() so they combine into a single effect card.  Requires that the card's effect text uses |n substitutions.
void pump_creatures_until_eot_merge_pt_alternate_legacy_text(int player, int card, int t_player, int power, int toughness, test_definition_t *this_test /* optional */, int alt_text_number);	// Just like pump_creatures_until_eot_merge_pt(), but allows an alternate legacy text number.
void pump_ability_by_test(int player, int card, int t_player, pump_ability_t *pump, test_definition_t *this_test);
int legacy_effect_pump_ability_until_eot(int player, int card, event_t event );

	// Effect Creation, Destruction & Modification
int create_legacy_effect(int player, int card, int (*func_ptr)(int, int, event_t));
int create_legacy_activate(int player, int card, int (*func_ptr)(int, int, event_t));
int create_targetted_legacy_effect(int player, int card, int (*func_ptr)(int, int, event_t), int t_player, int t_card);
int create_targetted_legacy_activate(int player, int card, int (*func_ptr)(int, int, event_t), int t_player, int t_card);
int create_targetted_legacy_effect_no_repeat(int player, int card, int (*func_ptr)(int, int, event_t), int target_player_id, int target_card);	// Just like create_targetted_legacy_effect(), but if there's an effect from the same source with the same func_ptr already affecting the card, just gives that a new timestamp instead.
int create_legacy_effect_for_opponent(int player, int card, int (*func_ptr)(int, int, event_t), int t_player, int t_card);	// Creates a legacy effect from (player,card) under control of 1-player.
int create_legacy_activate_for_opponent(int player, int card, int (*func_ptr)(int, int, event_t), int t_player, int t_card);	// As create_legacy_effect_for_opponent, but for an activate legacy
int create_legacy_effect_from_iid(int player, int iid, int (*func_ptr)(int, int, event_t), int target_player, int target_card);	// Creates a sourceless effect card, with name/text/image from iid.
int create_legacy_activate_from_iid(int player, int iid, int (*func_ptr)(int, int, event_t), int t_player, int t_card);
int find_legacy_effect(int player, int card, int (*func_ptr)(int, int, event_t)); // Find a legacy effect created by create legacy_effect.
int find_repeat_legacy_effect(int player, int card, int (*func_ptr)(int, int, event_t), int target_player_id, int target_card);	// If there's already an effect card attached to {target_player_id,target_card} with func_ptr created by {player,card} and controlled by player, give it a new timestamp and return it; else return -1.
target_t find_repeat_legacy_effect_alt(int player, int card, int (*func_ptr)(int, int, event_t), int target_player_id, int target_card, int alternate_legacy_text, int whose_control);	// As find_repeat_legacy_effect(), but only match if alternate_legacy_text is the same as the effect's or -1, and the controller of the effect doesn't necessarily have to be the same as {player,card}'s current controller.
int effect_follows_control_of_attachment(int player, int card, int event);	// If this effect is controlled by a different player than the card it's attached to, then transfer control and ownership of the effect.  Calling effect should return 0 if this returns true.
int create_my_legacy(int player, int card, int (*func_ptr)(int, int, event_t));
int create_card_name_legacy(int player, int card, int id);
int create_card_name_legacy_unattached(int player, int card, int id);
int create_subtype_name_legacy(int player, int card, int subtype);
void kill_my_legacy(int player, int card);
int create_id_legacy(int player, int card, int, int, int);
void legacy_name(char* name, int player, int card);
void legacy_name_or_text(char* str, int player, int card, event_t event);
int alternate_legacy_text(int textnum, int player, int legacycard);	// Flags an effect card to use alternate text, set off with |#1, |#2, etc. tags in its text.  Works only on csvid 903 effects (which includes both LEGACY_EFFECT_CUSTOM and LEGACY_EFFECT_GENERIC) other than LEGACY_EFFECT_PUMP.  So it's nonfunctional with create_card_name_legacy().  Returns legacycard again.
int set_legacy_image(int player, int csvid, int legacycard);	// Sets {player,legacycard}'s image (and therefore title and text) to be csvid.  Works only on effect cards.  Returns legacycard again.
int create_legacy_name_with_rfg_check(int player, int card, int owner, int iid);
void add_legacy_effect_to_all(int player, int card, int (*func_ptr)(int, int, event_t), int, test_definition_t *this_test);

	// Blink, Flicker, Obliviation
void obliviation(int player, int card, int targ_player, int targ_card);
void return_from_oblivion(int player, int card, event_t event);
int remove_until_eot(int player, int card, int t_player, int t_card);
int remove_until_upkeep(int player, int card, int t_player, int t_card, int whose_upkeep);
int remove_until_upkeep_discard_cards_equal_to_toughness(int player, int card, int t_player, int t_card, int whose_upkeep); // Vanish into Memory implementation
void blink_effect(int player, int card, void (*before_etb)(int player, int card));	// Exiles {t_player,t_card} and then returns it to the battlefield under its owner's control.  If before_etb is non-null, call that function with the card just before it re-enters the battlefield.
void blink_effect_controller(int player, int card, void (*before_etb)(int player, int card)); //like blink_effect but returns to the battlefield under it's controller control.
int exiledby_choose(int player, int card, int csvid, exiledby_choose_mode_t mode, int testarg, const char* cardtype_txt, int faceup);	// player/card: The card that exiled the cards to search for. * csvid: Csvid to display in the dialog.  Typically the same as player/card's; but must be provided since player/card may have been obliterated. * mode, testarg: Action and constraints per exiledby_choose_mode_t, documented in manalink.h. * cardtype_txt: Descriptor of cards exiled (e.g. "creature"), or NULL if arbitrary cards. * faceup: Whether the cards are exiled face-up (and thus should exist in rfg_ptr[][]) or face-down (and thus should not yet).
int* exiledby_find_any(int player, int card, int* ret_leg, int* ret_idx);	// Find the first card exiled by player/card starting at ret_leg/ret_idx.
int* exiledby_find(int player, int card, int needle, int* ret_leg, int* ret_idx);	// Find the first card exiled by player/card starting at ret_leg/ret_idx with stored value needle.
int exiledby_count(int player, int card, int owned_by);	// Returns total number of cards exiled by player/card owned by owned_by.
int exiledby_count_cmcs(int player, int card, int owned_by);	// Returns number of different cmcs exiled by player, card
void exiledby_remember(int player, int card, int t_player, int iid, int* ret_leg, int* ret_idx);	// Remembers that a card with iid owned by t_player was exiled.  This doesn't actually exiled the card; if the exiled card is to be face-up, the caller should do so.
int exiledby_detach(int player, int card);	// Normally, these legacies are attached to the card that exiled them.  This is problematic when that permanent leaves the battlefield: all the attached effects will be obliterated.  This function turns the effect cards into freestanding legacies, determines a unique id, and stores that id in their targets[18].card so they can be distinguished from each other.  Returns the id.  Other functions in this package - except for exiledby_remember() - can then be called with player=(player-2), card=id to examine the legacies.  Caller will have to call exiledby_destroy_detached() later with that id, or else the legacies stay in place permanently.
void exiledby_destroy_detached(int player, int detach_id);	// Destroys all detached exiledby legacies set to detach_id.
void exile_card_and_remember_it_on_exiledby(int player, int card, int t_player, int t_card);
void true_return_from_oblivion(int player, int card);
void return_cards_exiled_by_me_to_hand(int player, int card);
void return_cards_exiled_by_me_to_play(int player, int card);
void get_back_cards_stored_in_exiledby(int player, int exby_player, int exby_card, get_back_cards_stored_in_exiledby_mode flags);

	// Animation & Type Change
int manland_animated(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white);
int manland_normal(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white);
int animate_self(int player, int card, int pow, int tgh, keyword_t kws_to_add, sp_keyword_t sp_kws_to_add, color_test_t color, int permanent);	// Animates {player,card} by adding TYPE_CREATURE, with characteristic power, toughness, and keywords; continuously-added sp_keywords; and continuously-overriden color (unless color is 0).  Lasts until end of turn unless permanent is nonzero.  The animated card will have token_status & STATUS_LEGACY_TYPECHANGE set while animated by this effect.  Returns a legacy effect index, but you shouldn't do anything with it except maybe give it alternate text.
int animate_self_to_artifact_creature(int player, int card, int pow, int tgh, keyword_t kws_to_add, sp_keyword_t sp_kws_to_add, color_test_t color, int permanent);
int animate_other(int src_player, int src_card, int tgt_player, int tgt_card, int pow, int tgh, keyword_t kws_to_add, sp_keyword_t sp_kws_to_add, color_test_t color, int permanent);	// As per animate_self(), but works on a different card than the effect source and doesn't set STATUS_LEGACY_TYPECHANGE.
int animate_self_remove_type(int player, int card, int pow, int tgh, type_t types_to_remove, keyword_t kws_to_add, sp_keyword_t sp_kws_to_add, color_test_t color, int permanent); // As animate_self(), but removes also the type in types_to_remove
void has_subtype_if_animated_self(int player, int card, event_t event, subtype_t subt);	// {player,card} has an additional subtype subt if it animated itself via animate_self().
void has_subtypes_if_animated_self(int player, int card, event_t event, subtype_t subt1, subtype_t subt2);	// {player,card} has two additional subtypes subt1 and subt2 if it animated itself via animate_self().
int artifact_animation(int player, int card, int, int, int, int, int, int, int);
void land_animation(int player, int card);
int land_animation2(int player, int card, int, int, int, int, int, int, int, int, test_definition_t *this_test);
int type_change_legacy(int player, int card, event_t event);
int turn_into_artifact(int player, int card, int, int, int);
int turn_into_creature(int player, int card, int, int, int, int, int);
void global_type_change(int player, int card, event_t event, int, int, test_definition_t *this_test, int, int, int, int, int);

	// Change of Control
int gain_control(int, int, int, int); // use only if it targets only an opponent's creature
int switch_control(int, int, int, int);
int give_control(int effect_source_player, int effect_source_card, int tar_player, int tar_card);
int give_control_until_eot(int effect_source_player, int effect_source_card, int tar_player, int tar_card);
void give_control_of_self(int player, int card);
int gain_control_until_eot(int player, int card, int t_player, int t_card);
int gain_control_until_eoyt(int player, int card, int t_player, int t_card);	//Gain control until end of player's next turn
void exchange_control_of_target_permanents(int player, int card, int, int, int, int);
int gain_control_permanently(int player, int t_player, int t_card);
int gain_control_permanently_no_sound(int player, int t_player, int t_card);
int disable_all_control_effects_attached_to_me(int player, int card);
int re_enable_the_most_recent_control_effect_attached_to_me(int player, int card);
int re_enable_the_other_most_recent_control_effect_attached_to_me(int player, int card, int legacy_p, int legacy_c);
void gain_control_until_source_is_in_play_and_tapped(int player, int card, int t_player, int t_card, gcus_t mode);
int gain_control_and_attach_as_aura(int player, int card, event_t event, int t_player, int t_card);

	// Modify Subtypes
card_instance_t* update_alter_add_subtype(subtype_t subt, card_instance_t* inst);
card_instance_t* update_alter_remove_subtype(subtype_t subt, card_instance_t* inst);
card_instance_t* update_alter_remove_creature_subtypes(card_instance_t* inst);
void force_a_subtype(int player, int card, subtype_t subtype);
void add_a_subtype(int player, int card, subtype_t subtype);
void remove_a_subtype(int player, int card, subtype_t subtype);
void reset_subtypes(card_instance_t* inst, iid_t iid);
int force_a_subtype_until_eot(int player, int card, int, int, subtype_t subtype);
int add_a_subtype_until_eot(int player, int card, int, int, subtype_t subtype);
int force_a_subtype_permanently(int player, int card, int, int, subtype_t subtype);
int add_a_subtype_permanently(int player, int card, int, int, subtype_t subtype);
int remove_a_subtype_permanently(int player, int card, int, int, subtype_t subtype);
void purge_add_force_a_subtype_permanently_legacy(int player, int card, int mode);
int add_a_subtype_not_in_play(int player, event_t, subtype_t);
int force_a_subtype_not_in_play(int player, event_t, subtype_t);

	// Mana
int permanents_you_control_can_tap_for_mana(int player, int card, event_t event, type_t type, int32_t subtype, color_t color, int amount);	// Implements "X you control have 'T: Add Y to your mana pool.'", where Y is a specific color and amount of mana.  Set subtype to -1 if just checking for a type, as usual. (Example: Sachi, Daughter of Seshiro - X is Shamans, and Y is |G|G.)
int permanents_you_control_can_tap_for_mana_all_one_color(int player, int card, event_t event, type_t type, int32_t subtype, color_test_t available, int num_mana);	// As permanents_you_control_can_tap_for_mana(), but choice of colors set in available.  (Example: Overlaid Terrain - Lands, and 2 of COLOR_TEST_ANY_COLORED.)
int tap_a_permanent_you_control_for_mana(int player, int card, event_t event, type_t type, int32_t subtype, color_t color, int amount);	// Implements "Tap an untapped X you control: Add Y to your mana pool.", where Y is a specific color and amount of mana. (Example: Seton, Krosan Protector - X is Druid and Y is |G.)  Differs from permanents_you_control_can_tap_for_mana() in that 1. this is correct, not an approximation; and 2. it can tap summoning-sick creatures.

/* Generalized Card Functions & Effects*/
	// Generalized Effects
void pandemonium_effect(int player, int card);
int metamorphosis(int player, int card, type_t type_to_search_for, kill_t kill_code);
int impulse_effect(int player, int, int);
int lobotomy_effect(int player, int t_player, int csvid, int max, int flags);
void effect_fof(int player, int who_chooses, int number, int put_rest_where);	// 1-who_chooses separates the top number cards of player's deck into two piles.  who_chooses picks a pile to put in player's hand.  The rest are put in put_rest_where, which must currently be TUTOR_GRAVE or TUTOR_BOTTOM_OF_DECK.
int effect_act_of_treason(int player, int card, int, int);
int vineyard_effect(int player, int card, event_t event);
int maze_of_ith_effect(int player, int card, int, int);
void activate_oran_rief_pump(int player, int card, int color);
int effect_mana_drain(int player, int card, event_t event);
int effect_scars_of_the_veteran(int player, int card, event_t event);
int new_effect_coercion(ec_definition_t *this_definition, test_definition_t *this_test);
int pariah_effect(int player, int card, event_t event, int, int);
void dark_confidant_effect(int player, int card, int);
int mind_funeral_effect(int player, int card, int);
void oblivion_stone_effect(void);
int dungeon_geist_effect(int player, int card, event_t event);
void spirit_link_effect(int player, int card, event_t event, int who_gains);
int lead_the_stampede_effect(int player, int card, int amount);
void pendrell_effect(int player, int card, event_t event, kill_t kill_mode);
int extra_combat_effect(int player, int card, event_t event, int untap, test_definition_t *this_test/*optional*/, int can_repeat);
int teferis_puzzle_box_effect(int s_player, int s_card, int t_player);
void lowland_basilisk_effect(int player, int card, int t_player, int t_card);
void abyss_trigger(int player, int card, event_t event);	// At the beginning of each player's upkeep, destroy target nonartifact creature that player controls of his or her choice. It can't be regenerated.
void ereboss_titan_effect(int player);
void tragic_arrogance_effect(int player, int card, int who_chooses);
int notion_thief_effect(int player, int card, event_t event);
int jared_carthalion_effect(int player, int card, event_t event);
void  warp_world_effect(int player, int card, int t_player, int tutor_rest); // ravnica.c
int effect_yawgmoths_will(int player, int card, event_t event);
void end_of_stealing_aura_effect(int player, int card);
int effect_nettling_imp(int player, int card, event_t event);

	// Generalized Card Functions & Partial Functions
int generic_spell(int player, int card, event_t event, int flags, target_definition_t *td, const char *prompt, int max_targets, test_definition_t *this_test);
int spell_puts_up_to_x_target_cards_from_graveyard_on_top_of_deck(int player, int card, event_t event, int t_player, int max_targets,
																	test_definition_t *test, int draw_else_slowtrip);
int spell_return_up_to_n_target_cards_from_your_graveyard_to_your_hand(int player, int card, event_t event, int max_cards, test_definition_t* test, int dont_kill_self);	// test only needs to be defined during EVENT_CAST_SPELL.
int spell_return_one_or_two_cards_from_gy_to_hand(int player, int card, event_t event, type_t type1, type_t type2);	// Choose one or both - Return target [type1] card from your graveyard to your hand; and/or return target [type2] card from your graveyard to your hand.  Not really appropriate if type1 == type2, for which you want spell_return_up_to_n_target_cards_from_your_graveyard_to_your_hand().
int x_spell_with_x_targets(int player, int card, event_t event, target_definition_t *td, const char *msg, int additional_flags);
int basic_spell(int player, int card, event_t event);
int card_exploration(int, int, event_t );
int card_dissipate(int , int, event_t);
int card_eureka(int, int, event_t);
int krovikan_horror(int, int, event_t);
int bridge_from_below(int, int, event_t );
void activate_astral_slide(void);
int changeling_switcher(int player, int card, event_t event);
int al_cantrip(int player, int card, event_t event);
int generic_spike(int player, int card, event_t event, int);
void symbiotic_creature(int player, int card, event_t event, int token_type, int amount);
int generic_shade(int player, int card, event_t event, int life_to_pay, int cless, int black, int blue, int green, int red, int white, int p_pump, int t_pump, int k_pump, int sp_key_pump);	// If p_pump >= 100, adds p_pump-100 +1/+1 counters, doesn't add power, and ignores t_pump.
int generic_shade_merge_pt(int player, int card, event_t event, int life_to_pay, int cless, int black, int blue, int green, int red, int white, int p_pump, int t_pump);	// Just like generic_shade(), but can't pump abilities or merge counters, and sends its effect through pump_until_eot_merge_previous() so they combine into a single effect card.  Requires that the card's effect text uses |n substitutions.
int generic_shade_amt_can_pump(int player, int card, int pump, int life_to_pay, int cless, int black, int blue, int green, int red, int white, int limit);	// Returns the number of times {player,card} can activate for the given life and mana cost, multiplied by pump.  If limit is >= 0, it's an additional constraint on the maximum number of times it can activate (e.g., to deal with a cost involving a sacrifice).
int generic_shade_tap(int player, int card, event_t event, int cless, int black, int blue, int green, int red, int white, int power, int toughness);	// Like generic_shade, but includes T in activation cost.  Only supports modifications to power or toughness, due to the limited card pool.
int generic_husk(int player, int card, event_t event, int type, int p_pump, int t_pump, int k_pump, int sp_key_pump);	// If p_pump >= 100, adds p_pump-100 +1/+1 counters, doesn't add power, and ignores t_pump.
int cip_damage_creature(int player, int card, event_t event, target_definition_t *td1, const char *prompt, int amount);
int curse(int player, int card, event_t event);
void skaabs(int player, int card, event_t event, int);
int gather_body_parts(int player, int card, int body_parts, int special);
int vanilla_pump(int player, int card, event_t event, target_definition_t *td, int power, int toughness, int keyword, int sp_keyword);	// Can be used with sorceries and with any target restrictions, but the AI can't fully understand the power/toughness modifications.  td only needs to be set if IS_CASTING(player, card, event).
int vanilla_instant_pump(int player, int card, event_t event, int allowed_controller, int preferred_controller, int power, int toughness, int keyword, int sp_keyword);	// A more restricted version of generic_pump(), usable only for instants and only when there are no restrictions on targeting except for whose creature it can target; but this lets us teach the AI about the power/toughness modifications.
int vanilla_creature_pumper(int player, int card, event_t event, int, int, int, int, int, int, int, int, int, int, int, target_definition_t *td);
int altar_basic(int player, int card, event_t event, int, int);
int can_activate_altar_basic(int player, int card, int, int);
int altar_basic_activation(int player, int card, int, int);
int altar_extended(int player, int card, event_t event, int, int, int, int, int, int, int, int, int, int, int);
int nims(int player, int card, event_t event);
int totem_armor(int player, int card, event_t event, int, int, int, int);
int lifegaining_charm(int player, int card, event_t event, int, int, int, int);
int generic_spell_with_convoke(int player, int card, event_t event);
int ravnica_manachanger(int player, int card, event_t event, int, int, int, int, int);
int evincars(int player, int card, event_t event, color_test_t color);
int liege(int player, int card, event_t event, int, int);
int champion(int player, int card, event_t event, int, int);
int monolith(int player, int card, event_t event, int);
int hidden_enchantment(int player, int card, event_t event, int type, test_definition_t *this_test, int subt);
int keyrune(int player, int card, event_t event, int, int, int, int, int, int, int, int, int, int, int, int);
int cantrip(int player, int card, int);
void al_pitchspell(int player, int card, event_t event, int, int);
int casting_al_pitchspell(int player, int card, event_t event, int, int);
int generic_licid(int player, int card, event_t event, int, int, int, int, int, int, int, int, int, int, int);
int seal(int player, int card, event_t event, target_definition_t *td, const char *prompt);
int hom_clockwork(int player, int card, event_t event, int);
int ivory_gargoyle_impl(int player, int card, event_t event, int x, int b, int u, int g, int r, int w);
int pestilence_impl(int player, int card, event_t event, int sac_at_eot_if_no_creatures, color_t color);
int shrouded_lore_impl(int player, int card, event_t event, color_t color);
int thirst_impl(int player, int card, event_t event, int x, int b, int u, int g, int r, int w);
int generic_creature_with_bestow(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white, int pow, int tou, int key, int s_key);
int creature_with_targeted_bestow(int player, int card, event_t event, target_definition_t *td, int colorless, int black, int blue, int green, int red, int white, int pow, int tou, int key, int s_key);
int new_generic_creature_with_bestow(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white, int pow, int tou, int key, int s_key);
int new_creature_with_targeted_bestow(int player, int card, event_t event, target_definition_t *td, int colorless, int black, int blue, int green, int red, int white, int pow, int tou, int key, int s_key);	// using create_a_card_type() instead of true_transform()
void generic_creature_with_devotion(int player, int card, event_t event, int dev_color1, int dev_color2, int amount);	// Colors are sleighted internally.
int lace(int player, int card, event_t event, int color_test);
int northern_southern_paladin(int player, int card, event_t event, color_t color);
int quirion_ranger_ability(int player, int card, event_t event, target_definition_t* td_bounce, const char* prompt);
void volver(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white,
			int colorless2, int black2, int blue2, int green2, int red2, int white2, int kicker1_priority, int kicker2_priority);
void volver1(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white,
			int colorless2, int black2, int blue2, int green2, int red2, int white2, int kicker1_priority, int kicker2_priority);
void uthden_creature(int player, int card, event_t event, int land_color);
int nightveil_specter_like_ability(int player, int card, event_t event, unsigned int flags, unsigned int cards_to_exile, unsigned int csvid_to_display);
void oath_of_lim_dul_lifeloss_trigger(int player, int card, int amount);
void twiddle(int player, int card, int tgtnum);	// Resolve a Twiddle-like effect.
int resolve_timetwister(int player, int card, event_t event);	// Does everything Timetwister does except kill the card at resolution.
void ai_modifier_twiddle(int player, int card, int tgtnum);	// Change ai_modifier for a Twiddle-like effect.  Should happen in EVENT_ACTIVATE or EVENT_CAST_SPELL after targetting.
void immortal_enchantment(int player, int card, event_t event);
void landwalk_disabling_card(int player, int card, event_t event, player_bits_t landwalk_disabled);
int en_kor_damage_prevention_ability(int player, int card, event_t event);
int mana_battery_generic(int player, int card, event_t event, color_t color, int colorless_cost);
int basic_landtype_killer(int player, int card, event_t event, int basic_land_type);
void saint_traft_ability(int player, int card, event_t event, int attacker_player, int attacker_card);
void holy_nimbus(int player, int card, event_t event, int cost);
int recruiting(int player, int card, int subtype, int cards_to_look);
int vow(int player, int card, event_t event, int pow, int tou, int key, int s_key);
int aot_like_spell(int player, int card, event_t event, target_definition_t *td, const char *msg, int additional_flags);
void spiny_starfish_splitting_ability(int player, int card);
int gift_ungiven_impl(int player, int card, event_t event, test_definition_t *test, int must_target_opponent);
void activated_abilities_disabler_enters_bf(int player, int card, int action);
int activated_abilities_disabler(int player, int card, event_t event, int action);
int soul_foundry_impl(int player, int card, event_t event);
void true_phyrexian_negator(int player, int card, event_t event);
int buddy_creature(int player, int card, event_t event, subtype_t type, int cless);
int nemesis_freespell(int player, int card, int event);
int sliver_with_shared_shade_ability(int player, int card, event_t event, int pow, int tou, int key, int s_key);

	// General Card Type Functions
int planeswalker(int, int, event_t, int);
void choose_who_attack(int player, int card);
int check_for_alternate_identities(int player, int card); //AKA Planeswalker legend rule

int vehicle(int player, int card, event_t event, int crew);

int global_enchantment(int player, int card, event_t event);

		// Auras
void disabling_aura_ai(int player, int card, event_t event);
int this_effect_doesnt_remove_this(int player, int card, event_t event);
int aura(int player, int card, event_t event, target_definition_t *td, const char* prompt);
int aura_literal_prompt(int player, int card, event_t event, target_definition_t *td, const char* prompt);
int aura_pref_controller(int player, int card, event_t event, int pref_controller, const char* prompt); // like aura() but with preffered controller for AI very common and less typing
// Backward compatibility for auras; prefer aura() with mix-ins
int generic_aura(int player, int card, event_t event, int pref_controller, int power, int toughness, int abilities, int sp_abilities, int subtype, int color, int forbid);
int targeted_aura(int player, int card, event_t event, target_definition_t* td, const char* prompt);	// An aura that does absolutely nothing itself.
int targeted_aura_custom_prompt(int player, int card, event_t event, target_definition_t* td, const char* prompt);
int disabling_targeted_aura(int player, int card, event_t event, target_definition_t* td, const char* prompt, int mode);
int vanilla_aura(int player, int card, event_t event, int pref_controller);	// An aura with enchant creature that does absolutely nothing itself.
int disabling_aura(int player, int card, int event);	// A frontend to vanilla_aura() with AI settings for Pacifism-like auras.
//
int enchant_player(int player, int card, event_t event, target_definition_t *td);
int generic_animating_aura(int player, int card, event_t event, target_definition_t *td, const char *prompt, int pow, int tou, int key, int s_key);
int generic_animating_aura_custom_prompt(int player, int card, event_t event, target_definition_t *td, const char *prompt, int pow, int tou, int key, int s_key);
int generic_animating_aura_with_added_subtype(int player, int card, event_t event, target_definition_t *td, const char *prompt, int pow, int tou, int key, int s_key, subtype_t subtype);
int attach_aura_to_target(int aura_player, int aura_card, event_t event, int t_player, int t_card);
int enchanted_land_is_basic_land_type(int player, int card, event_t event, subtype_t subtype, int hackable, target_definition_t *td /*optional*/);
int generic_stealing_aura(int player, int card, event_t event, target_definition_t *td, const char *prompt);
int aura_with_variable_pt_boost_depending_on_condition(int player, int card, event_t event, target_definition_t *td, test_definition_t *this_test, int pow, int tou, int pow2, int tou2);
void cannot_be_enchanted_granted(int granting_player, int granting_card, event_t event, int t_player, int t_card);

		// Equipment
int vanilla_equipment(int player, int card, event_t event, int equip_cost, int p_plus, int t_plus, int k_plus, int k_special);
int basic_equipment(int, int, event_t, int);
int living_weapon(int player, int card, event_t event, int);
void equip_target_creature(int equipment_controller, int equipment_card, int t_player, int t_card);
int altar_equipment(int player, int card, event_t event, int, int, int, int);
void unattach(int, int);
int resolve_activation_basic_equipment(int player, int card);
int resolve_activation_equipment(int player, int card, target_definition_t *td);
int activate_basic_equipment(int player, int card, int equip_cost);

		//Mix-ins for Auras & Equipment
void attached_gets_pt(int player, int card, event_t event, int power, int toughness);
void attached_set_pt(int player, int card, event_t event, int power, int toughness);
void attached_gets_kw(int player, int card, event_t event, keyword_t keyword, sp_keyword_t sp_keyword);
void attached_gets_sp_kw2(int player, int card, event_t event, sp_keyword2_t sp_keyword2);
void disable_attached(int player, int card, event_t event, int disabling_mode);
void attached_is_additional_subtype(int player, int card, event_t event, subtype_t subtype);
void attached_is_forced_subtype(int player, int card, event_t event, subtype_t subtype);
void attached_is_additional_color(int player, int card, event_t event, color_test_t color);
void attached_is_forced_color(int player, int card, event_t event, color_test_t color);
void pump_attached(int player, int card, event_t event, pump_ability_t *ability_mod);
int attached_creature_gains_sacrifice_when_becomes_target(int player, int card, event_t event);	// "(Creature this effect is attached to) gains 'When this creature becomes the target of a spell or ability, sacrifice it.'"
void aura_ability_for_color(int player, int card, event_t event, int, int, int, int, int);
void when_enchanted_permanent_dies_return_aura_to_hand(int player, int card, event_t event);
int enchanted_land_has_T_add_n_mana_of_any_one_color(int player, int card, event_t event, int amt);

		// DFC
void double_faced_card(int player, int card, event_t event);
int mdfc_front(int player, int card, event_t event);
int mdfc_front_conditional(int player, int card, event_t event, int can_play_front);
int mdfc_front_suppress_charging_mana(int player, int card, event_t event);
int mdfc_back(int player, int card, event_t event);
void transform(int player, int card);
void true_transform(int player, int card);
void true_transform_to_csvid(int player, int card, int csvid);
void put_into_play_transformed(int player, int card);
void exile_and_return_to_bf_transformed(int player, int card);
void turn_face_down(int player, int card);	// Beware, this only works for cards that originally had morph, cards with an ixidron_legacy attached, and cards that call can_exist_while_face_down().
int morph(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white);
int casting_permanent_with_morph(int player, int card, event_t event);
int can_exist_while_face_down(int player, int card, event_t event);	// A card without morph that has a turn-self-face-down ability.
void flip_card(int player, int card);
void check_for_turned_face_up_card_interactions(int player, int card, int new_identity);
int dfc_front_to_back(int csvid);
int dfc_back_to_front(int csvid);

		// Split Cards
int split_cards_id_table(int csvid, int half_played);
inline int is_split_card(int csvid) { return split_cards_id_table(csvid, 1) > -1; }
int generic_split_card(int player, int card, event_t event, int id_first_half, int can_play_first_half, int priority_first_half,
						int id_second_half, int can_play_second_half, int priority_second_half);
int split_card_with_fuse(int player, int card, event_t event, int id_first_half, int can_play_first_half, int priority_first_half,
						int id_second_half, int can_play_second_half, int priority_second_half);
int hybrid_split_card(int player, int card, event_t event, int card_id_first_half, int can_play_first_half, int priority_first_half,
						int id_second_half, int can_play_second_half, int priority_second_half);

		// Mana Producers
int fetchland(int player, int card, event_t event, subtype_t subtype1, subtype_t subtype2, int lifecost);
int generic_painland(int player, int card, event_t event);
int card_generic_boltland(int, int, event_t);
int m10_lands(int player, int card, event_t event, int, int);
int karoo(int player, int card, event_t event, int color1, int color2, int ai_card);
int recycling_land(int player, int card, event_t event, int, int, int, int, int, int, int);
void lorwyn_need_subtype_land(int player, int card, event_t event, subtype_t subtype);
int card_filter_land(int player, int card, event_t event, int, int, int, int, const char * str);
int enable_flash_land(int player, int card, event_t event, int x, int b, int u, int g, int r, int w, int required_type, int illegal_type, const char* prompt, int literal);
int wild_growth_aura(int player, int card, event_t event, int subtype, color_t color, int amount);	// An enchant land that produces a specific amount of color of mana when enchanted land is tapped for mana.
int wild_growth_aura_all_one_color(int player, int card, event_t event, int subtype, color_test_t available, int num_mana);	// As wild_growth_aura(), but produces num_mana of any one color set in available.
int wild_growth_aura_any_combination_of_colors(int player, int card, event_t event, int subtype, color_test_t available, int num_mana);	// As wild_growth_aura(), but produces num_mana of any combination of colors set in available.
int mana_producing_creature(int player, int card, event_t event, int reluctance_to_fight, color_t color, int amount);	// A generic creature that taps to produce mana, all of a single constant color.  If reluctance_to_fight is nonzero, it will tend not to attack or block if its controller controls few lands of matching color.  Higher numbers are more reluctant; Llanowar Elves and Birds of Paradise use 24.
int mana_producing_creature_multi(int player, int card, event_t event, int reluctance_to_fight, int colorless, int black, int blue, int green, int red, int white);	// As mana_producing_creature(), but produces multiple colors.  reluctance_to_fight goes by total number of lands.
int mana_producing_creature_all_one_color(int player, int card, event_t event, int reluctance_to_fight, color_test_t available, int num_mana);	// As mana_producing_creature(), but produces num_mana all of a single color in available.  reluctance_to_fight goes by total number of lands.
int two_mana_land(int player, int card, event_t event, color_t color1, color_t color2);
int sac_land(int player, int card, event_t event, int base_color, int color1, int color2);
int sac_land_tapped(int player, int card, event_t event, int base_color, int color1, int color2);
int artifact_mana_all_one_color(int player, int card, event_t event, int amount, int sac);	// A generic artifact that taps to produce mana of its mana_color.  If sac is nonzero, then sacrifices itself when activated.
int artifact_mana_all_different_colors(int player, int card, event_t event, int amount, int sac);	//As artifact_mana_all_one_color(), but must produce all different colors; only relevant if num_mana > 1

	// Copying & Shapeshifting
int shapeshift_target(int src_player, int src_card, int t_player, int t_card, int turn_into_player, int turn_into_card, int mode);	// Shapeshifts a single permanent.  mode is a shapeshift_t.
void shapeshift_all(int src_player, int src_card, int t_player, test_definition_t* test, int turn_into_player, int turn_into_card, int mode);	// Shapeshifts all cards matching test and controlled by t_player (or ANYBODY).
void cloning(int player, int card, int t_player, int t_card);	// Should be called only before entering or as enters the battlefield
void cloning_and_verify_legend(int player, int card, int t_player, int t_card);	// Should be called if changing types after already being in play.
void cloning_card(int player, int card, event_t event);
void enters_the_battlefield_as_copy_of(int player, int card, event_t event, int t_player, int t_card);	// t_player and t_card only need to be initialized during EVENT_RESOLVE_SPELL.
int enters_the_battlefield_as_copy_of_any(int player, int card, event_t event, target_definition_t* td, const char* prompt);	// As enters_the_battlefield_as_copy_of(), but prompts for a target.  Returns nonzero if copies.  td only needs to be initialized during EVENT_RESOLVE_SPELL.
int enters_the_battlefield_as_copy_of_any_creature(int player, int card, event_t event);	// Common case of enters_the_battlefield_as_copy_of_any().
int real_shapeshift_target(int src_player, int src_card, int t_player, int t_card, int turn_into_player, int turn_into_card, int mode);
int gain_control_until_eot_haste(int player, int card, int t_player, int t_card);

		// Vanguard et al.
int vanguard_card(int player, int card, event_t event, int, int, int);
int get_new_plane(int);
void planeswalk_to(int player, int, int);

/* Tokens */
void default_token_definition(int player, int card, int csvid, token_generation_t *token);
void copy_token_definition(int player, int card, token_generation_t* token, int t_player, int t_card);	// Create a token definition that's a copy of (t_player,t_card).
int copy_token_characteristics_for_clone(int player, int card, int t_player, int t_card);
int token_characteristic_setting_effects(int player, int card, event_t event, int t_player, int t_card);	// Just like generic_token(), but supports storing the values on an effect card to set them on a different permanent.  The idea is that changing a permanent to temporarily be a copy of a token shouldn't have to overwrite all of its targets.
int generic_token(int player, int card, event_t event);
void convert_to_token(int, int);
void generate_token(token_generation_t *token);
int generate_token_by_id(int player, int card, int csvid);
int generate_reserved_token_by_id(int player, int csvid);	// Just like generate_token_by_id(), but returns the added token.  Only safe for non-cards, e.g. rules engine, deadbox, emblems, CARD_ID_SPECIAL_EFFECT.
void generate_tokens_by_id(int player, int card, int csvid, int howmany);
void copy_token(int player, int card, int, int);
void copy_all_tokens(int player, int card, int type, test_definition_t *test);
void copy_all_tokens_both_players(int player, int card, int type, test_definition_t *test);
void generate_custom_token_from_subtype(int player, int card, int subtype, int color, int pow, int tou, int amount);
void make_servo(int player, int card, int amount);

/* Counters */
extern int counters_added;	// for XTRIGGER_1_1_COUNTERS & EVENT_COUNTERS
extern int counters_added_type;	// for EVENT_COUNTERS
extern int hack_silent_counters;	// If greater than 0, don't play sound effects when adding counters - intended for non-game counters stored as counters, as on Rules Engine and Deadbox.  Be sure to reset it afterward.
void add_counters(int player, int card, int t_player, int t_card, counter_t type, int num);	// num must be > 0, or no effect
void add_counters_as_cost(int player, int card, counter_t type, int num);	// unaffected by doubling effects; num may be positive or negative
void add_counters_predoubled(int player, int card, int t_player, int t_card, counter_t type, int num);	// num must be > 0, or no effect.  Assumes caller has already called get_updated_counters_number().  This still accounts for putting counters on Melira's Keepers, but not onto effect cards.  Do not call for the latter.
counter_t choose_existing_counter_type(int who_chooses, int src_player, int src_card, int t_player, int t_card, cect_t mode, int smallcard_player, int smallcard_card);	// Returns COUNTER_invalid if cancelled, or if there are no counters.
void copy_counters(int player, int card, int t_player, int t_card, int src_player, int src_card, int raw);	// For each counter on {src_player, src_card}, add one of that type to {t_player, t_card}.  If raw is set, add the exact amount (even for Melira's Keepers or Melira, Sylvok Outcast, or if Doubling Season etc. are present).
int count_counters(int player, int card, counter_t type);	// use -1 to get total count
int count_counters_no_parent(int player, int card, counter_t type);	// Just like count_counters(), but if called for an activation_card, return the counters that were on th parent card as it was activated, not how many are on it now.
int count_counters_by_counter_and_card_type(int player, counter_t counter_type, type_t card_type);	// May use ANYBODY for player and/or -1 for counter_type to indicate any player's cards or any kind of counter.  Returns a total count.
void enters_the_battlefield_with_counters(int player, int card, event_t event, counter_t type, int number);
void enters_the_battlefield_with_counters_fn(int player, int card, event_t event, counter_t type, int (*fn)(int player, int card));	// evaluates fn(player, card) only as #/counters needs to be determined, not before
int get_counter_type_by_id(int id);
int get_updated_counters_number(int player, int card, counter_t type, int number);
int has_any_counters(int player, counter_t counter_type, type_t type);	// May use ANYBODY for player and/or -1 for counter_type to indicate any player's cards or any kind of counter.  Stops looking after the first match.
void increment_all_counters(int src_player, int src_card, int t_player, int t_card);	// For each kind of counter on {t_player, t_card}, src_player puts another counter of that kind on it.
void move_counters(int player, int card, int t_player, int t_card, int src_player, int src_card, counter_t counter_type, int number);	// Moves number of counter_type from {src_player, src_card} to {t_player, t_card}.  Moves all counters of all types if counter_type is -1; moves all of counter_type if number is -1.
void remove_all_counters(int player, int card, int t_player, int t_card, counter_t type);	// use -1 to remove all of all types
void remove_counters(int player, int card, int t_player, int t_card, counter_t type, int num);	// num must be > 0, or no effect
void poison(int player, int number_of_counters);
void raw_set_poison(int player, uint8_t new_number_of_counters);	// avoid
void add_experience(int player, int number_of_counters);
void raw_set_experience(int player, uint8_t new_number_of_counters);	// avoid
void add_energy(int player, int number_of_counters);
void remove_energy(int player, int number_of_counters);
int can_have_counters_placed_on_it(int player, int card);
void add_spore_counters(int player, int card, event_t event);
int count_player_counters(int player, player_counter_names_t type);
void add_player_counters(int player, player_counter_names_t, int amount);
void remove_player_counters(int player, player_counter_names_t, int amount);


static inline void add_counter(int player, int card, int t_player, int t_card, counter_t type)	{ add_counters(player, card, t_player, t_card, type, 1); }
static inline void remove_counter(int player, int card, int t_player, int t_card, counter_t type)	{ remove_counters(player, card, t_player, t_card, type, 1); }
static inline void add_1_1_counter(int player, int card, int t_player, int t_card)				{ add_counters(player, card, t_player, t_card, COUNTER_P1_P1, 1); }
static inline void add_1_1_counters(int player, int card, int t_player, int t_card, int num)		{ add_counters(player, card, t_player, t_card, COUNTER_P1_P1, num); }
static inline void remove_1_1_counter(int player, int card, int t_player, int t_card)				{ remove_counters(player, card, t_player, t_card, COUNTER_P1_P1, 1); }
static inline void remove_1_1_counters(int player, int card, int t_player, int t_card, int num)	{ remove_counters(player, card, t_player, t_card, COUNTER_P1_P1, num); }
static inline void add_minus1_minus1_counters(int player, int card, int t_player, int t_card, int num)	{ add_counters(player, card, t_player, t_card, COUNTER_M1_M1, num); }
static inline int count_1_1_counters(int player, int card)				{ return count_counters(player, card, COUNTER_P1_P1); }
static inline int count_minus1_minus1_counters(int player, int card)	{ return count_counters(player, card, COUNTER_M1_M1); }

/* Create, Modify, & Move Cards */
	// Modify data
void set_special_infos(int player, int card, int);
void add_state(int player, int card, int);
void remove_state(int player, int card, int);
void state_untargettable(int player, int card, int);
void add_status(int player, int card, int);
void remove_status(int player, int card, int);
void make_all_untargettable(void);
void remove_untargettable_from_all(void);
void set_special_flags(int player, int card, int);
void remove_special_flags(int player, int card, int);
void set_special_flags2(int player, int card, int);
void remove_special_flags2(int player, int card, int);
void set_special_flags3(int player, int card, int);
void remove_special_flags3(int player, int card, int);
void give_haste(int player, int card);
void remove_summoning_sickness(int player, int card );
int set_inst_info(card_instance_t* inst, int cid, uint32_t data, uint16_t data2);
inst_info_t inst_info(card_instance_t* inst, int cid);
int increment_data(card_instance_t* inst, int cid);
int increment_data2(card_instance_t* inst, int cid);
void clear_info(card_instance_t* inst, int cid);
int store_iid(card_instance_t* inst, int16_t generating_id, int16_t stored_iid);
void clear_stored_iids(card_instance_t* inst, int16_t generating_id);
void new_timestamp(int player, int card);	// Resets {player,card}'s timestamp to now.
void store_num_colors_paid_in_info_slot(int player, int card, event_t event);	// Sets {player,card}->info_slot to the number of different colors of mana paid to cast during EVENT_CAST_SPELL.  Must have the Modifies Casting Cost bit set.
void store_num_colors_paid_in_eot_toughness0(int player, int card, event_t event);
void add_flag_to_special_effect(int player, int card, int flag);

	// Library & GY manipulation
int put_top_card_of_deck_to_bottom(int player);	// Moves the card on top of player's library to the bottom, and returns its internal_card_id (or -1 if library is empty).  Equivalent to put_card_in_deck_to_bottom(player, 0).
int put_card_in_deck_to_bottom(int player, int position);	// Moves the card at deck_ptr[player][position] to the bottom of his library, and returns its internal_card_id (or -1 if position is higher than the number of cards in the library).
void obliterate_top_card_of_grave(int);
void mill(int target_player, int amount);
void special_mill(int player, int card, int csvid, int target, int amount);
int rfg_top_card_of_deck(int player);	// Exile the top card of player's library.
int generic_wish(int, int, event_t, int, int);
void generic_wish_effect(int player, int card, test_definition_t *test, int ai_card);
void obliterate_card(int player, int card);
void obliterate_card_and_recycle(int player, int card);	// Obliterates card and immediately marks its slot as suitable for recycling.  Dangerous.  Should only be used if he card has never been visible to other cards and add_card_to_hand() has not been called again after this card was created.
void rearrange_top_x(int t_player, int who_chooses, int number);
void rearrange_bottom_x(int t_player, int who_chooses, int number);
int rfg_card_in_hand(int player, int card);	// Exile an arbitrary player/card.  Works for cards on the stack, in play, or oublietted, not just in hand, despite the name.
int rfg_card_in_deck(int player, int pos);	// Exile the card at position pos in player's library.
int rfg_card_from_grave(int player, int position);	// Exile the card at position grave_id in player's graveyard.
int rfg_whole_library(int player);	// Exile player's entire library.
int rfg_whole_graveyard(int player);	// Exile player's entire graveyard.
void rfg_top_n_cards_of_deck(int player, int number);	// Exile the top number cards of player's library.
int add_card_to_rfg(int player, int iid);	// Add a card with internal_card_id iid to player's exile zone.  Does not remove it from anywhere else first.  Returns its position in rfg_ptr[player].
int add_csvid_to_rfg(int player, int csvid);	// As add_card_to_rfg(), but converts the csvid to an iid first.
int remove_card_from_rfg(int player, int csvid);	// Obliterates the highest-positioned card in player's exile zone with csvid.  Returns 1 if not found, else 0.
void remove_card_from_rfg_by_position(int player, int count);	// Obliterates the card at position count in player's exile zone.
int obliterate_top_card_of_deck(int player);	// Remove the top card of player's library, without putting it anywhere else
void obliterate_top_n_cards_of_deck(int player, int number);	// Remove the top number cards of player's library, without putting them anywhere else
static inline void obliterate_card_in_grave(int player, int position){remove_card_from_grave(player, position);}	// The primary function the exe uses to remove a card from a player's graveyard.  Does not put the card anywhere else.
int from_graveyard_to_deck(int player, int, int);
void reshuffle_all_into_deck(int player, int);
void put_on_bottom_of_deck(int player, int card);
int rfg_target_permanent(int player, int card);
void put_top_x_on_bottom(int player, int t_player, int remaining);
void put_top_x_on_bottom_in_random_order(int player, int amount);
int reshuffle_hand_into_deck(int player, int);
int reshuffle_grave_into_deck(int player, int);
void remove_id_from_grave(int player, int csvid, remove_id_from_grave_t mode);
void shuffle(int player);
int raw_put_iid_on_top_of_graveyard(int player, int iid);	// Put a newly-created card with internal_card_id iid on top of player's graveyard and return its position.  Should only be used to replace cards temporarily removed as an implementation detail - doesn't run any "whenever a card is put into a graveyard" triggers.
void put_iid_under_the_first_x_cards_of_library(int player, int iid, int pos);
void put_permanent_under_the_first_x_card_of_its_owners_library(int player, int card, int pos);
void from_exile_to_graveyard(int player, int position_in_exile);	// Moves a card from a player's exile zone to his graveyard.
void from_grave_to_hand(int player, int grave_position, int unused);
int from_grave_to_hand_multiple(int player, test_definition_t* test);	// Returns all cards matching test in player's graveyard to his hand.  Returns the number of matching cards.
void from_grave_to_hand_triggers(int player, int card_added);	// Runs triggers specifically looking for a card moving from graveyard to hand, like Golgari Brownscale.  Avoid calling directly; use from_grave_to_hand(), from_grave_to_hand_multiple(), or new_global_tutor() instead.
int exile_from_owners_graveyard(int player, int card);	// Given a (player,card) pair of a card that has left the battlefield, searches its owner's graveyard for the underlying card.  If found, exile it and return nonzero.

	// Draw
int draw_some_cards_if_you_want(int player, int card, int who_draws, int howmany);
int draw_up_to_n_cards(int player, int maximum);
int draw_cards(int player, int amount);

/* Mana */
int has_mana_multi(int player, int colorless, int black, int blue, int green, int red, int white);
int has_mana_multi_a(int player, int colorless_or_artifact, int black, int blue, int green, int red, int white);
int charge_mana_from_id_with_cost_mod(int player/*to_charge*/, int card/*to_charge_for - optional; set to -1 to omit*/, event_t event, int csvid, int cost_mod);
int charge_mana_from_id(int player_to_charge, int card_to_charge_for/*optional; set to -1 to omit*/, event_t event, int csvid);
int charge_mana_multi(int player, int colorless, int black, int blue, int green, int red, int white);
int charge_mana_multi_a(int player, int colorless, int black, int blue, int green, int red, int white, int artifact);
// These variants should be called instead of charge_mana()/charge_mana_multi() during EVENT_RESOLVE_TRIGGER, EVENT_RESOLVE_SPELL, and RESOLVE_ACTIVATION, so the prompt is correct.
int charge_mana_while_resolving(int player, int card, event_t event, int charged_player, color_t color, int amount);
int charge_mana_while_resolving_csvid(int csvid, event_t event, int charged_player, color_t color, int amount);
int charge_mana_multi_while_resolving(int player, int card, event_t event, int charged_player, int colorless, int black, int blue, int green, int red, int white);
int charge_mana_multi_while_resolving_csvid(int csvid, event_t event, int charged_player, int colorless, int black, int blue, int green, int red, int white);
int charge_mana_hybrid_while_resolving(int player, int card, event_t event, int amt_colored, color_t first_color, color_t second_color, int amt_colorless);
int charge_mana_for_activated_ability_while_resolving(int player, int card, event_t event, int colorless, int black, int blue, int green, int red, int white);	// An unusual case - the card is worded to be an activated, not a triggered ability, but we're charging for it during resolution.
int charge_spell_cost(card_data_t* cd, int player, int card);
int paying_mana(void);
int mana_producer(int, int, event_t);
int mana_producer_fixed(int, int, event_t, int);
int mana_producer_tapped(int, int, event_t);
int plain_mana_producer(int, int, event_t);
int plain_mana_producer_tapped(int, int, event_t);
int count_free_mana(int player, int);
int has_mana_for_activated_ability(int player, int card, int cless, int black, int blue, int green, int red, int white);
int charge_mana_for_activated_ability(int player, int card, int cless, int black, int blue, int green, int red, int white);
void declare_mana_available_maybe_hex(int player, color_test_t colors, int amount);	// Forwards to either declare_mana_available() or declare_mana_available_hex(), depending on whether more than one bit is set in colors.  declare_mana_available() is always preferable to declare_mana_available_hex(), which has limited slots and is much slower in has_mana(), charge_mana(), etc.  Calling declare_mana_available() directly instead of this is preferable too when the combination of colors is known.
void declare_mana_available_any_combination_of_colors(int player, color_test_t available, int amount);
int choose_mana_all_one_color(int player, color_test_t available, int num_mana, const char* prompt, color_test_t default_color);
int multimana_producer_per_type_count(int player, int card, event_t event, int sel_type, int clr); // urza_saga.c

int you_may_spend_mana_as_though_it_were_mana_of_any_color_to_play_spell(int player, int card, event_t event, int type, test_definition_t *test);

void null_casting_cost(int player, int card);
void infinite_casting_cost(void);

	// Hybrid
int hybrid(int player, int card, event_t event);
int has_mana_hybrid(int player, int, int, int, int);
int charge_mana_hybrid(int player, int card, int, int, int, int);
int get_number_of_hybrid_mana(int player, int card, int, int);
int get_colors_for_hybrid(int player, int card, int, int);
int hybrid_casting(int player, int card, int);
int modify_cost_for_hybrid_spells(int player, int card, event_t event, int);
int can_cast_reaper_king(int player, int card, event_t event);
int casting_reaper_king(int player, int card, event_t event);
int get_color_for_monocolored_hybrid(int player, int card);
int get_number_of_monocolored_hybrid_mana(int player, int card, int);
int has_mana_for_monocolor_hybrid(int player, int, int, int);
int charge_mana_for_monocolor_hybrid(int player, int card, int, int, int);
int is_monocolor_hybrid(card_ptr_t* cp);
int is_normal_hybrid(card_ptr_t* cp);
int is_mixed_hybrid(card_ptr_t* cp);

	// Snow
int has_snow_mana(int player, int, int);
int charge_snow_mana(int player, int card, int, int);

	// Phyrexian
int has_phyrexian_mana(int player, int cless, int black, int blue, int green, int red, int white, int clred_artifact);
int charge_phyrexian_mana(int player, int card, event_t event, int cless, int black, int blue, int green, int red, int white, int clred_artifact);
int has_phyrexian_mana_for_activated_ability(int player, int card, int cless, int black, int blue, int green, int red, int white);
int charge_phyrexian_mana_for_activated_ability(int player, int card, int cless, int black, int blue, int green, int red, int white);
int phyrexian_casting_costs(int player, int card, event_t event, int cless, int black, int blue, int green, int red, int white, int clred_artifact );

	// Colorless
int charge_generic_mana_with_colorless_only(int player, int amount_of_generic, int amount_of_colorless_only);
int player_has_generic_and_colorless_available(int player, int generic_needed, int colorless_needed);

int is_mana_producer_land(int player, int card);
int get_updated_casting_cost(int player, int card, int iid, event_t event, int cless);	// exactly one of card and iid must be >= 0.  Player must always be valid.
int true_get_updated_casting_cost(int player, int card, int iid, event_t event, int cless);
extern color_test_t chosen_colors;	// Color or colors activately chosen to tap for.  Won't be set if the color is overridden by e.g. Contamination.  Only set for some of the functions in produce_mana.c; inspect them before inspecting this.
void produce_mana_multi(int player, int, int, int, int, int, int);
void produce_mana_tapped(int player, int card, color_t color, int amount);	// Produces the specified color/amount of mana (modified by Contamination if the card is a land) and taps card.  Only produces mana if card is < 0, though it'll still set tapped_for_mana_color, so you probably don't want to do this.
void produce_mana_tapped2(int player, int card, color_t color1, int amount1, color_t color2, int amount2);	// As produce_mana_tapped(), but for two colors of mana.
void produce_mana_tapped_multi(int player, int card, int colorless, int black, int blue, int green, int red, int white);	// As produce_mana_tapped, but for arbitrary amounts of colored/unrestricted-colorless mana.
int produce_mana_tapped_all_one_color(int player, int card, color_test_t available, int num_mana);	// As produce_mana_tapped(), but num_mana all of the same color (chosen from those set in available).  Cancellable.
int produce_mana_tapped_all_one_color_with_default(int player, int card, color_test_t available, int num_mana, color_test_t default_color);	// As produce_mana_tapped_all_one_color(), but if no specific color is needed and default_color is produceable, produce that.  Cancellable.
int produce_mana_all_one_color(int player, color_test_t available, int num_mana);	// As produce_mana_tapped_x_all_one_color(), but doesn't tap card, account for Contamination, or set tapped_for_mana_color.  Cancellable.
int produce_mana_tapped_any_combination_of_colors(int player, int card, color_test_t available, int num_mana, const char* prompt);	// As produce_mana_tapped(), but num_mana of any combination of the colors set in available.  If prompt is NULL, one will be constructed on-the-fly for each choose_a_color dialog, showing amount of mana left and colors chosen so far.  Cancellable.
int produce_mana_any_combination_of_colors(int player, color_test_t available, int num_mana, const char* prompt);	// As produce_mana_tapped_any_combination_of_colors(), but doesn't tap card, account for Contamination, or set tapped_for_mana_color.  Cancellable.
int produce_mana_tapped_all_different_colors(int player, int card, color_test_t available, int num_mana, const char* prompt);
void produce_mana_tapped_impl(int player, int card, color_t color, int amount, int mca, int contaminate);	// no_mca as in no mana_colors_added[], to avoid asking to use mca's if a choice has already been made
void produce_mana_tapped2_impl(int player, int card, color_t color1, int amount1, color_t color2, int amount2, int mca);
void produce_mana_tapped_multi_impl(int player, int card, int colorless, int black, int blue, int green, int red, int white, int mca);
int produce_mana_tapped_all_one_color_impl(int player, int card, color_test_t available, int num_mana, int mca);
int produce_mana_tapped_all_one_color_with_default_impl(int player, int card, color_test_t available, int num_mana, color_test_t default_color, int mca, int contaminate);
int produce_mana_tapped_any_combination_of_colors_impl(int player, int card, color_test_t available, int num_mana, const char* prompt, int mca);	// As produce_mana_tapped(), but num_mana of any combination of the colors set in available.  If prompt is NULL, one will be constructed on-the-fly for each choose_a_color dialog, showing amount of mana left and colors chosen so far.  Cancellable.
int produce_mana_all_one_color(int player, color_test_t available, int num_mana);	// As produce_mana_tapped_x_all_one_color(), but doesn't tap card, account for Contamination, or set tapped_for_mana_color.  Cancellable.
int produce_mana_tapped_any_combination_of_colors(int player, int card, color_test_t available, int num_mana, const char* prompt);	// As produce_mana_tapped(), but num_mana of any combination of the colors set in available.  If prompt is NULL, one will be constructed on-the-fly for each choose_a_color dialog, showing amount of mana left and colors chosen so far.  Cancellable.
void produce_mana_of_any_type_tapped_for(int player, int card, int amount);	// Produces amount of mana in any combination of the types put into tapped_for_mana_color/tapped_for_mana[].  This is the back-end function of Mana Flare and similar effects.
void produce_mana_when_subtype_is_tapped(int allowed_player, event_t event, int type, int subtype, color_t color, int amount);	// Produces amount of color mana when allowed_player taps a card of type and subtype for mana.  allowed_player may be 2 to work for both players; as usual, subtype may be 0 or -1 to ignore subtype.  This is the back-end function of High Tide and similar effects.
int has_mana_to_cast_iid(int player, event_t event, int iid);	// prefer this one to has_mana_to_cast_id() if you already have an internal_card_id
int has_mana_to_cast_id(int player, event_t event, int csvid);
void produce_mana_from_colors(int player, int card, int);
int charge_mana_for_double_x(int player, int color);	// Charges XX of color.  Returns total mana spent, not what X is.
int charge_mana_for_multi_x(int player, int color, int num_x);	// A generalization of charge_mana_for_double_x().  num_x==2 => charge XX.  num_x==3 => charge XXX.  etc.  Returns total mana spent, not what X is.
void multi_x_spell(int player, int card, event_t event, int num_x);
int charge_changed_mana(int player, int card, int, int, int, int, int);

	// Convoke
int has_convoked_mana(int player, int card, int, int, int);
int has_convoked_mana_extended(int player, int card, event_t event, int cless, int black, int blue, int green, int red, int white);
int has_convoked_mana_extended_generic(int player, int card, event_t event, int cless, int black, int blue, int green, int red, int white, int cmc_modifier);
int charge_convoked_mana(int player, int card, int, int, int);
int charge_convoked_mana_extended(int player, int card, event_t event, int cless, int black, int blue, int green, int red, int white);
int charge_convoked_mana_extended_generic(int player, int card, event_t event, int cless, int black, int blue, int green, int red, int white, int check_for_cc_modifier);
int cast_spell_with_convoke(int player, int card, event_t event);

/* Pregame & Rules Engine */
int get_setting(int);
void read_settings(void);
void set_opponent_deck(int);
void shuffle_vanguard(int, int);
void challenge_mode_upkeep(int);
int get_challenge_round(void);
int is_unlocked(int, int, event_t, int);
void apply_challenge_vanguard(void);
void set_challenge_round(void);
void apply_challenge_onslaught(void);
int is_valid_card(int csvid);
int get_challenge2(void);
int get_challenge3(void);
int get_challenge4(void);
int get_momir(void);
void set_challenge_round_to_0(void);
void recalculate_rules_engine_and_deadbox(void);
int get_deadbox_card(int player);
void update_rules_engine(int);
void set_starting_life_total(int player, int);
int get_starting_life_total(int player);
int get_rules_engine_infos(int player);
void after_load_game(void);
int check_card_for_rules_engine(int);
int create_random_test_deck(int player, int card, int, int, int, int);
int limit_allowed_in_deck(int csvid);
// booster pack/starter deck creation
int is_valid_pack(expansion_t expansion, int booster);	// Returns nonzero if we can create a starter deck (if booster == 0) or booster pack (otherwise) from expansion.  Edit this to allow a set to be selected for make_pack(), but be sure to run test_packs() to see if there's enough cards for each of its slots after.
int pack_size(expansion_t expansion, int booster);	// Returns the maximum number of cards in a starter deck (if booster == 0) or booster pack (otherwise) from expansion.
int make_pack(expansion_t expansion, int booster, csvid_t* out_csvids);	// Makes a pack from expansion - a starter/tournament deck if booster is 0, else a booster pack.  out_csvids must be a pointer to an array of at least pack_size(expansion, booster) ints.  Returns the number of csvids stored.  Runs internal tests if out_csvids == NULL.
int test_packs(int run_time_test);	// Run internal tests on all pack definitions.  If run_time_test is > 0, benchmarks making that many of each kind of valid pack.  Also useful for ensuring each branch of conditional pack defs has (likely) been run.
typedef enum
{
	PACK_0				= 0,
	PACK_ALLOW_BOOSTER	= 1<<0,
	PACK_ALLOW_STARTER	= 1<<1,
	PACK_ALLOW_CANCEL	= 1<<2,
} pack_flags_t;
int choose_packs(int num_packs, pack_flags_t flags, expansion_t* expansions, int* is_booster);	// Pick num_packs booster packs or starter decks.  expansions must be an array at least num_packs long; so must is_booster if non-NULL.  Returns 0 on cancel.
void announce_expansion_choice(int player, int card, expansion_t expansion);
// End

/* Event & Trigger Dispatch */
int dispatch_event_with_initial_event_result(int new_affected_card_controller, int new_affected_card, event_t event, int initial_event_result);	// dispatch_event() forces the initial value of event_result to 0; this lets you set it arbitrarily.
int dispatch_event_with_attacker(int new_affected_card_controller, int new_affected_card, event_t event, int new_attacking_card_controller, int new_attacking_card);	// dispatch_event() forces attacking_card_controller to 1-player and attacking_card to -1; this lets you set them explicitly.  Returns the value of event_result as set by the cards' functions (before restoring event_result's previous value).
int dispatch_event_with_attacker_and_initial_event_result(int new_affected_card_controller, int new_affected_card, event_t event, int new_attacking_card_controller, int new_attacking_card, int initial_event_result);	// as dispatch_event_with_attacker(), but initialize event_result to initial_event_result instead of 0.
int dispatch_event_with_attacker_to_one_card(int new_affected_card_controller, int new_affected_card, event_t event, int new_attacking_card_controller, int new_attacking_card);	// Identical to dispatch_event_with_attacker(), but only sends the event to (new_affeced_card_controller,new_affected_card).  Differs from a bare call_card_function() in that it preserves affected_card_controller, affected_card, trigger_condition, event_result, etc.  Returns the value of event_result as set by the card function (before restoring event_result's previous value).
int dispatch_event_arbitrary_to_one_card(int player, int card, event_t event, int new_affected_card_controller, int new_affected_card, int new_attacking_card_controller, int new_attacking_card);	// Identical to dispatch_event_with_attacker_to_one_card(), but sends the event to an arbitrary (player, card) pair which can differ from (affected_card_controller, affected_card).
int dispatch_event_arbitrary_to_one_card_with_initial_event_result(int player, int card, event_t event, int new_affected_card_controller, int new_affected_card, int new_attacking_card_controller, int new_attacking_card, int initial_event_result);
int dispatch_event_to_single_card(int player, int card, event_t event, int new_attacking_card_controller, int new_attacking_card);
int dispatch_event_to_single_card_overriding_function(int player, int card, event_t event, int iid);	// Properly stashes globals then calls an arbitrary iid's card function for player/card (instead of that card's own one).  Returns what the function does.
int dispatch_trigger(int player, trigger_t trig, const char *prompt, int TENTATIVE_allow_response);	// Only sends the trigger with player == reason_for_trigger_controller.  Available only for backwards compatibility with exe handlers.  Avoid.
int dispatch_trigger2(int player, trigger_t trig, const char *prompt, int TENTATIVE_allow_response, int new_trigger_cause_controller, int new_trigger_cause);
int dispatch_xtrigger2(int player, xtrigger_t xtrig, const char *prompt, int TENTATIVE_allow_response, int new_trigger_cause_controller, int new_trigger_cause);

/* Commander Functions */
int locate_edh_card(int player);
int is_commander_in_command_zone(int player);
int get_commander_storm_count(int player);
int put_commander_from_command_zone_to(int player, int where);
int put_all_commanders_from_command_zone_to(int player, int where, int (*rv));
int get_commander_id(int player, int commander_code);
int commander_enters_the_battlefield(int edh_player, int edh_card, int commander_player, int commander_card, int commander_code);
void put_commander_in_the_command_zone_from_play(int player, int card);

/* Other */
int get_random_card(void);
int duh_mode(int player);
void play_land_sound_effect(int player, int card);
void play_land_sound_effect_force_color(int player, int card, int colors);
void descending_qsort(int number, int* array);	// Quicksort on array[0..number-1], descending.
void descending_qsort_on_player(int number, target_t* array);	// Quicksort on array[0..number-1].player, descending.

	// Data conversion
keyword_t color_to_protection(color_t color);
subtype_t from_hardcodedsubtype_to_subtype(hardcoded_subtype_t hcs);	// Only needed for engine.c:effect_asterisk(), field ASTERISK_SUBTYPE_OF_INFO_SLOT.  I'm reasonably certain that only gets called from card_swarm_of_rats() at 0x4140f0, for HARDCODED_SUBTYPE_RAT; that happens to have the same value as SUBTYPE_RAT.  But no reason to risk it.
int single_color_test_bit_to_color(color_test_t col);	// Converts from a color_test_t with exactly one bit set to a color_t.
int color_to_color_test(int);
int keyword_to_color(int);
void mana_into_string(int, int, int, int, int, int, test_definition_t *this_test);
const char* get_color_text(int player, char *buffer, int clr);
char* type_text(char* buf, int maxlen, type_t type, type_text_t flags);	// Translates type into text, writing at most maxlen characters into buf (including terminating NUL).  Returns buf.
const char* raw_get_subtype_text(subtype_t subtype);	// Returns text corresponding to subtype.  Safely usable in display functions and targeting, since it doesn't call load_text().
const char* get_subtype_text(const char* fmt, subtype_t subtype);	// Any occurrence of %s or %a in fmt will be replaced by raw_get_subtype_text(subtype).  %a will also insert a "a " or "an " before the subtype's text as appropriate.  Returns a pointer to a static buffer.

	// Misc AI
int ai_can_hack_card(int player, int card);
int ai_can_sleight_card(int player, int card);
void ai_modifier_for_act_of_treason(int player, int card);
void ai_modifier_for_targeted_card_drawing(int player, int card, int target_pos, int cards_to_draw);
void ai_modifier_for_land_untappers(int player, int card, int target_pos);
void ai_mod_for_untap_effects(int player, int card, int target_pos, int total_mana_spent);
void ai_mod_for_tap_effects(int player, int card, int target_pos);
void ai_modifier_for_haste_granting_effects(int player, int card);
int ai_name_a_random_csvid(int player, int card, int t_player, type_t type, test_definition_t *test);
int helper_for_carrion_like_effects(int p, int c, int mode, int modifier_for_instant_sorceries); // mirage.c

	// Traps
void increase_trap_condition(int player, int, int);
int get_trap_condition(int player, int);
void set_trap_condition(int, int, int);

	// Coins & Dice
int flip_a_coin(int player, int card);
int player_flips_a_coin(int player, int card, int who_flips);	// Returns a flip_a_coin_values
// The versions of these without a t after the die size use -1, -1 for tgt_player and tgt_card.  Those and src_player, src_card are just used for display in the dialog anyway.
int roll_d4t(int player, int src_player, int src_card, int tgt_player, int tgt_card);	// roll d4 and return the result.
int roll_d6t(int player, int src_player, int src_card, int tgt_player, int tgt_card);	// roll d6 and return the result.
int roll_d8t(int player, int src_player, int src_card, int tgt_player, int tgt_card);	// roll d8 and return the result.
int roll_d10t(int player, int src_player, int src_card, int tgt_player, int tgt_card);	// roll d10 and return the result.
int roll_d12t(int player, int src_player, int src_card, int tgt_player, int tgt_card);	// roll d12 and return the result.
int roll_d20t(int player, int src_player, int src_card, int tgt_player, int tgt_card);	// roll d20 and return the result.
int roll_d20t_plus(int player, int plus, int src_player, int src_card, int tgt_player, int tgt_card);	// roll d20, add plus, and return the result.
int roll_d20t_nat(int player, int src_player, int src_card, int tgt_player, int tgt_card, int* natural_result);	// roll d20, return the result, and return the natural result in natural_result.
void roll_2d6t(int player, int src_player, int src_card, int tgt_player, int tgt_card, int* r1, int* r2);	// roll 2d6 and return the results in r1 and r2.
int roll_2d6t_difference(int player, int src_player, int src_card, int tgt_player, int tgt_card);	// roll 2d6 and return their difference.
int roll_xd6t(int player, int x, int src_player, int src_card, int tgt_player, int tgt_card);	// roll xd6 and return their total.
static inline int roll_d4(int player, int src_player, int src_card)	{ return roll_d4t(player, src_player, src_card, -1, -1); }
static inline int roll_d6(int player, int src_player, int src_card)	{ return roll_d6t(player, src_player, src_card, -1, -1); }
static inline int roll_d8(int player, int src_player, int src_card)	{ return roll_d8t(player, src_player, src_card, -1, -1); }
static inline int roll_d10(int player, int src_player, int src_card)	{ return roll_d10t(player, src_player, src_card, -1, -1); }
static inline int roll_d12(int player, int src_player, int src_card)	{ return roll_d12t(player, src_player, src_card, -1, -1); }
static inline int roll_d20(int player, int src_player, int src_card)	{ return roll_d20t(player, src_player, src_card, -1, -1); }
static inline int roll_d20_plus(int player, int plus, int src_player, int src_card)	{ return roll_d20t_plus(player, plus, src_player, src_card, -1, -1); }
static inline int roll_d20_nat(int player, int src_player, int src_card, int* natural_result)	{ return roll_d20t_nat(player, src_player, src_card, -1, -1, natural_result); }
static inline void roll_2d6(int player, int src_player, int src_card, int* r1, int* r2)	{ return roll_2d6t(player, src_player, src_card, -1, -1, r1, r2); }
static inline int roll_2d6_difference(int player, int src_player, int src_card)	{ return roll_2d6t_difference(player, src_player, src_card, -1, -1); }
static inline int roll_xd6(int player, int x, int src_player, int src_card)	{ return roll_xd6t(player, x, src_player, src_card, -1, -1); }

/* Play for free */
void play_card_in_hand_for_free(int player, int card);
void play_card_in_hand_madness(int player, int card);
void opponent_plays_card_in_your_hand_for_free(int player, int card);
int play_card_in_deck_for_free(int player, int t_player, int deck_pos);
int play_card_in_grave_for_free(int player, int t_player, int g_pos);
int play_card_in_grave_for_free_and_exile_it(int player, int t_player, int g_pos);
int fake_play_card_in_zone_for_free(int player, int t_player, int iid, int special_flags);//For special cases, see Talent of the Telepath from Origins
int flashback_spell(int player, int g_pos);
int escape_spell(int player, int g_pos);	//Escape mechanic from Theros, Beyond Death
int play_card_in_exile_for_free(int player, int t_player, int csvid);
int play_spell_for_free(int player, int csvid);
int put_into_play_a_card_from_deck(int player, int, int);
int put_into_play(int player, int card);
int steal_permanent_from_target_opponent_deck(int player, int card, event_t event, test_definition_t *this_test);
int play_card_in_exile_for_free_commander(int player, int t_player, int csvid, int mana_paid_for_this);
void play_card_in_opponent_hand_by_test(int player, int card, test_definition_t *this_test);
int exile_top_x_card_you_may_play_them(int player, int card, int howmany, test_definition_t *test, int t_player, mpcfe_mode_t flags);
void play_card_in_hand_for_free_miracle(int player, int card);

/* Other Backend */
void recalculate_all_cards_in_play(void);	// *SLOW*.  Make sure it's really needed before considering calling.
unsigned int round_down_value(unsigned int orig_value);
unsigned int round_up_value(unsigned int orig_value);
void allow_response_to_activation(int player, int card);
int card_instances_should_be_displayed_identically(card_instance_t* inst1, card_instance_t* inst2);
void set_x_for_x_spells(int player, int card, event_t event, int value);
void minimize_nondraining_mana(void);
void unmeld(int csvid, int* csvida, int* csvidb);
void memcpy_inst_and_ext(card_instance_t* dest, const card_instance_t* src);	// copies src to dest and src->ext to dest->ext
void memcpy_suppress_size_warning(void* dest, const void* src, size_t sz);
void memset_suppress_size_warning(void* addr, int val, size_t sz);
void show_backtrace(const char*, const char*);

/* Cards in already coded, for re-utilization purposes */
int card_aladdin(int, int, event_t);
int card_animate_artifact(int, int, event_t);
int card_aven_fisher(int, int, event_t);
int card_aven_flock(int, int, event_t);
int card_ball_lightning(int, int, event_t);
int card_black_lotus(int, int, event_t);
int card_boomerang(int, int, event_t);
int card_burning_sands(int player, int card, event_t event);
int card_coercion(int, int, event_t);
int card_consecrate_land(int, int, event_t);
int card_control_magic(int, int, event_t);
int card_counterspell(int, int, event_t);
int card_crusade(int, int, event_t);
int card_disenchant(int, int, event_t);
int card_drudge_skeletons(int, int, event_t);
int card_evil_presence(int, int, event_t);
int card_firebreathing(int, int, event_t);
int card_fog(int, int, event_t);
int card_gust_skimmer(int player, int card, event_t event);
int card_hurr_jackal(int, int, event_t);
int card_hypnotic_specter(int, int, event_t);
int card_jokulhaups(int, int, event_t);
int card_last_gasp(int, int, event_t);
int card_lich_exe(int, int, event_t);
int card_lightning_blast(int, int, event_t);
int card_lightning_bolt(int, int, event_t);
int card_lim_duls_high_guard(int, int, event_t);
int card_living_lands(int, int, event_t);
int card_magical_hack(int, int, event_t);
int card_mana_flare(int, int, event_t);
int card_mana_leak(int, int, event_t);
int card_memory_lapse(int, int, event_t);
int card_nantuko_shade(int player, int card, event_t event);
int card_orcish_oriflamme(int, int, event_t);
int card_pacifism(int, int, event_t);
int card_phyrexian_arena(int, int, event_t);
int card_pit_scorpion(int, int, event_t);
int card_prodigal_sorcerer(int, int, event_t);
int card_pyroclasm(int, int, event_t);
int card_raise_dead(int, int, event_t);
int card_rampant_growth(int, int, event_t);
int card_regeneration(int, int, event_t);
int card_remove_soul(int, int, event_t);
int card_rod_of_ruin(int, int, event_t);
int card_ring_of_maruf(int, int, event_t);
int card_samite_healer(int, int, event_t);
int card_shivan_dragon(int, int, event_t);
int card_shock2(int, int, event_t);
int card_sleight_of_mind(int, int, event_t);
int card_squall_drifter(int player, int card, event_t event);
int card_storm_seeker(int, int, event_t);
int card_sylvan_scrying(int, int, event_t);
int card_tawnoss_weaponry(int, int, event_t);
int card_the_rack(int, int, event_t);
int card_time_walk_exe(int, int, event_t);
int card_unsummon(int, int, event_t);
int card_warriors_honor(int, int, event_t);
int card_wrath_of_god(int, int, event_t);
int card_zombie_master_exe(int, int, event_t);
int card_ancestral_recall_exe(int, int, event_t);
int card_swords_to_plowshares_exe(int, int, event_t);
int card_sengir_vampire(int, int, event_t);
int card_daring_apprentice(int, int, event_t);
int card_timetwister(int, int, event_t);
int card_xenic_poltergeist(int, int, event_t);
int card_nekrataal(int, int, event_t);
int card_eladamris_call(int, int, event_t);
int card_animate_dead(int, int, event_t);
int card_death_ward(int, int, event_t);
int card_gilded_lotus(int, int, event_t);
int card_ghazban_ogre(int, int, event_t);
int card_sol_ring(int, int, event_t);
int card_icy_manipulator(int, int, event_t);
int card_mogg_fanatic(int, int, event_t);
int card_rabid_wombat(int, int, event_t);
int card_coastal_piracy(int, int, event_t);
int card_strip_mine(int, int, event_t);
int card_confiscate(int, int, event_t);
int card_flash_counter(int, int, event_t);
int card_steal_artifact(int, int, event_t);
int card_fireball_exe(int, int, event_t);
int card_spell_blast_exe(int, int, event_t);
int card_detonate_exe(int, int, event_t);
int card_whimsy_exe(int, int, event_t);
int card_winter_blast_exe(int, int, event_t);
int card_winter_orb(int, int, event_t);
int card_balance(int, int, event_t);
int card_merfolk_looter(int, int, event_t);
int card_kormus_bell(int, int, event_t);
int card_monstrous_growth(int, int, event_t);
int card_shatter(int, int, event_t);
int card_arena(int player, int card, event_t event);
int card_arrest(int player, int card, event_t event);
int card_basking_rootwalla(int, int, event_t);
int card_benevolent_unicorn(int player, int card, event_t event);
int card_cabal_coffers(int player, int card, event_t event);
int card_call_to_mind(int, int, event_t);
int card_day_of_judgment(int player, int card, event_t event);
int card_deathgazer(int player, int card, event_t event);
int card_demonic_tutor(int, int, event_t);
int card_diabolic_edict(int, int, event_t);
int card_dwarven_miner(int player, int card, event_t event);
int card_endless_cockroaches(int player, int card, event_t event);
int card_falkenrath_noble(int player, int card, event_t event);
int card_force_spike(int player, int card, event_t event);
int card_generic_noncombat_1_mana_producing_creature(int player, int card, event_t event);
int card_ghitu_war_cry(int player, int card, event_t event);
int card_goblin_shortcutter(int player, int card, event_t event);
int card_guardian_angel(int player, int card, event_t event );
int card_gush(int player, int card, event_t event);
int card_hermetic_study(int player, int card, event_t event);
int card_intimidation(int player, int card, event_t event );
int card_ivy_elemental(int player, int card, event_t event);
int card_journey_to_nowhere(int player, int card, event_t event);
int card_lowland_basilisk(int player, int card, event_t event);
int card_man_o_war(int player, int card, event_t event);
int card_master_of_diversion(int player, int card, event_t event);
int card_maze_of_ith(int player, int card, event_t event);
int card_memory_jar(int player, int card, event_t event);
int card_monk_realist(int player, int card, event_t event);
int card_negate(int player, int card, event_t event);
int card_no_mercy(int player, int card, event_t event);
int card_nomads_en_kor(int player, int card, event_t event);
int card_ogre_arsonist(int player, int card, event_t event);
int card_orchard_spirit(int player, int card, event_t event );
int card_pillar_of_flame(int player, int card, event_t event);
int card_quirion_ranger(int player, int card, event_t event);
int card_saber_ants(int player, int card, event_t event);
int card_skulking_ghost(int player, int card, event_t event);
int card_slith_predator(int player, int card, event_t event);
int card_spellbook(int player, int card, event_t event);
int card_spiketail_hatchling(int player, int card, event_t event);
int card_stealer_of_secrets(int player, int card, event_t event);
int card_thorn_elemental(int player, int card, event_t event);
int card_thorn_of_amethyst(int, int, event_t);
int card_thundermare(int player, int card, event_t event);
int card_time_walk(int, int, event_t);
int card_uktabi_orangutan(int player, int card, event_t event);
int card_urborg_tomb_of_yawgmoth(int player, int card, event_t event);
int card_wrap_in_vigor(int player, int card, event_t event);
int card_yew_spirit(int player, int card, event_t event);
int card_furnace_of_rath(int player, int card, event_t event);
int card_timberland_guide(int player, int card, event_t event);
int card_choke(int player, int card, event_t event);
int card_heavy_ballista(int player, int card, event_t event);
int card_fellwar_stone(int player, int card, event_t event);
int card_smoke(int player, int card, event_t event);
int card_shocker(int player, int card, event_t event);
int card_elvish_mystic(int player, int card, event_t event);
int card_auramancer(int player, int card, event_t event);
int card_gravedigger(int player, int card, event_t event);
int card_mana_reflection(int player, int card, event_t event);
int card_assassinate(int player, int card, event_t event);
int card_act_of_treason(int player, int card, event_t event);
int card_rakish_heir(int player, int card, event_t event);
int card_clone(int player, int card, event_t event);
int card_fervor(int player, int card, event_t event);
int card_omniscience(int player, int card, event_t event);
int card_static_orb(int player, int card, event_t event);
int card_cloudshift(int player, int card, event_t event);
int card_wall_of_brambles(int player, int card, event_t event);
int card_horizon_stone(int player, int card, event_t event);
int card_return_to_nature(int player, int card, event_t event);
int card_noose_constrictor(int player, int card, event_t event);
int card_bribery(int player, int card, event_t event);
int card_sandblast(int player, int card, event_t event);
int card_excoriate(int player, int card, event_t event);
int card_replenish(int player, int card, event_t event);
int card_archaeomancer(int player, int card, event_t event);
int card_frost_breath(int player, int card, event_t event);
int card_undo(int player, int card, event_t event);
int card_murder2(int player, int card, event_t event);
int card_tormods_crypt(int player, int card, event_t event);
int card_ajanis_pridemate(int player, int card, event_t event);
int card_doublecast(int player, int card, event_t event);
int card_carrion(int player, int card, event_t event);

#define IS_MELDED(csvid)	(csvid == CARD_ID_BRISELA_VOICE_OF_NIGHTMARES || csvid == CARD_ID_CHITTERING_HOST || csvid == CARD_ID_HANWEIR_THE_WRITHING_TOWNSHIP)
#define PARAM_CHECK()		do { if(player < 0 || player > 2 || card < 0  || card > 150){return 0;} } while (0)
#define AFFECT_ME()			(affected_card == card && affected_card_controller == player)
#define DECL_INST()			card_instance_t* inst = get_card_instance(player, card)
#define DECL_PARENT()		card_instance_t* parent = get_card_instance(inst->parent_controller, inst->parent_card)
#define DECL_ATT()			card_instance_t* att = get_card_instance(inst->damage_target_player, inst->damage_target_card)
#define DECL_AFF()			card_instance_t* aff = get_card_instance(affected_card_controller, affected_card)

void backtrace_and_abort(const char* header);
void fatal(const char* fmt, ...) __attribute__((format(printf, 1, 2)));	// printf-like interface to backtrace_and_abort()
#define ASSERT(cond) do { if (!(cond)) backtrace_and_abort(__FILE__ ":" STRINGIZE(__LINE__) "\n" #cond); } while (0)

// 6 args in a row is just too many to verify correctness at a glance.
#define MANACOST_X(x)		(x), 0, 0, 0, 0, 0
#define MANACOST0			MANACOST_X(0)

#define MANACOST_XB(x,b)	(x), (b), 0, 0, 0, 0
#define  MANACOST_B(b)		MANACOST_XB(0,b)
#define MANACOST_XU(x,u)	(x), 0, (u), 0, 0, 0
#define  MANACOST_U(u)		MANACOST_XU(0,u)
#define MANACOST_XG(x,g)	(x), 0, 0, (g), 0, 0
#define  MANACOST_G(g)		MANACOST_XG(0,g)
#define MANACOST_XR(x,r)	(x), 0, 0, 0, (r), 0
#define  MANACOST_R(r)		MANACOST_XR(0,r)
#define MANACOST_XW(x,w)	(x), 0, 0, 0, 0, (w)
#define  MANACOST_W(w)		MANACOST_XW(0,w)

#define MANACOST_XBU(x,b,u)	(x), (b), (u), 0, 0, 0
#define  MANACOST_BU(  b,u)	MANACOST_XBU(0,b,u)
#define MANACOST_XUB(x,u,b)	MANACOST_XBU(x,b,u)
#define  MANACOST_UB(  u,b)	MANACOST_XUB(0,u,b)
#define MANACOST_XBG(x,b,g)	(x), (b), 0, (g), 0, 0
#define  MANACOST_BG(  b,g)	MANACOST_XBG(0,b,g)
#define MANACOST_XGB(x,g,b)	MANACOST_XBG(x,b,g)
#define  MANACOST_GB(  g,b)	MANACOST_XGB(0,g,b)
#define MANACOST_XBR(x,b,r)	(x), (b), 0, 0, (r), 0
#define  MANACOST_BR(  b,r)	MANACOST_XBR(0,b,r)
#define MANACOST_XRB(x,r,b)	MANACOST_XBR(x,b,r)
#define  MANACOST_RB(  r,b)	MANACOST_XRB(0,r,b)
#define MANACOST_XBW(x,b,w)	(x), (b), 0, 0, 0, (w)
#define  MANACOST_BW(  b,w)	MANACOST_XBW(0,b,w)
#define MANACOST_XWB(x,w,b)	MANACOST_XBW(x,b,w)
#define  MANACOST_WB(  w,b)	MANACOST_XWB(0,w,b)
#define MANACOST_XUG(x,u,g)	(x), 0, (u), (g), 0, 0
#define  MANACOST_UG(  u,g)	MANACOST_XUG(0,u,g)
#define MANACOST_XGU(x,g,u)	MANACOST_XUG(x,u,g)
#define  MANACOST_GU(  g,u)	MANACOST_XGU(0,g,u)
#define MANACOST_XUR(x,u,r)	(x), 0, (u), 0, (r), 0
#define  MANACOST_UR(  u,r)	MANACOST_XUR(0,u,r)
#define MANACOST_XRU(x,r,u)	MANACOST_XUR(x,u,r)
#define  MANACOST_RU(  r,u)	MANACOST_XRU(0,r,u)
#define MANACOST_XUW(x,u,w)	(x), 0, (u), 0, 0, (w)
#define  MANACOST_UW(  u,w)	MANACOST_XUW(0,u,w)
#define MANACOST_XWU(x,w,u)	MANACOST_XUW(x,u,w)
#define  MANACOST_WU(  w,u)	MANACOST_XWU(0,w,u)
#define MANACOST_XGR(x,g,r)	(x), 0, 0, (g), (r), 0
#define  MANACOST_GR(  g,r)	MANACOST_XGR(0,g,r)
#define MANACOST_XRG(x,r,g)	MANACOST_XGR(x,g,r)
#define  MANACOST_RG(  r,g)	MANACOST_XRG(0,r,g)
#define MANACOST_XGW(x,g,w)	(x), 0, 0, (g), 0, (w)
#define  MANACOST_GW(  g,w)	MANACOST_XGW(0,g,w)
#define MANACOST_XWG(x,w,g)	MANACOST_XGW(x,g,w)
#define  MANACOST_WG(  w,g)	MANACOST_XWG(0,w,g)
#define MANACOST_XRW(x,r,w)	(x), 0, 0, 0, (r), (w)
#define  MANACOST_RW(  r,w)	MANACOST_XRW(0,r,w)
#define MANACOST_XWR(x,w,r)	MANACOST_XRW(x,r,w)

// 3-color ally
#define MANACOST_XWUB(x,w,u,b)	(x), (b), (u), 0, 0, (w)
#define  MANACOST_WUB(  w,u,b)	MANACOST_XWUB(0,w,u,b)
#define MANACOST_XUBR(x,u,b,r)	(x), (b), (u), 0, (r), 0
#define  MANACOST_UBR(  u,b,r)	MANACOST_XUBR(0,u,b,r)
#define MANACOST_XBRG(x,b,r,g)	(x), (b), 0, (g), (r), 0
#define  MANACOST_BRG(  b,r,g)	MANACOST_XBRG(0,b,r,g)
#define MANACOST_XRGW(x,r,g,w)	(x), 0, 0, (g), (r), (w)
#define  MANACOST_RGW(  r,g,w)	MANACOST_XRGW(0,r,g,w)
#define MANACOST_XGWU(x,g,w,u)	(x), 0, (u), (g), 0, (w)
#define  MANACOST_GWU(  g,w,u)	MANACOST_XGWU(0,g,w,u)

// 3-color shard, pre-Khans of Tarkir order
#define MANACOST_XWBR(x,w,b,r)	(x), (b), 0, 0, (r), (w)
#define  MANACOST_WBR(  w,b,r)	MANACOST_XWBR(0,w,b,r)
#define MANACOST_XURG(x,u,r,g)	(x), 0,(u), (g), (r), 0
#define  MANACOST_URG(  u,r,g)	MANACOST_XURG(0,u,r,g)
#define MANACOST_XBGW(x,b,g,w)	(x), (b), 0, (g), 0, (w)
#define  MANACOST_BGW(  b,g,w)	MANACOST_XBGW(0,b,g,w)
#define MANACOST_XRWU(x,r,w,u)	(x), 0, (u), 0, (r), (w)
#define  MANACOST_RWU(  r,w,u)	MANACOST_XRWU(0,r,w,u)
#define MANACOST_XGUB(x,g,u,b)	(x), (b),(u), (g), 0, 0
#define  MANACOST_GUB(  g,u,b)	MANACOST_XGUB(0,g,u,b)

// 3-color shard, post-Khans of Tarkir order
#define MANACOST_XRWB(x,r,w,b)	(x), (b), 0, 0, (r), (w)
#define  MANACOST_RWB(  r,w,b)	MANACOST_XRWB(0,r,w,b)
#define MANACOST_XGUR(x,g,u,r)	(x), 0,(u), (g), (r), 0
#define  MANACOST_GUR(  g,u,r)	MANACOST_XGUR(0,g,u,r)
#define MANACOST_XWBG(x,w,b,g)	(x), (b), 0, (g), 0, (w)
#define  MANACOST_WBG(  w,b,g)	MANACOST_XWBG(0,w,b,g)
#define MANACOST_XURW(x,u,r,w)	(x), 0, (u), 0, (r), (w)
#define  MANACOST_URW(  u,r,w)	MANACOST_XURW(0,u,r,w)
#define MANACOST_XBGU(x,b,g,u)	(x), (b),(u), (g), 0, 0
#define  MANACOST_BGU(  b,g,u)	MANACOST_XBGU(0,b,g,u)

// Needed when a macro expects a single MANACOST macro as an argument.
#define MANACOST6(x,b,u,g,r,w) (x),(b),(u),(g),(r),(w)

// If color is an unknown color_t:
#define MANACOST_CLR(clr,amt)	(clr) == COLOR_COLORLESS ? (amt) : 0,	(clr) == COLOR_BLACK ? (amt) : 0,	(clr) == COLOR_BLUE ? (amt) : 0,	\
								(clr) == COLOR_GREEN ? (amt) : 0,		(clr) == COLOR_RED ? (amt) : 0,		(clr) == COLOR_WHITE ? (amt) : 0

// 	Used to check abilities for AI in EVENT_CHECK_ABILITIES (analogous to EVENT_POW_BOOST) be careful not to use with evasion abilities like flying, unblockable, landwalking as AI will think creatures have it all the time and will not activate the ability. More info in EVENT_CHECK_ABILITIES in defs.h
#define check_abilities_keywords  EXE_DWORD(0x78FEF0)

//  analogous to EVENT_POW_BOOST for arbitrary cards see EVENT_CHECK_ABILITIES in defs.h for more details
#define check_abilities_power  EXE_DWORD(0x739b50)

 //  analogous to EVENT_TOU_BOOST for arbitrary cards see EVENT_CHECK_ABILITIES in defs.h for more details
#define check_abilities_toughness  	EXE_DWORD(0x7A371C)

// These checks are used *everywhere* and are far too verbose.
// The arguments are deliberately not parenthesized, so they're more likely to elicit compilation errors if misused.
#define CAN_ACTIVATE0(player, card)				(can_use_activated_abilities(player, card) && has_mana_for_activated_ability(player, card, MANACOST_X(0)))
#define CAN_ACTIVATE(player, card, manacost)	(can_use_activated_abilities(player, card) && has_mana_for_activated_ability(player, card, manacost))
#define CAN_TAP(player, card)					(!is_tapped(player, card) && !is_animated_and_sick(player, card))
#define CAN_TAP_FOR_MANA(player, card)			(CAN_TAP(player, card) && can_produce_mana(player, card))

#define IS_CASTING(player, card, event)	(event == EVENT_CAN_CAST || (event == EVENT_CAST_SPELL && affect_me(player, card)) || event == EVENT_RESOLVE_SPELL || event == EVENT_CAN_CHANGE_TARGET || event == EVENT_CHANGE_TARGET)
#define IS_ACTIVATING(event)			(event == EVENT_CAN_ACTIVATE || event == EVENT_ACTIVATE || event == EVENT_RESOLVE_ACTIVATION)
#define IS_ACTIVATING_FROM_HAND(event)	(event == EVENT_CAN_ACTIVATE_FROM_HAND || event == EVENT_ACTIVATE_FROM_HAND || event == EVENT_RESOLVE_ACTIVATION_FROM_HAND)
#define IS_CASTING_FROM_GRAVE(event)	(event == EVENT_GRAVEYARD_ABILITY || event == EVENT_PAY_FLASHBACK_COSTS)
#define IS_GAA_EVENT(event)				(IS_ACTIVATING(event) || event == EVENT_CLEANUP)
#define IS_GS_EVENT(player, card, event)		(IS_CASTING(player, card, event) || event == EVENT_CHANGE_TARGET || event == EVENT_CAN_CHANGE_TARGET)
#define IS_AURA_EVENT(player, card, event)		(IS_GS_EVENT(player, card, event) ||  event == EVENT_CAN_MOVE_AURA || event == EVENT_MOVE_AURA || event == EVENT_RESOLVE_MOVING_AURA || event == EVENT_POWER || event == EVENT_TOUGHNESS || event == EVENT_CHANGE_TYPE || event == EVENT_ABILITIES || event == EVENT_SET_COLOR || event == EVENT_GET_SELECTED_CARD || event == EVENT_STATIC_EFFECTS)
#define IS_DDBM_EVENT(event)			(event == EVENT_DEAL_DAMAGE || event == EVENT_GRAVEYARD_FROM_PLAY || trigger_condition == TRIGGER_DEAL_DAMAGE || event == EVENT_CHANGE_TYPE)
#define IS_SHADE_EVENT(event)			(IS_ACTIVATING(event) || event == EVENT_POW_BOOST || event == EVENT_TOU_BOOST)
#define IS_GAB_EVENT(event)			(event == EVENT_GRAVEYARD_ABILITY || event == EVENT_PAY_FLASHBACK_COSTS || event == EVENT_RESOLVE_ACTIVATED_GRAVEYARD_ABILITY || event == EVENT_RETURN_TO_PLAY_FROM_GRAVE_MODIFIED)

int vscnprintf(char *buf, size_t size, const char* fmt, va_list args);
int scnprintf(char * buf, size_t size, const char* fmt, ...);

#define DIALOG(player, card, event...)	dialog_impl(player, card, event, NULL, NULL, NULL, NULL)
  /* Usage:
   * DIALOG(player, card, event,
   *        [any number of options and their arguments]
   *        "Choice 1", legality_1, ai_priority_1,
   *        "Choice 2", legality_2, ai_priority_2,
   *        ...
   *        "Choice 74", legality_74, ai_priority_74);
   *
   * player/card should always be the player/card of the calling card, and event the calling event.
   *
   * Handles EVENT_CAN_CAST, EVENT_CAST_SPELL, EVENT_RESOLVE_SPELL;
   * and EVENT_CAN_ACTIVATE, EVENT_ACTIVATE, and EVENT_RESOLVE_ACTIVATION.
   * You most likely only want to use it for one of the two sets; so just calling DIALOG() at the start of a function without checking event is probably wrong.
   *
   * In EVENT_CAN_CAST and EVENT_CAN_ACTIVATE, this returns 1 if there's at least one legal option (and, if it's being chosen by the AI, its priority is 1 or
   * higher), or else 0.
   *
   * In EVENT_CAST_SPELL and EVENT_ACTIVATE, this displays the dialog, using the option with the highest AI priority for ai_choice.  It'll set spell_fizzled=1
   * and return 0 if no option is legal or the player chooses "Cancel" (which is added by default).  Otherwise, it returns the index of the chosen choice, with
   * the first choice being 1.  (It also stores the choice in BYTE0 of get_card_instance(player, card)->info_slot, so you shouldn't set anything else there; you
   * shouldn't need to inspect it directly, though.  Other bytes in info_slot are untouched, though BYTE1 will be used also if DLG_CHOOSE_TWO below is set.)
   *
   * In EVENT_RESOLVE_SPELL and EVENT_RESOLVE_ACTIVATION, just returns the choice given before (and stored in info_slot).  You could also inspect info_slot
   * directly, but be aware that bytes in it not specified as changing won't have changed - so you want instance->info_slot && 0x000000FF for the normal choice
   * and, if DLG_CHOOSE_TWO is given, (instance->info_slot & 0x0000FF00)>>8 for the second choice.  Calling this again is easier.
   *
   * Options that can be given in "[any number of options and their arguments]":
   *
   * DLG_RANDOM - If more than one choice with ai_priority > 0 is legal, then makes a weighted random choice among them.
   *              E.g., with ai_priority_1 == 5, ai_priority_2 = -1, ai_priority_3 = 2, ai_priority_4 = 7, there is a 5 out of 14 (5+2+7) chance of choosing
   *              option 1; a 2 out of 14 chance of choosing option 3, and a 7 out of 14 chance of choosing option 3.  Option 2 is never chosen, since its
   *              priority is 0 or below.
   *              If there are no legal choices with priority 1 or higher (and it got here anyway, instead of returning false in EVENT_CAN_CAST), always choose
   *              the highest priority.
   *              If an option has a priority of 1 000 000 or higher, always choose that one.  (It still makes sense to use DLG_RANDOM with such an option; it
   *              might not be legal, or DLG_CHOOSE_TWO below might also be given.)
   *              If this option isn't given, choose the choice with the highest ai_priority.
   *
   * DLG_RANDOM_NO_SAVE - As DLG_RANDOM, but doesn't save the choice during speculation.  Appropriate if the choice depends on a random event.
   *
   * DLG_NO_CANCEL - No "Cancel" option is added to the end.  Also allows the dialog to be displayed if there are no choices, just header text.
   *
   * DLG_OMIT_ILLEGAL - Don't display illegal options at all, instead of greying them out.  The returned value always corresponds to the options given as
   *                    arguments, even if some of them weren't displayed.  Probably shouldn't be set unless there's a specific reason not to display an option,
   *                    and instead add a setting in config.txt so end-users can choose the default on their own.
   *
   * DLG_CHOOSE_TWO(&second_choice) - After the first choice is made, make that choice illegal and prompt for a second choice.  Return its value in
   *                                  second_choice, and store it BYTE1 of info_slot.
   *
   * DLG_SORT_RESULTS - if DLG_CHOOSE_TWO is given and the second option chosen has a lower index than the first, swap them when returning the results.  For
   *                    example, with options "Choice_A", "Choice B", "Choice C", if the player picks "Choice C" then "Choice B", return 2 and put 3 in
   *                    second_choice, just as if he'd picked "Choice B" then "Choice C".
   *
   * DLG_FULLCARD(fullcard_player, fullcard_card) - show a specific card in the left half of the dialog.  If not given, this is player/card.
   *
   * DLG_FULLCARD_ID(internal_card_id) - Shows a card with the given internal card id for the fullcard, instead of an existing card in-play/in-hand/on-stack.
   *
   * DLG_FULLCARD_CSVID(csv_id) - Just like DLG_FULLCARD_ID, except use a csv id instead of an internal card id.  DLG_FULLCARD_ID is more efficient.
   *
   * DLG_SMALLCARD(smallcard_player, smallcard_card) - show a small card in the lower right corner of the dialog.  If not given, nothing is shown.
   *
   * DLG_SMALLCARD_ID(internal_card_id) - Shows a card with the given internal card id for the smallcard, instead of an existing card in-play/in-hand/on-stack.
   *
   * DLG_SMALLCARD_CSVID(csv_id) - Just like DLG_SMALLCARD_ID, except use a csv id instead of an internal card id.  DLG_SMALLCARD_ID is more efficient.
   *
   * DLG_WHO_CHOOSES(choosing_player) - choosing_player picks the choice instead of player.
   *
   * DLG_HEADER(header_txt) - Display header_txt before the choices.
   *
   * DLG_MSG(header_txt) - Equivalent to DLG_NO_STORAGE, DLG_NO_CANCEL, and DLG_HEADER(header_txt).
   *
   * DLG_NO_STORAGE - Always display the dialog in this call, as if event were EVENT_CAST_SPELL or EVENT_CAN_ACTIVATE.  (event must be still one of the six
   *                  normally-handled events, though.)  Don't store the result in (player,card)->info_slot, and don't set spell_fizzled=1 if cancelled.  Avoid
   *                  passing this after any choices.
   *
   * DLG_STORE_IN(location) - Store the choice in location, an unsigned char*, during EVENT_CAST_SPELL/EVENT_ACTIVATE instead of BYTE0(instance->info_slot); and
   *                          retrieve it from there during EVENT_RESOLVE_SPELL/EVENT_RESOLVE_ACTIVATION.  If DLG_CHOOSE_TWO() is also set, store its result in
   *                          ((unsigned char*)location) + 1.
   *
   * DLG_MODE - Equivalent to DLG_STORE_IN(&inst->mode).
   *
   * DLG_AUTOCHOOSE_IF_1 - If only one choice is legal, choose it automatically and don't display a dialog.  Ignored for the AI or if DLG_CHOOSE_TWO.
   *
   * DLG_NO_DISPLAY_FOR_AI - If who_chooses is the AI, don't display the dialog.
   *
   * DLG_PLANESWALKER - Add another int argument after each choice's ai_priority for the choice's loyalty cost.  If fewer than that many counters are on the
   *                    card, the choice is flagged illegal (in addition to the normal legality check); and planeswalker() will add or remove that many counters
   *                    if it's chosen and spell_fizzled != 1.  Stores in SBYTE1 of targets[9].player.
   *
   * DLG_MANA(MANACOST_*(...)) - This option is placed after a ["Text", legality, priority] triplet (or a ["Text", legality, priority, loyalty] quadruplet, if
   *                             DLG_PLANESWALKER is set).  In addition to the usual legality check, player must have the specified amount of mana available
   *                             during EVENT_CAN_CAST or EVENT_CAN_ACTIVATE for this choice to be legal; and in EVENT_CAST_SPELL or EVENT_ACTIVATE, this amount
   *                             is charged if this choice is picked.  Declining to pay the mana sets spell_fizzled = 1 and returns 0 from DIALOG().  For
   *                             EVENT_CAN_ACTIVATE and EVENT_ACTIVATE, (player,card) is passed to has_mana_for_activated_ability() /
   *                             charge_mana_for_activated_ability().  x_value will contain the amount of mana paid if one of the mana costs is below zero.
   *
   *                             If DLG_WHO_CHOOSES(choosing_player) is also set, it's still player's mana that's checked and charged, not choosing_player's.
   *
   *                             DLG_CHOOSE_TWO() is only partially supported, and it's probably a bad idea.  If set, mana requirements aren't added together to
   *                             see whether DIALOG() as a whole is legal during EVENT_CAN_CAST and EVENT_CAN_ACTIVATE, but they are for charging when the
   *                             choices have been made in EVENT_CAST_SPELL and EVENT_ACTIVATE.  It's also unsafe to use a <0 cost (to charge {X}), though might
   *                             be doable if exactly one option has an {X}.
   *
   * DLG_MANA6(x,b,u,g,r,w) - Just like DLG_MANA, but specifies the 6 mana costs explicitly instead of using a MANACOST macro.
   *
   * DLG_TARGET(td, prompt) - This option is placed after a ["Text", legality, priority] triplet (or a ["Text", legality, priority, loyalty] quadruplet, if
   *                          DLG_PLANESWALKER is set).  In addition to the usual legality check, can_target(td) must return true during EVENT_CAN_CAST or
   *                          EVENT_CAN_ACTIVATE for this choice to be legal; in EVENT_CAST_SPELL or EVENT_ACTIVATE, (player,card)'s number of targets is set to
   *                          0 and pick_target(td, prompt) is called, setting choice to 0 if targetting is cancelled; and in EVENT_RESOLVE_SPELL or
   *                          EVENT_RESOLVE_ACTIVATION, choice is set to 0 if valid_target(td) fails.
   *
   *                          Unless the loyalty cost for an option is set to 999, an activated mana cost will always be charged.  The amount is usually 0, of
   *                          course, but it can be overridden by DLG_MANA() or increased by activated ability cost increasers.
   *
   *                          If DLG_WHO_CHOOSES(choosing_playre) is also set, td.who_chooses should be manually set by the caller as well (if appropriate).
   *
   *                          This doesn't work with DLG_CHOOSE_TWO().
   *
   * DLG_LITERAL_TARGET(td, prompt) - As per DLG_TARGET, but prompt is used verbatim instead of loading from Text.res.
   *
   * DLG_TAP - Placed after an option triplet/quadruplet.  Calling card must be able to tap for this choice to be legal, and it does so during EVENT_ACTIVATE
   *           (or EVENT_CAST_SPELL, though this option makes little sense in that case).
   *
   * DLG_99 - Placed after an option triplet/quadruplet.  If this option is legal during EVENT_CAN_CAST/EVENT_CAN_ACTIVATE, DIALOG() returns 99 instead of 1.
   *          If DLG_CHOOSE_TWO is also set, then only one legal option needs DLG_99 for DIALOG() as a whole to return 99.
   *
   * DLG_NO_OP - Does nothing.  May be used as an alternative to another argumentless option, e.g. (should_tap ? DLG_TAP : DLG_NO_OP).
   */

// Implementation details - do not use directly
int dialog_impl(int player, int card, event_t event, ...);
typedef enum
{
#define DLGIMPL						"\x01"
  DLGIMPL_CH						=0x01,
#define DLG_RANDOM			DLGIMPL	"\x02"
  DLGIMPL_RANDOM_CH					=0x02,
#define DLG_NO_CANCEL		DLGIMPL	"\x03"
  DLGIMPL_NO_CANCEL_CH				=0x03,
#define DLG_OMIT_ILLEGAL	DLGIMPL	"\x04"
  DLGIMPL_OMIT_ILLEGAL_CH			=0x04,
#define DLG_CHOOSE_TWO(loc)	DLGIMPL	"\x05", (loc)
  DLGIMPL_CHOOSE_TWO_CH				=0x05,
#define DLG_FULLCARD(p,c)	DLGIMPL	"\x06", (p), (c)
  DLGIMPL_FULLCARD_CH				=0x06,
#define DLG_SMALLCARD(p,c)	DLGIMPL	"\x07", (p), (c)
  DLGIMPL_SMALLCARD_CH				=0x07,
#define DLG_WHO_CHOOSES(p)	DLGIMPL	"\x08", (p)
  DLGIMPL_WHO_CHOOSES_CH			=0x08,
#define DLG_HEADER(t)		DLGIMPL	"\x09", (t)
  DLGIMPL_HEADER_CH					=0x09,
#define DLG_MSG(t)			DLG_HEADER(t), DLG_NO_STORAGE, DLG_NO_CANCEL
#define DLG_FULLCARD_ID(i)	DLGIMPL	"\x0A", (i)
  DLGIMPL_FULLCARD_ID_CH			=0x0A,
#define DLG_FULLCARD_CSVID(i)	DLGIMPL	"\x0B", (i)
  DLGIMPL_FULLCARD_CSVID_CH			=0x0B,
#define DLG_NO_STORAGE		DLGIMPL	"\x0C"
  DLGIMPL_NO_STORAGE_CH				=0x0C,
#define DLG_SORT_RESULTS	DLGIMPL	"\x0D"
  DLGIMPL_SORT_RESULTS_CH			=0x0D,
#define DLG_AUTOCHOOSE_IF_1	DLGIMPL	"\x0E"
  DLGIMPL_AUTOCHOOSE_IF_1_CH		=0x0E,
#define DLG_PLANESWALKER	DLGIMPL	"\x0F"
  DLGIMPL_PLANESWALKER_CH			=0x0F,
#define DLG_MANA(x)			DLG_MANA6(x)
#define DLG_MANA6(x,b,u,g,r,w)	DLGIMPL	"\x10", (x), (b), (u), (g), (r), (w)
  DLGIMPL_MANA_CH					=0x10,
#define DLG_SMALLCARD_ID(i)	DLGIMPL	"\x11", (i)
  DLGIMPL_SMALLCARD_ID_CH			=0x11,
#define DLG_SMALLCARD_CSVID(i)	DLGIMPL	"\x12", (i)
  DLGIMPL_SMALLCARD_CSVID_CH		=0x12,
#define DLG_STORE_IN(p)		DLGIMPL	"\x13", (p)
  DLGIMPL_STORE_IN_CH				=0x13,
#define DLG_TARGET(td, prompt)	DLGIMPL	"\x14", (td), (prompt)
  DLGIMPL_TARGET_CH					=0x14,
#define DLG_TAP				DLGIMPL	"\x15"
  DLGIMPL_TAP_CH					=0x15,
#define DLG_NO_DISPLAY_FOR_AI	DLGIMPL	"\x16"
  DLGIMPL_NO_DISPLAY_FOR_AI_CH		=0x16,
#define DLG_NO_OP			DLGIMPL	"\x17"
  DLGIMPL_NO_OP_CH					=0x17,
#define DLG_LITERAL_TARGET(td, prompt)	DLGIMPL	"\x18", (td), (prompt)
  DLGIMPL_LITERAL_TARGET_CH			=0x18,
#define DLG_99				DLGIMPL	"\x19"
  DLGIMPL_99_CH						=0x19,
#define DLG_RANDOM_NO_SAVE	DLGIMPL	"\x1A"
  DLGIMPL_RANDOM_NO_SAVE_CH			=0x1A,
#define DLG_MODE			DLGIMPL	"\x1B"
  DLGIMPL_MODE						=0x1B,

} DlgImplCh;

// C interface to std::set<void*>
typedef struct SetVoidptr_t* SetVoidptr;
int SetVoidptr_insert(SetVoidptr* s, void* val);	// Inserts val into the set described by s, creating the set first if s is NULL.  Returns nonzero if val was already in the set.

// C interface to std::sort
void sort_ArrayConstCharPtr(const char** arr, int num_elements);	// In-place textual sort on a num_elements-length array of const char*.

// C Interface to std::unordered_map<int, int>
typedef struct UnorderedMapIntInt_t* UnorderedMapIntInt;
int* UnorderedMapIntInt_fetch(UnorderedMapIntInt* m, int key);	// Returns a pointer to the value for key in the map described by m.  If key isn't in the map, returns NULL.
int* UnorderedMapIntInt_set(UnorderedMapIntInt* m, int key);	// Returns a pointer to the value for key in the map described by m, creating the map first if m is NULL.  If key isn't in the map, inserts it first.
void UnorderedMapIntInt_delete(UnorderedMapIntInt* m);	// Destroys the map described by m.

#ifdef __cplusplus
}
#endif

#endif
