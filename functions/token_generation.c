#include "manalink.h"
#define NUMBER_OF_DYNAMIC_CARD_TYPES 16
#define MAX_CARD_INSTANCE 150

void default_token_definition(int player, int card, int id, token_generation_t *token)
{
  token->id = id;
  token->eff_player = player;
  token->eff_card = card;
  token->t_player = player;

  if (player >= 0 && card >= 0)	// Find the real source if this was given either an activation card or an effect card
	{
	  card_instance_t* instance = get_card_instance(player, card);
	  if (instance->internal_card_id == activation_card)
		{
		  player = instance->parent_controller;
		  card = instance->parent_card;
		}
	  else if (instance->internal_card_id >= 0)	// No need to check backup_internal_card_id; if it's tokens from an effect card that's already left play, it's always a bug
		{
		  int csvid = cards_data[instance->internal_card_id].id;
		  if (csvid >= 901 && csvid <= 908)
			{
			  player = instance->damage_source_player;
			  card = instance->damage_source_card;
			}
		}
	}
  if (player >= 0 && card >= 0)
	{
	  token->s_player = player;
	  token->s_card = card;
	  token->no_sleight = 0;
	}
  else
	{
	  token->s_player = token->s_card = -1;
	  token->no_sleight = 1;
	}

  token->qty = 1;
  token->pow = -1;
  token->tou = -1;
  token->key_plus = 0;
  token->s_key_plus = 0;
  token->color_forced = 0;
  token->special_infos = 0;
  token->action = 0;
  token->action_argument = 0;
  token->legacy = 0;
  token->special_code_for_legacy = &empty;
  token->special_code_on_generation = NULL;
  token->keep_track_of_tokens_generated = 0;
  token->special_flags2 = 0;
  token->special_flags3 = 0;
}

static int get_copyable_special_infos(int t_player, int t_card);

// Create a token definition that's a copy of (t_player,t_card).
void copy_token_definition(int player, int card, token_generation_t* token, int t_player, int t_card)
{
  int csvid = get_id(t_player, t_card);
  default_token_definition(player, card, csvid, token);
  token->no_sleight = 1;

  if (cards_ptr[csvid]->card_type == 8)	// A token defined in manalink.csv
	{
	  card_instance_t* instance = get_card_instance(t_player, t_card);
	  if (check_special_flags(t_player, t_card, SF_DONT_COPY_TOKEN_SOURCE))
		token->s_player = token->s_card = -1;
	  else
		{
		  token->s_player = instance->damage_source_player;
		  token->s_card = instance->damage_source_card;
		}
	  token->s_key_plus = instance->ext->sp_keywords;
	  token->special_flags2 = instance->ext->special_flags2;
	  token->special_infos = get_copyable_special_infos(t_player, t_card);
		if( check_special_flags2(t_player, t_card, SF2_ENCHANTED_EVENING) ){
			token->special_flags2 = SF2_ENCHANTED_EVENING;
		}
	}
}

int copy_token_characteristics_for_clone(int player, int card, int t_player, int t_card)
{
  int csvid = get_id(t_player, t_card);

  if (cards_ptr[csvid]->card_type == 8)	// A token defined in manalink.csv
	{
	  card_instance_t* instance = get_card_instance(player, card);
	  card_instance_t* token = get_card_instance(t_player, t_card);

	int iid_actual = token->original_internal_card_id;
	if( iid_actual == -1 )
		iid_actual = token->backup_internal_card_id;

	  int i;
	  for (i = 7; i <= 8; ++i)
		instance->targets[i] = token->targets[i];	// struct copy

	  if (cards_data[iid_actual].color != cards_data[get_internal_card_id_from_csv_id(csvid)].color)
		instance->initial_color = cards_data[iid_actual].color & COLOR_TEST_ANY_COLORED;

	  instance->color = instance->initial_color & COLOR_TEST_ANY_COLORED;
	  instance->regen_status |= KEYWORD_RECALC_SET_COLOR;

	  set_special_infos(player, card, get_copyable_special_infos(t_player, t_card));

		if( check_special_flags2(t_player, t_card, SF2_ENCHANTED_EVENING) ){
			set_special_flags2(player, card, SF2_ENCHANTED_EVENING);
		}

	  return 1;
	}
  else
	return 0;
}

/* Just like generic_token(), but supports storing the values on an effect card to set them on a different permanent.  The idea is that changing a permanent to
 * temporarily be a copy of a token shouldn't have to overwrite all of its targets. */
int token_characteristic_setting_effects(int player, int card, event_t event, int t_player, int t_card){
	if (card == -1){
		return 0;
	}
	if (check_special_flags2(player, card, SF2_TEMPORARY_COPY_OF_TOKEN)){
		return 0;
	}
	card_instance_t* instance = get_card_instance(player, card);

	// Deliberately use the attached-to card as the effect source, not the attachment
	special_abilities(t_player, t_card, event, instance->unused0x124, t_player, t_card);
	if (event == EVENT_CHANGE_TYPE && affect_me(t_player, t_card) && instance->ext->special_flags2 > 0){
		if (!(land_can_be_played & LCBP_DURING_EVENT_CHANGE_TYPE_SECOND_PASS)){
			// So there's a chance to set SF2_TEMPORARY_COPY_OF_TOKEN.
			land_can_be_played |= LCBP_NEED_EVENT_CHANGE_TYPE_SECOND_PASS;
		} else {
			set_special_flags2(t_player, t_card, instance->ext->special_flags2);
		}
	}
	return 0;
}

int generic_token(int player, int card, event_t event){
	return token_characteristic_setting_effects(player, card, event, player, card);
}

static void set_token(int player, int card, token_generation_t *token ){
	card_instance_t *instance = get_card_instance(player, card);
	instance->damage_source_player = token->s_player;
	instance->damage_source_card = token->s_card;
	//	instance->targets[5].player unused, originally power
	//	instance->targets[5].card unused, originally toughness
	//	instance->targets[6].player unused, originally keywords
	// instance->targets[6].card unused
	instance->ext->sp_keywords = token->s_key_plus;
	instance->unused0x124 = token->s_key_plus;
	// instance->targets[7].card unused, originally color_forced
	//instance->targets[8].card = token->special_flags2;

	set_special_flags2(player, card, token->special_flags2);

	convert_to_token(player, card);
	set_special_infos(player, card, token->special_infos);
}

void convert_to_token(int player, int card){
	card_instance_t *instance = get_card_instance(player, card);
	instance->token_status |= STATUS_TOKEN;
}

static int get_updated_tokens_number(int player, int number)
{
  card_instance_t* instance;
  int p, c;
  for (p = 0; p <= 1; ++p)
	for (c = 0; c < active_cards_count[p]; ++c)
	  if ((instance = in_play(p, c)))
		switch (cards_data[instance->internal_card_id].id)
		  {
			case CARD_ID_DOUBLING_SEASON:		// self only: doubles
			case CARD_ID_PARALLEL_LIVES:
			case CARD_ID_ANOINTED_PROCESSION:
			  if (p != player)
				continue;
			  // else fall through
			case CARD_ID_SELESNYA_LOFT_GARDENS:	// everyone: doubles
			case CARD_ID_PRIMAL_VIGOR:
			  number *= 2;
			  break;
		  }
  return number;
}

static int is_reserved_id(int csvid){
	int iid = get_internal_card_id_from_csv_id(csvid);
	return (cards_data[iid].cc[2] == 3	// vanguard card, edh, etc.
			|| cards_data[iid].type == TYPE_EFFECT);
}

void set_special_infos(int player, int card, int infos){
	card_instance_t *instance = get_card_instance(player, card);
	instance->targets[14].player = infos;
}

int get_special_infos(int player, int card){
	if( player >= 0 && card >= 0 ){
		card_instance_t *instance = get_card_instance(player, card);
		if( instance->targets[14].player > -1 ){
			return instance->targets[14].player;
		}
	}
	return 0;
}

static int get_copyable_special_infos(int t_player, int t_card)
{
  /* Augh.  Most special_infos are characteristic of the token, and so should be copied; some are added by the effect putting it into play, and so shouldn't.
   * But many of the latter are on token function that are shared among multiple ids and so are prohibitively difficult to test for; so only allow special_infos
   * that are whitelisted here. */
  int special_infos = get_special_infos(t_player, t_card);
  if (special_infos)
	switch (get_backup_id(t_player, t_card))
	  {
		case CARD_ID_ASSASSIN:			// Vraska the Unseen assassin: has "Whenever this creature deals combat damage to a player, that player loses the game."
		case CARD_ID_ASSEMBLY_WORKER:	// Urza's Factory assembly-worker: does *not* have Mishra's Factory assembly-worker abilities
		case CARD_ID_BAT:				// Sengir Nosferatu bat: has "1B, Sacrifice this creature: Return an exiled card named Sengir Nosferatu to the battlefield under its owner's control."
		case CARD_ID_CLERIC:			// Deathpact Angel cleric: has "3WBB, T, Sacrifice this creature: Return a card named Deathpact Angel from your graveyard to the battlefield."
		case CARD_ID_ELDRAZI_SPAWN:		// Hedron Fields of Agadeem eldrazi: has annihilator 1; does *not* have eldrazi spawn mana generation.
		case CARD_ID_ILLUSION_TOKEN:	// Summoner's Bane et al. illusion: does *not* have flying.
		case CARD_ID_SAPROLING:			// Saproling Burst saproling: has "This creature's power and toughness are each equal to the number of fade counters on Saproling Burst."
		case CARD_ID_SCULPTURE:			// Doomed Artisan "This creature's power and toughness are each equal to the number of Sculptures you control."
		case CARD_ID_SPIRIT:			// Daxos the Returned spirit : has "This creature's power and toughness are each equal to the number of experience counters you have."
		  if (special_infos != 66)
			special_infos = 0;
		  break;

		case CARD_ID_ELEMENTAL:			// Voice of Resurgence elemental: has "This creature's power and toughness are each equal to the number of creatures you control."
		case CARD_ID_GOBLIN:			// Goblin Assault goblin: has haste
		case CARD_ID_INSECT:			// Carrion Call/Phyrexian Swarmlord/Trigon of Infestation insect: has infect
		  if (special_infos != 67)
			special_infos = 0;
		  break;

		case CARD_ID_DRAGON: 			// Dragon Broodmother dragon: has Devour 2
										// Dragon Egg dragon: has "R: This creature gets +1/+0 until end of turn."
		case CARD_ID_OOZE:				// Gutter Grime ooze: has "This creature's power and toughness are each equal to the number of slime counters on Gutter Grime."
										// Mitotic Slime ooze: has "When this creature dies, put two 1/1 green Ooze creature tokens onto the battlefield."
		case CARD_ID_WOLF:				// Sound the Call wolf: has "This creature gets +1/+1 for each card named Sound the Call in each graveyard."
										// Garruk, Cursed Huntsman: have "When this creature dies, put a loyalty counter on each ~ you control."
		  if (special_infos != 66
			  && special_infos != 67)
			special_infos = 0;
		  break;

		default:
		  special_infos = 0;
	  }
  return special_infos;
}

static int compare_iid_token(iid_t int_id, token_generation_t* token){
	int rv = 0;
	if( token->id == cards_data[int_id].id &&
		(token->pow < 0 || token->pow == cards_data[int_id].power) &&
		(token->tou < 0 || token->tou == cards_data[int_id].toughness) &&
		token->key_plus & cards_data[int_id].static_ability
	){
		rv = 1;
		if( (token->action & TOKEN_ACTION_CONVERT_INTO_ARTIFACT) && !(cards_data[int_id].type & TYPE_ARTIFACT) )
			rv = 0;

		color_test_t color = cards_data[int_id].color;
		if( token->color_forced )
			color = token->color_forced;
		if (token->s_player >= 0 && token->s_card >= 0 && !token->no_sleight){
			color = get_sleighted_color_test(token->s_player, token->s_card, color & COLOR_TEST_ANY_COLORED);
		}/* else {
			color &= COLOR_TEST_ANY_COLORED;
		} */	//I don't think this is right for forcing colorless
		if( cards_data[int_id].color != color )
			rv = 0;
	}
	return rv;
}

static void release_dynamic_card_type(iid_t dynamic_iid){
	if (dynamic_iid >= EXE_DWORD(0x7a5380)
			&& dynamic_iid < EXE_DWORD(0x7a5380) + NUMBER_OF_DYNAMIC_CARD_TYPES)
		cards_data[dynamic_iid].id = -1;
}

static int resolve_iid(iid_t int_id, token_generation_t* token){
	if( is_reserved_id(cards_data[int_id].id) )
		return int_id;

	iid_t new_type, start_of_dynamic_types = EXE_DWORD(0x7a5380);
	iid_t end_of_dynamic_types = EXE_DWORD(0x7a5380) + NUMBER_OF_DYNAMIC_CARD_TYPES;

	for( new_type = start_of_dynamic_types; new_type < end_of_dynamic_types; new_type++ ){
		if( cards_data[new_type].id == cards_data[int_id].id &&
			compare_iid_token(new_type, token)	// An identical version already exists
		){
			int_id = new_type;
			return int_id;
		}
	}

	color_test_t color = cards_data[int_id].color;
	if( token->color_forced ){
		color = token->color_forced;
	}
	int sleight = token->s_player >= 0 && token->s_card >= 0 && !token->no_sleight;
	if (sleight){
		color = get_sleighted_color_test(token->s_player, token->s_card, color & COLOR_TEST_ANY_COLORED);
	}/* else {
		color &= COLOR_TEST_ANY_COLORED;
	}*/	// I don't think this is right for forcing colorless

	if( (token->pow < 0 || token->pow == cards_data[int_id].power) && (token->tou < 0 || token->tou == cards_data[int_id].toughness) && (!token->key_plus || token->key_plus == cards_data[int_id].static_ability) && (cards_data[int_id].color == color) &&
			!(!(cards_data[int_id].type & TYPE_ARTIFACT) && (token->action & TOKEN_ACTION_CONVERT_INTO_ARTIFACT)) &&
			!(token->action & TOKEN_ACTION_ISNT_LEGENDARY) )	//nothing that would be added by create_a_card_type() anyway
		return int_id;

	// try to find one no longer in use.
	// From ending_phase() via Shandalar's create_a_card_type_raw()
	int dynused[NUMBER_OF_DYNAMIC_CARD_TYPES];
	memset(dynused, 0, sizeof(dynused));
	int dynlo = start_of_dynamic_types;
	int dynhi = dynlo + NUMBER_OF_DYNAMIC_CARD_TYPES - 1;

	int p, c, i;
	for (p = 0; p <= 1; ++p)
		for (c = 0; c < MAX_CARD_INSTANCE; ++c){	// sic, not active_cards_count[p]
			card_instance_t* inst = get_card_instance(p, c);
			int inst_iid = inst->original_internal_card_id;
			if( inst_iid == -1 )
				inst_iid = inst->backup_internal_card_id;

			if (inst_iid >= dynlo && inst_iid <= dynhi)
				dynused[inst_iid - dynlo] = 1;
			if (inst->dummy3 >= dynlo && inst->dummy3 <= dynhi
					&& inst_iid)
				dynused[inst->dummy3 - dynlo] = 1;
		}

	iid_t dyniid = start_of_dynamic_types;
	for (i = 0; i < NUMBER_OF_DYNAMIC_CARD_TYPES; ++i, ++dyniid)
		if (!dynused[i]){
			release_dynamic_card_type(dyniid);
		}

	new_type = create_a_card_type(int_id);
	memcpy(&cards_data[new_type], &cards_data[int_id], sizeof(card_data_t));

	if( token->pow > -1 && token->pow != cards_data[int_id].power){
		cards_data[new_type].power = token->pow;
	}
	if( token->tou > -1 && token->tou != cards_data[int_id].toughness){
		cards_data[new_type].toughness = token->tou;
	}
	if( token->key_plus > 0 ){
		cards_data[new_type].static_ability |= token->key_plus;
	}
	if(!(cards_data[int_id].type & TYPE_ARTIFACT) && (token->action & TOKEN_ACTION_CONVERT_INTO_ARTIFACT)){// not is_what() - deliberately ignore SF2_MYCOSYNTH_LATTICE
		cards_data[new_type].type |= TYPE_ARTIFACT;
	}
	if(token->action & TOKEN_ACTION_ISNT_LEGENDARY)
		cards_data[new_type].subtype = 0;

	cards_data[new_type].color = color;

	return new_type;
}

static int real_generate_token(int player, int int_id, token_generation_t *token, int delay_put_into_play){
	int card_added = add_card_to_hand( player, int_id );
	set_token(player, card_added, token);
	if (delay_put_into_play){
		get_card_instance(player, card_added)->state |= STATE_INVISIBLE;
		--hand_count[player];
	} else {
		put_into_play(player, card_added);
	}
	return card_added;
}

static int generate_tokens_impl(token_generation_t *token, int int_id, int cycle_number){
	int card_added = -1;
	ASSERT(token->eff_card != -1 || !(token->keep_track_of_tokens_generated > 0 || token->legacy == 1 ||
									  (token->action & (TOKEN_ACTION_EQUIP | TOKEN_ACTION_HASTE | TOKEN_ACTION_PUMP_POWER | TOKEN_ACTION_PUMP_TOUGHNESS))));

	card_instance_t *source = token->keep_track_of_tokens_generated ? get_card_instance(token->eff_player, token->eff_card) : NULL;
	card_added = real_generate_token(token->t_player, int_id, token, 1);

	card_instance_t* instance = get_card_instance(token->t_player, card_added);

	if (token->legacy == 1){
		int legacy = create_targetted_legacy_effect(token->eff_player, token->eff_card, token->special_code_for_legacy, token->t_player, card_added);
		card_instance_t* leg = get_card_instance(token->eff_player, legacy);
		leg->eot_toughness = EVENT_SET_LEGACY_EFFECT_NAME | EVENT_SET_LEGACY_EFFECT_TEXT;
		leg->display_pic_csv_id = cards_data[int_id].id;	//Maybe better to use get_id(token->eff_player, token->eff_card) but this might be unreliable, I'm not sure
	}

	if (token->action & TOKEN_ACTION_TAPPED){
		instance->state |= STATE_TAPPED;	// Not tap_card() to avoid an EVENT_TAP_CARD
	}
	if (token->action & TOKEN_ACTION_ATTACKING_UNTAPPED){
		instance->state |= STATE_ATTACKING;
		if( !(token->action & TOKEN_ACTION_SKIP_ATTACK_CHECK) )
			choose_who_attack(token->t_player, card_added);
	}
	if (token->action & TOKEN_ACTION_BLOCKING){
		card_instance_t* to_block = get_card_instance(1 - token->t_player, token->action_argument);
		instance->blocking = to_block->blocking == 255 ? token->action_argument : to_block->blocking;
		instance->state |= STATE_UNKNOWN8000|STATE_BLOCKING;
	}
	if ((token->action & TOKEN_ACTION_EQUIP) && cycle_number == 0){
		equip_target_creature(token->eff_player, token->eff_card, token->t_player, card_added);
	}
	if ((token->action & TOKEN_ACTION_EQUIP_ANY) && cycle_number == 0){	// "You may attach an Equipment you control to [the token]."
		target_definition_t td;
		default_target_definition(token->eff_player, token->eff_card, &td, TYPE_ANY);
		td.required_subtype = SUBTYPE_EQUIPMENT;
		td.illegal_abilities = 0;
		card_instance_t* inst = get_card_instance(token->eff_player, token->eff_card);
		target_t old_targ0 = inst->targets[0];
		if( can_target(&td) && new_pick_target(&td, "Select an equipment you control", 0, GS_LITERAL_PROMPT) ){
			equip_target_creature(inst->targets[0].player, inst->targets[0].card, token->t_player, card_added);
		}
		inst->targets[0] = old_targ0;
	}
	if (token->action & TOKEN_ACTION_DONT_COPY_TOKEN_SOURCE){
		set_special_flags(token->t_player, card_added, SF_DONT_COPY_TOKEN_SOURCE);
	}
	if (token->action & (TOKEN_ACTION_HASTE | TOKEN_ACTION_PUMP_POWER | TOKEN_ACTION_PUMP_TOUGHNESS)){
		pump_ability_until_eot(token->eff_player, token->eff_card, token->t_player, card_added,
		(token->action & TOKEN_ACTION_PUMP_POWER) ? token->action_argument : 0,
		(token->action & TOKEN_ACTION_PUMP_TOUGHNESS) ? token->action_argument : 0,
		0,
		(token->action & TOKEN_ACTION_HASTE) ? SP_KEYWORD_HASTE : 0);
	}
	if (token->action & TOKEN_ACTION_ADD_SUBTYPE){
		add_a_subtype_permanently(token->eff_player, token->eff_card, token->t_player, card_added, token->action_argument);
	}

	if (token->action & TOKEN_ACTION_RECORD_SOURCE_ID){
		instance->damage_source_card = get_id(token->s_player, token->s_card);
	}

	if (token->special_code_on_generation){
		(*token->special_code_on_generation)(token, card_added, cycle_number);
	}

	if( (int)token->keep_track_of_tokens_generated > cycle_number ){
		source->targets[cycle_number].player = token->t_player;
		source->targets[cycle_number].card = card_added;
	}

	put_into_play(token->t_player, card_added);

	if (token->action & TOKEN_ACTION_ADD_COUNTERS){
		++hack_silent_counters;
		add_counters(token->s_player, token->s_card, token->t_player, card_added, HIWORD(token->action_argument) > 0 ? HIWORD(token->action_argument) : COUNTER_P1_P1, token->action_argument & 0xFFFF);
		--hack_silent_counters;
	}

	if ((token->action & TOKEN_ACTION_BLOCKING) && in_play(token->t_player, card_added)){
		play_sound_effect(WAV_BLOCK2);
		if (event_flags & EA_SELECT_BLOCK){
			dispatch_trigger2(current_turn, TRIGGER_BLOCKER_CHOSEN, EXE_STR(0x790074)/*PROMPT_BLOCKERSELECTION[0]*/, 0, token->t_player, card_added);
		}
	}

	// legendary tokens
	if( token->special_infos == 99 ){
		// I'm almost certain this is no longer used.
		int p, c;
		int kill_me = 0;
		int leg_id = get_id(token->t_player, card_added);
		for(p=0;p<2;p++){
			c = active_cards_count[p]-1;
			while( c > -1 ){
					if( in_play(p, c) && ! (p==token->t_player && c==card_added) ){
						if( get_id(p, c) == leg_id && get_special_infos(p, c) == 99 ){
							kill_card(p, c, KILL_SACRIFICE);
							kill_me = 1;
						}
					}
					c--;
			}
		}
		if( kill_me == 1 ){
			kill_card(token->t_player, card_added, KILL_SACRIFICE);
		}
	}
	
	return card_added;
}

void generate_token(token_generation_t *token){
	int int_id = get_internal_card_id_from_csv_id(token->id);
	int number = token->qty;
	if( ! is_what(-1, int_id, TYPE_EFFECT) ){
		number = get_updated_tokens_number(token->t_player, number);
	}
	if( number < 1 )
		return;
	int max_quantities_stored = 4;
	int quantities_stored[max_quantities_stored][2];	// csv_id/number
	int i;
	for(i=0; i<max_quantities_stored; i++){
		quantities_stored[i][0] = -1;
		quantities_stored[i][1] = 0;
	}
	quantities_stored[0][0] = token->id;
	quantities_stored[0][1] = number;

	int am_number = 0;
	int chatterfang_number = 0;
	int divine_visitation_flag = 0;
	int types_index = 0;

	int c;
	for(c=0; c<active_cards_count[token->t_player]; c++){
		if( in_play(token->t_player, c) && ! is_humiliated(token->t_player, c, AL_STATIC) ){ 
			if( get_id(token->t_player, c) == CARD_ID_ACADEMY_MANUFACTOR )
				am_number++;
			if( get_id(token->t_player, c) == CARD_ID_CHATTERFANG_SQUIRREL_GENERAL )
				chatterfang_number++;
			if( get_id(token->t_player, c) == CARD_ID_DIVINE_VISITATION )
				divine_visitation_flag = 1;
		}
	}

	while( am_number ){
			if( quantities_stored[types_index][0] == CARD_ID_CLUE ){
				if( am_number > 1 ){
					quantities_stored[0][1] += number;
				}
				quantities_stored[1][0] = CARD_ID_FOOD;
				quantities_stored[1][1] += number;
				quantities_stored[2][0] = CARD_ID_TREASURE;
				quantities_stored[2][1] += number;
			}
			if( quantities_stored[0][0] == CARD_ID_FOOD ){
				if( am_number > 1 ){
					quantities_stored[0][1] += number;
				}
				quantities_stored[1][0] = CARD_ID_CLUE;
				quantities_stored[1][1] += number;
				quantities_stored[2][0] = CARD_ID_TREASURE;
				quantities_stored[2][1] += number;
			}
			if( quantities_stored[0][0] == CARD_ID_TREASURE){
				if( am_number > 1 ){
					quantities_stored[0][1] += number;
				}
				quantities_stored[1][0] = CARD_ID_FOOD;
				quantities_stored[1][1] += number;
				quantities_stored[2][0] = CARD_ID_CLUE ;
				quantities_stored[2][1] += number;
			}
			am_number--;
	}

	while( chatterfang_number ){
			quantities_stored[3][0] = CARD_ID_SQUIRREL;
			quantities_stored[3][1] += number;
			chatterfang_number--;
	}

	int k;
	for(k=0; k<max_quantities_stored; k++){
		if( quantities_stored[k][0] > -1 ){
			if( divine_visitation_flag && ! is_reserved_id(quantities_stored[k][0]) ){
				quantities_stored[k][0] = CARD_ID_ANGEL;
			}
			int_id = get_internal_card_id_from_csv_id(quantities_stored[k][0]);
			for(i=0; i < quantities_stored[k][1]; i++){
				if( k > 0 ){ // AKA we're dealing with tokens added to the original definition by Academy Manufactor, Chatterfang and so on
					default_token_definition(token->s_player, token->s_card, quantities_stored[k][0], token);
					if( quantities_stored[k][0] == CARD_ID_SQUIRREL ){ // Chatterfang replacement ability 
						token->pow = token->tou = 1;
						token->color_forced = COLOR_TEST_GREEN;
					}
				}
				if( divine_visitation_flag && ! is_reserved_id(quantities_stored[k][0]) ){
					token->key_plus = KEYWORD_FLYING;
					token->s_key_plus = SP_KEYWORD_VIGILANCE;
					token->pow = token->tou = 4;
					token->color_forced = COLOR_TEST_WHITE;
					token->special_infos = 0;
				}
				int_id = resolve_iid(int_id, token);
				int card_added = generate_tokens_impl(token, int_id, i);
				if( (int)token->keep_track_of_tokens_generated > i ){
					card_instance_t *source = get_card_instance(token->eff_player, token->eff_card);
					source->targets[i].player = token->t_player;
					source->targets[i].card = card_added;
				}
			}
			increase_trap_condition(token->t_player, TRAP_TOKENS_CREATED, quantities_stored[k][1]);
		}
	}

	if( token->keep_track_of_tokens_generated > 0  ){
		token->keep_track_of_tokens_generated = MIN(token->keep_track_of_tokens_generated, (unsigned int)number);
	}
}

void copy_token(int player, int card, int tok_player, int tok_card ){
	if( tok_player < 0 || tok_card < 0 ){
		return;
	}

	token_generation_t token;
	copy_token_definition(player, card, &token, tok_player, tok_card);
	generate_token(&token);
}

static int generate_token_by_id_impl(int player, int card, int csvid, int number, int reserved){
	if (number <= 0){
		return 0;
	}
	token_generation_t token;
	default_token_definition(player, card, csvid, &token);
	int card_added = -1;
	if( ! reserved ){
		token.qty = number;
		generate_token(&token);
		return -1; // Since the only cards that use this result are dealing with "reserved id" tokens;
	}
	else{
		token.no_sleight = 1;
		int int_id = get_internal_card_id_from_csv_id(csvid);
		int_id = resolve_iid(int_id, &token);
		int i;
		for( i = 0; i < number; i++){
			card_added = real_generate_token(player, int_id, &token, 0);
		}
	}

	return card_added;
}

int generate_token_by_id(int player, int card, int csvid){
	return generate_token_by_id_impl(player, card, csvid, 1, is_reserved_id(csvid));
}

void generate_tokens_by_id(int player, int card, int csvid, int howmany){
	generate_token_by_id_impl(player, card, csvid, howmany, is_reserved_id(csvid));
}

int generate_reserved_token_by_id(int player, int csvid){
	ASSERT(is_reserved_id(csvid));
	// It's only safe to use -1 for card because we're sending 1 for reserved, and therefore will be setting no_sleight=1
	return generate_token_by_id_impl(player, -1, csvid, 1, 1);
}

void copy_all_tokens(int player, int card, int type, test_definition_t *test){
	int c, marked[151] = {0};
	for (c = 0; c < active_cards_count[player]; ++c){
		if (in_play(player, c) && is_token(player, c)){
			if( (type && is_what(player, c, type)) || (test != NULL && new_make_test_in_play(player, c, -1, test)) ){
				marked[c] = 1;
			}
		}
	}

	for (c = active_cards_count[player]-1; c >-1 ; c--){
		if (marked[c]){
			copy_token(player, card, player, c);
		}
	}
}

void copy_all_tokens_both_players(int player, int card, int type, test_definition_t *test){
	CYCLE_ALL_CARDS(p, c, 	{
	                            int marked[151] = {0};
	                            for (c = 0; c < active_cards_count[p]; ++c){
		                             if (in_play(p, c) && is_token(p, c)){
			                             if( (type && is_what(p, c, type)) || (test != NULL && new_make_test_in_play(p, c, -1, test)) ){
				                              marked[c] = 1;
			                             }
		                             }
	                             }

	                              for (c = active_cards_count[p]-1; c >-1 ; c--){
		                               if (marked[c]){
			                               copy_token(p, c, p, c);
		                               }
	                              }
	                          }
                     );
}

static int from_subtype_to_token_id(int subtype){
	switch( subtype ){
			case	SUBTYPE_ADVISOR: return 0;
			case	SUBTYPE_ALLY: return 0;
			case	SUBTYPE_ANGEL: return CARD_ID_ANGEL;
			case	SUBTYPE_ANTEATER: return 0;
			case	SUBTYPE_ANTELOPE: return 0;
			case	SUBTYPE_APE: return CARD_ID_APE;
			case	SUBTYPE_ARCHER: return 0;
			case	SUBTYPE_ARCHON: return 0;
			case	SUBTYPE_ARTIFICER: return 0;
			case	SUBTYPE_ASSASSIN: return CARD_ID_ASSASSIN;
			case	SUBTYPE_ASSEMBLY_WORKER: return 0;
			case	SUBTYPE_ATOG: return 0;
			case	SUBTYPE_AUROCHS: return 0;
			case	SUBTYPE_AVATAR: return CARD_ID_AVATAR;
			case	SUBTYPE_BADGER: return 0;
			case	SUBTYPE_BARBARIAN: return 0;
			case	SUBTYPE_BASILISK: return 0;
			case	SUBTYPE_BAT: return CARD_ID_BAT;
			case	SUBTYPE_BEAR: return CARD_ID_BEAR;
			case	SUBTYPE_BEAST: return CARD_ID_BEAST;
			case	SUBTYPE_BEEBLE: return 0;
			case	SUBTYPE_BERSERKER: return 0;
			case	SUBTYPE_BIRD: return CARD_ID_BIRD;
			case	SUBTYPE_BLINKMOTH: return 0;
			case	SUBTYPE_BOAR: return CARD_ID_BOAR;
			case	SUBTYPE_BRINGER: return 0;
			case	SUBTYPE_BRUSHWAGG: return 0;
			case	SUBTYPE_CAMARID: return CARD_ID_CAMARID;
			case	SUBTYPE_CAMEL: return 0;
			case	SUBTYPE_CARIBOU: return CARD_ID_CARIBOU;
			case	SUBTYPE_CARRIER: return 0;
			case	SUBTYPE_CAT: return CARD_ID_CAT;
			case	SUBTYPE_CENTAUR: return CARD_ID_CENTAUR;
			case	SUBTYPE_CEPHALID: return 0;
			case	SUBTYPE_CHIMERA: return 0;
			case	SUBTYPE_CITIZEN: return CARD_ID_CITIZEN;
			case	SUBTYPE_CLERIC: return CARD_ID_CLERIC;
			case	SUBTYPE_COCKATRICE: return 0;
			case	SUBTYPE_CONSTRUCT: return CARD_ID_CONSTRUCT;
			case	SUBTYPE_COWARD: return 0;
			case	SUBTYPE_CRAB: return 0;
			case	SUBTYPE_CROCODILE: return 0;
			case	SUBTYPE_CYCLOPS: return 0;
			case	SUBTYPE_DAUTHI: return 0;
			case	SUBTYPE_DEMON: return CARD_ID_DEMON;
			case	SUBTYPE_DESERTER: return CARD_ID_DESERTER;
			case	SUBTYPE_DEVIL: return CARD_ID_DEVIL;
			case	SUBTYPE_DJINN: return 0;
			case	SUBTYPE_DRAGON: return CARD_ID_DRAGON;
			case	SUBTYPE_DRAKE: return CARD_ID_DRAKE;
			case	SUBTYPE_DREADNOUGHT: return 0;
			case	SUBTYPE_DRONE: return 0;
			case	SUBTYPE_DRUID: return 0;
			case	SUBTYPE_DRYAD: return 0;
			case	SUBTYPE_DWARF: return 0;
			case	SUBTYPE_EFREET: return 0;
			case	SUBTYPE_ELDER: return 0;
			case	SUBTYPE_ELDRAZI: return CARD_ID_ELDRAZI;
			case	SUBTYPE_ELEMENTAL: return CARD_ID_ELEMENTAL;
			case	SUBTYPE_ELEPHANT: return CARD_ID_ELEPHANT;
			case	SUBTYPE_ELF: return 0;
			case	SUBTYPE_ELK: return 0;
			case	SUBTYPE_EYE: return 0;
			case	SUBTYPE_FAERIE: return CARD_ID_FAERIE;
			case	SUBTYPE_FERRET: return 0;
			case	SUBTYPE_FISH: return CARD_ID_FISH;
			case	SUBTYPE_FLAGBEARER: return 0;
			case	SUBTYPE_FOX: return 0;
			case	SUBTYPE_FROG: return 0;
			case	SUBTYPE_FUNGUS: return 0;
			case	SUBTYPE_GARGOYLE: return CARD_ID_GARGOYLE;
			case	SUBTYPE_GERM: return CARD_ID_PHYREXIAN_GERM;
			case	SUBTYPE_GIANT: return CARD_ID_GIANT;
			case	SUBTYPE_GNOME: return CARD_ID_GNOME;
			case	SUBTYPE_GOAT: return CARD_ID_GOAT;
			case	SUBTYPE_GOBLIN: return CARD_ID_GOBLIN;
			case	SUBTYPE_GOD: return 0;
			case	SUBTYPE_GOLEM: return CARD_ID_GOLEM;
			case	SUBTYPE_GORGON: return 0;
			case	SUBTYPE_GRAVEBORN: return CARD_ID_GRAVEBORN;
			case	SUBTYPE_GREMLIN: return 0;
			case	SUBTYPE_GRIFFIN: return CARD_ID_GRIFFIN;
			case	SUBTYPE_HAG: return 0;
			case	SUBTYPE_HARPY: return CARD_ID_HARPY;
			case	SUBTYPE_HEAD: return 0;
			case	SUBTYPE_HELLION: return CARD_ID_HELLION;
			case	SUBTYPE_HIPPO: return CARD_ID_HIPPO;
			case	SUBTYPE_HIPPOGRIFF: return 0;
			case	SUBTYPE_HOMARID: return 0;
			case	SUBTYPE_HOMUNCULUS: return CARD_ID_HOMUNCULUS;
			case	SUBTYPE_HORROR: return CARD_ID_HORROR;
			case	SUBTYPE_HORSE: return 0;
			case	SUBTYPE_DOG: return CARD_ID_DOG;
			case	SUBTYPE_HUMAN: return CARD_ID_HUMAN;
			case	SUBTYPE_HYDRA: return CARD_ID_HYDRA;
			case	SUBTYPE_HYENA: return 0;
			case	SUBTYPE_ILLUSION: return CARD_ID_ILLUSION_TOKEN;
			case	SUBTYPE_IMP: return 0;
			case	SUBTYPE_INCARNATION: return 0;
			case	SUBTYPE_INSECT: return CARD_ID_INSECT;
			case	SUBTYPE_JELLYFISH: return 0;
			case	SUBTYPE_JUGGERNAUT: return 0;
			case	SUBTYPE_KAVU: return CARD_ID_KAVU;
			case	SUBTYPE_KIRIN: return 0;
			case	SUBTYPE_KITHKIN: return 0;
			case	SUBTYPE_KNIGHT: return CARD_ID_KNIGHT;
			case	SUBTYPE_KOBOLD: return 0;
			case	SUBTYPE_KOR: return 0;
			case	SUBTYPE_KRAKEN: return CARD_ID_KRAKEN;
			case	SUBTYPE_LAMIA: return 0;
			case	SUBTYPE_LAMMASU: return 0;
			case	SUBTYPE_LEECH: return 0;
			case	SUBTYPE_LEVIATHAN: return 0;
			case	SUBTYPE_LHURGOYF: return 0;
			case	SUBTYPE_LICID: return 0;
			case	SUBTYPE_LIZARD: return CARD_ID_LIZARD;
			case	SUBTYPE_MANTICORE: return 0;
			case	SUBTYPE_MASTICORE: return 0;
			case	SUBTYPE_MERCENARY: return 0;
			case	SUBTYPE_MERFOLK: return CARD_ID_MERFOLK;
			case	SUBTYPE_METATHRAN: return 0;
			case	SUBTYPE_MINION: return CARD_ID_MINION;
			case	SUBTYPE_MINOTAUR: return CARD_ID_MINOTAUR;
			case	SUBTYPE_MOLE: return 0;
			case	SUBTYPE_MONGER: return 0;
			case	SUBTYPE_MONGOOSE: return 0;
			case	SUBTYPE_MONK: return CARD_ID_MONK;
			case	SUBTYPE_MOONFOLK: return 0;
			case	SUBTYPE_MUTANT: return 0;
			case	SUBTYPE_MYR: return CARD_ID_MYR;
			case	SUBTYPE_MYSTIC: return 0;
			case	SUBTYPE_NAGA: return 0;
			case	SUBTYPE_NAUTILUS: return 0;
			case	SUBTYPE_NEPHILIM: return 0;
			case	SUBTYPE_NIGHTMARE: return 0;
			case	SUBTYPE_NIGHTSTALKER: return 0;
			case	SUBTYPE_NINJA: return 0;
			case	SUBTYPE_NOGGLE: return 0;
			case	SUBTYPE_NOMAD: return 0;
			case	SUBTYPE_NYMPH: return 0;
			case	SUBTYPE_OCTOPUS: return CARD_ID_OCTOPUS;
			case	SUBTYPE_OGRE: return CARD_ID_OGRE;
			case	SUBTYPE_OOZE: return CARD_ID_OOZE;
			case	SUBTYPE_ORB: return CARD_ID_ORB;
			case	SUBTYPE_ORC: return 0;
			case	SUBTYPE_ORGG: return 0;
			case	SUBTYPE_OUPHE: return 0;
			case	SUBTYPE_OX: return 0;
			case	SUBTYPE_OYSTER: return 0;
			case	SUBTYPE_PEGASUS: return CARD_ID_PEGASUS;
			case	SUBTYPE_PENTAVITE: return CARD_ID_PENTAVITE;
			case	SUBTYPE_PEST: return CARD_ID_PEST;
			case	SUBTYPE_PHELDDAGRIF: return 0;
			case	SUBTYPE_PHOENIX: return 0;
			case	SUBTYPE_PINCHER: return CARD_ID_PINCHER;
			case	SUBTYPE_PIRATE: return 0;
			case	SUBTYPE_PLANT: return CARD_ID_PLANT;
			case	SUBTYPE_PRAETOR: return 0;
			case	SUBTYPE_PRISM: return CARD_ID_PRISM;
			case	SUBTYPE_PROCESSOR: return 0;
			case	SUBTYPE_RABBIT: return 0;
			case	SUBTYPE_RAT: return CARD_ID_RAT;
			case	SUBTYPE_REBEL: return 0;
			case	SUBTYPE_REFLECTION: return CARD_ID_REFLECTION;
			case	SUBTYPE_REVELER: return 0;
			case	SUBTYPE_RHINO: return CARD_ID_RHINO;
			case	SUBTYPE_RIGGER: return 0;
			case	SUBTYPE_ROGUE: return 0;
			case	SUBTYPE_SABLE: return 0;
			case	SUBTYPE_SALAMANDER: return 0;
			case	SUBTYPE_SAMURAI: return 0;
			case	SUBTYPE_SAND: return 0;
			case	SUBTYPE_SAPROLING: return CARD_ID_SAPROLING;
			case	SUBTYPE_SATYR: return CARD_ID_SATYR;
			case	SUBTYPE_SCARECROW: return 0;
			case	SUBTYPE_SCION: return 0;
			case	SUBTYPE_SCORPION: return 0;
			case	SUBTYPE_SCOUT: return 0;
			case	SUBTYPE_SERF: return CARD_ID_SERF;
			case	SUBTYPE_SERPENT: return 0;
			case	SUBTYPE_SHADE: return 0;
			case	SUBTYPE_SHAMAN: return 0;
			case	SUBTYPE_SHAPESHIFTER: return CARD_ID_SHAPESHIFTER_TOKEN;
			case	SUBTYPE_SHEEP: return CARD_ID_SHEEP;
			case	SUBTYPE_SIREN: return 0;
			case	SUBTYPE_SKELETON: return CARD_ID_SKELETON;
			case	SUBTYPE_SLITH: return 0;
			case	SUBTYPE_SLIVER: return CARD_ID_SLIVER;
			case	SUBTYPE_SLUG: return 0;
			case	SUBTYPE_SNAKE: return CARD_ID_SNAKE;
			case	SUBTYPE_SOLDIER: return CARD_ID_SOLDIER;
			case	SUBTYPE_SOLTARI: return 0;
			case	SUBTYPE_SPAWN: return CARD_ID_SPAWN;
			case	SUBTYPE_SPECTER: return 0;
			case	SUBTYPE_SPELLSHAPER: return 0;
			case	SUBTYPE_SPHINX: return CARD_ID_SPHINX;
			case	SUBTYPE_SPIDER: return CARD_ID_SPIDER;
			case	SUBTYPE_SPIKE: return CARD_ID_SPIKE;
			case	SUBTYPE_SPIRIT: return CARD_ID_SPIRIT;
			case	SUBTYPE_SPLINTER: return CARD_ID_SPLINTER_TOKEN;
			case	SUBTYPE_SPONGE: return 0;
			case	SUBTYPE_SQUID: return CARD_ID_SQUID;
			case	SUBTYPE_SQUIRREL: return CARD_ID_SQUIRREL;
			case	SUBTYPE_STARFISH: return CARD_ID_STARFISH;
			case	SUBTYPE_SURRAKAR: return CARD_ID_SURVIVOR;
			case	SUBTYPE_SURVIVOR: return 0;
			case	SUBTYPE_TETRAVITE: return 0;
			case	SUBTYPE_THALAKOS: return 0;
			case	SUBTYPE_THOPTER: return CARD_ID_THOPTER;
			case	SUBTYPE_THRULL: return CARD_ID_THRULL;
			case	SUBTYPE_TREEFOLK: return CARD_ID_TREEFOLK;
			case	SUBTYPE_TRISKELAVITE: return CARD_ID_TRISKELAVITE;
			case	SUBTYPE_TROLL: return 0;
			case	SUBTYPE_TURTLE: return 0;
			case	SUBTYPE_UNICORN: return 0;
			case	SUBTYPE_VAMPIRE: return CARD_ID_VAMPIRE;
			case	SUBTYPE_VEDALKEN: return 0;
			case	SUBTYPE_VIASHINO: return 0;
			case	SUBTYPE_VOLVER: return 0;
			case	SUBTYPE_WALL: return 0;
			case	SUBTYPE_WARRIOR: return CARD_ID_WARRIOR;
			case	SUBTYPE_WEIRD: return CARD_ID_WEIRD;
			case	SUBTYPE_WEREWOLF: return 0;
			case	SUBTYPE_WHALE: return CARD_ID_WHALE;
			case	SUBTYPE_WIZARD: return 0;
			case	SUBTYPE_WOLF: return CARD_ID_WOLF;
			case	SUBTYPE_WOLVERINE: return 0;
			case	SUBTYPE_WOMBAT: return 0;
			case	SUBTYPE_WORM: return CARD_ID_WORM;
			case	SUBTYPE_WRAITH: return 0;
			case	SUBTYPE_WURM: return 0;
			case	SUBTYPE_YETI: return 0;
			case	SUBTYPE_ZOMBIE: return CARD_ID_ZOMBIE;
			case	SUBTYPE_ZUBERA: return 0;
			default: return 0;
	}
}

static void store_selected_subtype(token_generation_t* token, int beast, int unused)
{
	get_card_instance(token->t_player, beast)->targets[1].card = token->action_argument;
}

static int legacy_negate_static_abilities(int player, int card, event_t event){
	card_instance_t *instance = get_card_instance(player, card);

	if (event == EVENT_ABILITIES){
		if (affect_me(instance->damage_target_player, instance->damage_target_card)){
			event_result &= ~KEYWORD_FLYING; //I'm pretty sure this is the only ability native to tokens in csv
		}
	}

	if( event == EVENT_CHANGE_TYPE && affect_me(player, card) )
		instance->regen_status |= KEYWORD_RECALC_ALL;

	return 0;
}

void generate_custom_token_from_subtype(int player, int card, int subtype, int color, int pow, int tou, int amount){
	// See Riptide Replicator and Volrath's Laboratory

	int csvid = from_subtype_to_token_id(subtype);
	token_generation_t token;

	if( csvid ){
		default_token_definition(player, card, csvid, &token);
		if( cards_data[get_internal_card_id_from_csv_id(csvid)].static_ability ){
			token.legacy = 1;
			token.special_code_for_legacy = legacy_negate_static_abilities;
		}
	}
	else{
		default_token_definition(player, card, CARD_ID_RIPTIDE_REPLICATOR_TOKEN, &token);
	}
	token.qty = amount;
	if( ! csvid ){
		token.action = TOKEN_ACTION_ADD_SUBTYPE;
		token.special_code_on_generation = &store_selected_subtype;
		token.action_argument = subtype;
	}
	token.color_forced = color;
	token.no_sleight = 1;
	token.pow = pow;
	token.tou = tou;
	generate_token(&token);
}

#undef NUMBER_OF_DYNAMIC_CARD_TYPES
#undef MAX_CARD_INSTANCE
