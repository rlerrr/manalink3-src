// -*- c-basic-offset:2 -*-
#include "manalink.h"

// These are fairly common here, but shouldn't be used elsewhere
#define push_affected_card_stack	EXE_FN(void, 0x435C80, void)
#define pop_affected_card_stack		EXE_FN(void, 0x435CD0, void)

void count_colors_of_lands_in_play(void)
{
  // 0x4725C0

  /* Essentially rewritten, as the exe version was poorly treated by previous injections.  It included such gems as counting Blinking Spirit like a Bayou, and
   * similarly for about a dozen other random Homelands/Ice Age cards.  It's more reliable to just query the card instead of checking id by id anyway. */

  int i;
  for (i = 0; i < 8; ++i)
	{
	  basiclandtypes_controlled[0][i] = 0;
	  basiclandtypes_controlled[1][i] = 0;
	  landsofcolor_controlled[0][i] = 0;
	  landsofcolor_controlled[1][i] = 0;
	}

  colors_of_lands_in_play[0] = 0;
  colors_of_lands_in_play[1] = 0;

  int player, card;
  for (player = 0; player < 2; ++player)
	for (card = 0; card < active_cards_count[player]; ++card)
	  if (in_play(player, card) && is_what(player, card, TYPE_LAND))
		{
		  card_instance_t* instance = get_card_instance(player, card);

		  int colors = instance->card_color | mana_colors_added[player];
		  int basics;

		  ++landsofcolor_controlled[player][COLOR_ANY];
		  ++basiclandtypes_controlled[player][COLOR_ANY];

		  if (check_special_flags2(player, card, SF2_PRISMATIC_OMEN))
			{
			  colors |= COLOR_TEST_ANY_COLORED;
			  basics = COLOR_TEST_ANY_COLORED;
			}
		  else
			{
			  basics = 0;

			  if (has_subtype(player, card, SUBTYPE_SWAMP))
				basics |= COLOR_TEST_BLACK;
			  if (has_subtype(player, card, SUBTYPE_ISLAND))
				basics |= COLOR_TEST_BLUE;
			  if (has_subtype(player, card, SUBTYPE_FOREST))
				basics |= COLOR_TEST_GREEN;
			  if (has_subtype(player, card, SUBTYPE_MOUNTAIN))
				basics |= COLOR_TEST_RED;
			  if (has_subtype(player, card, SUBTYPE_PLAINS))
				basics |= COLOR_TEST_WHITE;

			  colors |= basics;
			}

		  if (check_special_flags2(player, card, SF2_CONTAMINATION))
			colors = COLOR_TEST_BLACK;

		  if (colors & COLOR_TEST_BLACK)
			++landsofcolor_controlled[player][COLOR_BLACK];
		  if (basics & COLOR_TEST_BLACK)
			++basiclandtypes_controlled[player][COLOR_BLACK];

		  if (colors & COLOR_TEST_BLUE)
			++landsofcolor_controlled[player][COLOR_BLUE];
		  if (basics & COLOR_TEST_BLUE)
			++basiclandtypes_controlled[player][COLOR_BLUE];

		  if (colors & COLOR_TEST_GREEN)
			++landsofcolor_controlled[player][COLOR_GREEN];
		  if (basics & COLOR_TEST_GREEN)
			++basiclandtypes_controlled[player][COLOR_GREEN];

		  if (colors & COLOR_TEST_RED)
			++landsofcolor_controlled[player][COLOR_RED];
		  if (basics & COLOR_TEST_RED)
			++basiclandtypes_controlled[player][COLOR_RED];

		  if (colors & COLOR_TEST_WHITE)
			++landsofcolor_controlled[player][COLOR_WHITE];
		  if (basics & COLOR_TEST_WHITE)
			++basiclandtypes_controlled[player][COLOR_WHITE];

		  if (colors & COLOR_TEST_ARTIFACT)
			++landsofcolor_controlled[player][COLOR_ARTIFACT];

		  if (!(colors & (COLOR_TEST_ANY_COLORED | COLOR_TEST_ARTIFACT)))
			++landsofcolor_controlled[player][COLOR_COLORLESS];

		  if (!(basics & COLOR_TEST_ANY_COLORED))
			++basiclandtypes_controlled[player][COLOR_COLORLESS];

		  colors_of_lands_in_play[player] |= colors;
		}

  colors_of_lands_in_play[0] &= COLOR_TEST_ANY_COLORED;
  colors_of_lands_in_play[1] &= COLOR_TEST_ANY_COLORED;

  /* This is called both from recalculate_all_cards_in_play() and from reassess_all_cards(); in the latter, it's before the checks for whether cards are
   * playable.  So this is a handy spot to check this, less wasteful than doing so continuously, and always gets done in time. */
  if ((player_bits[current_turn] & PB_COUNT_TOTAL_PLAYABLE_LANDS)
	  && (land_can_be_played & LCBP_LAND_HAS_BEEN_PLAYED)
	  && lands_played < total_playable_lands(current_turn))
	land_can_be_played &= ~LCBP_LAND_HAS_BEEN_PLAYED;
}

int add_to_die_rolls[2];
int roll_extra_dice[2];
uint8_t card_counts[2][7];
uint32_t card_flags[2];
uint8_t your_spells_cant_be_countered_by_color[2];

void recalculate_all_cards_in_play(void)
{
  // Original at 0x4351C0

  player_bits[0] &= ~PB_RESET_ON_RECALC_MASK;
  player_bits[1] &= ~PB_RESET_ON_RECALC_MASK;

  int disabling_mask = PB_HAND_ABILITIES_DISABLED | PB_GY_ABILITIES_DISABLED;

  memset(card_counts, 0, sizeof(card_counts));
  card_flags[0] = card_flags[1] = 0;
  add_to_die_rolls[0] = add_to_die_rolls[1] = 0;
  roll_extra_dice[0] = roll_extra_dice[1] = 0;
  int i;
  for(i=0;i<15;i++){
	  added_subtypes_not_in_play[0][i].subtype = added_subtypes_not_in_play[1][i].subtype = SUBTYPE_INVALID;
	  added_subtypes_not_in_play[0][i].added_forced = added_subtypes_not_in_play[1][i].added_forced = 0;
  }

  player_bits[0] &= ~disabling_mask;
  player_bits[1] &= ~disabling_mask;

  minimize_nondraining_mana();

  int p, c;

  for (p = 0; p < 2; ++p)
	{
	  card_instance_t* instance = get_card_instance(p, 0);
	  for (c = 0; c < active_cards_count[p]; ++c, ++instance)
		if (instance->internal_card_id != -1)
		{
		  if ((instance->state & (STATE_OUBLIETTED|STATE_IN_PLAY)) == STATE_IN_PLAY)	// These two (almost) equivalent to in_play(), which also excludes cards with STATE_INVISIBLE set
			{
			  // Original order here: regen status gets all five recalc flags; SET_COLOR; CHANGE_TYPE.  Abilities not forced to recalc.
			  instance->regen_status |= KEYWORD_RECALC_CHANGE_TYPE;
			  get_abilities(p, c, EVENT_CHANGE_TYPE, -1);
			  instance->regen_status |= KEYWORD_RECALC_SET_COLOR|KEYWORD_RECALC_ABILITIES|KEYWORD_RECALC_POWER|KEYWORD_RECALC_TOUGHNESS;
			  get_abilities(p, c, EVENT_SET_COLOR, -1);
			  get_abilities(p, c, EVENT_ABILITIES, -1);
			}
		  else{
			  reset_subtypes(instance, instance->internal_card_id);
		  }
		}
	}

  count_colors_of_lands_in_play();

  count_mana();

  player_bits[0] &= ~PB_HAND_REVEALED;
  player_bits[1] &= ~PB_HAND_REVEALED;

  card_instance_t* instance;
  for (p = 0; p < 2; ++p)
	for (c = 0; c < active_cards_count[p]; ++c)
	  if ((instance = in_play(p, c)))
		{
		  if (is_what(p, c, TYPE_CREATURE))
			{
			  get_abilities(p, c, EVENT_TOUGHNESS, -1);
			  if (instance->internal_card_id == -1)	// destroyed during get_abilities by lethal damage or toughness < 0
				continue;
			  get_abilities(p, c, EVENT_POWER, -1);
			}

		  /* 704.5r If a permanent has both a +1/+1 counter and a -1/-1 counter on it, N +1/+1 and N -1/-1 counters are removed from it, where N is the smaller
		   * of the number of +1/+1 and -1/-1 counters on it. */
		  if (instance->counters > 0 && instance->counters_m1m1 > 0 && is_what(p, c, TYPE_PERMANENT)
			  && !(instance->toughness <= 0 && is_what(p, c, TYPE_CREATURE)))
			{
			  int n = MIN(instance->counters, instance->counters_m1m1);
			  instance->counters -= n;
			  instance->counters_m1m1 -= n;
			}

		  /* There may well be a better place for this.  recalculate_all_cards_in_play() is called, at least, after a card or effect card resolves, a turn
		   * begins, at the end of untap, the start of the main phase, and when a permanent is killed. */
		  dispatch_event_with_attacker_to_one_card(p, c, EVENT_STATIC_EFFECTS, 1-p, -1);
		}

  if (ai_is_speculating == 0)	// Usually only checked for != 1.  Makes a difference during startup, I think.
	{
	  if (!(player_bits[0] & PB_HAND_REVEALED) != !(EXE_DWORD(0x628C24) & (1<<0)))
		{
		  if (player_bits[0] & PB_HAND_REVEALED)
			EXE_DWORD(0x628C24) |= 1<<0;
		  else
			EXE_DWORD(0x628C24) &= ~(1<<0);
		}

	  if (!(player_bits[1] & PB_HAND_REVEALED) != !(EXE_DWORD(0x628C24) & (1<<1)))
		{
		  if (player_bits[1] & PB_HAND_REVEALED)
			EXE_DWORD(0x628C24) |= 1<<1;
		  else
			EXE_DWORD(0x628C24) &= ~(1<<1);

		  EXE_FN(void, 0x47D2F0, void*)(EXE_PTR_VOID(0x786DC4));	// TENTATIVE_update_hand_window(hwnd_HandClass_opponent);
		}
	}
}

// Turn structure

void hook_helper_for_startduel(void)
{
  // This is usually called twice.  Sigh.

  EXE_FN(void, 0x432F80, void)();	// original helper_for_startduel()

  // Likely unnecessary - each will be initialized in either create_card_instance() or copy_to_display()
  for (int p = 0; p < 2; ++p)
	for (int c = 0; c < 150; ++c)
	  {
		get_card_instance(p, c)->ext = &card_ext[p][c];
		get_displayed_card_instance(p, c)->ext = &disp_card_ext[p][c];
	  }
}

void phase_changed(int player, int new_phase)
{
  //0x435F20
  if (ai_is_speculating != 1)
	EXE_FN(void, 0x4377e0, int, int)(player, new_phase);	// TENTATIVE_update_display_for_changed_phase(player, new_phase)

  cancel = 0;

  // Begin additions
  dispatch_event(player, 0, EVENT_PHASE_CHANGED);
  // End additions
}

int target_player_skips_untap(int player, int card, event_t event);

int untap_phase(int player)
{
  // Reset globals that are reset each turn
  your_spells_cant_be_countered_by_color[0] = your_spells_cant_be_countered_by_color[1] = 0;

  // Return 1 to skip the rest of the turn (without even a cleanup step!).  The exe only does this if a player dies.
  player_bits[0] &= ~PB_SEND_EVENT_UNTAP_CARD_TO_ALL;
  player_bits[1] &= ~PB_SEND_EVENT_UNTAP_CARD_TO_ALL;
  event_flags &= ~EF_ATTACKER_CHOOSES_BLOCKERS;	// Should get zerod at end of turn, but might as well be sure.
  dispatch_event(player, 0, EVENT_BEGIN_TURN);	// even if untap step will end up being skipped

  if (trace_mode & 2)
	{
	  char buf[200];
	  sprintf(buf, "%d: Entering Untap Phase.\n", ++EXE_DWORD(0x60EC40));
	  EXE_FN(void, 0x4A7D80, const char*)(buf);
	}

  /* The comprehensive rules don't say whether a temporary "You skip your next untap step" effect like Yosei, the Morning Star's goes away when there's a
   * continuous one like Stasis's on the battlefield, and I can't find a ruling.  I'm going to assume the active player chooses, and that he always chooses to
   * use the temporary one (so if the Stasis goes away, he'll untap sooner). */

  card_instance_t* instance;

  // Effects that make a specific player skip his next untap phase.  Also check for Shimmer here.
  int shimmering_lands = 0, curse_flag = 0;
  int p, c, skip = 0;
  for (p = 0; p < 2; ++p)
	for (c = 0; c < active_cards_count[p]; ++c)
	  if ((instance = in_play(p, c)))
		{
		  if( p == player )
			{
			  instance->state &= ~STATE_SUMMON_SICK_BACKUP;
			}
		  if (instance->internal_card_id == LEGACY_EFFECT_CUSTOM && instance->info_slot == (int)target_player_skips_untap && instance->targets[0].player == player && !skip)
			{
			  kill_card(p, c, KILL_EXILE);
			  skip = 1;
			}
		  else if (cards_data[instance->internal_card_id].id == CARD_ID_SHIMMER){
			shimmering_lands |= instance->info_slot;
		  }
		  else if (p == 1-player && (cards_data[instance->internal_card_id].id == CARD_ID_TEFERIS_CURSE ||
			cards_data[instance->internal_card_id].id == CARD_ID_CLOAK_OF_INVISIBILITY) && instance->damage_target_player == player)
		  {
			curse_flag = 1;
		  }
		}

  if( skip )
	return 0;

  // Permanents that make everyone skip their untap phase
  if (check_battlefield_for_id(2, CARD_ID_STASIS)
	  || check_battlefield_for_id(2, CARD_ID_THE_EON_FOG)
	  || check_battlefield_for_id(2, CARD_ID_SANDS_OF_TIME))
	return 0;

  untap_phasing(player, shimmering_lands, curse_flag);

  EXE_FN(int, 0x43A700, int)(player);	// The original version (with the Stasis check removed from the start, and the parts below removed)

  int untapped[151] = {0};
  for (c = 0; c < active_cards_count[player]; ++c)
	if ((instance = in_play(player, c)))
	  {
		if ((instance->untap_status & 3) == 3)
		  {
			// Begin additions
			untapped[c] = 1;
			// End additions
			instance->state &= ~STATE_TAPPED;
		  }

		// This is done in a separate loop in the exe; I don't think that's necessary.
		SET_BYTE0(instance->untap_status) = 0;
	  }

  // Begin additions
  count_colors_of_lands_in_play();
  count_mana();

  for (c = 0; c < active_cards_count[player]; ++c)
	if (untapped[c])
	  {
		if (player_bits[player] & PB_SEND_EVENT_UNTAP_CARD_TO_ALL)
		  dispatch_event(player, c, EVENT_UNTAP_CARD);
		else
		  dispatch_event_with_attacker_to_one_card(player, c, EVENT_UNTAP_CARD, 1-player, -1);
	  }
  // End additions

  recalculate_all_cards_in_play();
  EXE_FN(void, 0x472260, void)();	// TENTATIVE_reassess_all_cards()

  if (!EXE_DWORD(0x7a34d0))
	EXE_FN(int, 0x439c90, int)(1);	// TENTATIVE_check_for_stops(1)

  // Begin additions
  dispatch_event(player, 0, EVENT_END_OF_UNTAP_STEP);
  // End additions

  EXE_FN(void, 0x43a060, void)();	// mana_burn()

  return is_anyone_dead();
}

extern int hack_ai_decision_phase_upkeep;
int ai_decision_phase(int player, int *phase_code_to_go_to, int *becomes_second_arg_of_main_phase_and_discard_phase, int *becomes_third_arg_of_main_phase);
void mana_burn(void);
int upkeep_phase(int player)
{
  // 0x43acf0

  if (trace_mode & 2)
	{
	  char str[100];
	  sprintf(str, "%d: Entering UpKeep Phase.\n", EXE_DWORD(0x60EC40)++);
	  EXE_FN(void, 0x4a7d80, const char*)(str);	// append_to_trace_txt(str)
	}

  EXE_DWORD(0x7A2FD8) = 0;
  EXE_DWORD(0x7A34D0) = 0;
  EXE_DWORD(0x60A43C) = 0;

  // I strongly suspect this has to do with phase stops.
  if (trace_mode & 2)
	{
	  if (EXE_DWORD(0x4EF1AC) == -1)
		EXE_DWORD(0x60A54C) = 0;
	  else
		EXE_DWORD(0x60A54C) = ((EXE_DWORD(0x4EF1AC) != 4 || EXE_DWORD(0x4EF1B0) != player) && (EXE_DWORD(0x60A4AC) != 4 || EXE_DWORD(0x60A55C) != player));
	}
  else if (ai_is_speculating != 1)
	EXE_DWORD(0x60A54C) = (EXE_DWORD(0x4EF1AC) != -1 && (EXE_DWORD(0x4EF1AC) != 4 || EXE_DWORD(0x4EF1B0) != player));

  // Begin additions
  /* Normally ai speculation runs until end of turn and ai_decision_phase() returns a code to make switch_phase() go back to where speculation started, but
   * main_phase() seems to assume no speculation takes place before it. */
  if (ai_is_speculating != 1 && !(trace_mode & 2))
	{
	  EXE_FN(void, 0x472260, void)();	// TENTATIVE_reassess_all_cards()
	  EXE_FN(void, 0x435140, int, int)(17, 10);	// TENTATIVE_backup_data_for_ai_frontend_0(17, 5)	// first arg is unique to each call of TENTATIVE_backup_data_for_ai_frontend_0(), ends up in EXE_DWORD(0x60EC3C), and is interpreted in ai_decision_phase(); the latter is a relative amount of time to spend speculating, and is always 30 in exe calls.  Lower here since we're only speculating until end of phase.
	}
 speculate_more:
  if (EXE_DWORD(0x60EC3C) == 17)
	{
	  //card_instance_t* instance = get_card_instance(1,9);
	  EXE_FN(void, 0x498ED0, void)();	// TENTATIVE_restore_data_for_ai_frontend_0()
	  EXE_DWORD(0x72835C) = 0;
	  ai_modifier = 0;
	}
 // End additions

  current_phase = PHASE_BEGIN_UPKEEP;
  phase_changed(player, PHASE_BEGIN_UPKEEP);
  dispatch_trigger2(player, TRIGGER_UPKEEP, EXE_STR(0x739C20), 0, 0, 0);	//PROMPT_SPECIALFEPHASE[8]

  EXE_DWORD(0x60A43C) = 1;
  current_phase = PHASE_UPKEEP;
  EXE_FN(int, 0x436A20, int, int, const char*, int)(-1, current_phase, EXE_STR(0x60EEAC)/*PROMPT_CHECKFEPHASE[5]*/, EVENT_UPKEEP_PHASE);	// allow_response()
  EXE_DWORD(0x60A43C) = 0;

  dispatch_trigger2(player, TRIGGER_END_UPKEEP, EXE_STR(0x78FA70), 0, 0, 0);	//PROMPT_SPECIALFEPHASE[9]

  EXE_DWORD(0x60A54C) = 0;
  EXE_DWORD(0x620860) = 1;
  EXE_FN(void, 0x477070, void)();	// resolve_damage_cards_and_prevent_damage();

  EXE_DWORD(0x620860) = 0;
  EXE_DWORD(0x7A2FD8) = 0;
  mana_burn();

  // Begin additions
  int phase_code_to_go_to, becomes_second_arg_of_main_phase_and_discard_phase, becomes_third_arg_of_main_phase;
  hack_ai_decision_phase_upkeep = 1;
  ai_decision_phase(player, &phase_code_to_go_to, &becomes_second_arg_of_main_phase_and_discard_phase, &becomes_third_arg_of_main_phase);
  if (phase_code_to_go_to == 4)
	goto speculate_more;
  // End additions

  return is_anyone_dead();
}

// Effect cards

int effect_asterisk(int player, int card, event_t event)
{
  // 0x4a1bb0
  card_instance_t* instance = get_card_instance(player, card);
  if (!affect_me(instance->damage_target_player, instance->damage_target_card)
	  || affected_card == -1
	  || !((event == EVENT_POWER && (instance->eot_toughness & ASTERISK_AFFECTS_POWER))
		   || (event == EVENT_TOUGHNESS && (instance->eot_toughness & ASTERISK_AFFECTS_TOUGHNESS))))
	return 0;

  int p, c;
  int tp = instance->damage_target_player, tc = instance->damage_target_card;
  int modifier = 0;
  int count_who = instance->eot_toughness & (ASTERISK_COUNT_CONTROLLER | ASTERISK_COUNT_OPPONENT);
  int category = instance->eot_toughness & (ASTERISK_SUBTYPE_OF_INFO_SLOT
											|ASTERISK_HAND_COUNT
											|ASTERISK_CREATURES_IN_GRAVEYARD_PLUS_POWER_IN_BYTE0_TOUGHNESS_IN_BYTE1_OF_INFO_SLOT
											|ASTERISK_POWER_IN_BYTE0_TOUGHNESS_IN_BYTE1_MIN1_OF_INFO_SLOT
											|ASTERISK_NONWALL_CREATURES
											|ASTERISK_POWER_IN_BYTE0_TOUGHNESS_IN_BYTE1_OF_INFO_SLOT
											|ASTERISK_IID_OF_INFO_SLOT
											|ASTERISK_BASICLAND_TYPES_OF_INFO_SLOT);

  switch (category)
	{
	  case ASTERISK_BASICLAND_TYPES_OF_INFO_SLOT:
		/* Dakkon Blackblade 0x403840 (replaced in C): ASTERISK_BASICLAND_TYPES_OF_INFO_SLOT
		 *                                             |ASTERISK_AFFECTS_TOUGHNESS|ASTERISK_AFFECTS_POWER
		 *                                             |ASTERISK_COUNT_CONTROLLER
		 *                                             info_slot = COLOR_ANY */
		/* People of the Woods 0x42a910: ASTERISK_BASICLAND_TYPES_OF_INFO_SLOT
		 *                               |ASTERISK_AFFECTS_TOUGHNESS
		 *                               |ASTERISK_COUNT_CONTROLLER
		 *                               info_slot = COLOR_GREEN, token_status |= STATUS_BASICLAND_DEPENDANT */
		/* Nightmare 0x4c5450 (replaced in C): ASTERISK_BASICLAND_TYPES_OF_INFO_SLOT
		 *                                     |ASTERISK_AFFECTS_TOUGHNESS|ASTERISK_AFFECTS_POWER
		 *                                     |ASTERISK_COUNT_CONTROLLER
		 *                                     info_slot = COLOR_BLACK, token_status |= STATUS_BASICLAND_DEPENDANT */
		/* Angry Mob 0x4c54c0: ASTERISK_BASICLAND_TYPES_OF_INFO_SLOT
		 *                     |ASTERISK_AFFECTS_TOUGHNESS|ASTERISK_AFFECTS_POWER
		 *                     |ASTERISK_COUNT_OPPONENT (set only during controller's turn)
		 *                     info_slot = COLOR_BLACK */
		/* Gaea's Liege 0x4c5570: ASTERISK_BASICLAND_TYPES_OF_INFO_SLOT
		 *                        |ASTERISK_AFFECTS_TOUGHNESS|ASTERISK_AFFECTS_POWER
		 *                        |ASTERISK_COUNT_OPPONENT (set only while STATE_ATTACKING)
		 *                        |ASTERISK_COUNT_CONTROLLER (set only while not STATE_ATTACKING)
		 *                        info_slot = COLOR_GREEN */
		if (instance->eot_toughness & ASTERISK_COUNT_CONTROLLER)
		  modifier += basiclandtypes_controlled[tp][get_hacked_color(tp, tc, instance->info_slot)];

		if (instance->eot_toughness & ASTERISK_COUNT_OPPONENT)
		  modifier += basiclandtypes_controlled[1 - tp][get_hacked_color(tp, tc, instance->info_slot)];

		break;

	  case ASTERISK_IID_OF_INFO_SLOT:
		/* Beast of Burden 0x403c00: ASTERISK_TYPE_OF_INFO_SLOT__MUST_ALSO_SET_IID_OF_INFO_SLOT|ASTERISK_IID_OF_INFO_SLOT
		 *                           |ASTERISK_AFFECTS_TOUGHNESS|ASTERISK_AFFECTS_POWER
		 *                           |ASTERISK_COUNT_OPPONENT|ASTERISK_COUNT_CONTROLLER
		 *                           info_slot = TYPE_CREATURE */
		/* Gaea's Avenger 0x452cd0: ASTERISK_TYPE_OF_INFO_SLOT__MUST_ALSO_SET_IID_OF_INFO_SLOT|ASTERISK_IID_OF_INFO_SLOT
		 *                          |ASTERISK_AFFECTS_TOUGHNESS|ASTERISK_AFFECTS_POWER
		 *                          |ASTERISK_COUNT_OPPONENT
		 *                          info_slot = TYPE_ARTIFACT */
		/* Plague Rats 0x4c5790: ASTERISK_IID_OF_INFO_SLOT
		 *                           |ASTERISK_AFFECTS_TOUGHNESS|ASTERISK_AFFECTS_POWER
		 *                           |ASTERISK_COUNT_OPPONENT|ASTERISK_COUNT_CONTROLLER
		 *                           info_slot = (creature's internal_card_id) */
		for (p = 0; p < 2; ++p)
		  if (count_who & (p == tp ? ASTERISK_COUNT_CONTROLLER : ASTERISK_COUNT_OPPONENT))
			for (c = 0; c < active_cards_count[p]; ++c)
			  if (in_play(p, c))
				{
				  if (instance->eot_toughness & ASTERISK_TYPE_OF_INFO_SLOT__MUST_ALSO_SET_IID_OF_INFO_SLOT)
					{
					  if (is_what(p, c, instance->info_slot))
						++modifier;
					}
				  else if (get_id(p, c) == cards_data[instance->info_slot].id)
					++modifier;
				}
		break;

	  case ASTERISK_NONWALL_CREATURES:
		/* Keldon Warlord 0x4c57f0: ASTERISK_NONWALL_CREATURES
		 *                          |ASTERISK_AFFECTS_TOUGHNESS|ASTERISK_AFFECTS_POWER
		 *                          |ASTERISK_COUNT_CONTROLLER */
		for (p = 0; p < 2; ++p)
		  if (count_who & (p == tp ? ASTERISK_COUNT_CONTROLLER : ASTERISK_COUNT_OPPONENT))
			for (c = 0; c < active_cards_count[p]; ++c)
			  if (in_play(p, c) && is_what(p, c, TYPE_CREATURE) && !has_subtype(p, c, SUBTYPE_WALL))
				++modifier;
		break;

	  case ASTERISK_CREATURES_IN_GRAVEYARD_PLUS_POWER_IN_BYTE0_TOUGHNESS_IN_BYTE1_OF_INFO_SLOT:
		/* Lhurgoyf 0x40df80: ASTERISK_CREATURES_IN_GRAVEYARD_PLUS_POWER_IN_BYTE0_TOUGHNESS_IN_BYTE1_OF_INFO_SLOT
		 *                    |ASTERISK_AFFECTS_TOUGHNESS|ASTERISK_AFFECTS_POWER
		 *                    |ASTERISK_COUNT_OPPONENT|ASTERISK_COUNT_CONTROLLER
		 *                    info_slot = 0x100 */
		for (p = 0; p < 2; ++p)
		  if (count_who & (p == tp ? ASTERISK_COUNT_CONTROLLER : ASTERISK_COUNT_OPPONENT))
			for (c = 0; c < 500; ++c)
			  {
				int iid = get_grave(p)[c];
				if (iid >= 0 && is_what(-1, iid, TYPE_CREATURE))
				  ++modifier;
			  }

		if (event == EVENT_POWER)
		  modifier += BYTE0(instance->info_slot);
		else
		  modifier += BYTE1(instance->info_slot);
		break;

	  case ASTERISK_HAND_COUNT:
		/* Maro 0x40e4a0 (replaced in C): ASTERISK_HAND_COUNT
		 *                                |ASTERISK_AFFECTS_TOUGHNESS|ASTERISK_AFFECTS_POWER
		 *                                |ASTERISK_COUNT_CONTROLLER
		 *                                info_slot = 0 */
		if (count_who & ASTERISK_COUNT_CONTROLLER)
		  modifier += hand_count[player];
		if (count_who & ASTERISK_COUNT_OPPONENT)
		  modifier += hand_count[1-player];
		break;

	  case ASTERISK_SUBTYPE_OF_INFO_SLOT:
		/* Swarm of Rats 0x4140f0: ASTERISK_SUBTYPE_OF_INFO_SLOT
		 *                         |ASTERISK_AFFECTS_POWER
		 *                         |ASTERISK_COUNT_CONTROLLER
		 *                         info_slot = SUBTYPE_RAT */
		for (p = 0; p < 2; ++p)
		  if (count_who & (p == tp ? ASTERISK_COUNT_CONTROLLER : ASTERISK_COUNT_OPPONENT))
			for (c = 0; c < active_cards_count[p]; ++c)
			  if (in_play(p, c) && has_subtype(p, c, from_hardcodedsubtype_to_subtype(instance->info_slot)))
				++modifier;
		break;

	  case ASTERISK_POWER_IN_BYTE0_TOUGHNESS_IN_BYTE1_OF_INFO_SLOT:
		// Unused
		if (event == EVENT_POWER)
		  modifier = BYTE0(instance->info_slot);
		else
		  modifier = BYTE1(instance->info_slot);
		break;

	  case ASTERISK_POWER_IN_BYTE0_TOUGHNESS_IN_BYTE1_MIN1_OF_INFO_SLOT:
		// Unused
		if (event == EVENT_POWER)
		  modifier = BYTE0(instance->info_slot);
		else
		  {
			modifier = BYTE1(instance->info_slot);
			if (event_result + modifier < 1)
			  {
				if (event_result > 1)
				  modifier = 1 - event_result;
				else
				  modifier = 0;
			  }
		  }
		break;
	}

  event_result += modifier;

  /* counter_power/toughness on the effect card, not what it's attached to.  The Sorceress Queen effect looks for this effect when determining the attached
   * card's characteristic-defining power/toughness. */
  if (event == EVENT_POWER)
	instance->counter_power = modifier;
  else
	instance->counter_toughness = modifier;

  return 0;
}

// If an effect is created with source hack_force_effect_change_source.from, change it to be hack_force_effect_change_source.to before sending it to the exe.
HackForceEffectChangeSource hack_force_effect_change_source = {{-1,-1}, {-1,-1}};

int create_legacy_effect_exe(int player, int card, int iid, int t_player, int t_card)
{
  // Not a replacement for the original function at 0x4a09a0, but a front end to make things right if called with an activation card or another effect.

  if (hack_force_effect_change_source.from.player != -1
	  && player == hack_force_effect_change_source.from.player
	  && card == hack_force_effect_change_source.from.card)
	{
	  player = hack_force_effect_change_source.to.player;
	  card = hack_force_effect_change_source.to.card;
	}

  card_instance_t* instance = get_card_instance(player, card);
  int csvid;

  if (instance->internal_card_id == activation_card)
	return EXE_FN(int, 0x4a09a0, int, int, int, int, int)(instance->parent_controller, instance->parent_card, iid, t_player, t_card);

  if (instance->internal_card_id < 0)	// Maybe use original_internal_card_id?
	return EXE_FN(int, 0x4a09a0, int, int, int, int, int)(player, card, iid, t_player, t_card);

  csvid = cards_data[instance->internal_card_id].id;
  if (csvid >= 901 && csvid <= 908)
	{
	  int leg = EXE_FN(int, 0x4a09a0, int, int, int, int, int)(player, card, iid, t_player, t_card);
	  if (leg != -1)
		{
		  card_instance_t* legacy = get_card_instance(player, leg);
		  legacy->damage_source_player = instance->damage_source_player;
		  legacy->damage_source_card = instance->damage_source_card;
		  legacy->original_internal_card_id = instance->original_internal_card_id;
		  legacy->display_pic_csv_id = instance->display_pic_csv_id;
		  legacy->display_pic_num = instance->display_pic_num;
		}
	  return leg;
	}

  if (csvid == CARD_ID_FACE_DOWN_CREATURE && instance->targets[12].player >= 0 && instance->targets[12].player <= available_slots)
	{
	  int leg = EXE_FN(int, 0x4a09a0, int, int, int, int, int)(player, card, iid, t_player, t_card);
	  if (leg != -1)
		{
		  card_instance_t* legacy = get_card_instance(player, leg);
		  legacy->original_internal_card_id = get_internal_card_id_from_csv_id(instance->targets[12].player);
		  legacy->display_pic_csv_id = instance->targets[12].player;
		  legacy->display_pic_num = get_card_image_number(instance->targets[12].player, player, card);
		}
	  return leg;
	}

  return EXE_FN(int, 0x4a09a0, int, int, int, int, int)(player, card, iid, t_player, t_card);
}

// Creates a sourceless effect card, with name/text/image from iid.
int create_legacy_effect_from_iid(int player, int iid, int (*func_ptr)(int, int, event_t), int t_player, int t_card)
{
  int legacy_card = add_card_to_hand(player, LEGACY_EFFECT_CUSTOM);
  if (legacy_card == -1)
	return -1;

  card_instance_t* legacy = get_card_instance(player, legacy_card);
  legacy->state = (player == 1) ? STATE_IN_PLAY | STATE_OWNED_BY_OPPONENT : STATE_IN_PLAY;
  --hand_count[player];

  card_data_t* cd = &cards_data[iid];
  legacy->mana_color = legacy->card_color = legacy->initial_color = legacy->color = cd->color;
  legacy->damage_source_player = player;
  legacy->damage_source_card = legacy_card;

  int csvid = cards_data[iid].id;

  legacy->display_pic_csv_id = csvid;
  int num_pics = cards_ptr[csvid]->num_pics;
  legacy->display_pic_num = num_pics <= 1 ? 0 : internal_rand(num_pics);

  legacy->damage_target_player = t_player;
  legacy->damage_target_card = t_card;

  if (t_player != -1 && t_card != -1)
	{
	  card_instance_t* attached_to = get_card_instance(t_player, t_card);
	  attached_to->regen_status |= KEYWORD_RECALC_ALL;
	}

  legacy->info_slot = (int)func_ptr;

  return legacy_card;
}

int create_legacy_activate_from_iid(int player, int iid, int (*func_ptr)(int, int, event_t), int t_player, int t_card)
{
  int legacy_card = add_card_to_hand(player, LEGACY_EFFECT_ACTIVATED);
  if (legacy_card == -1)
	return -1;

  card_instance_t* legacy = get_card_instance(player, legacy_card);
  legacy->state = (player == 1) ? STATE_IN_PLAY | STATE_OWNED_BY_OPPONENT : STATE_IN_PLAY;
  --hand_count[player];

  card_data_t* cd = &cards_data[iid];
  legacy->mana_color = legacy->card_color = legacy->initial_color = legacy->color = cd->color;
  legacy->damage_source_player = player;
  legacy->damage_source_card = legacy_card;

  int csvid = cards_data[iid].id;

  legacy->display_pic_csv_id = csvid;
  int num_pics = cards_ptr[csvid]->num_pics;
  legacy->display_pic_num = num_pics <= 1 ? 0 : internal_rand(num_pics);

  legacy->damage_target_player = t_player;
  legacy->damage_target_card = t_card;

  if (t_player != -1 && t_card != -1)
	{
	  card_instance_t* attached_to = get_card_instance(t_player, t_card);
	  attached_to->regen_status |= KEYWORD_RECALC_ALL;
	}

  legacy->info_slot = (int)func_ptr;

  return legacy_card;
}

int hack_xx = 1;
int override_xx = 0;
void format_manacost_into_global_allpurpose_buffer(int ignored, int* mana_cost_array, int x_so_far, int max_x)
{
  // 0x42f1f0

  char intro[300];
  intro[0] = 0;

  if (stack_size > 0)
	// sprintf_CastingActivatingOrProcessing_CardName(...)
	EXE_FN(void, 0x436980, char*, int, int, int)(intro, stack_data[stack_size - 1].generating_event,
												 stack_cards[stack_size - 1].player, stack_cards[stack_size - 1].card);

  char str[100];
  str[0] = 0;
  char* p = str;

  if (mana_cost_array[COLOR_COLORLESS] == -1 || mana_cost_array[COLOR_ARTIFACT] == -1)
	{
	  // Begin additions
	  int our_xx = hack_xx;
	  const char* cost;
	  if (hack_xx == 1
		  && stack_size > 0
		  && stack_data[stack_size - 1].generating_event == EVENT_RESOLVE_SPELL
		  && (cost = cards_ptr[get_id(stack_cards[stack_size - 1].player, stack_cards[stack_size - 1].card)]->mana_cost_text)
		  && strstr(cost, "|X|X"))
		{
		  our_xx = 2;
		  if (strstr(cost, "|X|X|X"))
			our_xx = 3;
		}

	  if( override_xx )		// For cases in which an alternate cost has a different number of |X's (see card Fall of the Titans); caller's responsibility to restore
		our_xx = override_xx;

	  int divisor = our_xx == 2 ? 2 : our_xx == 3 ? 3 : 1;
	  const char* fmt = divisor == 1 ? "|X" : divisor == 2 ? "|X|X" : "|X|X|X";
	  // End additions

	  if (max_x == -1)
		p += sprintf(p, EXE_STR(0x728578)/*PROMPT_GRABMANA[1]*/, fmt, x_so_far / divisor);
	  else if (max_x > x_so_far)
		p += sprintf(p, EXE_STR(0x62853C)/*PROMPT_GRABMANA[2]*/, fmt, x_so_far / divisor, max_x / divisor);
	}
  else if (mana_cost_array[COLOR_COLORLESS] || mana_cost_array[COLOR_ARTIFACT])
	{
	  int generic = mana_cost_array[COLOR_COLORLESS] + mana_cost_array[COLOR_ARTIFACT];
	  if (generic > 20)
		while (generic >= 10)
		  {
			p += sprintf(p, "|10");
			generic -= 10;
		  }

	  if (generic)
		p += sprintf(p, "|%d", generic);
	}

  char mana_symbol[3] = {'|', 'B', 0};
  const char* mana_colors = "XBUGRW";
  int i, j;
  for (i = COLOR_BLACK; i <= COLOR_WHITE; ++i)
	if (mana_cost_array[i])
	  {
		mana_symbol[1] = mana_colors[i];

		if (mana_cost_array[i] == -1)
		  {
			if (max_x == -1)
			  p += sprintf(p, EXE_STR(0x728578)/*PROMPT_GRABMANA[1]*/, mana_symbol, x_so_far);
			else if (max_x > x_so_far)
			  p += sprintf(p, EXE_STR(0x62853C)/*PROMPT_GRABMANA[2]*/, mana_symbol, x_so_far, max_x);
		  }
		else
		  for (j = 0; mana_cost_array[i] > j; ++j)
			p += sprintf(p, "%s", mana_symbol);
	  }

  p = (char*)(0x60a690);	// global_all_purpose_buffer[]
  p += sprintf(p, "%s, ", intro);
  sprintf(p, EXE_STR(0x786B00)/*PROMPT_GRABMANA[0]*/, str);
}

void event_activate_then_duplicate_into_stack(int player, int card, int event, int new_attacking_card_controller, int new_attacking_card);
void human_autotap_for_mana(int player, int* amt, int* unknown_v46, int unknown_v47);
int pay_mana_maximally_satisfied(int* pay_mana_array, int x_val, int max_x_val);
int try_to_pay_for_mana_by_autotapping(int player, int* amt, int* unknown_v46, int autotap_flags, int unknown_v47);
extern int pay_mana_xbugrwaU[8];
int mana_colors_added[2];
int mana_color_override[2][8];
int mana_quantity_override[2][8];
int multi_mana_transmutation[2][2];
extern int charge_mana_called_from_pay_phyrexian_mana;
#define APPLY_MANA_IN_POOL_TO_COSTS(total_paid)	\
	apply_mana_in_pool_to_cost(player, amtspaid, total_paid, amt_of_nonartifact_mana);	\
	apply_mana_in_pool_to_colorless_cost(player, amtspaid, total_paid, amt_of_nonartifact_mana, &x_value, max_x_value);	\
	apply_mana_in_pool_to_x_cost(player, amtspaid, total_paid, amt_of_nonartifact_mana, &x_value, max_x_value)

#define amt_to_apply_to_cost					EXE_FN(int, 0x4300d0, int*, int, int*, int, int, int, int)
#define apply_mana_in_pool_to_colorless_cost	EXE_FN(void, 0x42ef80, int, int*, int*, int, int*, int)
#define apply_mana_in_pool_to_cost				EXE_FN(void, 0x42ec40, int, int*, int*, int)
#define apply_mana_in_pool_to_x_cost			EXE_FN(void, 0x42edc0, int, int*, int*, int, int*, int)
#define apply_mana_to_cost						EXE_FN(void, 0x430060, int*, int, int, int*, int, int, color_t, int*, int*)
#define calculate_needed_mana_colors			EXE_FN(int, 0x42f1a0, int*)
#define copy_mana_pool_to_display				EXE_FN(void, 0x4388d0, void)
#define TENTATIVE_reassess_all_cards			EXE_FN(void, 0x472260, void)
#define resolve_top_card_on_stack				EXE_FN(void, 0x436740, void)
#define single_color_test_bit_to_color_t		EXE_FN(color_t, 0x4358f0, color_test_t)
#define TENTATIVE_update_mana_spent				EXE_FN(void, 0x430260, int*)

#define EXE_2D_ARR(typ, dim1, dim2, addr)		((typ(*)[dim2])addr)	// dim1 for documentation only

#define TENTATIVE_color_clicked_in_mana_summary_pane	EXE_DWORD(0x60a52c)
#define global_all_purpose_buffer				((char*)(0x60a690))
#define WILDGUESS_phase_to_run_to				EXE_DWORD(0x4ef1ac)
#define raw_mana_may_be_spent_as_color			EXE_2D_ARR(int, 2, 11, 0x60a4b4)
#define WILDGUESS_whose_phase_to_run_to			EXE_DWORD(0x4ef1b0)

int charge_mana(int player, color_t color, int amount)
{
  int old_affected_card_controller = affected_card_controller;
  int old_affected_card = affected_card;

  if (color == COLOR_ANY)    // added
    color = COLOR_COLORLESS; // added

  unknown62BCEC = 0;
  EXE_DWORD(0x4d7cb0) = 200;

  int amtspaid[COLOR_ARTIFACT + 1] = {0};
  int total_paid = 0;

  int life_to_pay_for_krrik = 0;

  if (!(land_can_be_played & LCBP_CARD_BEING_COPIED))
    {
	  int old_land_can_be_played = land_can_be_played;
	  land_can_be_played |= LCBP_CHARGING_MANA;

#if 0	// Apparently MicroProse's attempt at Power Artifact.  We won't be using it.
      if (pay_mana_xbugrwaU[7] > 0)
		{
		  if (color)
			{
			  if (pay_mana_xbugrwaU[0] > 0)
				{
				  int diff = pay_mana_xbugrwaU[0] - 2*pay_mana_xbugrwaU[7];
				  pay_mana_xbugrwaU[0] = MAX(diff, 1);
				}
			}
		  else if (amount != -1)
			{
			  int diff = amount - 2*pay_mana_xbugrwaU[7];
			  amount = MAX(diff, 1);
			}
		}
#endif

      pay_mana_xbugrwaU[color] += amount;

      int amt_of_nonartifact_mana = has_mana(player, COLOR_ARTIFACT, 1) - has_mana(player, COLOR_ANY, 1);
      int autotap_matching_colors_in_pool = 1;	// a parameter in Shandalar
      int autotap_colored_in_pool_for_colorless, autotap_pool_for_x, autotap_sources_human, autotap_sources_ai;
      if (!ldoubleclicked
		  && !IS_AI(player))
		{
		  autotap_colored_in_pool_for_colorless = autotap_pool_for_x = autotap_sources_human = 0;
		  autotap_sources_ai = 0;
		}
      else
		{
		  //autotap_matching_colors_in_pool = 1;
		  autotap_colored_in_pool_for_colorless = autotap_pool_for_x = autotap_sources_human = 1;
		  if (!IS_AI(player))
			autotap_sources_ai = 0;
		  else
			autotap_sources_ai = 1;
		}

      if (player == AI && !(trace_mode & 2))
		{
		  int any_x_cost = 0;
		  int x = 0;

		  color_t c;
		  for (c = COLOR_COLORLESS; c <= COLOR_ARTIFACT; ++c)
			if (pay_mana_xbugrwaU[c] == -1)
			  {
				any_x_cost = 1;
				if (ai_is_speculating == 1)
				  {
					int avail = has_mana(player, c, 1);
					if (c == COLOR_COLORLESS)
					  {
						color_t d;
						for (d = COLOR_COLORLESS; d <= COLOR_ARTIFACT; ++d)
						  if (pay_mana_xbugrwaU[d] > 0)
							avail -= pay_mana_xbugrwaU[d];
					  }

					if (avail > 0)
					  x += avail;
				  }
			  }

		  if (any_x_cost)
			{
			  if (ai_is_speculating == 1)
				{
				  if (x > 1 && internal_rand(3))
					x = internal_rand(x - 1) + 1;

				  if (x > max_x_value && max_x_value != -1)
					x = max_x_value;

				  EXE_DWORD(0x7a2fe4) = x;		// TENTATIVE_ai_branch_value_99_is_abort
				  EXE_FN(void, 0x498f20, void)();	// TENTATIVE_ai_save_values_on_speculative_branch()
				}
			  else
				{
				  EXE_FN(int, 0x499050, void)();	// TENTATIVE_ai_retrieve_values_on_chosen_branch()

				  if (EXE_DWORD(0x7a2fe4) == 99)	// TENTATIVE_ai_branch_value_99_is_abort
					EXE_DWORD(0x7a2fe4) = 0;		// TENTATIVE_ai_branch_value_99_is_abort

				  x = EXE_DWORD(0x7a2fe4);		// TENTATIVE_ai_branch_value_99_is_abort
				}
			}

		  max_x_value = x;
		}

#if 0	// as above
      if (pay_mana_xbugrwaU[7] <= 0)
		x_value = 0;
      else
		x_value = 2 * pay_mana_xbugrwaU[7];
#else
      x_value = 0;	// Shandalar: = additional_x_avail (a parameter)
#endif

      if (max_x_value == 0)
		{
		  color_t c;
		  for (c = COLOR_COLORLESS; c <= COLOR_ARTIFACT; ++c)
			if (pay_mana_xbugrwaU[c] == -1)
			  pay_mana_xbugrwaU[c] = 0;
		}

      int pay_mana_has_x = 0;
      color_t c;
      for (c = COLOR_COLORLESS; c <= COLOR_ARTIFACT; ++c)
		if (pay_mana_xbugrwaU[c] == -1)
		  pay_mana_has_x = 1;

// Begin additions
	  if((card_flags[player] & CFLAGS_KRRIK) && pay_mana_xbugrwaU[COLOR_BLACK] && !charge_mana_called_from_pay_phyrexian_mana)
		{
			int cpl = can_pay_life(player, 2);
			int max_life = how_much_life_can_i_pay(player);
			char buffer[150];
			int max, min;
			if(cpl){
				max = MIN(pay_mana_xbugrwaU[COLOR_BLACK], (max_life/2));
				min = MAX(0, pay_mana_xbugrwaU[COLOR_BLACK] - has_mana(player, COLOR_BLACK, 1));
				sprintf(buffer, " Pay 2 life for how much black mana? (max %d, min %d)", max, min);
				redo:;
				int chosen = choose_a_number(player, buffer, max);
				if( chosen == -1 ){
					cancel = 1;
					return 0;
				}
				else if(chosen <= max){
					if(chosen >= ((max_life-6)/2) && player == AI){
						ai_modifier -= 999;
						cancel = 1;
						return 0;
					}
					life_to_pay_for_krrik += 2*chosen;
					pay_mana_xbugrwaU[COLOR_BLACK] -= chosen;
				}
				else{
					if(player == AI){
						ai_modifier -= 100;
						cancel = 1;
						return 0;
					}
					else{
						goto redo;
					}
				}
			}
		}
//End additions

      if (autotap_matching_colors_in_pool
		  && !pay_mana_maximally_satisfied(pay_mana_xbugrwaU, x_value, max_x_value))
		{
		  apply_mana_in_pool_to_cost(player, amtspaid, &total_paid, amt_of_nonartifact_mana);
		  copy_mana_pool_to_display();
		}

      if (autotap_colored_in_pool_for_colorless
		  && !pay_mana_maximally_satisfied(pay_mana_xbugrwaU, x_value, max_x_value))
		{
		  apply_mana_in_pool_to_colorless_cost(player, amtspaid, &total_paid, amt_of_nonartifact_mana, &x_value, max_x_value);
		  copy_mana_pool_to_display();
		}

      if (autotap_pool_for_x && pay_mana_has_x
		  && !pay_mana_maximally_satisfied(pay_mana_xbugrwaU, x_value, max_x_value))
		{
		  apply_mana_in_pool_to_x_cost(player, amtspaid, &total_paid, amt_of_nonartifact_mana, &x_value, max_x_value);
		  copy_mana_pool_to_display();
		}

      if (autotap_sources_human)
		human_autotap_for_mana(player, amtspaid, &total_paid, 1);

      if (autotap_sources_ai
		  && !pay_mana_maximally_satisfied(pay_mana_xbugrwaU, x_value, max_x_value))
		{	// AI-only autotapping
		  try_to_pay_for_mana_by_autotapping(player, amtspaid, &total_paid, AUTOTAP_NO_CREATURES|AUTOTAP_NO_DONT_AUTO_TAP, 1);

		  if (!pay_mana_maximally_satisfied(pay_mana_xbugrwaU, x_value, max_x_value))
			try_to_pay_for_mana_by_autotapping(player, amtspaid, &total_paid, AUTOTAP_NO_DONT_AUTO_TAP, 1);

		  if (!pay_mana_maximally_satisfied(pay_mana_xbugrwaU, x_value, max_x_value))
			try_to_pay_for_mana_by_autotapping(player, amtspaid, &total_paid, AUTOTAP_NO_CREATURES|AUTOTAP_NO_ARTIFACTS|AUTOTAP_NO_NONBASIC_LANDS, 1);

		  if (!pay_mana_maximally_satisfied(pay_mana_xbugrwaU, x_value, max_x_value))
			try_to_pay_for_mana_by_autotapping(player, amtspaid, &total_paid, AUTOTAP_NO_CREATURES|AUTOTAP_NO_ARTIFACTS, 1);

		  if (!pay_mana_maximally_satisfied(pay_mana_xbugrwaU, x_value, max_x_value))
			try_to_pay_for_mana_by_autotapping(player, amtspaid, &total_paid, AUTOTAP_NO_CREATURES, 1);

		  if (!pay_mana_maximally_satisfied(pay_mana_xbugrwaU, x_value, max_x_value))
			try_to_pay_for_mana_by_autotapping(player, amtspaid, &total_paid, 0, 1);
		}

      if (IS_AI(player))
		{
		  if (!pay_mana_maximally_satisfied(pay_mana_xbugrwaU, x_value, max_x_value)
			  && !pay_mana_has_x)
			cancel = 1;
		}
      else
		while (!pay_mana_maximally_satisfied(pay_mana_xbugrwaU, x_value, max_x_value))
		  {
			int any_nonx_mana = 0;
			for (c = COLOR_COLORLESS; c <= COLOR_ARTIFACT; ++c)
			  if (pay_mana_xbugrwaU[c] > 0)
				{
				  any_nonx_mana = 1;
				  break;
				}

			format_manacost_into_global_allpurpose_buffer(0, pay_mana_xbugrwaU, x_value, max_x_value);
			int card = EXE_FN(int, 0x49C8D0, int, int, int, int, int, char*, int)(player, player, player, 0, 0, global_all_purpose_buffer, any_nonx_mana ? 1 : 3);
			if (EXE_DWORD(0x60a550) != -1 || (card != -1 && card != -2))
			  {
				if (EXE_DWORD(0x60a550) == -1 || card != -1)
				  {
					card_instance_t* inst = get_card_instance(player, card);
					int iid = inst->internal_card_id;
					if (iid >= 0
						&& (cards_data[iid].extra_ability & EA_MANA_SOURCE)
						&& ((cards_data[iid].type & TYPE_INTERRUPT)
							|| (inst->state & (STATE_IN_PLAY | STATE_OUBLIETTED)) == STATE_IN_PLAY))
					  {
						int old_mana_pool[8], old_pay_mana[8], old_x_value, old_max_x_value, i;
						for (i = 0; i < 8; ++i)
						  old_mana_pool[i] = mana_pool[player][i];

						int (*old_charge_mana_addr_of_pre_mana_pool)[8] = charge_mana_addr_of_pre_mana_pool;
						charge_mana_addr_of_pre_mana_pool = &old_mana_pool;
						int* old_charge_mana_addr_of_x_value = charge_mana_addr_of_x_value;
						charge_mana_addr_of_x_value = &old_x_value;
						int (*old_charge_mana_addr_of_pay_mana_xbugrw)[8] = charge_mana_addr_of_pay_mana_xbugrw;
						charge_mana_addr_of_pay_mana_xbugrw = &old_pay_mana;
						int* old_charge_mana_addr_of_max_x_value = charge_mana_addr_of_max_x_value;
						charge_mana_addr_of_max_x_value = &old_max_x_value;

						old_x_value = x_value;
						x_value = 0;
						old_max_x_value = max_x_value;
						max_x_value = -1;
						for (i = 0; i < 8; ++i)
						  {
							old_pay_mana[i] = pay_mana_xbugrwaU[i];
							pay_mana_xbugrwaU[i] = 0;
						  }

						if ((inst->state & (STATE_OUBLIETTED|STATE_IN_PLAY)) != STATE_IN_PLAY)
						  {
							put_card_on_stack2(player, card);
							TENTATIVE_reassess_all_cards();
						  }
						else if (dispatch_event_to_single_card(player, card, EVENT_CAN_ACTIVATE, 1 - player, -1))
						  {
							put_card_or_activation_onto_stack(player, card, EVENT_RESOLVE_ACTIVATION, player, 0);
							needed_mana_colors = calculate_needed_mana_colors(old_pay_mana);
							tapped_for_mana_color = -1;
							int was_tapped = inst->state & STATE_TAPPED;
							event_activate_then_duplicate_into_stack(player, card, EVENT_ACTIVATE, 1 - player, -1);

							needed_mana_colors = 0;

							if (cancel == 1)
							  {
								cancel = 0;
								obliterate_top_card_of_stack();
							  }
							else
							  {
								land_can_be_played &= ~LCBP_CHARGING_MANA;

								if (!was_tapped && (inst->state & STATE_TAPPED))
								  {
									dispatch_event(player, card, EVENT_TAP_CARD);// Needs to either dispatch EVENT_PLAY_ABILITY instead, or also dispatch EVENT_TAPPED_TO_PLAY_ABILITY
									//begin additions
									dispatch_trigger2(player, TRIGGER_TAP_CARD, EXE_STR(0x78fba8), 1, player, card);	// PROMPT_SPECIALFEPHASE[7]
									//end additions
									play_sound_effect(WAV_TAP);
								  }
								resolve_top_card_on_stack();

								land_can_be_played |= LCBP_CHARGING_MANA;

								TENTATIVE_reassess_all_cards();
							  }
						  }

						charge_mana_addr_of_pre_mana_pool = old_charge_mana_addr_of_pre_mana_pool;
						charge_mana_addr_of_x_value = old_charge_mana_addr_of_x_value;
						charge_mana_addr_of_pay_mana_xbugrw = old_charge_mana_addr_of_pay_mana_xbugrw;
						charge_mana_addr_of_max_x_value = old_charge_mana_addr_of_max_x_value;

						x_value = old_x_value;
						max_x_value = old_max_x_value;

						for (i = 0; i < 8; ++i)
						  pay_mana_xbugrwaU[i] = old_pay_mana[i];

						for (i = 0; i < 8; ++i)
						  mana_pool[player][i] -= old_mana_pool[i];

						amt_of_nonartifact_mana = 0;
						APPLY_MANA_IN_POOL_TO_COSTS(&total_paid);

						for (i = 0; i < 8; ++i)
						  mana_pool[player][i] += old_mana_pool[i];

						copy_mana_pool_to_display();
					  }
				  }
			  }
			else if (EXE_DWORD(0x60a564) == -2)
			  {
				if (WILDGUESS_whose_phase_to_run_to == -1 && WILDGUESS_phase_to_run_to == -1)
				  {
					if (card == -1)
					  cancel = 1;
					break;
				  }
				else if (!any_nonx_mana)
				  break;
			  }
			else if (EXE_DWORD(0x60a564) == -3 && EXE_DWORD(0x60a434) == player && TENTATIVE_color_clicked_in_mana_summary_pane != -1)
			  {
				if (mana_pool[player][TENTATIVE_color_clicked_in_mana_summary_pane] > 0)
				  {
					// Apply directly
					if (TENTATIVE_color_clicked_in_mana_summary_pane != COLOR_ARTIFACT || pay_mana_xbugrwaU[COLOR_ARTIFACT])
					  {
						int col_to_apply_to = -1;
						if (pay_mana_xbugrwaU[TENTATIVE_color_clicked_in_mana_summary_pane])
						  col_to_apply_to = TENTATIVE_color_clicked_in_mana_summary_pane;
						else if (pay_mana_xbugrwaU[COLOR_ARTIFACT])
						  col_to_apply_to = COLOR_ARTIFACT;
						else if (pay_mana_xbugrwaU[COLOR_COLORLESS])
						  col_to_apply_to = COLOR_COLORLESS;

						if (col_to_apply_to != -1)
						  {
							apply_mana_to_cost(pay_mana_xbugrwaU, col_to_apply_to,
											   amt_to_apply_to_cost(pay_mana_xbugrwaU, col_to_apply_to, mana_pool[player],
																	TENTATIVE_color_clicked_in_mana_summary_pane, ldoubleclicked, max_x_value, x_value),
											   &x_value, max_x_value, player, TENTATIVE_color_clicked_in_mana_summary_pane,
											   amtspaid, &total_paid);
							copy_mana_pool_to_display();
							continue;
						  }
					  }

					// Apply via raw_mana_may_be_spent_as_color[][]
					{
					  color_test_t colors = 0;
					  int n;
					  for (n = 0; n < 10 && raw_mana_may_be_spent_as_color[player][n] != -1; ++n)
						if (TENTATIVE_color_clicked_in_mana_summary_pane == LOWORD(raw_mana_may_be_spent_as_color[player][n]))
						  colors |= 1 << BYTE3(raw_mana_may_be_spent_as_color[player][n]);

					  color_test_t paymask = 0;
					  for (c = COLOR_COLORLESS; c <= COLOR_ARTIFACT; ++c)
						if (pay_mana_xbugrwaU[c])
						  paymask |= 1 << c;
					  colors &= paymask;

					  if (colors)
						{
						  int num_colors = num_bits_set(colors);

						  color_t col_to_apply_to;
						  if (num_colors == 1)
							col_to_apply_to = single_color_test_bit_to_color_t(colors);
						  else
							{
							  load_text(0, "PROMPT_GRABMANA_DUALUSE");
							  col_to_apply_to = choose_a_color_exe(player, text_lines[0], 1, TENTATIVE_color_clicked_in_mana_summary_pane, colors);
							}

						  apply_mana_to_cost(pay_mana_xbugrwaU, col_to_apply_to,
											 amt_to_apply_to_cost(pay_mana_xbugrwaU, col_to_apply_to, mana_pool[player],
																  TENTATIVE_color_clicked_in_mana_summary_pane, ldoubleclicked, max_x_value, x_value),
											 &x_value, max_x_value, player, TENTATIVE_color_clicked_in_mana_summary_pane,
											 amtspaid, &total_paid);
						  copy_mana_pool_to_display();
						}
					}
				  }
			  }
		  }

	  if (!(old_land_can_be_played & LCBP_CHARGING_MANA))
		land_can_be_played &= ~LCBP_CHARGING_MANA;
    }

  if (cancel == 1)
    {
      TENTATIVE_update_mana_spent(amtspaid);
      color_t c;
      for (c = COLOR_COLORLESS; c <= COLOR_ARTIFACT; ++c)
		{
		  produce_mana(player, c, amtspaid[c]);
		  amtspaid[c] = 0;
		}
      total_paid = 0;
      x_value = 0;
    }

  int c;
  for (c = 0; c < 7; ++c)
	{
	  mana_paid[c] = amtspaid[c];
	  pay_mana_xbugrwaU[c] = 0;
	}
  pay_mana_xbugrwaU[7] = 0;

// Begin additions
  if(card_flags[player] & CFLAGS_KRRIK)
	lose_life(player, life_to_pay_for_krrik);
// End additions

  max_x_value = -1;
  unknown62BCEC = -1;

  affected_card_controller = old_affected_card_controller;
  affected_card = old_affected_card;

  return total_paid;
}

int autotap_mana_source(int player, int card)
{
  card_instance_t* inst = get_card_instance(player, card);
  if (inst->state & STATE_TAPPED)
    return 0;

  if ((inst->state & STATE_SUMMON_SICK) && is_what(player, card, TYPE_CREATURE))
	return 0;

  int old_land_can_be_played = land_can_be_played;
  land_can_be_played |= LCBP_CHARGING_MANA;

  int old_pay_mana[8], old_x_value, old_max_x_value;

  int* old_charge_mana_addr_of_x_value = charge_mana_addr_of_x_value;
  charge_mana_addr_of_x_value = &old_x_value;
  int (*old_charge_mana_addr_of_pay_mana_xbugrw)[8] = charge_mana_addr_of_pay_mana_xbugrw;
  charge_mana_addr_of_pay_mana_xbugrw = &old_pay_mana;
  int* old_charge_mana_addr_of_max_x_value = charge_mana_addr_of_max_x_value;
  charge_mana_addr_of_max_x_value = &old_max_x_value;

  old_x_value = x_value;                              // inject before this
  x_value = 0;
  old_max_x_value = max_x_value;
  max_x_value = -1;

  int c;
  for (c = 0; c < 8; ++c)
	{
	  old_pay_mana[c] = pay_mana_xbugrwaU[c];
	  pay_mana_xbugrwaU[c] = 0;
	}

  put_card_or_activation_onto_stack(player, card, EVENT_RESOLVE_ACTIVATION, player, 0);
  needed_mana_colors = calculate_needed_mana_colors(old_pay_mana);
  tapped_for_mana_color = -1;
  int was_tapped = inst->state & STATE_TAPPED;

  event_activate_then_duplicate_into_stack(player, card, EVENT_ACTIVATE, 1 - player, -1);

  needed_mana_colors = 0;

  int rval;
  if (cancel == 1)
	{
	  cancel = 0;
	  obliterate_top_card_of_stack();
	  rval = 0;
	}
  else
	{
	  land_can_be_played &= ~LCBP_CHARGING_MANA;

	  if (!was_tapped && (inst->state & STATE_TAPPED)){
		  dispatch_event(player, card, EVENT_TAP_CARD);
		  //begin additions
		  dispatch_trigger2(player, TRIGGER_TAP_CARD, EXE_STR(0x78fba8), 1, player, card);	// PROMPT_SPECIALFEPHASE[7]
		  //end additions
		}

	  play_sound_effect(WAV_TAP);
	  resolve_top_card_on_stack();

	  rval = 1;
	}

  charge_mana_addr_of_x_value = old_charge_mana_addr_of_x_value;
  charge_mana_addr_of_pay_mana_xbugrw = old_charge_mana_addr_of_pay_mana_xbugrw;
  charge_mana_addr_of_max_x_value = old_charge_mana_addr_of_max_x_value;

  x_value = old_x_value;
  max_x_value = old_max_x_value;

  for (c = 0; c < 8; ++c)
	pay_mana_xbugrwaU[c] = old_pay_mana[c];

  land_can_be_played = old_land_can_be_played;

  return rval;
}

void count_mana(void)
{
	color_t c;
	for (c = COLOR_COLORLESS; c <= COLOR_ANY; ++c)
	{
		//	global_cost_mod[c] = 0;//old variable for card Gloom
		raw_mana_available[0][c] = raw_mana_available[1][c] = 0;
		mana_color_override[0][c] = mana_color_override[1][c] = c;
		mana_quantity_override[0][c] = mana_quantity_override[1][c] = -1;
	}
	raw_mana_available_hex[0][0] = raw_mana_available_hex[1][0] = -1;
	raw_mana_may_be_spent_as_color[0][0] = raw_mana_may_be_spent_as_color[1][0] = -1;
	mana_colors_added[0] = mana_colors_added[1] = 0;
	multi_mana_transmutation[0][0] = multi_mana_transmutation[1][0] = multi_mana_transmutation[0][1] = multi_mana_transmutation[1][1] = 0;

	int player, card, mana_sources[2][MAX(active_cards_count[0], active_cards_count[1])], ms_count_0 = 0, ms_count_1 = 0;
	memset( mana_sources, -1, sizeof(mana_sources) );

	for (player = 0; player <= 1; ++player)
	{
		remove_special_flags2(player, -1, SF2_CONTAMINATION);
		dispatch_event(player, 0, EVENT_MODIFY_MANA_PROD);

		for (card = 0; card < active_cards_count[player]; ++card)
		{
			card_instance_t* inst = in_play(player, card);
			if ( inst )
			{
				if ((cards_data[inst->internal_card_id].extra_ability & EA_MANA_SOURCE) /*&& !(inst->state & STATE_TAPPED)*/)
				{
					if( player == 0 ){
						mana_sources[0][ms_count_0] = card;
						ms_count_0++;
					}
					else{
						mana_sources[1][ms_count_1] = card;
						ms_count_1++;
					}
				}
				switch (cards_data[inst->internal_card_id].id)
				{

					case CARD_ID_SUNGLASSES_OF_URZA:
						if( !(inst->state & STATE_TAPPED))
							dispatch_event_to_single_card(player, card, EVENT_COUNT_MANA, -1, -1);
						break;

					case CARD_ID_GLOOM:
						dispatch_event_to_single_card(player, card, EVENT_COUNT_MANA, -1, -1);
						break;

					default: break;
				}
			}
			inst = in_hand(player, card);
			if (inst)
			{
				if (cards_data[inst->internal_card_id].id == CARD_ID_ELVISH_SPIRIT_GUIDE ||
					cards_data[inst->internal_card_id].id == CARD_ID_SIMIAN_SPIRIT_GUIDE)
				{
					dispatch_event_to_single_card(player, card, EVENT_COUNT_MANA, -1, -1);
				}
			}
		}

		if (is_id_in_grave(player, CARD_ID_RIFTSTONE_PORTAL ) && !(player_bits[player] & PB_GY_ABILITIES_DISABLED))
			mana_colors_added[player] |= COLOR_TEST_GREEN | COLOR_TEST_WHITE;
	}

	int src;
	for(src=0;src<ms_count_0;src++)
		dispatch_event(0, mana_sources[0][src], EVENT_COUNT_MANA);
	for(src=0;src<ms_count_1;src++)
		dispatch_event(1, mana_sources[1][src], EVENT_COUNT_MANA);

  // Part of the exe function. No cards still have code_pointer 0x413c80 or 0x422360, so the rest of this does nada; comment it out
#if 0
  if (event_flags & EA_FELLWAR_STONE)
    for (int player = 0; player <= 1; ++player)
      for (int card = 0; card < active_cards_count[player]; ++card)
        {
          card_instance_t* inst = get_card_instance(player, card);
          if (inst->internal_card_id != -1
              && (cards_data[inst->internal_card_id].code_pointer == 0x413c80   // asm_card_star_compass()
                  || cards_data[inst->internal_card_id].code_pointer == 0x422360)       // asm_card_fellwar_stone()
              && in_play_or_in_play_and_invisible(player, card)
              && !(inst->state & STATE_TAPPED))
            dispatch_event_to_single_card(player, card, EVENT_VARIABLE_MANA_SRC, -1, -1);
        }
#endif
	return;
}
#undef APPLY_MANA_IN_POOL_TO_COSTS

#undef amt_to_apply_to_cost
#undef apply_mana_in_pool_to_colorless_cost
#undef apply_mana_in_pool_to_cost
#undef apply_mana_in_pool_to_x_cost
#undef apply_mana_to_cost

#undef calculate_needed_mana_colors
#undef copy_mana_pool_to_display
#undef TENTATIVE_reassess_all_cards
#undef resolve_top_card_on_stack
#undef single_color_test_bit_to_color_t
#undef TENTATIVE_update_mana_spent

#undef EXE_2D_ARR

#undef TENTATIVE_color_clicked_in_mana_summary_pane
#undef global_all_purpose_buffer
#undef WILDGUESS_phase_to_run_to
#undef raw_mana_may_be_spent_as_color
#undef WILDGUESS_whose_phase_to_run_to

#define mana_cost_xbugrw									EXE_BYTE_PTR(0x55cf18)
#define TENTATIVE_ai_branch_value_99_is_abort				EXE_DWORD(0x7a2fe4)
#define TENTATIVE_mana_paid_for_spell						EXE_BYTE_PTR(0x55cef0)
#define TENTATIVE_ai_save_values_on_speculative_branch		EXE_FN(int, 0x498F20, int)
#define TENTATIVE_ai_retrieve_values_on_chosen_branch		EXE_FN(int, 0x499050, void)
#define charge_mana_w_global_cost_mod						EXE_FN(int, 0x4302c0, int, int, color_t, int)
#define TENTATIVE_update_mana_spent							EXE_FN(int, 0x430260, int)
int charge_spell_cost(card_data_t* cd, int player, int card)	// 0x402680
{
	int i, result;
	int has_x_cost = cd->cc[1] == 255;
	int8_t* byte_55CF20 = (int8_t*)EXE_BYTE_PTR(0x55cf20);	// Amount of surplus free mana?
	int8_t* byte_4EF4FC = (int8_t*)EXE_BYTE_PTR(0x4EF4FC);

	// begin 0x402593
	for(i=COLOR_COLORLESS;i<=COLOR_WHITE;i++)
		pay_mana_xbugrwaU[i] = mana_cost_xbugrw[i];

	if ( cd->type & TYPE_ARTIFACT ){
		PAY_MANA_ARTIFACT = PAY_MANA_COLORLESS;
		PAY_MANA_COLORLESS = 0;
	}
	// end 0x402593

	if ( (player == HUMAN || trace_mode & 2) && ai_is_speculating != 1 ){
		if ( ! has_x_cost )
			return charge_mana_w_global_cost_mod(player, card, COLOR_COLORLESS, 0);

		if ( !(result = charge_mana_w_global_cost_mod(player, card, COLOR_COLORLESS, 0)) )
			return 0;

		memcpy(TENTATIVE_mana_paid_for_spell, &mana_paid, 0x1Cu);
		int v7[8];
		for(i=COLOR_COLORLESS;i<=COLOR_ANY;i++)
			v7[i] = byte_55CF20[i];
		if ( *byte_55CF20 < 0 ){
			for(i=COLOR_COLORLESS;i<=COLOR_ANY;i++){
				mana_pool[player][i] -= byte_55CF20[i];
				byte_4EF4FC[player] -= v7[i];
			}
		}
		charge_mana(player, 0, -1);
		goto epilogue;
	}
	if ( cd->type & TYPE_ARTIFACT ){
		int v9 = PAY_MANA_ARTIFACT;
		PAY_MANA_ARTIFACT = 0;
		return charge_mana_w_global_cost_mod(player, card, COLOR_ARTIFACT, v9);
	}
	result = charge_mana_w_global_cost_mod(player, card, COLOR_COLORLESS, 0);
	if ( result ){
		if ( has_x_cost ){
			memcpy(TENTATIVE_mana_paid_for_spell, &mana_paid, 0x1Cu);
			int v11 = mana_paid[COLOR_ANY];
			int v12[8];
			for(i=COLOR_COLORLESS;i<=COLOR_ANY;i++)
				v12[i] = byte_55CF20[i];

			if ( *byte_55CF20 < 0 ){
				for(i=COLOR_COLORLESS;i<=COLOR_ANY;i++){
					mana_pool[player][i] -= byte_55CF20[i];
					byte_4EF4FC[player] -= v12[i];
				}
			}
			if ( player == HUMAN ){
				int old_max_x = max_x_value;
				max_x_value = has_mana(player, COLOR_ANY, 1);
				charge_mana(player, 0, -1);
				max_x_value = old_max_x;
			}
			else{
				int amt_for_x;
				if ( ai_is_speculating == 1 ){
					if ( internal_rand(2) ){
						amt_for_x = has_mana(player, COLOR_ANY, 1);
						TENTATIVE_ai_branch_value_99_is_abort = amt_for_x;
						if ( life[HUMAN] < amt_for_x && !internal_rand(3) ){
							amt_for_x = life[HUMAN];
							TENTATIVE_ai_branch_value_99_is_abort = life[HUMAN];
						}
						if ( max_x_value != -1 && max_x_value < TENTATIVE_ai_branch_value_99_is_abort ){
							amt_for_x = max_x_value;
							TENTATIVE_ai_branch_value_99_is_abort = max_x_value;
						}
					}
					else{
						int v14 = has_mana(player, COLOR_ANY, 1);
						if ( v14 )
							v14 = internal_rand(v14) + 1;
						amt_for_x = v14;
						TENTATIVE_ai_branch_value_99_is_abort = v14;
					}
					TENTATIVE_ai_save_values_on_speculative_branch(v11);
				}
				else{
					TENTATIVE_ai_retrieve_values_on_chosen_branch();
					amt_for_x = TENTATIVE_ai_branch_value_99_is_abort;
				}
				int store_max_x_value = max_x_value;
				max_x_value = amt_for_x;
				charge_mana(player, 0, -1);
				max_x_value = store_max_x_value;
			}
			epilogue:
			result = *byte_55CF20;
			if ( byte_55CF20[COLOR_ANY] != 0 ){
				int found = 0;
				for(i=COLOR_COLORLESS;i<=COLOR_ANY;i++){
					if( byte_55CF20[i] + (mana_pool[player][i] < 0) )	// v18
						found = 1;
					mana_pool[player][i] += byte_55CF20[i];
				}
				if ( found ){
					int8_t v19 = 0;
					for(i=COLOR_COLORLESS;i<=COLOR_ANY;i++)
						v19 |= ((mana_pool[player][i] > 0) << i);
					EXE_FN(int, 0x4301a0, int, int)(0, v19);
					result = v19;
					memset(mana_pool[player], 0, sizeof(mana_pool[player]));
				}
				else{
					byte_4EF4FC[player] += result;
				}
			}
			if ( !x_value )
				ai_modifier -= 100;
			if ( spell_fizzled == 1 ){
				TENTATIVE_update_mana_spent(*TENTATIVE_mana_paid_for_spell);
				for(i=COLOR_COLORLESS;i<=COLOR_ANY;i++){
					result = TENTATIVE_mana_paid_for_spell[i];
					mana_pool[player][i] += result;
					byte_4EF4FC[player] += result;
				}
			}
			return result;
		}
	}
	return result;
}
#undef mana_cost_xbugrw
#undef TENTATIVE_ai_branch_value_99_is_abort
#undef TENTATIVE_mana_paid_for_spell
#undef TENTATIVE_ai_save_values_on_speculative_branch
#undef TENTATIVE_ai_retrieve_values_on_chosen_branch
#undef charge_mana_w_global_cost_mod
#undef TENTATIVE_update_mana_spent

// Combat

#define MAX_CARD_INSTANCE 150
#define EXE_2D_ARR(typ, dim1, dim2, addr)	((typ(*)[dim2])addr)	// dim1 for documentation only
#define ai_combat_attack_abils				EXE_TYP_PTR(keyword_t, 0x6075d8)	// 16 dwords long
#define ai_combat_attack_attack_rating			EXE_DWORD_PTR(0x60823c)	// 16 dwords long
#define ai_combat_attack_card				EXE_DWORD_PTR(0x607698)
#define ai_combat_attack_defensive_modifier		EXE_DWORD_PTR(0x607cd0)	// 16 dwords long
#define ai_combat_attack_power				EXE_DWORD_PTR(0x6081fc)
#define ai_combat_attack_toughness			EXE_DWORD_PTR(0x6077a0)
#define ai_combat_block_abils				EXE_TYP_PTR(keyword_t, 0x607618)
#define ai_combat_block_attack_rating			EXE_DWORD_PTR(0x60834c)	// 16 dwords long
#define WILDGUESS_ai_combat_block_card				EXE_DWORD_PTR(0x608304) //607698?
#define ai_combat_block_defensive_modifier		EXE_DWORD_PTR(0x607c70)	// 16 dwords long
#define ai_combat_block_power				EXE_DWORD_PTR(0x6082c0)
#define ai_combat_block_toughness			EXE_DWORD_PTR(0x6077e0)
#define ai_combat_blocking_choices_bitmask		EXE_DWORD_PTR(0x607864)	// 16 dwords long
#define ai_combat_overall_opinion_on_blocking_choice	EXE_DWORD_PTR(0x607658)	// 16 dwords long
#define TENTATIVE_ai_speculation_opponent				 EXE_DWORD(0x607C2C)
#define best_seen_rating				EXE_DWORD(0x60827C)
#define blockers_assigned_per_attacker			EXE_DWORD_PTR(0x6076D8)	// 16 dwords long
#define blockers_assigned_per_attacker2			EXE_DWORD_PTR(0x607D78)	// 16 dwords long
#define card_for_blocker_to_block			EXE_DWORD_PTR(0x60775C)	// 16 dwords long
#define enemyagainstcolor_attackeridx_destroys_defenderbitfield	EXE_DWORD_PTR(0x607cb0)	// 7 dwords long
#define enemyagainstcolor_defenderidx_destroys_attackerbitfield	EXE_DWORD_PTR(0x607d58)	// 7 dwords long
#define max_blockers_per_attacker			EXE_DWORD(0x607860)
#define num_attackers					EXE_DWORD(0x607ccc)
#define num_blockers					EXE_DWORD(0x607d54)
#define number_of_activateable_royal_assassins		EXE_DWORD(0x60a424)
#define provisional_blocking_assignments		EXE_DWORD_PTR(0x607ae4)	// 16 dwords long
#define royal_assassin_target_order			EXE_DWORD_PTR(0x607820)	// 16 dwords long
#define times_defending_has_mana_to_activate_cop	EXE_DWORD(0x60a42c)
#define check_abilities_cop_colors		EXE_DWORD(0x60a428)
#define usually_8_but_idx_0_is_16_when_dueling_nonwizards_in_dungeons	EXE_DWORD_PTR(0x628c14)
#define ai_defensive_modifier		EXE_DWORD(0x78fba4)
#define backup_data_for_ai_hook		EXE_FN(void, 0x498e30, void)
#define ai_opinion_of_combat_effectiveness		EXE_FN(int, 0x4b4350, int, int)
#define ai_combat_data		EXE_2D_ARR(ai_combat_data_t, 2, 150, 0x609164)
#define TENTATIVE_ai_speculate_on_combat		EXE_FN(void, 0x4aF6f0, int)
#define restore_data_for_ai_hook		EXE_FN(void, 0x498e70, void)
#define attack_destroys_if_blocked_bitmask		EXE_DWORD(0x60779c)
#define skip_ai_speculation_on_combat_during_ai_assign_blockers		EXE_DWORD(0x607d50)
#define speculating_during_combat		EXE_DWORD(0x7a5378)

static int mod_pow_unblocked(int pow_unblocked, int player, int card)
{
  int rv = pow_unblocked;
  switch (get_id(player, card))
	{
	  case CARD_ID_LIM_DULS_PALADIN:	rv = 4;break;	// Lim-Dul's Paladin: ignore power, lose 4 life
	  case CARD_ID_KEEPER_OF_TRESSERHORN:	rv = 2;break;	// Keeper of Tresserhorn: ignore power, lose 2 life
	  case CARD_ID_MASTER_OF_CRUELTIES:	rv = life[1-player]-1; break;	// Master of Cruelties: ignore power, life becomes 1
	  case CARD_ID_GUILTFEEDER: rv = (pow_unblocked + count_graveyard(TENTATIVE_ai_speculation_opponent)); break;	// I think I did this right
	  case CARD_ID_MURK_DWELLERS: rv += 2; break;
	  case CARD_ID_PHAGE_THE_UNTOUCHABLE: rv = 9999; break;
	  default:	break;
	}

  if( has_subtype(player, card, SUBTYPE_ROGUE) && check_battlefield_for_id(player, CARD_ID_STINKDRINKER_BANDIT) )
	  rv += 2;

	return rv;
}

static int ai_blockers_guts(void)
{
	// sub_4B1B90
#define ATTACKER	(1 - TENTATIVE_ai_speculation_opponent)
#define ATTACKCARD	(ai_combat_attack_card[attacker_idx])
#define DEFENDER	(TENTATIVE_ai_speculation_opponent)
#define DEFENDCARD(n)	(WILDGUESS_ai_combat_block_card[(n)])

  ai_defensive_modifier = 0;
  int rating = 0;
  int life_if_unblocked = life[TENTATIVE_ai_speculation_opponent];
  int num_cop_benefit = 0;
  int cop_benefit[16];
  int cop_times = times_defending_has_mana_to_activate_cop;

  int outflanked[num_blockers + 1];	// +1 since num_blockers is sometimes 0
  memset(outflanked, 0, sizeof(outflanked));
  int rampage = 0;

  int attacker_idx;
  for (attacker_idx = 0; attacker_idx < num_attackers; ++attacker_idx)
    {
      int attack_power = ai_combat_attack_power[attacker_idx];
      int attack_toughness = ai_combat_attack_toughness[attacker_idx];
      int total_pow_of_blockers = 0;
      int total_tgh_of_blockers = 0;
      int best_opinion_on_blocking_choice = -1;
      int blockers_that_will_be_destroyed[16];
      int num_blockers_that_will_be_destroyed = 0;
      int any_blockers_have_banding = 0;
      int any_destroyed_by_enemiesagainstcolor = 0;
      int num_blocks = 0;

      ai_defensive_modifier += ai_combat_attack_defensive_modifier[attacker_idx];

    //  card_instance_t* attacker_inst = get_card_instance(ATTACKER, ATTACKCARD);
      int attacker_flanking = check_for_special_ability(ATTACKER, ATTACKCARD, SP_KEYWORD_FLANKING);
      int i;
      for (i = 0; i < num_blockers; ++i)
	if (provisional_blocking_assignments[i] == ATTACKCARD)
	  {
	    ++num_blocks;

	    if (num_blocks == 2
		&& check_for_special_ability(ATTACKER, ATTACKCARD, SP_KEYWORD_RAMPAGE))
	      rampage = dispatch_event_with_attacker(ATTACKER, ATTACKCARD, EVENT_QUERY_AFF, -1, SP_KEYWORD_RAMPAGE);

	    ai_defensive_modifier += ai_combat_block_defensive_modifier[i];

	    int defender_flanked = (attacker_flanking
				    && !(check_for_special_ability(DEFENDER, DEFENDCARD(i), SP_KEYWORD_FLANKING)) ) ? 1 : 0;
	    outflanked[i] = defender_flanked && ai_combat_block_toughness[i] <= 1;

	    if (outflanked[i])
	      {
		any_destroyed_by_enemiesagainstcolor = 1;
		blockers_that_will_be_destroyed[num_blockers_that_will_be_destroyed++] = i;
	      }
	    else
	      {
		int pow = ai_combat_block_power[i] - defender_flanked;
		int tgh = ai_combat_block_toughness[i] - defender_flanked;
		total_pow_of_blockers += MAX(pow, 0);
		total_tgh_of_blockers += MAX(tgh, 0);

		if (ai_combat_block_abils[i] & KEYWORD_BANDING)
		  any_blockers_have_banding = 1;

		if (enemyagainstcolor_defenderidx_destroys_attackerbitfield[i] & (1 << attacker_idx))
		  total_pow_of_blockers += 99;

		if (enemyagainstcolor_attackeridx_destroys_defenderbitfield[attacker_idx] & (1 << i))
		  any_destroyed_by_enemiesagainstcolor = 1;

		if ((attack_power >= ai_combat_block_toughness[i] || any_destroyed_by_enemiesagainstcolor)
		    && !(ai_combat_block_abils[i] & KEYWORD_REGENERATION))
		  blockers_that_will_be_destroyed[num_blockers_that_will_be_destroyed++] = i;
	      }

	    if (ai_combat_overall_opinion_on_blocking_choice[i] > best_opinion_on_blocking_choice)
	      best_opinion_on_blocking_choice = ai_combat_overall_opinion_on_blocking_choice[i];
	  }

      if (rampage > 0)
	{
	  rampage *= (num_blocks - 1);
	  attack_power += rampage;
	  attack_toughness += rampage;
	}

      int life_if_prevented = life_if_unblocked;
      if (num_blocks < minimum_blockers(ATTACKER, ATTACKCARD))
	{
	  if (!number_of_activateable_royal_assassins
		  || royal_assassin_target_order[attacker_idx] >= number_of_activateable_royal_assassins)
		{
		  if (player_bits[ATTACKER] & PB_COMMANDER_IN_PLAY)
			{
			  if(check_special_flags2(ATTACKER, ATTACKCARD, SF2_COMMANDER) || get_commander_id(ATTACKER, 1) == get_id(ATTACKER, ATTACKCARD)
			  || get_commander_id(ATTACKER, 2) == get_id(ATTACKER, ATTACKCARD))
				{
					if(attack_power + count_counters(ATTACKER, locate_edh_card(ATTACKER), COUNTER_DEATH) >= 21)
						life_if_unblocked -= 9999;
				}
			}
			life_if_unblocked -= mod_pow_unblocked(attack_power, ATTACKER, ATTACKCARD);
		}
	}
	  else if ((ai_combat_attack_abils[attacker_idx] & KEYWORD_TRAMPLE) && attack_power > total_tgh_of_blockers)
	life_if_unblocked -= attack_power - total_tgh_of_blockers;

	  if (check_abilities_cop_colors
	  && life_if_unblocked < life_if_prevented
	  && (get_color(ATTACKER, ATTACKCARD) & check_abilities_cop_colors))
	cop_benefit[num_cop_benefit++] = life_if_prevented - life_if_unblocked;
	  int64_t convert_64 = 0;
	  convert_64 |= ai_combat_attack_attack_rating[attacker_idx];
      if (num_blocks > 0
	  && ((attack_toughness <= total_pow_of_blockers
	       && (!(ai_combat_attack_abils[attacker_idx] & (KEYWORD_REGENERATION|KEYWORD_FIRST_STRIKE))
		   || num_blockers_that_will_be_destroyed <= 0))
	      || (number_of_activateable_royal_assassins
		  && royal_assassin_target_order[attacker_idx] < number_of_activateable_royal_assassins)))
	rating += ((convert_64 * usually_8_but_idx_0_is_16_when_dueling_nonwizards_in_dungeons[3 - TENTATIVE_ai_speculation_opponent])
		   / 8);

      int v13 = -1;
	  int j;
      for (j = 0; j < (1 << num_blockers_that_will_be_destroyed); ++j)
	{
	  int effective_attack_power = attack_power;
	  int attack_rating;

	  if ((any_destroyed_by_enemiesagainstcolor && (effective_attack_power = 99))
	      || !any_blockers_have_banding)
	    {
	      attack_rating = 0;
	      int l;
	      for (l = 0; l < num_blockers_that_will_be_destroyed; ++l)
		{
		  if (!(j & (1 << l)))
		    continue;

		  int n = blockers_that_will_be_destroyed[l];

		  if ((!(ai_combat_block_abils[n] & KEYWORD_FIRST_STRIKE)
		       || attack_toughness > ai_combat_block_power[n])
		      && (outflanked[n]
			  || !is_protected_from(TENTATIVE_ai_speculation_opponent, WILDGUESS_ai_combat_block_card[n],
						  ATTACKER, ATTACKCARD,
						  IPF_DAMAGE)))
		    attack_rating += ai_combat_block_attack_rating[n];

		  effective_attack_power -= ai_combat_block_toughness[n];
		  if (effective_attack_power < 0)
		    break;
		}
	    }
	  else if (attack_power <= total_pow_of_blockers - num_blocks)
	    attack_rating = 0;
	  else
	    {
	      attack_rating = j ? 9999 : 0;
	      int k;
	      for (k = 0; k < num_blockers_that_will_be_destroyed; ++k)
		if (j & (1 << k))
		  {
		    int n = blockers_that_will_be_destroyed[k];

		    if (attack_rating > ai_combat_block_attack_rating[n])
		      attack_rating = ai_combat_block_attack_rating[n];

		    if (attack_power < ai_combat_block_toughness[n])
		      attack_rating = 0;
		    else if (is_protected_from(TENTATIVE_ai_speculation_opponent, WILDGUESS_ai_combat_block_card[n],
						 ATTACKER, ATTACKCARD,
						 IPF_DAMAGE))
		      attack_rating = 0;
		  }
	    }

	  if (effective_attack_power >= 0 && v13 < attack_rating)
	    v13 = attack_rating;
	}

      rating -= v13;
    }

  rating += ai_defensive_modifier;

  if (num_cop_benefit)
    while (cop_times)
      {
	int v3 = 0, v4;
	int i;
	for (i = 0; i < num_cop_benefit; ++i)
	  if (cop_benefit[i] > v3)
	    {
	      v3 = cop_benefit[i];
	      v4 = i;
	    }

	if (v3)
	  {
	    life_if_unblocked += cop_benefit[v4];
	    cop_benefit[v4] = 0;
	    --cop_times;
	  }
	else
	  cop_times = 0;
      }
  int64_t rating_64 = 0;
  rating_64 |= 6;
  if (life_if_unblocked <= 0)
    rating -= 999 - 96 * life_if_unblocked;
  else
    rating -= ((rating_64
		* usually_8_but_idx_0_is_16_when_dueling_nonwizards_in_dungeons[TENTATIVE_ai_speculation_opponent]
		* (life[TENTATIVE_ai_speculation_opponent] - life_if_unblocked))
	       / life_if_unblocked);

  return rating;
#undef ATTACKER
#undef ATTACKCARD
#undef DEFENDER
#undef DEFENDCARD
}

int minimum_blockers(int player, int card)
{
	if( check_for_special_ability(player, card, SP_KEYWORD_MINBLOCKERS_3) )
		return 3;
	if( check_for_special_ability(player, card, SP_KEYWORD_MENACE) )
		return 2;
	return 1;
}

int has_protection_from_impl(int protected_player, int protected_card, int from_player, int from_card, is_protected_from_mode_t new_protection_mode, keyword_t keywords);
static int is_legal_block_impl2(int blocking_player, int blocking_card, int blocked_player, int blocked_card, keyword_t abils, int landwalks)
{
  // 0x434f90
  card_instance_t* blocking_inst = get_card_instance(blocking_player, blocking_card);
  if (blocking_inst->internal_card_id < 0
	  || !((cards_data[blocking_inst->internal_card_id].type & TYPE_CREATURE) || (blocking_inst->state & STATE_NONCREATURE_CAN_BLOCK))
	  || blocking_inst->state & (STATE_OUBLIETTED|STATE_BLOCKING|((card_flags[blocking_player] & CFLAGS_MASAKO) ? 0 : STATE_TAPPED))
	  || ((blocking_inst->state & STATE_ATTACKING) && !(get_special_abilities_by_instance(blocking_inst) & SP_KEYWORD_VIGILANCE))
	  || !(blocking_inst->state & STATE_IN_PLAY)
	  || ((abils & KEYWORD_FLYING) && !(get_abilities(blocking_player, blocking_card, EVENT_ABILITIES, -1) & (KEYWORD_REACH|KEYWORD_FLYING))))
	return 0;

  if (abils & KEYWORD_PROT_COLORED)
	{
	  int colorbits = get_color(blocking_player, blocking_card);
	  colorbits <<= 10;	// COLOR_TEST_BLACK => KEYWORD_PROT_BLACK
	  if (colorbits & abils & KEYWORD_PROT_COLORED)
		return 0;
	}
  if (abils & KEYWORD_PROT_CREATURES)
	return 0;

  if (is_what(blocking_player, blocking_card, TYPE_ARTIFACT)
	  && (abils & KEYWORD_PROT_ARTIFACTS))
	return 0;

  if (has_protection_from_impl(blocked_player, blocked_card, blocking_player, blocking_card, IPF_BLOCK, abils))
	return 0;

  if (abils & landwalks & KEYWORD_BASIC_LANDWALK)
	{
	  if ((abils & landwalks & KEYWORD_SWAMPWALK) && !(player_bits[blocked_player] & PB_SWAMPWALK_DISABLED))
		return 0;

	  if ((abils & landwalks & KEYWORD_ISLANDWALK) && !(player_bits[blocked_player] & PB_ISLANDWALK_DISABLED))
		return 0;

	  if ((abils & landwalks & KEYWORD_FORESTWALK) && !(player_bits[blocked_player] & PB_FORESTWALK_DISABLED))
		return 0;

	  if ((abils & landwalks & KEYWORD_MOUNTAINWALK) && !(player_bits[blocked_player] & PB_MOUNTAINWALK_DISABLED))
		return 0;

	  if ((abils & landwalks & KEYWORD_PLAINSWALK) && !(player_bits[blocked_player] & PB_PLAINSWALK_DISABLED))
		return 0;
	}

  // Begin additions
  card_instance_t* blocked_inst = get_card_instance(blocked_player, blocked_card);
  int sp_keywords_blocked = is_humiliated(blocked_player, blocked_card, AL_KEY) ? 0 : blocked_inst->ext->sp_keywords;
  int sp_keywords_blocking = is_humiliated(blocking_player, blocking_card, AL_KEY) ? 0 : blocking_inst->ext->sp_keywords;

  if (sp_keywords_blocking & SP_KEYWORD_CANNOT_BLOCK)
	return 0;
  if (sp_keywords_blocked & SP_KEYWORD_UNBLOCKABLE)
	return 0;
  if ((sp_keywords_blocked & SP_KEYWORD_SHADOW) && !(sp_keywords_blocking & (SP_KEYWORD_SHADOW | SP_KEYWORD_SHADOW_HOSER)))
	return 0;
  if (!(sp_keywords_blocked & SP_KEYWORD_SHADOW) && (sp_keywords_blocking & SP_KEYWORD_SHADOW))
	return 0;
  if ((sp_keywords_blocked & SP_KEYWORD_HORSEMANSHIP) && !(sp_keywords_blocking & SP_KEYWORD_HORSEMANSHIP))
	return 0;
  if ((sp_keywords_blocked & SP_KEYWORD_FEAR)
	  && !((get_color(blocking_player, blocking_card) & COLOR_TEST_BLACK) || is_what(blocking_player, blocking_card, TYPE_ARTIFACT)))	// Intentionally not sleightable
	return 0;
  if ((sp_keywords_blocked & SP_KEYWORD_INTIMIDATE)
	  && !(has_my_colors(blocking_player, blocking_card, blocked_player, blocked_card) || is_what(blocking_player, blocking_card, TYPE_ARTIFACT)))
	return 0;
  if ((sp_keywords_blocked & SP_KEYWORD_SKULK)
	  && get_power(blocking_player, blocking_card) > get_power(blocked_player, blocked_card))
	return 0;

  if ((sp_keywords_blocked & SP_KEYWORD_MAXBLOCKERS_1)
      && ((sp_keywords_blocked & SP_KEYWORD_MENACE) || (sp_keywords_blocked & SP_KEYWORD_MINBLOCKERS_3)))
    return 0;
  // End additions

  int result = dispatch_event_with_attacker(blocking_player, blocking_card, EVENT_BLOCK_LEGALITY, blocked_player, blocked_card);

  if (result > 0)
	return 0;

  if (sp_keywords_blocked & SP_KEYWORD_MAXBLOCKERS_1)
	return -1;
  else
	return minimum_blockers(blocked_player, blocked_card);
}

int is_legal_block_impl(int blocking_player, int blocking_card, int blocked_player, int blocked_card,
		    keyword_t abils, int ignored_previously_landwalks)
{
  int min_blk = is_legal_block_impl2(blocking_player, blocking_card, blocked_player, blocked_card, abils, ignored_previously_landwalks);
  if (min_blk == 0 || min_blk == 1)
    return min_blk;

  card_instance_t* blocking_inst;
  if (min_blk > 1)
    {
      // attacker with menace/min-blockers-3, otherwise blockable
      int c, total_blockers = 1;
      for (c = 0; c < active_cards_count[blocking_player]; ++c)
	if (c != blocking_card
	    && (blocking_inst = in_play(blocking_player, c))
	    && (blocking_inst->blocking == blocked_card
		|| is_legal_block_impl2(blocking_player, c, blocked_player, blocked_card, abils, ignored_previously_landwalks))
	    && ++total_blockers >= min_blk)
	  return 1;

      return 0;
    }
  else
    {
      // attacker with max-blockers-1, otherwise blockable
	  int c;
      for (c = 0; c < active_cards_count[blocking_player]; ++c)
	if (c != blocking_card
	    && (blocking_inst = in_play(blocking_player, c))
	    && blocking_inst->blocking == blocked_card)
	  return 0;

      return 1;
    }
}

int is_legal_block(int blocking_player, int blocking_card, int blocked_player, int blocked_card)
{
  // Two copies, at 0x434f30 and 0x4b9220.

  /* No changes here, but moved into C for clarity.
   *
   * It's probably a bad idea overall to change this; it's inlined in about a half dozen places for efficiency, only computing abils and landwalks once and then
   * checking multiple blocking_card's against blocked_card.
   *
   * landwalks_controlled() is based on basiclandtypes_controlled[][], which is set in count_colors_of_lands_in_play(), overridden above. */

  int abils = get_abilities(blocked_player, blocked_card, EVENT_ABILITIES, -1);

  int player1_landwalks, player0_landwalks, landwalks;
  EXE_FN(void, 0x499DF0, int*, int*)(&player1_landwalks, &player0_landwalks);	// landwalks_controlled(&player1_landwalks, &player0_landwalks)
  landwalks = (blocking_player == 1) ? player1_landwalks : player0_landwalks;

  return is_legal_block_impl(blocking_player, blocking_card, blocked_player, blocked_card, abils, landwalks);
}

static int check_attack_legality_if_enchanting_affected_card(int player, int card)
{
  //0x4b7110
  // The exe version is a callback for call_function_for_each_card_in_play(), and the temporaries are saved in can_attack_instead of here.

  push_affected_card_stack();

  event_result = 0;
  affected_card_controller = player;
  affected_card = card;

  // Begin call_function_for_each_card_in_play()
  /* (This differs from dispatch_event_raw() in that the cards are examined in id order, not in timestamp order.  Also, it calls an arbitrary function instead
   * of calling each card's own function with a given event.) */
  {
	int p, c;
	for (p = 0; p < 2; ++p)
	  for (c = 0; c < active_cards_count[p]; ++c)
		if (in_play(p, c))
		  {
			// Begin exe version of check_attack_legality_if_enchanting_affected_card()
			card_instance_t* instance = get_card_instance(player, card);
			if (affect_me(instance->damage_target_player, instance->damage_target_card) && affected_card != -1)
			  {
				call_card_function_i(instance, player, card, EVENT_ATTACK_LEGALITY);
				if (cancel == 1)
				  {
					++event_result;
					cancel = 0;
				  }
			  }
			// End exe version of check_attack_legality_if_enchanting_affected_card()
		  }
  }
  // End call_function_for_each_card_in_play()

  int result = event_result;

  pop_affected_card_stack();

  return result;
}

int can_attack(int player, int card)
{
  //0x434c30
  card_instance_t* instance = get_card_instance(player, card);

  if (instance->internal_card_id >= 0
	  && (!(instance->regen_status & KEYWORD_DEFENDER)
		  || (instance->token_status & STATUS_WALL_CAN_ATTACK))
	  && (is_what(player, card, TYPE_CREATURE) || (instance->state & STATE_NONCREATURE_CAN_ATTACK))
	  && !(instance->state & (STATE_OUBLIETTED|STATE_SUMMON_SICK|STATE_TAPPED))
	  && !(instance->token_status & STATUS_CANT_ATTACK))
	{
	  int old_cancel = cancel;
	  int old_event_result = event_result;
	  int old_affected_card_controller = affected_card_controller;
	  int old_affected_card = affected_card;

	  event_result = 0;
	  affected_card_controller = player;
	  affected_card = card;

	  call_card_function_i(instance, player, card, EVENT_ATTACK_LEGALITY);
	  int new_event_result = event_result;

	  affected_card = old_affected_card;
	  affected_card_controller = old_affected_card_controller;
	  event_result = old_event_result;
	  cancel = old_cancel;

	  if (new_event_result)
		return 0;

	  if (player != AI
		  || (trace_mode & 2)
		  || !check_attack_legality_if_enchanting_affected_card(player, card))
		return ((!(player_bits[1 - player] & PB_OPPONENT_CHECKS_ATTACK_LEGALITY)
				 && !(event_flags & EA_DECLARE_ATTACK))
				|| !dispatch_event(player, card, EVENT_ATTACK_LEGALITY));
	}

  return 0;
}

static void ai_assign_one_blocker(int player, int blockernum)
{
	// 0x4B1A50
  if (blockernum == num_blockers)
    {
      int rating = ai_blockers_guts();
	//  int rating = EXE_FN(int, 0x4B1B90, void)();
      if (rating > best_seen_rating)
	{
	  best_seen_rating = rating;
	  memcpy(card_for_blocker_to_block, provisional_blocking_assignments, 16*4);
	}
    }
  else
    {
      card_instance_t* inst = get_card_instance(TENTATIVE_ai_speculation_opponent, WILDGUESS_ai_combat_block_card[blockernum]);

      if (!(inst->state & STATE_UNKNOWN8000) || inst->blocking == 0xFF)
	{
	  provisional_blocking_assignments[blockernum] = -1;
	  ai_assign_one_blocker(player, blockernum + 1);
	}
	  int i;
      for (i = 0; i < num_attackers; ++i)
	{
	//  card_instance_t* attacker_inst = get_card_instance(1-ai_speculation_opponent, ai_combat_attack_card[i]);
	  if ((blockers_assigned_per_attacker2[i] < max_blockers_per_attacker
	       || blockers_assigned_per_attacker2[i] < minimum_blockers(1-TENTATIVE_ai_speculation_opponent, ai_combat_attack_card[i]))
	      && !(check_for_special_ability(1-TENTATIVE_ai_speculation_opponent, ai_combat_attack_card[i], SP_KEYWORD_MAXBLOCKERS_1)
		   && blockers_assigned_per_attacker2[i] >= 1)
	      && (ai_combat_blocking_choices_bitmask[i] & (1 << blockernum))
	      && (!(inst->state & STATE_UNKNOWN8000) || inst->blocking == ai_combat_attack_card[i]))
	    {
	      ++blockers_assigned_per_attacker2[i];
	      provisional_blocking_assignments[blockernum] = ai_combat_attack_card[i];
	      ai_assign_one_blocker(player, blockernum + 1);
	      --blockers_assigned_per_attacker2[i];
	    }
	}
    }
}

static void enforce_minimum_blockers(void)
{
  // Enforce minimum blockers
	int num_blocking[MAX_CARD_INSTANCE + 1];
	memset(num_blocking, 0, sizeof(num_blocking));
	card_instance_t* inst;
	int atk = current_turn;
	int def = 1-atk;

	int b;
	for (b = 0; b < active_cards_count[def]; ++b)
		if ((inst = in_play(def, b)) && inst->blocking <= MAX_CARD_INSTANCE)
			++num_blocking[inst->blocking];

	int c;
	for (c = 0; c < active_cards_count[atk]; ++c)
		if ((inst = in_play(atk, c)) && (inst->state & STATE_ATTACKING)
			&& num_blocking[c] > 0
			&& (minimum_blockers(atk, c) > num_blocking[c]
			|| (check_for_special_ability(atk, c, SP_KEYWORD_MAXBLOCKERS_1)
			&& num_blocking[c] > 1)))
		{
			for (b = 0; b < active_cards_count[def]; ++b)
				if ((inst = in_play(def, b)) && inst->blocking == c)
				{
					inst->blocking = 0xff;
					inst->state &= ~(STATE_BLOCKING | STATE_UNKNOWN8000);
					--num_blocking[c];
				}
			ASSERT(num_blocking[c] == 0);
		}
}

static int any_can_block(int player)
{
	// 0x434E70
	int i;
	for(i=0;i<active_cards_count[1-player];i++){
		if ( get_card_instance(1-player, i)->state & STATE_ATTACKING)
		{
			int j;
			for(j=0;j<active_cards_count[player];j++){
				card_instance_t* def_inst = get_card_instance(player, j);
				if ( (def_inst->state & (STATE_IN_PLAY | STATE_BLOCKING | ((card_flags[player] & CFLAGS_MASAKO) ? STATE_0 : STATE_TAPPED))) == STATE_IN_PLAY &&
						is_legal_block(player, j, 1-player, i) )
				{
					return 1;
				}
			}
		}
	}
	return 0;
}

void human_assign_blockers(int player)
{
  // 0x434960

  if (ai_is_speculating == 1)
	return;

  // Begin additions
  int who_chooses;
  if (event_flags & EF_ATTACKER_CHOOSES_BLOCKERS)
	{
	  who_chooses = player;
	  if (current_turn == AI)	// Nothing blocks
		return;
	}
  else
	who_chooses = 1-player;
  // End additions

  EXE_FN(void, 0x472260, void)();	// TENTATIVE_reassess_all_cards()

  // Begin removals
#if 0
  // This seems to be the remains of primitive AI handling; the values it computes aren't used.
  int indices[16], powers[16], highest_power = 0, pos = 0, c;
  for (c = 0; active_cards_count[player] > c; ++c)
	{
	  card_instance_t* instance = get_card_instance(player, c);
	  if (instance->internal_card_id != -1 && (instance->state & STATE_ATTACKING))
		{
		  int pow = get_abilities(player, c, EVENT_POWER, -1);
		  indices[pos] = c;
		  powers[pos] = pow;
		  ++pos;
		  if (highest_power < pow)
			highest_power = pow;
		}
	}
#endif
  // End removals

  target_definition_t td_choose_blocker;
  base_target_definition(1-player, 0, &td_choose_blocker, TARGET_TYPE_NONCREATURE_CAN_BLOCK | TYPE_CREATURE);
  td_choose_blocker.who_chooses = who_chooses;
  td_choose_blocker.allowed_controller = 1-player;
  td_choose_blocker.preferred_controller = 1-player;
  td_choose_blocker.zone = TARGET_ZONE_0x2000 | TARGET_ZONE_IN_PLAY;
  td_choose_blocker.special = TARGET_SPECIAL_ALLOW_MULTIBLOCKER;
  td_choose_blocker.illegal_state = TARGET_STATE_BLOCKING | (card_flags[player] & CFLAGS_MASAKO) ? 0 : TARGET_STATE_TAPPED;
  td_choose_blocker.allow_cancel = 2;

  target_definition_t td_block_which_attacker;
  base_target_definition(player, 0, &td_block_which_attacker, TYPE_CREATURE);
  td_block_which_attacker.who_chooses = who_chooses;
  td_block_which_attacker.allowed_controller = player;
  td_block_which_attacker.preferred_controller = player;
  td_block_which_attacker.required_state = TARGET_STATE_ATTACKING;

  target_t blocker, blocked;

  while (any_can_block(1-player))
//  while (EXE_FN(int, 0x434E70, int)(1-player))	// any_can_block() <--first check of EVENT_BLOCK_LEGALITY; hack_second_dispatch_event_block_legality is still 0
	{
	  load_text(0, "PROMPT_CHOOSEBLOCKERS");
	  if (!select_target(1-player, -1000, &td_choose_blocker, text_lines[0], &blocker))
		{
		  enforce_minimum_blockers();
		  return;
		}

	  forbid_attack = 0;
	  if (event_flags & EA_PAID_BLOCK)
		{
		  push_affected_card_stack();

		  trigger_cause_controller = blocker.player;
		  trigger_cause = blocker.card;
		  dispatch_trigger(1-player, TRIGGER_PAY_TO_BLOCK, EXE_STR(0x790248)/*PROMPT_TURNSEQUENCE[0]*/, 1);
		  pop_affected_card_stack();
		}

	  if (!forbid_attack
		  && select_target(player, -1000, &td_block_which_attacker, text_lines[1], &blocked))
		{
		  // 0x4350e0 clears blocking, checks legality, and then, if it was illegal, restores the previous values
		  if (EXE_FN(int, 0x4350E0, int, int, int, int)(blocker.player, blocker.card, blocked.player, blocked.card))	// try_block()
			{
			  int band = get_card_instance(blocked.player, blocked.card)->blocking;
			  if (band == 255)
				band = blocked.card;

			  card_instance_t* instance = get_card_instance(blocker.player, blocker.card);
			  instance->blocking = band;
			  instance->state |= STATE_BLOCKING;
			  get_card_instance(blocked.player, blocked.card)->state |= STATE_BLOCKED;
			  // Begin removals
			  // if (band_before_being_set_to_blocked.card != 255)	// Suppress the block sound when blocking a band
			  // End removals
			  play_sound_effect(WAV_BLOCK2);

			  EXE_FN(void, 0x472260, void)();	// TENTATIVE_reassess_all_cards()

			  if (event_flags & EA_SELECT_BLOCK)
				dispatch_trigger2(current_turn, TRIGGER_BLOCKER_CHOSEN, EXE_STR(0x790074)/*PROMPT_BLOCKERSELECTION[0]*/, 0, blocker.player, blocker.card);
			}
		  else // if (ai_is_speculating != 1)	// Redundant, already checked above
			{
			  load_text(0, "PROMPT_CHOOSEBLOCKERS");
			  set_centerwindow_txt(text_lines[2]);
			  EXE_STDCALL_FN(void, 0x4D5D32, int)(2000);	// Sleep(2000)
			  set_centerwindow_txt("");
			}
		}
	}
	enforce_minimum_blockers();
}

void ai_assign_blockers(int player)
{
  // 0x4b18e0

	TENTATIVE_ai_speculate_on_combat(player);

	best_seen_rating = -9999;

	int i;
	for (i = 0; i < 16; ++i)
		blockers_assigned_per_attacker[i] = 0;

 // EXE_FN(int, 0x4B1A50, int, int)(player, 0);	// ai_assign_one_blocker()
	ai_assign_one_blocker(player, 0);

	if (ai_is_speculating == 1 || current_turn == HUMAN)
	{
		// Begin additions
		if (event_flags & EF_ATTACKER_CHOOSES_BLOCKERS)
		{
			if (!(ai_is_speculating == 1 || current_turn == AI)){	// if speculating or AI is attacking, nothing blocks
				human_assign_blockers(player);
				return;
			}
		}

		int j;
		for (j = 0; j < num_blockers; ++j)
			get_card_instance(TENTATIVE_ai_speculation_opponent, WILDGUESS_ai_combat_block_card[j])->blocking =
					BYTE0(card_for_blocker_to_block[j]);

		enforce_minimum_blockers();

		for (j = 0; j < num_blockers; ++j)
		{
			uint8_t blk = BYTE0(card_for_blocker_to_block[j]);
			card_instance_t* instance = get_card_instance(TENTATIVE_ai_speculation_opponent,
														WILDGUESS_ai_combat_block_card[j]);

			if (instance->blocking == 0xff)
				continue;

			if (card_for_blocker_to_block[j] != -1)
			{
				forbid_attack = 0;
				if (event_flags & EA_PAID_BLOCK)
				{
					EXE_FN(void, 0x435C80, void)();	//push_affected_card_stack()
					trigger_cause_controller = TENTATIVE_ai_speculation_opponent;
					trigger_cause = WILDGUESS_ai_combat_block_card[j];
					dispatch_trigger(1 - current_turn, TRIGGER_PAY_TO_BLOCK, EXE_STR(0x790248)/*PROMPT_TURNSEQUENCE[0]*/, 1);
					EXE_FN(void, 0x435CD0, void)();	//pop_affected_card_stack()
					if (forbid_attack)
					{
						instance->blocking = 0xff;
						instance->state &= ~STATE_UNKNOWN8000;
						forbid_attack = 0;
						continue;
					}
				}

				if (event_flags & EA_SELECT_BLOCK)
					dispatch_trigger2(current_turn, TRIGGER_BLOCKER_CHOSEN, EXE_STR(0x790074), 0,//PROMPT_BLOCKERSELECTION[0]
							TENTATIVE_ai_speculation_opponent,
							WILDGUESS_ai_combat_block_card[j]);

				if (blk != 255)					// Originally !(blk & 0x80) - this failed when blocking ids 128-149
				{
					get_card_instance(1-TENTATIVE_ai_speculation_opponent, blk)->state |= STATE_BLOCKED;
					instance->state |= STATE_BLOCKING;
				}
			}

			instance->blocking = blk;	//sic, again


			if (ai_is_speculating != 1)
			{
				/* All this does is SendMessageA(hwnd_MainClass, 0x464u, 0xFFu, 0).  It's always called through a wrapper that checks ai_is_speculating != 1
				* (except from C where it's already been checked).  wndproc_MainClass responds by calling TENTATIVE_redisplay_all(0, 0xff) at 0x437ec0. */
				EXE_FN(void, 0x437E20, void)();
				if (card_for_blocker_to_block[j] != -1)
					play_sound_effect(WAV_BLOCK2);
			}
		}
		enforce_minimum_blockers();
	}
	else
		enforce_minimum_blockers();

}

/* Undeclare {player,card} as an attacker early in the process.  It's treated as if it had never attacked, not as if
 * it had attacked and then been removed from combat. */
void undeclare_attacker(int player, int card)
{
  card_instance_t* inst = get_card_instance(player, card);

  inst->state &= ~STATE_ATTACKING;
  if (inst->blocking != 0xFF)
    {
      inst->blocking = 0xFF;
      int band_base = -1;
      int num_banded = 0;
      for (int c = 0; c < active_cards_count[player]; ++c)
	if ((inst = in_play(player, c)))
	  if ((inst->state & STATE_ATTACKING)
	      && inst->blocking == card)
	    {
	      if (band_base == -1)
		band_base = c;
	      inst->blocking = c;
	      ++num_banded;
	    }
      if (num_banded == 1)	// was a band of two, so the other card is unbanded, not in a band of one
	get_card_instance(player, band_base)->blocking = 0xFF;
    }
}

typedef struct { int card; int effectiveness; int8_t bands; int8_t one_of_best_7; }PotentialAttacker;
typedef struct
{
  int potential_power;
  int potential_toughness;
  keyword_t abils;
  int opinion_of_game_state_without_this;
} ai_combat_data_t;
STATIC_ASSERT(sizeof(ai_combat_data_t) == 16, ai_combat_data_t_wrong_size);
STATIC_ASSERT(MAX_CARD_INSTANCE == 150, MAX_CARD_INSTANCE_wrong_size_for_ai_combat_data_in_exe);

static int
qsort_compare_attacker_effectiveness(const void* lhs, const void* rhs) // Sort descending
{
  int x = ((const PotentialAttacker*)lhs)->effectiveness;
  int y = ((const PotentialAttacker*)rhs)->effectiveness;
  return (x < y) - (x > y);
}

static int
qsort_cardvalue_ascending(const void* lhs, const void* rhs) // Sort ascending
{
  int x = ((const PotentialAttacker*)lhs)->card;
  int y = ((const PotentialAttacker*)rhs)->card;
  return (x > y) - (x < y);
}

//    [[[ support for power/toughness switching
static void
check_pow_tgh_boost(iid_t iid, int player, int card, int* pow_loc, int* tgh_loc)
{
  uint32_t ea = cards_data[iid].extra_ability & (EA_INF_POWER | EA_INF_TOUGHNESS);
  CardFunction fn = cards_data[iid].code_pointer;
  card_instance_t* inst = get_card_instance(player, card);
  if (ea)
    {
      int8_t old_activating_player = activating_player;
      activating_player = player;

      if (check_special_flags3(player, card, SF3_SWITCH_POW_TGH))
	{
	  if (ea & EA_INF_POWER)
	    *tgh_loc += call_card_fn(fn, inst, player, card, EVENT_POW_BOOST);
	  if (ea & EA_INF_TOUGHNESS)
	    *pow_loc += call_card_fn(fn, inst, player, card, EVENT_TOU_BOOST);
	}
      else
	{
	  if (ea & EA_INF_POWER)
	    *pow_loc += call_card_fn(fn, inst, player, card, EVENT_POW_BOOST);
	  if (ea & EA_INF_TOUGHNESS)
	    *tgh_loc += call_card_fn(fn, inst, player, card, EVENT_TOU_BOOST);
	}

      activating_player = old_activating_player;
    }
}

void
setup_ai_combat_data(int player)
{
/*
  for (int p = 0; p <= 1; ++p)
    for (int c = 0; c < active_cards_count[p]; ++c)
      if (card_instance_t* inst = in_play(p, c))
	inst->aux->pow_mod_unblocked = 0; */

  int old_ai_is_speculating = ai_is_speculating;
  ai_is_speculating = 1;
  int old_speculating_during_combat = speculating_during_combat;
  speculating_during_combat = 1;
  card_instance_t* inst;
  int i, c, p;

  number_of_activateable_royal_assassins = 0;
  memset(ai_combat_data, 0, sizeof(ai_combat_data_t) * 2 * MAX_CARD_INSTANCE);

  int final_check_abilities_cop_colors = 0;

  for (i = 0, p = player; i < 2; ++i, p = 1-p)
    {
      check_abilities_cop_colors = 0;

      for (c = 0; c < active_cards_count[p]; ++c)
	if ((inst = in_play(p, c)))
	  {
	    uint32_t old_state = inst->state;

	    if (p == 1-player)
	      inst->state |= STATE_BLOCKING;
	    else if (p == AI)
	      {
		if (check_for_special_ability(p, c, SP_KEYWORD_VIGILANCE))
		  inst->state |= STATE_ATTACKING;
		else
		  inst->state |= STATE_TAPPED | STATE_ATTACKING;
	      }

	    inst->regen_status |= KEYWORD_RECALC_ABILITIES | KEYWORD_RECALC_POWER | KEYWORD_RECALC_TOUGHNESS;

	    check_abilities_power = get_abilities(p, c, EVENT_POWER, -1);
	    check_abilities_toughness = get_abilities(p, c, EVENT_TOUGHNESS, -1);
	    check_abilities_keywords = get_abilities(p, c, EVENT_ABILITIES, -1);

	    {
	      int old_activating_player = activating_player;
	      activating_player = p;
	      dispatch_event(p, c, EVENT_CHECK_ABILITIES);
	      activating_player = old_activating_player;
	    }

	    ai_combat_data[p][c].potential_power += check_abilities_power;
	    ai_combat_data[p][c].potential_toughness += check_abilities_toughness;
	    ai_combat_data[p][c].abils |= check_abilities_keywords;

	    if (check_for_special_ability(p, c, SP_KEYWORD_INDESTRUCTIBLE))
	      ai_combat_data[p][c].abils |= KEYWORD_REGENERATION;

	    if (ai_combat_data[p][c].abils & KEYWORD_DOUBLE_STRIKE)
	      {
		ai_combat_data[p][c].abils |= KEYWORD_FIRST_STRIKE;
		if (ai_combat_data[p][c].potential_power > 0)
		  ai_combat_data[p][c].potential_power *= 2;
	      }

	    inst->state = old_state;
	  }

      // We are actively disinterested in what circles of protection the attacking player has.
      if (p == 1-player)
	final_check_abilities_cop_colors = check_abilities_cop_colors;
    }

  check_abilities_cop_colors = final_check_abilities_cop_colors;

  // an activation cost, but we don't have a specific card to activate
  if (check_abilities_cop_colors)
    times_defending_has_mana_to_activate_cop = has_mana(player, COLOR_ANY, 1);
  else
    times_defending_has_mana_to_activate_cop = 0;

  recalculate_all_cards_in_play();

  ai_is_speculating = old_ai_is_speculating;
  speculating_during_combat = old_speculating_during_combat;
}

int ai_choose_attackers(int player)
{
	// 0x4b02c0 Copied off of Shandalar - mostly unchanged from exe
	setup_ai_combat_data(player);

	int store_ai_is_speculating = ai_is_speculating;

	if (ai_is_speculating == 1)
		EXE_DWORD(0x60E9FC) ^= 2u;

	int i, j, c, idx;

	for (c = 0; c < active_cards_count[player]; ++c)
		get_card_instance(player, c)->state &= ~STATE_ATTACKING;

	int banding_attack_indices[16];
	int num_banding_attack_indices = 0;

	int total_potential_power_banding = 0;

	int attack_indices[16] = {0};
	int num_attack_indices = 0;

	uint32_t bitfield_of_unk8000 = 0;

	int attack_value_assessment[16] = {0};

	keyword_t ai_combat_data_abils_not_present = ~KEYWORD_0;

	card_instance_t* inst;	// local uses only

	{
		keyword_t banding_regen = KEYWORD_0;

		PotentialAttacker pot_atck[MAX_CARD_INSTANCE];
		int num_pot_atck = 0;
		int num_pot_atck_nonbanding = 0;

		for (c = 0; c < active_cards_count[player]; ++c)
			if ((inst = in_play(player, c))
					&& (is_what(player, c, TYPE_CREATURE)
					|| (inst->state & STATE_NONCREATURE_CAN_ATTACK))
					&& !(inst->state & (STATE_SUMMON_SICK | STATE_TAPPED))
					&& can_attack(player, c))
		{
			pot_atck[num_pot_atck].card = c;
			pot_atck[num_pot_atck].effectiveness = ai_opinion_of_combat_effectiveness(player, c);
			pot_atck[num_pot_atck].bands = ((EXE_DWORD(0x60e9fc) & 2)
					&& !(inst->state & STATE_UNKNOWN8000)
					&& ai_combat_data[player][c].abils & KEYWORD_BANDING);
			pot_atck[num_pot_atck].one_of_best_7 = 0;

			if (!pot_atck[num_pot_atck].bands)
				++num_pot_atck_nonbanding;

			++num_pot_atck;
		}
		if(num_pot_atck_nonbanding > 7)
		{
			qsort(pot_atck, num_pot_atck, sizeof(PotentialAttacker), qsort_compare_attacker_effectiveness);

			for (i = 0; i < num_pot_atck && num_attack_indices < 16; ++i)
				if (!pot_atck[i].bands)
					attack_indices[++num_attack_indices] = pot_atck[i].card;

			int attacker_power[16] = {0};

			for (i = 0; i < num_attack_indices; ++i)
				attacker_power[i] = ai_combat_data[player][attack_indices[i]].potential_power;

			{
				int num_potential_blockers = 0;

				for (c = 0; c < active_cards_count[TENTATIVE_ai_speculation_opponent]; ++c)
				if ((inst = in_play(TENTATIVE_ai_speculation_opponent, c))
						&& !(inst->state & STATE_TAPPED)
						&& is_what(TENTATIVE_ai_speculation_opponent, c, TYPE_CREATURE))
					++num_potential_blockers;

				for (i = 0; i < num_potential_blockers; ++i)
				{
					int highest_potential_power = 0;
					int highest_potential_power_idx = 0;

					for (j = 0; j < num_attack_indices; ++j)
						if (attacker_power[j] > highest_potential_power)
						{
							highest_potential_power = attacker_power[j];
							highest_potential_power_idx = j;
						}

					attacker_power[highest_potential_power_idx] = 0;
				}
			}

			{
				int total_potential_unblocked_power = 0;
				for (i = 0; i < num_attack_indices; ++i)
					total_potential_unblocked_power += attacker_power[i];

				if (life[1-player] <= total_potential_unblocked_power)
				{
					for (i = 0; i < num_attack_indices; ++i)
						get_card_instance(player, attack_indices[i])->state |= STATE_ATTACKING;

					int8_t alpha_strike_valid = 1;
					if (event_flags & EA_ATTACK_LEGALITY_ALL)
					{
						event_result = 0;
						dispatch_event_raw(EVENT_ATTACK_LEGALITY_ALL);
						if (event_result)
						alpha_strike_valid = 0;
					}

					if (alpha_strike_valid)
					{
						must_attack = (1 << num_attack_indices) - 1;
						return must_attack;
					}

					for (i = 0; i < num_attack_indices; ++i)
						get_card_instance(player, attack_indices[i])->state &= ~STATE_ATTACKING;
				}
			}
		}

		int best_7_marked = 0;
		for ( i = 0; i < num_pot_atck && best_7_marked < 7; i++ )
			if (!pot_atck[i].bands)
			{
				pot_atck[i].one_of_best_7 = 1;
				best_7_marked++;
			}
		/* ai_speculate_on_combat() expects data to be sorted in by ascending card index, so go back to that if we sorted
		* on effectiveness earlier */
		if (num_pot_atck_nonbanding > 7)
			qsort(pot_atck, num_pot_atck, sizeof(PotentialAttacker), qsort_cardvalue_ascending);

		num_attack_indices = 0;
		for (i = 0; i < num_pot_atck; ++i)
		{
			c = pot_atck[i].card;
			if (pot_atck[i].bands)
			{
				if (num_banding_attack_indices < 16)
				{
					total_potential_power_banding += ai_combat_data[player][c].potential_power;
					ai_combat_data_abils_not_present &= ai_combat_data[player][c].abils;
					banding_regen |= ai_combat_data[player][c].abils & KEYWORD_REGENERATION;
					banding_attack_indices[num_banding_attack_indices] = c;
					++num_banding_attack_indices;
				}
			}
			else if (pot_atck[i].one_of_best_7)
			{
				ASSERT(num_attack_indices < 7);
				inst = get_card_instance(player, c);
				attack_value_assessment[num_attack_indices] = pot_atck[i].effectiveness;
				attack_indices[num_attack_indices] = c;
				inst->state |= STATE_ATTACKING;
				if (inst->state & STATE_UNKNOWN8000)
					bitfield_of_unk8000 |= 1 << num_attack_indices;

				++num_attack_indices;
			}
		}
		ai_combat_data_abils_not_present |= banding_regen;
	}

	TENTATIVE_ai_speculate_on_combat(player);

	int local_ai_combat_attack_power[16];
	memcpy(local_ai_combat_attack_power, ai_combat_attack_power, 4 * 16);
	int local_ai_combat_attack_toughness[16];
	memcpy(local_ai_combat_attack_toughness, ai_combat_attack_toughness, 4 * 16);
	keyword_t local_ai_combat_attack_abils[16];
	memcpy(local_ai_combat_attack_abils, ai_combat_attack_abils, 4 * 16);
	int local_ai_combat_attack_rating[16];
	memcpy(local_ai_combat_attack_rating, ai_combat_attack_attack_rating, 4 * 16);
	int local_ai_combat_blocking_choices_bitmask[16];
	memcpy(local_ai_combat_blocking_choices_bitmask, ai_combat_blocking_choices_bitmask, 4 * 16);
	int local_ai_combat_attack_defensive_modifier[16];	// previously static
	memcpy(local_ai_combat_attack_defensive_modifier, ai_combat_attack_defensive_modifier, 4 * 16);
	int local_ai_combat_block_defensive_modifier[16];	// previously static
	memcpy(local_ai_combat_block_defensive_modifier, ai_combat_block_defensive_modifier, 4 * 16);

	backup_data_for_ai_hook();
	ai_is_speculating = 1;
	dispatch_event_raw(EVENT_SHOULD_AI_PLAY);
	ai_is_speculating = store_ai_is_speculating;

	// I don't get the point of this.
	//for (i = 0; i <= 7; ++i)
	//  raw_mana_available[TENTATIVE_ai_speculation_opponent][i] = landsofcolor_controlled[TENTATIVE_ai_speculation_opponent][i];

	int blocker_power[16];
	int blocker_toughness[16];

	uint8_t card_to_blocker_pt_idx[MAX_CARD_INSTANCE];
	int highest_blocker_toughness = 0;
	for (c = 0, idx = 0; c < active_cards_count[TENTATIVE_ai_speculation_opponent]; ++c)
		if ((inst = in_play(TENTATIVE_ai_speculation_opponent, c))
				&& is_what(TENTATIVE_ai_speculation_opponent, c,TYPE_CREATURE))
		{
			blocker_power[idx] = ai_combat_data[TENTATIVE_ai_speculation_opponent][c].potential_power;
			blocker_toughness[idx] = ai_combat_data[TENTATIVE_ai_speculation_opponent][c].potential_toughness;

			check_pow_tgh_boost(inst->internal_card_id, TENTATIVE_ai_speculation_opponent, c,
					&blocker_power[idx], &blocker_toughness[idx]);

			highest_blocker_toughness = MAX(highest_blocker_toughness, blocker_toughness[idx]);
			card_to_blocker_pt_idx[c] = idx;

			if (++idx >= 16)
				break;
		}

	int band = -1;
	for (i = 0; i < num_attack_indices; ++i)
		if (local_ai_combat_attack_power[i] < highest_blocker_toughness
				&& local_ai_combat_attack_power[i] + total_potential_power_banding >= highest_blocker_toughness
				&& ALL_SET(ai_combat_data_abils_not_present, local_ai_combat_attack_abils[i]))
		{
			local_ai_combat_attack_power[i] += total_potential_power_banding;
			band = attack_indices[i];
			break;
		}

	uint8_t card_to_attacker_pt_idx[MAX_CARD_INSTANCE];
	int attacker_power[16] = {0};
	int attacker_toughness[16] = {0};
	for (c = 0, idx = 0; c < active_cards_count[player]; ++c)
		if (in_play(player, c)
				&& is_what(player, c, TYPE_CREATURE))
		{
			attacker_power[idx] = ai_combat_data[player][c].potential_power;
			attacker_toughness[idx] = ai_combat_data[player][c].potential_toughness;

			attack_value_assessment[idx] = (attacker_toughness[idx] + 1) * (attacker_power[idx] + 1);
			for (i = 0; i < num_attackers; ++i)
				if (ai_combat_attack_card[i] == c)
					attack_value_assessment[idx] = ai_combat_attack_attack_rating[i];

			card_to_attacker_pt_idx[c] = idx;

			if (++idx >= 16)
			break;
		}

	restore_data_for_ai_hook();

	int combo_rating = 9999;
	int chosen_combo = 0;

	int combo;
	for (combo = 0; combo < (1 << num_attack_indices); ++combo)
	{
		num_attackers = 0;
		attack_destroys_if_blocked_bitmask = 0;

		int8_t combo_valid = 1;
		for (i = 0; i < num_attack_indices; ++i)
		{
			inst = get_card_instance(player, attack_indices[i]);
			csvid_t csvid = get_id(player, attack_indices[i]);

			if (combo & (1 << i))
			{
				inst->state |= STATE_ATTACKING;

				ai_combat_attack_card[num_attackers] = attack_indices[i];
				ai_combat_attack_power[num_attackers] = local_ai_combat_attack_power[i];
				ai_combat_attack_toughness[num_attackers] = local_ai_combat_attack_toughness[i];
				ai_combat_attack_abils[num_attackers] = local_ai_combat_attack_abils[i];
				ai_combat_attack_attack_rating[num_attackers] = local_ai_combat_attack_rating[i];
				ai_combat_blocking_choices_bitmask[num_attackers] = local_ai_combat_blocking_choices_bitmask[i];
				ai_combat_attack_defensive_modifier[num_attackers] = local_ai_combat_attack_defensive_modifier[i];
				ai_combat_block_defensive_modifier[num_attackers] = local_ai_combat_block_defensive_modifier[i];

				if (csvid == CARD_ID_COCKATRICE || csvid == CARD_ID_LURE)
					attack_destroys_if_blocked_bitmask |= 1 << num_attackers;

				++num_attackers;
			}
			else
			{
				inst->state &= ~STATE_ATTACKING;

				if (csvid == CARD_ID_ERG_RAIDERS
						|| csvid == CARD_ID_JUGGERNAUT
						|| (bitfield_of_unk8000 & (1 << i)))
					combo_valid = 0;
				/* It should be safe to abort this inner loop after setting combo_valid = false, but don't, just in case
				* STATE_ATTACKING is meaningful and isn't cleared, or one of those values gets looked at. */
			}
		}

		ASSERT(num_attackers <= 16);

		if (event_flags & EA_ATTACK_LEGALITY_ALL)
		{
			event_result = 0;
			dispatch_event_raw(EVENT_ATTACK_LEGALITY_ALL);
			if (event_result)
				combo_valid = 0;
		}

		if (!combo_valid)
			continue;

		if (number_of_activateable_royal_assassins)
		{
			int assassin_tgt[16];	// formerly static

			for (i = 0; i < num_attackers; ++i)
				if (get_special_abilities(player, ai_combat_attack_card[i]) & SP_KEYWORD_VIGILANCE)
					assassin_tgt[i] = 9999;	// formerly 99, as were the other 9999's here - move it well out of range of potential card indices
				else
					assassin_tgt[i] = i;

			for (i = 0; i < num_attackers; ++i){
				for (j = i + 1; j < num_attackers; ++j){
					if (assassin_tgt[i] != 9999
							&& assassin_tgt[j] != 9999
							&& ai_combat_attack_power[assassin_tgt[j]] > ai_combat_attack_power[assassin_tgt[i]])
						SWAP(assassin_tgt[j], assassin_tgt[i]);
				}
				for (i = 0; i < num_attackers; ++i){
					if (assassin_tgt[i] == 9999)
						royal_assassin_target_order[i] = 9999;
					else
						royal_assassin_target_order[assassin_tgt[i]] = i;
				}
			}
		}

		skip_ai_speculation_on_combat_during_ai_assign_blockers = 1;

		ai_assign_blockers(player);

		backup_data_for_ai_hook();
		ai_is_speculating = 1;
		dispatch_event_raw(EVENT_SHOULD_AI_PLAY);
		ai_is_speculating = store_ai_is_speculating;

		struct { int card; int pow; } cardpow[8];

		for (i = 0; i < 8; ++i)
			cardpow[i].pow = -1;

		for (c = 0; c < active_cards_count[TENTATIVE_ai_speculation_opponent]; ++c)
			if ((inst = in_play(TENTATIVE_ai_speculation_opponent, c))
					&& is_what(TENTATIVE_ai_speculation_opponent, c, TYPE_CREATURE)
					&& (inst->state & STATE_PLAYED_FROM_HAND))	// sic. (wtf?)
			{
				int pow_unblocked = blocker_power[card_to_blocker_pt_idx[c]];
				// Sic.  Is this trying to account for retaliatory attacks?
				pow_unblocked = MAX(0, mod_pow_unblocked(pow_unblocked, TENTATIVE_ai_speculation_opponent, c));

				for (i = 0; i < 8; ++i)
				if (pow_unblocked > cardpow[i].pow)
				{
					for (j = 7; j > i; --j)
						cardpow[j] = cardpow[j - 1];

					cardpow[i].card = c;
					cardpow[i].pow = pow_unblocked;
					break;
				}
			}

		int total_unblocked_opp_power = 0;

		for (i = 0; i < 8 && cardpow[i].pow != -1; ++i)
		{
			int oppcard = cardpow[i].card;
			keyword_t abils = get_abilities(TENTATIVE_ai_speculation_opponent, oppcard, EVENT_ABILITIES,
					-1);

			int opp_tgh = blocker_toughness[card_to_blocker_pt_idx[oppcard]];
			int opp_pow = blocker_power[card_to_blocker_pt_idx[oppcard]];
			// Sic.  Is this trying to account for retaliatory attacks?
			opp_pow = mod_pow_unblocked(opp_pow, TENTATIVE_ai_speculation_opponent, oppcard);

// #defines, not an enum, since we can't define operator overloads for local enums
#define BLOCKPRI_0	0
#define BLOCKPRI_CHUMP	1
#define BLOCKPRI_KILLER	2

			int blockpri = BLOCKPRI_0;
			int64_t chump_assessment = 32767;
			int my_chump = 0;

			int mycard;
			for (mycard = 0; mycard < active_cards_count[player]; ++mycard)
				if ((inst = in_play(player, mycard))
						&& (inst->state & STATE_PLAYED_FROM_HAND)	// sic. (wtf?)
						&& is_what(player, mycard, TYPE_CREATURE)
						&& !(inst->state & (check_for_special_ability(player, mycard, SP_KEYWORD_VIGILANCE)
						? STATE_BLOCKING : (STATE_BLOCKING | STATE_ATTACKING)))
						&& is_legal_block_impl(player, mycard, TENTATIVE_ai_speculation_opponent, oppcard, abils, 0))
				{
					blockpri |= BLOCKPRI_CHUMP;

					idx = card_to_attacker_pt_idx[mycard];
					if (opp_pow < attacker_toughness[idx]
							|| opp_tgh <= attacker_power[idx])
					{
						blockpri |= BLOCKPRI_KILLER;
						inst->state |= STATE_BLOCKING;
						break;
					}

					if (attack_value_assessment[idx] < chump_assessment)
					{
						chump_assessment = attack_value_assessment[idx];
						my_chump = mycard;
					}
				}

			if (!(blockpri & BLOCKPRI_KILLER))
			{
				int v45 = ((6 * opp_pow
						* usually_8_but_idx_0_is_16_when_dueling_nonwizards_in_dungeons[player])
						/ CLAMP(life[player] - opp_pow, 1, 99));
				int v64;

				if (blockpri && (v64 = chump_assessment * EXE_DWORD_PTR(0x628C1C)[player]/* ==12 */ / 8) <= v45)
				{
					best_seen_rating += v64;
					get_card_instance(player, my_chump)->state |= STATE_BLOCKING;
				}
				else
				{
					best_seen_rating += v45;
					total_unblocked_opp_power += opp_pow;
				}
			}
		}

		restore_data_for_ai_hook();

		if (life[player] <= total_unblocked_opp_power
				&& life[player] > 0
				&& life[1-player] > 0)
		best_seen_rating += (total_unblocked_opp_power - life[player] + 2) << 7;

		if (combo_rating > best_seen_rating)
		{
			combo_rating = best_seen_rating;
			chosen_combo = combo;
		}
	}

  if (chosen_combo && (event_flags & EA_BEFORE_COMBAT))
    dispatch_event_raw(EVENT_BEFORE_COMBAT);

  for (i = 0; i < num_attack_indices; ++i)
    {
      inst = get_card_instance(player, attack_indices[i]);

      if (!(chosen_combo & (1 << i)))
	inst->state &= ~STATE_ATTACKING;
      else
	{
	  inst->state |= STATE_ATTACKING;

	  if (num_banding_attack_indices
	      && band == -1
	      && ALL_SET(ai_combat_data_abils_not_present, local_ai_combat_attack_abils[i]))
	    band = attack_indices[i];
	}
    }

  if (num_banding_attack_indices
      && band != -1
      && (get_card_instance(player, band)->state & STATE_ATTACKING))
    {
      for (i = 0; i < num_banding_attack_indices; ++i)
	{
	  inst = get_card_instance(player, banding_attack_indices[i]);
	  inst->blocking = band;
	  inst->state |= STATE_ATTACKING;
	}

      get_card_instance(player, band)->blocking = band;
    }
  else if (num_banding_attack_indices
	   && !highest_blocker_toughness)
    {
      for (i = 0; i < num_banding_attack_indices; ++i)
	get_card_instance(player, banding_attack_indices[i])->state |= STATE_ATTACKING;

      chosen_combo = 1;
    }

  // This would be redundant, except that the banding checks just above might've added unaccounted-for attackers.
  if (event_flags & EA_ATTACK_LEGALITY_ALL)
    do
      {
	event_result = 0;
	dispatch_event_raw(EVENT_ATTACK_LEGALITY_ALL);
	if (event_result)
	  {
	    c = event_result & 0xFFFF;
	    undeclare_attacker(player, c);
	  }
      } while (event_result);

  must_attack = chosen_combo;
  return must_attack;
#undef BLOCKPRI_0
#undef BLOCKPRI_CHUMP
#undef BLOCKPRI_KILLER
}

#undef MAX_CARD_INSTANCE
#undef ai_combat_attack_abils
#undef ai_combat_attack_attack_rating
#undef ai_combat_attack_card
#undef ai_combat_attack_defensive_modifier
#undef ai_combat_attack_power
#undef ai_combat_attack_toughness
#undef ai_combat_block_abils
#undef ai_combat_block_attack_rating
#undef WILDGUESS_ai_combat_block_card
#undef ai_combat_block_defensive_modifier
#undef ai_combat_block_power
#undef ai_combat_block_toughness
#undef ai_combat_blocking_choices_bitmask
#undef ai_combat_overall_opinion_on_blocking_choice
#undef TENTATIVE_ai_speculation_opponent
#undef best_seen_rating
#undef blockers_assigned_per_attacker
#undef blockers_assigned_per_attacker2
#undef card_for_blocker_to_block
#undef enemyagainstcolor_attackeridx_destroys_defenderbitfield
#undef enemyagainstcolor_defenderidx_destroys_attackerbitfield
#undef max_blockers_per_attacker
#undef num_attackers
#undef num_blockers
#undef number_of_activateable_royal_assassins
#undef provisional_blocking_assignments
#undef royal_assassin_target_order
#undef times_defending_has_mana_to_activate_cop
#undef check_abilities_cop_colors
#undef usually_8_but_idx_0_is_16_when_dueling_nonwizards_in_dungeons
#undef ai_defensive_modifier
#undef backup_data_for_ai_hook
#undef ai_opinion_of_combat_effectiveness
#undef ai_combat_data
#undef TENTATIVE_ai_speculate_on_combat
#undef restore_data_for_ai_hook
#undef attack_destroys_if_blocked_bitmask
#undef skip_ai_speculation_on_combat_during_ai_assign_blockers
#undef speculating_during_combat

// Activation
int is_being_cast(int player, int card)
{
	card_instance_t* inst = get_card_instance(player, card);
	if (!inst)
		return 0;

	if (inst->internal_card_id == damage_card)	// Source of damage was from a spell that was cast, as determined by this function
		return (inst->targets[7].player & 2);

	if (on_stack(player, card))
		return inst->internal_card_id != activation_card;

	if (in_hand(player, card))
		return !(land_can_be_played & LCBP_ACTIVATING_FROM_HAND);	// Also set for activated abilities from the graveyard in the current implementation

	if (in_play(player, card))
		return !(is_what(player, card, TYPE_PERMANENT | TYPE_EFFECT));

	if (inst->token_status & STATUS_TRIGGER_CARD)
		return 0;

	return 0;
}

int
fx_activation_906(int player, int card, event_t event)
{
  if (event == EVENT_RESOLVE_ACTIVATION
      // || event == EVENT_UPKEEP_COSTS_UNPAID
      || event == EVENT_RESOLVE_TRIGGER)
    {
	  card_instance_t* inst = get_card_instance(player, card);

	  /* Only a few cards still use these globals instead of looking at the activation instance's parents
	   * themselves, but we still have to accommodate them */
	  activating_player = inst->parent_controller;
	  activating_card = inst->parent_card;

	  // for an activation card, original_internal_card_id is the iid of the card that's activating.
	  int rval = call_card_fn(cards_data[inst->original_internal_card_id].code_pointer, inst, player, card, event);

	  activating_player = -1;
	  activating_card = -1;

	  return rval;
    }

  return 0;
}

void allow_response_to_activation(int player, int card)
{
  // originally part of 0x4346e0

  const char* name = EXE_FN(const char*, 0x439690, int, int)(player, card);	// get_displayable_cardname_from_player_card()
  sprintf((char*)(0x60A690)/*global_all_purpose_buffer*/, EXE_STR(0x786264)/*PROMPT_CHECKFEPHASE[3]*/, name);

  int a1 = (EXE_DWORD(0x60A54C) && (player == 0 || (trace_mode & 2))) ? -1 : -2;
  EXE_FN(int, 0x436A20, int, int, const char*, int)(a1, current_phase, EXE_STR(0x60A690), EVENT_ACTIVATE);	// allow_response()
}

int finalize_activation(int player, int card)
{
  // 0x4346e0

  if (cancel == 1)
	return 1;

  card_instance_t* instance = get_card_instance(player, card);
  int iid = get_card_instance(player, card)->internal_card_id;
  // Begin additions
  if (iid == -1)
	iid = instance->backup_internal_card_id;
  // End additions

  int tapping_for_mana = (cards_data[iid].extra_ability & EA_MANA_SOURCE) && tapped_for_mana_color != -1;

  if (!tapping_for_mana && !cant_be_responded_to)
	allow_response_to_activation(player, card);

  EXE_FN(void, 0x436740, void)();	// resolve_top_card_on_stack()

  dispatch_trigger2(current_turn, TRIGGER_TAP_CARD, EXE_STR(0x78fba8), 0, player, card);	// PROMPT_SPECIALFEPHASE[7]

  return 1;
}

extern target_t totally_bletcherous_hack_dont_reset_x_value;
void put_card_or_activation_onto_stack(int player, int card, event_t event, int a4, int a5)
{
  // 0x436550

  if (stack_size >= 32)
	return;

  card_instance_t* instance = get_card_instance(player, card);

  stack_data[stack_size].internal_card_id = instance->internal_card_id;
  stack_data[stack_size].generating_event = event;
  stack_data[stack_size].unknown_sdt = a4;

  int stack_card;
  if (event == EVENT_RESOLVE_SPELL || event == EVENT_RESOLVE_TRIGGER || instance->internal_card_id <= 4)	// a basic land
	stack_card = card;

  else
	{
	  stack_card = add_card_to_hand(player, activation_card);
	  if (stack_card == -1)
		return;
	  card_instance_t* stack_inst = get_card_instance(player, stack_card);
	  int orig_timestamp = stack_inst->timestamp;
	  memcpy_inst_and_ext(stack_inst, instance);
	  stack_inst->internal_card_id = activation_card;
	  stack_inst->unknown0x14 = 0;
	  stack_inst->kill_code = 0;
	  if (instance->internal_card_id != -1)
		stack_inst->original_internal_card_id = instance->internal_card_id;
	  // Begin additions
	  else
		stack_inst->original_internal_card_id = instance->backup_internal_card_id;
	  // End additions
	  stack_inst->state |= STATE_IN_PLAY;		--hand_count[player];
	  stack_inst->parent_controller = player;
	  stack_inst->parent_card = card;
	  stack_inst->timestamp = orig_timestamp;

	  // Begin additions
	  stack_inst->token_status &= ~STATUS_DYING;	// so kill_card() will reap it, even if the original card sacrificed itself as an activation card
	  // End additions
	}

  stack_cards[stack_size].player = player;
  stack_cards[stack_size].card = stack_card;

  stack_damage_targets[stack_size].player = instance->damage_target_player;
  stack_damage_targets[stack_size].card = instance->damage_target_card;

  if (trigger_condition == (trigger_t)(-1))
	stack_phase[stack_size] = current_phase;
  else
	stack_phase[stack_size] = trigger_condition;

  if (ai_is_speculating != 1)
	EXE_DWORD_PTR(0x628674)[stack_size] = a5;

  ++stack_size;
  stack_cards[stack_size].player = -1;

  if (totally_bletcherous_hack_dont_reset_x_value.player >= 0 && event == EVENT_RESOLVE_SPELL
	  && totally_bletcherous_hack_dont_reset_x_value.player == player
	  && totally_bletcherous_hack_dont_reset_x_value.card == card)
	{
	  totally_bletcherous_hack_dont_reset_x_value.player = -1;
	  EXE_DWORD(0x78676C) = 1;
	}
}

void recopy_card_onto_stack(int a1)
{
  // 0x436450

  int pos = stack_size - 1;

  card_instance_t* stack_inst = get_card_instance(stack_cards[pos].player, stack_cards[pos].card);
  if (stack_inst->internal_card_id == activation_card)
	{
	  int pc = stack_inst->parent_card;
	  int pp = stack_inst->parent_controller;
	  int ts = stack_inst->timestamp;

	  card_instance_t* parent_inst = get_card_instance(stack_inst->parent_controller, stack_inst->parent_card);

	  if (parent_inst->state & STATE_DONT_RECOPY_ONTO_STACK)
		parent_inst->state &= ~STATE_DONT_RECOPY_ONTO_STACK;
	  else
		{
		  memcpy_inst_and_ext(stack_inst, parent_inst);

		  stack_inst->internal_card_id = activation_card;
		  stack_inst->unknown0x14 = 0;
		  stack_inst->kill_code = 0;
		  stack_inst->state |= STATE_IN_PLAY;
		  stack_inst->parent_controller = pp;
		  stack_inst->parent_card = pc;
		  stack_inst->timestamp = ts;

		  if (parent_inst->internal_card_id != -1)
			stack_inst->original_internal_card_id = parent_inst->internal_card_id;
		  // Begin additions
		  else
			stack_inst->original_internal_card_id = parent_inst->backup_internal_card_id;
		  // End additions

		  if ((int)stack_inst->original_internal_card_id < damage_card
			  || (int)stack_inst->original_internal_card_id >= damage_card + 47)
			{
			  stack_inst->display_pic_csv_id = cards_data[stack_inst->original_internal_card_id].id;
			  // Begin removals
			  // stack_inst->display_pic_num = 0
			  // End removals
			  // Begin additions
			  stack_inst->display_pic_num = get_card_image_number(stack_inst->display_pic_csv_id, pp, pc);
			  // End additions
			}
		}

	  // Begin additions
	  if (stack_inst->internal_card_id == activation_card)
		stack_inst->token_status &= ~STATUS_DYING;	// so kill_card() will reap it, even if the original card sacrificed itself as an activation card
	  // End additions
	}

  if (ai_is_speculating != 1)
	EXE_DWORD_PTR(0x628674)[pos] = a1;

  stack_damage_targets[pos].player = stack_inst->damage_target_player;
  stack_damage_targets[pos].card = stack_inst->damage_target_card;
}

static void comes_into_play_trigger(int player, int card)
{
  // 0x401bb0.  Not moved out of exe, since it has a non-standard calling convention and is only called from put_card_on_stack3().

  push_affected_card_stack();
  get_card_instance(player, card)->regen_status |= KEYWORD_RECALC_ALL;
  dispatch_trigger2(current_turn, TRIGGER_COMES_INTO_PLAY, EXE_STR(0x787108), 0, player, card);	//PROMPT_SPECIALFEPHASE[0]
  pop_affected_card_stack();
}

#define current_trigger_or_event					EXE_DWORD(0x62bce8)
#define interrupts_only								EXE_DWORD(0x628534)
#define ai_branch_value_byte0_card_byte1_player		EXE_DWORD(0x78fa30)
#define suppress_charging_spell_cost				EXE_DWORD(0x78676c)
#define card_on_stack_iid							EXE_DWORD(0x4ef19c)
#define increment_mana_spent_index					EXE_FN(int, 0x430150, void)
#define decrement_mana_spent_index					EXE_FN(int, 0x4301e0, void)
#define refund_spent_mana_to_pool					EXE_FN(int, 0x430200, int)
#define get_ai_modifier_for_x_spell					EXE_FN(int, 0x435940, int)
#define get_displayable_cardname_from_player_card	EXE_FN(char*, 0x439690, int, int)
#define allow_response								EXE_FN(int, 0x436a20, int, int, const char*, int)
#define schedule_call_to_redisplay_all				EXE_FN(void, 0x471d60, void)
#define set_stack_damage_targets					EXE_FN(int, 0x436700, void)
#define set_timestamp								EXE_FN(int, 0x4373b0, int, int)
extern int compute_and_check_casting_cost(int player, int unused, int card);	// 0x402930

int
put_card_on_stack2(int player, int card)   // 0x433850
{
  int changed_interrupts_only_global = 0;

  if (current_trigger_or_event == TRIGGER_SPELL_CAST)
    {
      interrupts_only = 1;
      changed_interrupts_only_global = 1;
    }

  if (put_card_on_stack(player, card, 0)
      && put_card_on_stack(player, card, 1)
      && put_card_on_stack3(player, card))
    {
      if (changed_interrupts_only_global)
        interrupts_only = 0;
      return 1;
    }
  else
    {
      if (changed_interrupts_only_global)
        interrupts_only = 0;
      return 0;
    }

  return 0;
}

int
put_card_on_stack(int player, int card, int second_call)   // 0x4338f0
{
  /* This is essentially two different functions always called in succession, split apart so that the AI can speculate
   * in between (when they're called from main_phase()).  They share a very brief prologue and epilogue.
   *
   * The first call ensures the card is playable, charges mana, and dispatches EVENT_CAST_SPELL.
   *
   * The second allows interrupts and fixes up the copy of the card on the stack. */

  // initialization common to both calls
  card_instance_t* instance = get_card_instance(player, card);

  int iid = instance->internal_card_id;
  if (iid < 0)
    return 0;

  card_data_t* cd = &cards_data[iid];
 // color_t color = single_color_test_bit_to_color_t(cd->color); //unused

  int stash_card_on_stack_iid;
  int stash_card_on_stack_controller;
  int stash_card_on_stack;
  if (!second_call)
	{
	  if (trace_mode & 2)
		{
		  int count = EXE_DWORD(0x60eC40)++;
		  char str[500];
		  sprintf(str, "%d: Player %d is playing %s(%d).\n", count, player, cd->name, card);
		  EXE_FN(void, 0x4a7d80, const char*)(str);	// append_to_trace_txt(str)
		}

	  if (!compute_and_check_casting_cost(player, player, card))
		return 0;

	  ai_branch_value_byte0_card_byte1_player = -1;
	  suppress_charging_spell_cost = 0;
	  max_x_value = -1;
	  if (((cd->type & (TYPE_SPELL | TYPE_ENCHANTMENT))
		/*  || cd->id == CARD_ID_VESUVAN_DOPPELGANGER	// Removed; these cards formerly declared targets on announcement
		  || cd->id == CARD_ID_CLONE*/)
		  && !dispatch_event_to_single_card(player, card, EVENT_CAN_CAST, 1 - player, -1))
		return 0;

	  cancel = -1;

	  // how never to use globals.
	  stash_card_on_stack_iid = card_on_stack_iid;
	  stash_card_on_stack_controller = card_on_stack_controller;
	  stash_card_on_stack = card_on_stack;

	  card_on_stack_iid = iid;
	  card_on_stack_controller = player;
	  card_on_stack = card;

	  put_card_or_activation_onto_stack(player, card, EVENT_RESOLVE_SPELL, player, 0);

	  increment_mana_spent_index();
	  if (!suppress_charging_spell_cost)
		charge_spell_cost(cd, player, card);

	  max_x_value = -1;
	  if (iid != -1)
		{
		  int p = -1;
		  if (!(instance->token_status & STATUS_OBLITERATED))
			{
			  p = player;
			  --hand_count[p];
			}
		  // else p is left unitialized - probably broken when charge_spell_cost() was replaced
		  if( p != -1 )
			{
			  type_t typ = cd->type;
			  if (typ & TYPE_CREATURE)
				++creature_count[p];
			  if (typ & TYPE_ARTIFACT)
				++artifact_count[p];
			  if (typ & TYPE_ENCHANTMENT)
				++enchantment_count[p];

			  types_of_cards_on_bf[p] |= typ;
			}

		  redraw_libraries();
		  instance->state |= STATE_SUMMON_SICK | STATE_INVISIBLE | STATE_SUMMON_SICK_BACKUP;
		  land_can_be_played |= LCBP_SPELL_BEING_PLAYED;

		  card_on_stack_iid = stash_card_on_stack_iid;
		  card_on_stack_controller = stash_card_on_stack_controller;
		  card_on_stack = stash_card_on_stack;

		  if (cancel == 1)
			decrement_mana_spent_index();
		  else
			{
			  if (dispatch_event(player, card, EVENT_CAST_SPELL))
				cancel = 1;

			  if (cancel == 1)
				refund_spent_mana_to_pool(player);

			  decrement_mana_spent_index();

			  if (cancel != 1)
				{
				  if (player == 1 && !(trace_mode & 2) && ai_is_speculating == 1
					  && cd->cc[1] == 255)
					ai_modifier -= 12 * EXE_FN(int, 0x435940, int)(1);	//get_ai_modifier_for_x_spell(1);
				//begin additions
				  if (instance->internal_card_id == -1)	// This can happen if a spell removes itself during EVENT_CAST_SPELL, as with cards cast with Suspend
					{
					  obliterate_top_card_of_stack();
					  land_can_be_played &= ~LCBP_SPELL_BEING_PLAYED;
					  schedule_call_to_redisplay_all();
					}
				//end additions
				  return 1;
				}
			}
		}
	}
  else
	{
	  stash_card_on_stack_iid = card_on_stack_iid;
	  stash_card_on_stack_controller = card_on_stack_controller;
	  stash_card_on_stack = card_on_stack;

	  card_on_stack_iid = iid;
	  card_on_stack_controller = player;
	  card_on_stack = card;

	  if (!(cd->type & TYPE_LAND))
		recopy_card_onto_stack(1);

	  type_t typ = cd->type;
	  if (!(typ & TYPE_LAND)
		/*  && !(typ == TYPE_INTERRUPT && (cd->extra_ability & EA_MANA_SOURCE))*/)	// Removed in patch_make_manasource_interrupts_interruptible.pl
		{
		  if (EXE_DWORD(0x628c7c))
			EXE_DWORD(0x628c7c) |= 2u;

		  sprintf((char*)(0x60a690)/*global_all_purpose_buffer*/, EXE_STR(0x6288d8)/*str_PROMPT_CHECKFEPHASE_1 "Trying to cast %s" */,
				  get_displayable_cardname_from_player_card(card_on_stack_controller, card_on_stack));
		  allow_response(-2, current_phase, (char*)(0x60a690)/*global_all_purpose_buffer*/, TRIGGER_SPELL_CAST);

		  if (EXE_DWORD(0x628c7c) & 2)
			{
			  schedule_call_to_redisplay_all();
			  EXE_STDCALL_FN(void, 0x4d5d32, int)(3000);	// sleep(3000);
			}
		}

	  card_on_stack_iid = stash_card_on_stack_iid;
	  card_on_stack_controller = stash_card_on_stack_controller;
	  card_on_stack = stash_card_on_stack;

	  if (instance->internal_card_id == -1)
		cancel = 1;

	  land_can_be_played &= ~LCBP_SPELL_BEING_PLAYED;

	  /* STATE_POWER_STRUGGLE is set on cards that are controlled by player 1 absent any change-of-control effects,
	   * like STATE_OWNED_BY_OPPONENT is set for cards currently controlled by player 1.  Neither of their names are
	   * remotely right. */
	  instance->state |= (player ? STATE_POWER_STRUGGLE : 0) | STATE_JUST_CAST;

	  if (ai_is_speculating != 1)
		set_stack_damage_targets();

	  if (cancel != 1)
		{
		  if (player == 1 && ai_is_speculating != 1 && !EXE_DWORD(0x628c7c) && !(cd->type & TYPE_LAND))
			{
			  load_text(0, "PROMPT_CAST1");

			  char str[300];
			  sprintf(str, text_lines[0] /* "%s plays..." */, opponent_name);
			  if (cd->cc[1] == 255)
				sprintf(str, text_lines[1] /* "%s plays...\nX is %d." */, opponent_name, x_value);

			  target_t tgt;
			  if (instance->number_of_targets == 1)
				tgt = instance->targets[0];
			  else
				tgt.player = tgt.card = -1;

			  raw_do_dialog(1, card, tgt.player, tgt.card, str, 0);
			}

		  schedule_call_to_redisplay_all();
		}
	}

  // epilogue common to both calls
  if (cancel == 1)
	{
	  int p = -1;
	  if (instance->token_status & STATUS_OBLITERATED)
		p = EXE_FN(int, 0x4779f0, int, int, kill_t)(player, card, KILL_BURY); //kill_card(player, card, KILL_BURY), but with an output
	  else
		{
		  p = player;
		  if (instance->internal_card_id != -1)
			++hand_count[player];
		}

	  type_t typ = cd->type;
	  if (typ & TYPE_CREATURE)
		--creature_count[p];
	  if (typ & TYPE_ARTIFACT)
		--artifact_count[p];
	  if (typ & TYPE_ENCHANTMENT)
		--enchantment_count[p];

	  redraw_libraries();

	  instance->state &= ~(STATE_SUMMON_SICK | STATE_SUMMON_SICK_BACKUP | STATE_JUST_CAST | STATE_INVISIBLE | STATE_IN_PLAY);

	  if (player == 1 && !(trace_mode & 2))
		EXE_DWORD(0x7A372C) = 1;

	  cancel = 0;

	  obliterate_top_card_of_stack();

	  land_can_be_played &= ~LCBP_SPELL_BEING_PLAYED;

	  return 0;
	}
  else
	{
	  set_timestamp(player, card);

	  return 1;
	}
}

#undef current_trigger_or_event
#undef interrupts_only
#undef ai_branch_value_byte0_card_byte1_player
#undef suppress_charging_spell_cost
#undef card_on_stack_iid
#undef increment_mana_spent_index
#undef decrement_mana_spent_index
#undef refund_spent_mana_to_pool
#undef get_ai_modifier_for_x_spell
#undef get_displayable_cardname_from_player_card
#undef allow_response
#undef schedule_call_to_redisplay_all
#undef set_stack_damage_targets
#undef set_timestamp

int put_card_on_stack3(int player, int card)
{
  // 0x433e10

  card_instance_t* instance = get_card_instance(player, card);

  int iid = instance->internal_card_id;
  // Begin additions
  instance->state |= STATE_BEING_CAST;
  // End additions
  if (iid == -1)
	{
	  obliterate_top_card_of_stack();
	  land_can_be_played &= ~LCBP_SPELL_BEING_PLAYED;	// Addition
	  return 0;
	}

  // Begin additions

  if( is_what(player, card, TYPE_LAND) ){
	  dispatch_event(player, card, EVENT_LAND_PLAYED);
	}
  else if( !check_special_flags(player, card, SF_NOT_CAST) )
	{
	  int amount = instance->ext->times_replicate_paid;
	  if( query(player, card, iid, QUERY_STORM) )
		amount = get_storm_count();
	  if( query(player, card, iid, QUERY_GRAVESTORM) )
		amount = get_dead_count(ANYBODY, TYPE_ANY);
	  if( amount ){
		  while( amount ){
			  copy_spell_from_stack(player, player, card);
			  amount--;
			}
		}
	  dispatch_event(player, card, EVENT_SPELL_CAST);
	}

  dispatch_event_to_single_card(player, card, EVENT_THIS_SPELL_CAST, -1, -1);	// even for lands

  // End additions
  dispatch_trigger2(current_turn, TRIGGER_SPELL_CAST, EXE_STR(0x715a04), 0, player, card);	//PROMPT_SPECIALFEPHASE[6]

  // Begin additions - allows TRIGGER_SPELL_CAST to safely counter a spell or change its iid
  land_can_be_played &= ~LCBP_SPELL_BEING_PLAYED;	// moved from lower, just after STATE_IN_PLAY is set
  iid = instance->internal_card_id;
  if (iid == -1)
	{
	  obliterate_top_card_of_stack();
	  return 0;
	}

  // End additions

  card_data_t* cd = get_card_data(player, card);

  if (!is_what(player, card, TYPE_LAND)
	// && !(is_what(player, card, TYPE_INTERRUPT) && (cd->extra_ability & EA_MANA_SOURCE)	// Removed by patch_make_manasource_interrupts_interruptible.pl
	  )
	{
	  const char* name = EXE_FN(const char*, 0x439690, int, int)(player, card);	// get_displayable_cardname_from_player_card()
	  sprintf((char*)(0x60A690)/*global_all_purpose_buffer*/, EXE_STR(0x737bc0)/*PROMPT_CHECKFEPHASE[2]*/, name);
	  EXE_FN(int, 0x436A20, int, int, const char*, int)(-2, current_phase, EXE_STR(0x60A690)/*global_all_purpose_buffer*/, EVENT_CAST_SPELL);	// allow_response()
	}
  instance->state &= ~STATE_INVISIBLE;
  instance->state |= STATE_IN_PLAY;

  // Begin removals
  // if (instance->internal_card_id != iid)
  //   {
  //     obliterate_top_card_of_stack();
  //     return 0;
  //   }

  uint8_t type = cd->type;
  types_of_cards_on_bf[player] |= type;
  if (ai_is_speculating != 1)
	{
	  if (type & TYPE_CREATURE)
		play_sound_effect(WAV_SUMMON);
	  if (type & TYPE_ARTIFACT)
		play_sound_effect(WAV_ARTIFACT);
	  if (type & TYPE_ENCHANTMENT)
		{
		  if (cd->cc[2] == 9)	// a Planeswalker
			play_sound_effect(WAV_PLANESWALKER);
		  else
			play_sound_effect(WAV_ENCHANT);
		}
	  if (type & TYPE_INSTANT)
		play_sound_effect(WAV_INSTANT);
	  if (type & TYPE_INTERRUPT)
		play_sound_effect(WAV_INTERUPT);
	  if (type & TYPE_SORCERY)
		play_sound_effect(WAV_SORCERY);

	  if (has_subtype(player, card, SUBTYPE_SNOW))
		play_sound_effect(WAV_SNOW);
	}
  //Begin additions
  instance->state &= ~STATE_BEING_CAST;
  if (enable_xtrigger_flags & ENABLE_XTRIGGER_REPLACE_ETB)
	dispatch_xtrigger2(player, XTRIGGER_REPLACE_ETB, "enters the battlefield", 0, player, card);
  //End additions
  EXE_FN(void, 0x436740, void)();	// resolve_top_card_on_stack()

  if (!(instance->internal_card_id == -1 && is_what(-1, iid, TYPE_PERMANENT)))	// Either an Aura whose target became invalid, or something like Mox Diamond
	{
	  comes_into_play_trigger(player, card);
	}

  EXE_FN(void, 0x477070, void)();	// resolve_damage_cards_and_prevent_damage()
  event_flags &= ~EF_RERUN_DAMAGE_PREVENTION;
  EXE_DWORD(0x4EF1B4) = 0x477B30;	// = &kill_card_guts()
  EXE_FN(int, 0x477a90, void)();	// regenerate_or_graveyard_triggers()
  EXE_FN(void, 0x477070, void)();	// resolve_damage_cards_and_prevent_damage() (again!)
  EXE_DWORD(0x4EF19C) = -1;			// card_on_stack_iid

  if (cd->type & TYPE_LAND)
	++lands_played;

  if (cancel == 1)	// Essentially never; will be cleared within both regenerate_or_graveyard_triggers() and resolve_damage_cards_and_prevent_damage()
	{
	  if (ai_is_speculating != 1)
		{
		  load_text(0, "PROMPT_FIZZLE");
		  EXE_FN(int, 0x471D70, const char*)(EXE_STR(0x60A690));	// TENTATIVE_centerwindow_message(global_all_purpose_buffer)
		  EXE_STDCALL_FN(void, 0x4D5D32, int)(2000);	// Sleep(2000)
		  EXE_FN(int, 0x471D70, const char*)("");	// TENTATIVE_centerwindow_message("")
		}
	  EXE_DWORD(0x7A372C) = 1;
	  instance->state &= ~STATE_BEING_CAST;
	  cancel = 0;
	  return 0;
	}
  else
	{
	  cancel = 0;
	  EXE_FN(void, 0x472260, void)();	// TENTATIVE_reassess_all_cards()
	  return 1;
	}
}

extern int event_rval;	// set only when calling our event dispatching functions directly
int is_a_tappable_mana_source(int player, int card)
{
  // 0x43a280

#if 0	// Exe version
  card_instance_t* instance;
  card_data_t* cd;
  if (!(instance = in_play(player, card)))
	return 0;
  if (!((cd = &cards_data[instance->internal_card_id])->extra_ability & EA_MANA_SOURCE))
	return 0;
  if (instance->state & STATE_TAPPED)
	return 0;
  if ((instance->state & STATE_SUMMON_SICK) && (cd->type & TYPE_CREATURE))
	return 0;
  return 1;
#else
  // Begin additions
  card_instance_t* instance = in_play(player, card);
  if (instance && (cards_data[instance->internal_card_id].extra_ability & EA_MANA_SOURCE))
	{
	  dispatch_event_with_attacker_to_one_card(player, card, EVENT_CAN_ACTIVATE, 1-player, -1);
	  return event_rval;
	}
  else
	return 0;
  // End additions
#endif
}

void event_activate_then_duplicate_into_stack(int player, int card, int event, int new_attacking_card_controller, int new_attacking_card);
// Interface for exe calls.
void tap_card_for_mana(int player, int card)
{
#if 0	// Exe version
  needed_mana_colors = COLOR_TEST_ANY_COLORED;
  tapped_for_mana_color = -1;
  dispatch_event_with_attacker_to_one_card(player, card, EVENT_ACTIVATE, 1-player, -1);
  if (cancel == 1)
	cancel = 0;
  else
	{
	  if (get_card_instance(player, card)->state & STATE_TAPPED)
		dispatch_event(player, card, EVENT_TAP_CARD);
	  resolve_damage_cards_and_prevent_damage();
	  regenerate_or_graveyard_triggers();
	}
  needed_mana_colors = 0;
#else
  force_activation_for_mana(player, card, COLOR_TEST_COLORLESS);
#endif
}

// Note that this doesn't check EVENT_CAN_ACTIVATE itself, or whether {player,card} has EA_MANA_SOURCE, and doesn't dispatch TRIGGER_TAP_CARD.
void force_activation_for_mana(int player, int card, color_test_t colors)
{
  put_card_or_activation_onto_stack(player, card, EVENT_RESOLVE_ACTIVATION, player, 0);
  needed_mana_colors = colors;
  tapped_for_mana_color = -1;
  int was_tapped = is_tapped(player, card);
  event_activate_then_duplicate_into_stack(player, card, EVENT_ACTIVATE, 1-player, -1);	// Yeah, the one that says "do not call directly".  I'm calling it directly because I'm duplicating the exe function it fixes.
  needed_mana_colors = 0;
  if (cancel == 1)
	{
	  cancel = 0;
	  obliterate_top_card_of_stack();
	}
  else
	{
	  if (was_tapped || !is_tapped(player, card))
		dispatch_event(player, card, EVENT_PLAY_ABILITY);
	  else
		{
		  dispatch_event(player, card, EVENT_TAP_CARD);
		  dispatch_event(player, card, EVENT_TAPPED_TO_PLAY_ABILITY);
		  //begin additions
		  dispatch_trigger2(player, TRIGGER_TAP_CARD, EXE_STR(0x78fba8), 1, player, card);	// PROMPT_SPECIALFEPHASE[7]
		  //end additions

		}
	  play_sound_effect(WAV_TAP);
	  EXE_FN(void, 0x436740, void)();	// resolve_top_card_on_stack()
	  EXE_FN(void, 0x472260, void)();	// TENTATIVE_reassess_all_cards()
	}
}

int card_instances_should_be_displayed_identically(card_instance_t* inst1, card_instance_t* inst2)
{
  // 0x48c9d0

  // (Changes in ability icons and unknown0x70 are detected separately.)
  return (inst1 == inst2
		  || !(inst1->internal_card_id != inst2->internal_card_id
			   || ((inst1->state ^ inst2->state) & (STATE_SUMMON_SICK|STATE_TAPPED|STATE_OWNED_BY_OPPONENT|STATE_TARGETTED|STATE_CANNOT_TARGET|STATE_OUBLIETTED
													|STATE_IS_TRIGGERING))	// added
			   || inst1->damage_on_card != inst2->damage_on_card
			   || inst1->power != inst2->power
			   || inst1->toughness != inst2->toughness
			   || inst1->mana_color != inst2->mana_color
			   || inst1->color != inst2->color
			   || inst1->blocking != inst2->blocking
			   || inst1->info_slot != inst2->info_slot
			   || inst1->special_counters != inst2->special_counters
			   || inst1->counters2 != inst2->counters2
			   || inst1->counters3 != inst2->counters3
			   || inst1->counters4 != inst2->counters4
			   || inst1->unknown0x11a != inst2->unknown0x11a
			   || inst1->counters != inst2->counters
			   || inst1->counters5 != inst2->counters5
			   || inst1->unknown0x122 != inst2->unknown0x122
			   || ((inst1->token_status ^ inst2->token_status) & STATUS_RED_BORDER)
			   || inst1->display_pic_csv_id != inst2->display_pic_csv_id
			   || inst1->display_pic_num != inst2->display_pic_num
			   || inst1->untap_status != inst2->untap_status
			   || inst1->kill_code != inst2->kill_code
			   || inst1->counters_m1m1 != inst2->counters_m1m1	// added
			   || inst1->targets[18].player != inst2->targets[18].player	// added; counter types
			   || inst1->targets[18].card != inst2->targets[18].card	// added; counter types
			   ));
}

int determine_start_duel_winner(void)
{
  // Replacement for the last part of start_duel().
  // This isn't actually reached most of the time - I think it never is, but that's difficult to prove.  Usually, lose_the_game() calls ExitThread() instead.
  int lost0 = life[0] <= 0 || POISON_COUNTERS(0) >= 10;
  int lost1 = life[1] <= 0 || POISON_COUNTERS(1) >= 10;

  if (!lost0 && lost1)
    return 1;
  else if (!lost1 && lost0)
    return 0;
  else
    return -1;
}

int is_anyone_dead(void)
{
  if (life[0] <= 0 || life[1] <= 0
	  || POISON_COUNTERS(0) >= 10 || POISON_COUNTERS(1) >= 10)
	{
	  if (ai_is_speculating != 1)
		{
		  EXE_FN(void, 0x472260, void)();	// TENTATIVE_reassess_all_cards()
		  return 1;
		}
	  else
		{
		  if (POISON_COUNTERS(0) >= 10)
			life[0] = -99;

		  if (POISON_COUNTERS(1) >= 10)
			life[1] = -99;
		}
	}
  return 0;
}

// Returns the most common color either in Deck[] (if plr == -1), or in initial_library[plr].
int sub_495BE0(int plr)
{
  int num_per_col[COLOR_WHITE + 1] = {0};
  int i;

  if (plr == -1)
	{
	  for (i = 0; i < 500; ++i)
		if (Deck[i] != -1 && !(Deck[i] & 0x88000))	// 0x8000 = offered as ante; 0x80000 = not in current deck (moved from 0x4000)
		  {
			color_test_t cols = cards_data[Deck[i] & 0x7FFF].color;
			if (cols & COLOR_TEST_BLACK)
			  ++num_per_col[COLOR_BLACK];
			if (cols & COLOR_TEST_WHITE)
			  ++num_per_col[COLOR_WHITE];
			if (cols & COLOR_TEST_GREEN)
			  ++num_per_col[COLOR_GREEN];
			if (cols & COLOR_TEST_RED)
			  ++num_per_col[COLOR_RED];
			if (cols & COLOR_TEST_BLUE)
			  ++num_per_col[COLOR_BLUE];
		  }
	}
  else
	{
	  for (i = 0; i < 200; ++i)
		{
		  csvid_t csvid = initial_library[plr][i].csvid;
		  int num = initial_library[plr][i].numcards;
		  if (csvid != -1 && num > 0)
			{
			  color_test_t cols = cards_data[get_internal_card_id_from_csv_id(csvid)].color;
			  if (cols & COLOR_TEST_BLACK)
				num_per_col[COLOR_BLACK] += num;
			  if (cols & COLOR_TEST_WHITE)
				num_per_col[COLOR_WHITE] += num;
			  if (cols & COLOR_TEST_GREEN)
				num_per_col[COLOR_GREEN] += num;
			  if (cols & COLOR_TEST_RED)
				num_per_col[COLOR_RED] += num;
			  if (cols & COLOR_TEST_BLUE)
				num_per_col[COLOR_BLUE] += num;
			}
		}
	}

  // Not quite the same as the original, which checks in the order black, white, green, red, blue, for no apparent reason.  The order matters for ties.
  int highest_idx = 0, highest_num = -1;
  for (i = COLOR_BLACK; i <= COLOR_WHITE; ++i)
	if (num_per_col[i] > highest_num)
	  {
		highest_idx = i;
		highest_num = num_per_col[i];
	  }

  return highest_idx;
}
