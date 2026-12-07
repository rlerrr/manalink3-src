#ifndef CARD_EXT_H	// -*- tab-width:4 -*-
#define CARD_EXT_H

// card_ext_t, shared between Manalink and Drawcardlib.

// If anything in here changes, drawcardlib must be rebuilt.

/* Special flags  - Generic flags */
typedef enum
{
	SF_0					= 0,
	SF_LETHAL_DAMAGE_DESTROY= 1<<0,	// Target has been dealt damage by a source with deathtouch, and will be destroyed when it resolves
	SF_WONT_RECEIVE_DAMAGE	= 1<<1,
	SF_TYPE_ALREADY_CHANGED	= 1<<2,
	SF_LETHAL_DAMAGE_BURY	= 1<<3,	// Target has been dealt combat damage by a source with deathtouch and a no-regen effect (probably Phage the Untouchable), and will be buried when it resolves
	SF_EXILE_IF_DAMAGED 	= 1<<4, // Target has been dealt damage by a source that exiles on damage like Pit Spawn, and will be exiled when it resolves
	SF_ECHO_TO_PAY			= 1<<5,
	SF_ATTACKING_PWALKER	= 1<<6,
	SF_KICKED				= 1<<7,	// Misplaced; only permanents should have these flags, since they overlap the targets array
	SF_KICKED2				= 1<<8,	// Misplaced; only permanents should have these flags, since they overlap the targets array
	SF_LETHAL_DAMAGE_EXILE	= 1<<9,	//Incinerate, for example.
	SF_CANNOT_PHASE_OUT		= 1<<10,
	SF_KILL_STATE_BASED_ACTION	= 1<<11,	// A permanent being put into a graveyard as a state-based action.  Handled internally as KILL_SACRIFICE.  This flag lets things triggering on cards-being-sacrificed, like It That Betrays, know that it's not really a sacrifice.
	SF_JUST_CAME_INTO_PLAY	= 1<<12,
	SF_DAMAGED_PLAYER		= 1<<13,
	SF_UNEARTH				= 1<<14,
	SF_MODULAR				= 1<<15,	// Must be set continuously during EVENT_ABILITIES.
	SF_PLAYED_FROM_DECK		= 1<<16,
	SF_HEXPROOF_OVERRIDE	= 1<<17,	// Must be set continuously during EVENT_ABILITIES.
	SF_NOT_CAST				= 1<<18,	// Misplaced; only permanents should have these flags, since they overlap the targets array
	SF_PLAYED_FOR_FREE		= 1<<19,	// Misplaced; only permanents should have these flags, since they overlap the targets array
	SF_EXILE_ON_RESOLUTION	= 1<<20,	// Misplaced; only permanents should have these flags, since they overlap the targets array
	SF_FLASHBACK			= 1<<21,
	SF_MANA_PRODUCER_DISABLED_FOR_AI	= 1<<22,
	SF_MOVE_AURA_LEGAL_TARGET			= 1<<23,
	SF_MOVE_AURA_SAME_CONTROLLER		= 1<<24,
	SF_CORRECTLY_RESOLVED				= 1<<25,
	SF_PHASED_OUT						= 1<<26,
	SF_PHASED_OUT_INDIRECTLY			= 1<<27,
	SF_PLAYED_FROM_GRAVE				= 1<<28,	// Misplaced; only permanents should have these flags, since they overlap the targets array
	SF_TARGETS_ALREADY_SET				= 1<<29,
	SF_DONT_COPY_TOKEN_SOURCE			= 1<<30,	// If this token is copied, don't set the copy's source
	SF_PLAYED_FROM_EXILE				= 1<<31,	// Misplaced; only permanents should have these flags, since they overlap the targets array
} special_flags_t;

/* Special flags  2*/
typedef enum
{
	SF2_0							= 0,
	SF2_KIRA_GREAT_GLASS_SPINNER	= 1<<0,
	SF2_SOULFIRE_GRAND_MASTER		= 1<<1,
	SF2_MYCOSYNTH_LATTICE			= 1<<2,		// Must be set continuously during EVENT_CHANGE_TYPE.
	SF2_CELESTIAL_DAWN				= 1<<3,
	SF2_KATABATIC_WINDS				= 1<<4,
	SF2_PRISMATIC_OMEN				= 1<<5,
	SF2_CONTAMINATION				= 1<<6,
	SF2_ENCHANTED_EVENING			= 1<<7,		// Must be set continuously during EVENT_CHANGE_TYPE.
	SF2_FACE_DOWN_DUE_TO_MANIFEST	= 1<<8,
	SF2_INFINITE_REFLECTION			= 1<<9,		// Also used for Essence of the Wild - flags permanents as cloning cards
	SF2_TEMPORARY_COPY_OF_TOKEN		= 1<<10,	// Don't apply token_characteristic_setting_effects() to this token from this source.  May be set either on tokens themselves or on effects that apply a token's characteristics; for tokens, must be set continuously during EVENT_CHANGE_TYPE.
	SF2_MONSTROUS					= 1<<11,	// Also used for creatures cast from Adventure while on the stack; so chosen because Monstrous, by design, should only be on permanents in play, so there should be no overlap
	SF2_THOUSAND_YEAR_ELIXIR		= 1<<12,	// Must be set continuously during EVENT_ABILITIES.
	SF2_MISDIRECTION				= 1<<13,	// Misplaced; only permanents should have these flags, since they overlap the targets array	// Unused under the current implementation of changing targets
	SF2_QUICKSILVER_DRAGON			= 1<<14,	// Misplaced; only permanents should have these flags, since they overlap the targets array	// Redirected target must be a creature
	SF2_REBOUND						= 1<<15,	// Misplaced; only permanents should have these flags, since they overlap the targets array	// Redirected target must be a player
	SF2_SPELLSKITE					= 1<<16,	// Misplaced; only permanents should have these flags, since they overlap the targets array
	SF2_X_SPELL						= 1<<17,	// Misplaced; only permanents should have these flags, since they overlap the targets array
	SF2_PAIRED						= 1<<18,
	SF2_GOBLIN_ARTISANS				= 1<<19,
	SF2_MIRACLE						= 1<<20,
	SF2_SOULBOND					= 1<<21,
	SF2_CANNOT_BE_SACRIFICED		= 1<<22,
	SF2_QUARUM_TRENCH_GNOMES		= 1<<23,
	SF2_COMMANDER					= 1<<24,
	SF2_COULD_NOT_UNTAP				= 1<<25,
	SF2_HAS_DAMAGED_PLAYER0			= 1<<26,
	SF2_HAS_DAMAGED_PLAYER1			= 1<<27,
	SF2_WILL_BE_EXILED_IF_PUTTED_IN_GRAVE = 1<<28,
	SF2_DEEP_WATER					= 1<<29,
	SF2_REDIRECT					= 1<<30,//used for changing targets of spells with multiple targets
	SF2_COPIED_FROM_STACK			= 1<<31,
} special_flags2_t;

/* Special flags  3*/
typedef enum
{
	SF3_0									=0,
	SF3_REANIMATED							= 1<<0,
	SF3_MANACOST_NULLIFIED					= 1<<1,
	SF3_ENCHANTED_PERMANENT_DYING			= 1<<2,
	SF3_MOVING_AURA_PLAYER0_SELECT_TARGET	= 1<<3,
	SF3_RENOWNED							= 1<<4,
	SF3_WONT_TRIGGER_AT_THIS_EOT			= 1<<5,
	// SF3_IN_PLAY_DIRECTLY must be added to Auras putted directly in play from exile / deck / graveyard so they could enchant permanest
	// which cannot be normally enchanted (permanents with Shroud, Hexproof, etc.)
	SF3_IN_PLAY_DIRECTLY					= 1<<6,
	/*
	If we're in the damaging phases, SF3_ARCHANGEL_OF_THUNE_COUNTER will be added instead of counters if we're dealing with
	Archangel of Thune lifegain-triggered ability and instance(player, card)->eot_thoughness will carry the number of counters.
	Then, the counters will be added in PHASE_AFTER_DAMAGE if the creature isn't already dead
	*/
	SF3_ARCHANGEL_OF_THUNE_COUNTER			= 1<<7,
	SF3_IS_STEALING_AURA					= 1<<8,
	/* From SOI "Double-Faced Cards Rules Changes" : "Under the new rules, the converted mana cost of the back face of a DFC is based on
		the mana cost of the front face. (Previously, because the back faces lacked mana costs, their converted mana costs were all 0.)"
		So, we need to discriminate which side is on.
	*/
	SF3_CARD_IS_FLIPPED						= 1<<9,
	SF3_EPIC								= 1<<10,
	SF3_ECHO_PAID							= 1<<11,
	SF3_MADNESS_COST_PAID					= 1<<12,
	SF3_HARDCODED_SLEIGHT_WORDS_REPLACED	= 1<<13,
	SF3_HARDCODED_HACK_WORDS_REPLACED		= 1<<14,
	SF3_ENCHANTMENT_ALTERATION_P0			= 1<<15,
	SF3_ENCHANTMENT_ALTERATION_P1			= 1<<16,
	SF3_EMULATING_LANDS_PLAYED				= 1<<17,
	SF3_EMBALMED_OR_ETERNALIZED				= 1<<18,
	SF3_ESCAPE								= 1<<19,
	SF3_SWITCH_POW_TGH						= 1<<20,	//doesn't actually switch p/t, just means "Effects that alter the creature's power alter its toughness instead, and vice versa"; applies automatically under the current layering rules, but Manalink needs this helper
	SF3_IMPROVISE_PAID						= 1<<21,
	SF3_IN_PLAY_VIA_KODAMA_EAST_TREE		= 1<<22,
	SF3_CANNOT_PHASE_IN						= 1<<23,
	SF3_LEGEND_RULE_DISABLED				= 1<<24,
} special_flags3_t;


typedef enum
{
  // Set in card_aux_t::cardfrom for each card.

  // Source zone.
  CFW_0			= 0,		// None of the below.  From the stack or ante, perhaps.
  CFW_HAND		= 0x1,
  CFW_EXILE		= 0x2,
  CFW_CLONED_AURA		= 0x4,		// A card like Clone coming into play as a copy of an Aura card
  CFW_GRAVEYARD		= 0x8,
  CFW_LIBRARY		= 0x10,
  CFW_OUTSIDE_THE_GAME	= 0x20,
  CFW_COMMAND_ZONE	= 0x40,
  CFW_SOURCE_ZONE		= 0x7F,

  // Modifiers.
  CFW_IGNORE_SORCERY_TIMING	= 0x400,	// Allow sorceries and permanents to be cast at instant speed, and even during regeneration/damage prevention steps like LCBP_IGNORE_TIMING_RESTRICTIONS; but not to be responded to  at faster-than-normal speed.
  CFW_CLEAVE_COST_PAID	= 0x800,	// This card's cleave cost was paid (or it's Graveyard Dig and its alternative cost was paid), so remove bracketed text when displaying the card.
  CFW_DASH_COST_PAID	= 0x1000,
  CFW_EVOKE_COST_PAID	= 0x2000,
  CFW_KICKER_COST_PAID	= 0x4000,	// Any kicker cost was paid.  Exactly which kicker should be set in info (they're all linked abilities).
  CFW_MADNESS_COST_PAID	= 0x8000,
  CFW_MANIFEST		= 0x10000,	// Card has manifest.
  CFW_MORPH		= 0x20000,	// Card is known by the human to have morph.
  CFW_PROWL_COST_PAID	= 0x40000,
  CFW_SURGE_COST_PAID	= 0x80000,
  CFW_MIRACLE_COST_PAID	= 0x100000,	// Miracle cost was paid.  Necessary for CARD_ID_BONFIRE_OF_THE_DAMNED and CARD_ID_ENTREAT_THE_ANGELS.
  CFW_UNEARTH_COST_PAID	= 0x200000,	// Unearth cost was paid.  For CARD_ID_AVATAR_MALFEGOR.
  CFW_SPECTACLE_COST_PAID	= 0x400000,
  CFW_FORETOLD		= 0x800000,	// Card was cast from exile while it was foretold (not necessarily with its foretell ability).
  CFW_CREATED_TOKEN	= 0x1000000,	// Also free cards at the start of a duel, and cards from debug menu
  CFW_EPIC		= 0x2000000,	// A spell copied except for its epic ability.  Will also have CARD_FROM_COPY_SPELL set.
  CFW_COPY_SPELL		= 0x4000000,	// Was copied from a spell on the stack.  Not set for copies created in exile and then cast.
  CFW_PUT_INTO_PLAY	= 0x8000000,
  CFW_CAST		= 0x10000000,	// Was actually cast (if a land, was played normally)
  CFW_CAST_BY_NONOWNER	= 0x20000000,	// Wasn't cast by its owner.  Meaningful only if CARD_FROM_CAST set.
  CFW_ALTERNATIVE_COST	= 0x40000000,	// An alternative cost is paid instead of the spell's mana cost.  Usually set in response to EVENT_CHOOSE_MODE, but if already set in put_card_on_stack_first_call()'s this_card_from parameter, charges its alternative_cost parameter instead of the spell's cost.
  CFW_ADDITIONAL_COST	= (int)(0x80000000),	// Return this bit from EVENT_CHOOSE_MODE to cause EVENT_PAY_ALTERNATIVE_COST and EVENT_CANCEL_ALTERNATIVE_COST get sent, without suppressing the spell's mana cost.

  CFW_COPIABLE_CARD_FROM	= (CFW_IGNORE_SORCERY_TIMING | CFW_CLEAVE_COST_PAID
				   | CFW_DASH_COST_PAID | CFW_EVOKE_COST_PAID
				   | CFW_KICKER_COST_PAID | CFW_MADNESS_COST_PAID | CFW_MANIFEST
				   | CFW_MORPH | CFW_PROWL_COST_PAID | CFW_SURGE_COST_PAID
				   | CFW_MIRACLE_COST_PAID | CFW_UNEARTH_COST_PAID
				   | CFW_SPECTACLE_COST_PAID | CFW_FORETOLD | CFW_EPIC
				   | CFW_ALTERNATIVE_COST | CFW_ADDITIONAL_COST),
} CardFromWhere;
STATIC_ASSERT(sizeof(CardFromWhere) == 4, CardFromWhere_wrong_size);

typedef struct
{
  uint16_t id;
  uint16_t data2;
  uint32_t data;
} inst_info_t;

typedef struct
{
  int16_t generating_id;
  int16_t stored_iid;
} inst_stored_iid_t;

typedef struct card_ext_t
{
	uint32_t sp_keywords;
	uint32_t sp_keywords2;	// 0x4

#define EXT_MAX_SUBTYPES 12
	uint16_t subtype[EXT_MAX_SUBTYPES];	// 0x8
#undef EXT_MAX_SUBTYPES

#define EXT_MAX_INFO 6
	inst_info_t inst_info_data[EXT_MAX_INFO];	// 0x20
#undef EXT_MAX_INFO

	uint8_t mana_paid_to_cast[8];	// 0x50
	uint8_t phyrexian_mana_spent_to_cast;	// 0x58
	uint8_t snow_mana_spent_to_cast;	// 0x59
	uint8_t any_snow_mana_of_color_spent_to_cast_raw;	// 0x5a bits 0x40 and 0x80 free for other usage; 0x01 (COLOR_TEST_COLORLESS) also unused, but reserve it for the time being
	uint8_t treasure_mana_spent_to_cast;	// 0x5b

#define EXT_MAX_STORED_IIDS 12
	inst_stored_iid_t inst_stored_iids[EXT_MAX_STORED_IIDS];	// 0x5c, currently 48 bytes
#undef EXT_MAX_STORED_IIDS

	CardFromWhere cardfromwhere;	// 0x8c 4 bytes

	int16_t turn_etb;	// 0x90 if a permanent, the turn_number it entered the battlefield; if an effect card, the turn_number it was created.  Never set for non-effect non-permanents.
	int8_t became_player;	// 0x92 if >= 0, then this card changed control, becoming {became_player, became_card}.  See follow_control() for usage.
	uint8_t became_card;	// 0x93 invalid unless became_player >= 0 - in particular, just because this is >= 0 doesn't mean it's valid

	int8_t base_power;	// 0x94
	int8_t base_toughness;	// 0x95
	int8_t pow_mod_unblocked;	// 0x96 set during EVENT_CHECK_ABILITIES.  Three special values: -128 means lose exactly 4 life, -127 means lose exactly 2, -126 means lose all but 1.
	int8_t pow_before_attack;	// 0x97 Card's power before being flagged as attacking.  Stored at start of combat since power can be changed by the act of attacking.

	/* Just like card_instance_t::power and toughness, but not truncated to 0 if negative.  Should be stored there
	* instead, and truncate at usage point as needed, but there's too many uses still from shandalar.exe. */
	int16_t raw_power;	//0x98
	int16_t raw_toughness;	// 0x9a

	uint8_t soulbond;		// 0x9c card index of creature this is soulbonded to, or 0xff if none.  Always same player.
	uint8_t times_regenerated;	// 0x9d times regenerated this turn, for CARD_ID_SPINY_STARFISH
	uint8_t times_conspire_paid;	// 0x9e
	uint8_t times_replicate_paid;	// 0x9f

#define EXT_NUM_INVIS_COUNTERS 8
	uint8_t invis_counters[EXT_NUM_INVIS_COUNTERS];	// 0xa0
	uint8_t invis_counter_types[EXT_NUM_INVIS_COUNTERS];	// 0xa8
#undef EXT_NUM_INVIS_COUNTERS

	int16_t copy_iid_;	// 0xb0
	int16_t change_name_csvid_;	// 0xb2

	special_flags_t special_flags;	// 0xb4
	special_flags2_t special_flags2;	// 0xb8
	special_flags3_t special_flags3;	// 0xbc


} card_ext_t;
// ensure ManalinkEh.dll and drawcardlib.dll agree on size
STATIC_ASSERT(sizeof(struct card_ext_t) == 192, card_ext_t_wrong_size);

#endif
