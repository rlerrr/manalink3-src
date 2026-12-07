#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../defs.h"
#include "utils.h"

#define CC_COLORED	0
#define CC_COLORLESS	1
#define CC_2		2

card_ptr_t* cards_ptr = NULL;
int available_slots = 0;
char* card_coded = NULL;

card_ptr_t** set_card_ptr = NULL;	// set of card_ptr_t* with non-empty full_name, sorted by full_name
int num_set_card_ptr = 0;

int
qsort_compare_cp_fullname(const void* lhs, const void* rhs)
{
  return strcmp((*(card_ptr_t* const *)lhs)->full_name, (*(card_ptr_t* const *)rhs)->full_name);
}

void
read_cards_dat(void)
{
#define CARDSDAT cardsdat, "Cards.dat"
  FILE *cardsdat;
  my_fopen(&CARDSDAT, "rb");

  my_fread(&available_slots, 4, CARDSDAT);
  if (available_slots >= MAXCARDS)
    fatal("Cards.dat reports %d cards; maximum is %d", available_slots, MAXCARDS - 1);

  int record_size;
  my_fread(&record_size, 4, CARDSDAT);

  cards_ptr = my_malloc(sizeof(card_ptr_t) * available_slots, "cards_ptr");
  my_fread(cards_ptr, sizeof(card_ptr_t) * available_slots, CARDSDAT);

  char* base_txt = my_malloc(record_size, "base_txt");
  my_fread(base_txt, record_size, CARDSDAT);
  int txt_offset = (int)base_txt;

  my_fread(&record_size, 4, CARDSDAT);
  card_coded = my_malloc0(MAX(record_size, MAXCARDS/8), "card_coded");
  my_fread(card_coded, record_size, CARDSDAT);

  // cards_txt follows, but we don't care about it

  my_fclose(CARDSDAT);
#undef CARDSDAT

  set_card_ptr = my_malloc(sizeof(card_ptr_t*) * available_slots, "set_card_ptr");
  num_set_card_ptr = 0;

  for (int csvid = 0; csvid < available_slots; ++csvid)
    {
      if (cards_ptr[csvid].id != (unsigned)csvid)
	fatal("cards_ptr[%d].id == %d, expected %d", csvid, cards_ptr[csvid].id, csvid);

      cards_ptr[csvid].full_name += txt_offset;
      cards_ptr[csvid].name += txt_offset;
      cards_ptr[csvid].type_text += txt_offset;
      cards_ptr[csvid].mana_cost_text += txt_offset;
      cards_ptr[csvid].rules_text += txt_offset;
      cards_ptr[csvid].flavor_text += txt_offset;

      // hijack this to indicate the number of times we've referred to this card_ptr_t
      cards_ptr[csvid].num_pics = 0;

      if (cards_ptr[csvid].full_name
	  && cards_ptr[csvid].full_name[0] != '\0'
	  && strcmp(cards_ptr[csvid].full_name, "None")
	  && strcmp(cards_ptr[csvid].full_name, "Empty"))
	{
	  set_card_ptr[num_set_card_ptr] = &cards_ptr[csvid];
	  ++num_set_card_ptr;
	}
    }

  qsort(set_card_ptr, num_set_card_ptr, sizeof(card_ptr_t*), qsort_compare_cp_fullname);

  // sanity check there are no duplicate non-empty full names
  for (int i = 0; i < num_set_card_ptr - 1; ++i)
    if (!strcmp(set_card_ptr[i]->full_name, set_card_ptr[i + 1]->full_name))
      warning("Cards.dat has more than one card with name \"%s\"", set_card_ptr[i]->full_name);
}

void
validate_card(card_data_t* cd, card_ptr_t* cp)
{
#if 0
  /* This is closer to correct than before, but still throws up false positives for the bottoms of flip cards,
   * the backs of dfcs, the alternate forms of bestowed cards, the adventures of adventurer cards, and such.
   * There isn't an immediately-obvious way to exclude only those except by a very long whitelist. */
  if (!(card_coded[cd->id / 8] & (1 << (cd->id % 8)))
      && cp->card_type != CP_TYPE_TOKEN
      && cd->code_pointer != NULL && cd->code_pointer != (CardFunction)(0x401000)	// added
      && cd->type != TYPE_EFFECT)	// added, replacing the skip of this for any forced csvid placement
    warning("Card \"%s\" has Code Address=0x%p but is marked as CARD CODED=0 in Cards.dat",
	    cd->name, cd->code_pointer);
#endif

  int pow = cp->power;
  if (pow >= 100)
    pow = (pow % 100) | 0x4000;
  int tgh = cp->toughness;
  if (tgh >= 100)
    tgh = (tgh % 100) | 0x4000;
  if ((pow != cd->power || tgh != cd->toughness)
      // WOTC violates its own internal logic on whether to print with */* or 0/0 on these
      && cd->id != CARD_ID_PRIMAL_CLAY && cd->id != CARD_ID_PRIMAL_PLASMA && cd->id != CARD_ID_SPAWN_OF_AZAR)
    warning("\"%s\" Power/Toughness mismatch: %d/%d and %d/%d",
	    cd->name, cp->power, cp->toughness, cd->power, cd->toughness);

#if 0	// Too many true positives to count, due to Manalink fuckage.
  if (strstr(cp->mana_cost_text, "|X") && cd->cc[CC_COLORLESS] != 255)
    warning("\"%s\" has |X in cost text but Required Colorless Mana = %d", cd->name, cd->cc[CC_COLORLESS]);
#endif

  int total_colored = (int)(cp->req_white) + cp->req_blue + cp->req_black + cp->req_red + cp->req_green;
  if ((cp->req_colorless == 40 ? 255 : cp->req_colorless) != cd->cc[CC_COLORLESS]
      || total_colored != cd->cc[CC_COLORED])
    warning("\"%s\" Colorless/Color cost mismatch: %d/%d and %d/%d", cd->name,
	    cp->req_colorless, total_colored, cd->cc[CC_COLORLESS], cd->cc[CC_COLORED]);

  if (cp->card_type != CP_TYPE_TOKEN && !(cd->type & TYPE_EFFECT))
    {
      color_test_t cols_by_cc = COLOR_TEST_0;
      if (cp->req_white)
	cols_by_cc |= COLOR_TEST_WHITE;
      if (cp->req_blue)
	cols_by_cc |= COLOR_TEST_BLUE;
      if (cp->req_black)
	cols_by_cc |= COLOR_TEST_BLACK;
      if (cp->req_red)
	cols_by_cc |= COLOR_TEST_RED;
      if (cp->req_green)
	cols_by_cc |= COLOR_TEST_GREEN;

      color_test_t cols_by_cd = cd->color;
      if ((cd->type & (TYPE_ARTIFACT | TYPE_LAND)) && (cd->extra_ability & EA_MANA_SOURCE))
	switch (cd->id)
	  {
	    // Unlike devoid below, there's only a few colored artifacts that produce mana.
	    // This list is duplicated in shandalar/engine.cpp:colored_land_or_artifact_mana_producer()
	    // Lands
	    case CARD_ID_DRYAD_ARBOR:
	    case CARD_ID_JASCONIAN_ISLE:
	      // Borderposts from Alara Reborn
	    case CARD_ID_FIELDMIST_BORDERPOST:
	    case CARD_ID_FIREWILD_BORDERPOST:
	    case CARD_ID_MISTVEIN_BORDERPOST:
	    case CARD_ID_VEINFIRE_BORDERPOST:
	    case CARD_ID_WILDFIELD_BORDERPOST:
	      // Other artifacts
	    case CARD_ID_CROWDED_CRYPT:
	    case CARD_ID_CURSED_MIRROR:
	    case CARD_ID_LAVABRINK_FLOODGATES:
	    case CARD_ID_MIDNIGHT_CLOCK:
	    case CARD_ID_MOONSNARE_PROTOTYPE:
	    case CARD_ID_ORB_OF_DRAGONKIND:
	    case CARD_ID_THE_GREAT_HENGE:
	    case CARD_ID_THE_RINGHART_CREST:
	    case CARD_ID_COURIERS_BRIEFCASE:
	    case CARD_ID_GLITTERING_STOCKPILE:
	    case CARD_ID_GOLDHOUND:
	      break;

	    default:
	      cols_by_cd = COLOR_TEST_0;
	      break;
	  }

      /* Ghostfire and cards with devoid are colorless despite casting cost.  We don't have access to the
	 rules text (it's in cards_txt, which we didn't read), so whitelist them, I guess. */
      switch (cd->id)
	{
	  case CARD_ID_GHOSTFIRE:

	  case CARD_ID_ABSTRUSE_INTERFERENCE:	case CARD_ID_ADVERSE_CONDITIONS:
	  case CARD_ID_BARRAGE_TYRANT:	case CARD_ID_BEARER_OF_SILENCE:	case CARD_ID_BENTHIC_INFILTRATOR:
	  case CARD_ID_BIRTHING_HULK:	case CARD_ID_BLINDING_DRONE:	case CARD_ID_BLISTERPOD:
	  case CARD_ID_BROOD_BUTCHER:	case CARD_ID_BROOD_MONITOR:	case CARD_ID_BRUTAL_EXPULSION:
	  case CARD_ID_CALL_THE_SCIONS:	case CARD_ID_CATACOMB_SIFTER:	case CARD_ID_COMPLETE_DISREGARD:
	  case CARD_ID_CONSUMING_SINKHOLE:	case CARD_ID_CRUMBLE_TO_DUST:	case CARD_ID_CRYPTIC_CRUISER:
	  case CARD_ID_CULLING_DRONE:	case CARD_ID_CULTIVATOR_DRONE:
	  case CARD_ID_DEEPFATHOM_SKULKER:	case CARD_ID_DIMENSIONAL_INFILTRATOR:
	  case CARD_ID_DOMINATOR_DRONE:	case CARD_ID_DREAD_DEFILER:	case CARD_ID_DROWNER_OF_HOPE:
	  case CARD_ID_DUST_STALKER:
	  case CARD_ID_ELDRAZI_AGGRESSOR:	case CARD_ID_ELDRAZI_DISPLACER:
	  case CARD_ID_ELDRAZI_OBLIGATOR:	case CARD_ID_ELDRAZI_SKYSPAWNER:
	  case CARD_ID_ESSENCE_DEPLETER:	case CARD_ID_EYELESS_WATCHER:
	  case CARD_ID_FATHOM_FEEDER:	case CARD_ID_FLAYER_DRONE:	case CARD_ID_FLAYING_TENDRILS:
	  case CARD_ID_FORERUNNER_OF_SLAUGHTER:	case CARD_ID_FROM_BEYOND:
	  case CARD_ID_GRAVE_BIRTHING:	case CARD_ID_GRAVITY_NEGATOR:	case CARD_ID_GRIP_OF_DESOLATION:
	  case CARD_ID_HAVOC_SOWER:	case CARD_ID_HERALD_OF_KOZILEK:	case CARD_ID_HORRIBLY_AWRY:
	  case CARD_ID_IMMOBILIZER_ELDRAZI:	case CARD_ID_INCUBATOR_DRONE:
	  case CARD_ID_INVERTER_OF_TRUTH:
	  case CARD_ID_KOZILEKS_RETURN:	case CARD_ID_KOZILEKS_SENTINEL:	case CARD_ID_KOZILEKS_SHRIEKER:
	  case CARD_ID_KOZILEKS_TRANSLATOR:
	  case CARD_ID_MAW_OF_KOZILEK:	case CARD_ID_MINDMELTER:	case CARD_ID_MIND_RAKER:
	  case CARD_ID_MIST_INTRUDER:	case CARD_ID_MOLTEN_NURSERY:	case CARD_ID_MURK_STRIDER:
	  case CARD_ID_NETTLE_DRONE:
	  case CARD_ID_OBLIVION_STRIKE:	case CARD_ID_ORACLE_OF_DUST:
	  case CARD_ID_PROCESSOR_ASSAULT:	case CARD_ID_PROPHET_OF_DISTORTION:
	  case CARD_ID_REALITY_HEMORRHAGE:	case CARD_ID_REAVER_DRONE:	case CARD_ID_RUINATION_GUIDE:
	  case CARD_ID_RUIN_IN_THEIR_WAKE:
	  case CARD_ID_SALVAGE_DRONE:	case CARD_ID_SCION_SUMMONER:	case CARD_ID_SERPENTINE_SPIKE:
	  case CARD_ID_SIFTER_OF_SKULLS:	case CARD_ID_SILENT_SKIMMER:
	  case CARD_ID_SIRE_OF_STAGNATION:	case CARD_ID_SKITTERSKIN:	case CARD_ID_SKY_SCOURER:
	  case CARD_ID_SLAUGHTER_DRONE:	case CARD_ID_SLIP_THROUGH_SPACE:	case CARD_ID_SLUDGE_CRAWLER:
	  case CARD_ID_SMOTHERING_ABOMINATION:	case CARD_ID_SPELL_SHRIVEL:	case CARD_ID_STALKING_DRONE:
	  case CARD_ID_SWARM_SURGE:
	  case CARD_ID_THOUGHT_HARVESTER:	case CARD_ID_TIDE_DRIFTER:
	  case CARD_ID_TOUCH_OF_THE_VOID:	case CARD_ID_TRANSGRESS_THE_MIND:
	  case CARD_ID_TURN_AGAINST:
	  case CARD_ID_ULAMOGS_NULLIFIER:	case CARD_ID_ULAMOGS_RECLAIMER:
	  case CARD_ID_UNNATURAL_AGGRESSION:	case CARD_ID_UNNATURAL_ENDURANCE:
	  case CARD_ID_VESTIGE_OF_EMRAKUL:
	  case CARD_ID_VILE_AGGREGATE:	case CARD_ID_VILE_REDEEMER:	case CARD_ID_VISIONS_OF_BRUTALITY:
	  case CARD_ID_VOID_ATTENDANT:	case CARD_ID_VOID_GRAFTER:	case CARD_ID_VOID_SHATTER:
	  case CARD_ID_WASTELAND_STRANGLER:	case CARD_ID_WITNESS_THE_END:	case CARD_ID_WORLD_BREAKER:
	    cols_by_cc = COLOR_TEST_0;
	}

      if (cols_by_cc != cols_by_cd)
	{
	  if ((cols_by_cc & COLOR_TEST_WHITE) && !(cols_by_cd & COLOR_TEST_WHITE))
	    warning("\"%s\" requires white mana to cast but Color is missing it", cd->name);
	  if ((cols_by_cc & COLOR_TEST_BLUE) && !(cols_by_cd & COLOR_TEST_BLUE))
	    warning("\"%s\" requires blue mana to cast but Color is missing it", cd->name);
	  if ((cols_by_cc & COLOR_TEST_BLACK) && !(cols_by_cd & COLOR_TEST_BLACK))
	    warning("\"%s\" requires black mana to cast but Color is missing it", cd->name);
	  if ((cols_by_cc & COLOR_TEST_RED) && !(cols_by_cd & COLOR_TEST_RED))
	    warning("\"%s\" requires red mana to cast but Color is missing it", cd->name);
	  if ((cols_by_cc & COLOR_TEST_GREEN) && !(cols_by_cd & COLOR_TEST_GREEN))
	    warning("\"%s\" requires green mana to cast but Color is missing it", cd->name);

#if 0	// false positives all over the place with hybrid mana and split cards
	  if (!(cols_by_cc & COLOR_TEST_WHITE) && (cols_by_cd & COLOR_TEST_WHITE))
	    warning("\"%s\" doesn't require white mana to cast but Color has it", cd->name);
	  if (!(cols_by_cc & COLOR_TEST_BLUE) && (cols_by_cd & COLOR_TEST_BLUE))
	    warning("\"%s\" doesn't require blue mana to cast but Color has it", cd->name);
	  if (!(cols_by_cc & COLOR_TEST_BLACK) && (cols_by_cd & COLOR_TEST_BLACK))
	    warning("\"%s\" doesn't require black mana to cast but Color has it", cd->name);
	  if (!(cols_by_cc & COLOR_TEST_RED) && (cols_by_cd & COLOR_TEST_RED))
	    warning("\"%s\" doesn't require red mana to cast but Color has it", cd->name);
	  if (!(cols_by_cc & COLOR_TEST_GREEN) && (cols_by_cd & COLOR_TEST_GREEN))
	    warning("\"%s\" doesn't require green mana to cast but Color has it", cd->name);
#endif
	}
    }
}

int
main(int argc, char** argv)
{
  linenum = 0;
  read_cards_dat();

  card_data_t* cards_data = my_malloc(4 + sizeof(card_data_t) * MAXCARDS, "cards_data");

  char linebuf[8192];
  linebuf[0] = 0;
  line = linebuf;

#define CTCSV ctcsv, "ct_all.csv"
  FILE* ctcsv;
  my_fopen(&CTCSV, "rb");

  my_fgets(linebuf, 8192, CTCSV);	// skip the columns line

  card_data_t* cd;
  for (cd = cards_data;
       my_fgets(linebuf, 8192, CTCSV), linebuf[0] && linebuf[0] != '\n' && linebuf[0] != '#';
       ++cd)
    {
      const char* l = linebuf;
      const char** p = &l;

      cd->secret = 0;

      grabnumber(p);	// skip first column

      //[[[ card_data_t::name
      {
	char name[8192];
	grabstring(p, name);
	strncpy(cd->name, name, 35);	// deliberate use of strncpy() - we really do want the other bytes zeroed out
	cd->name[34] = 0;
      }
      //]]]

      //[[[ card_data_t::id
      card_ptr_t* cp;
      if (*l == '#')
	{
	  ++l;
	  int csvid = grabnumber(p);
	  cd->id = csvid;
	  if (csvid >= 0)
	    cp = &cards_ptr[cd->id];
	  else
	    {
	      cp = NULL;	// cp->id is a uint16_t, so hard to compare to < 0 later - just set cp NULL to mark it
	      cd->secret = 0xff;
	    }
	}
      else
	{
	  char name[8192];
	  grabstring(p, name);

	  card_ptr_t search_cp;
	  search_cp.full_name = name;
	  cp = &search_cp;

	  card_ptr_t** found = bsearch(&cp, set_card_ptr, num_set_card_ptr, sizeof(card_ptr_t*),
				       qsort_compare_cp_fullname);

	  if (!found)
	    fatal("No card named \"%s\" in Cards.dat", name);

	  cp = *found;
	  if (++(cp->num_pics) > 1)
	    warning("Card name \"%s\" used %d times", cp->full_name, cp->num_pics);

	  cd->id = cp->id;
	}
      //]]]

      cd->reserved2 = cp ? 0 : 0xffff;
      cd->type = grabbits(p, 8, "Type");
      cd->subtype = grabnumber(p);
      cd->color = grabbits(p, 8, "Color");
      cd->cc[CC_COLORLESS] = grabnumber(p);	// cc[1] and cc[0] are in reverse order in ct_all.csv
      cd->cc[CC_COLORED] = grabnumber(p);
      cd->cc[CC_2] = grabnumber(p);
      cd->power = grabnumber(p);
      cd->toughness = grabnumber(p);
      cd->new_field = grabbits(p, 8, "Extra Flags");
      cd->reserved3 = grabnumber(p);
      cd->code_pointer = (CardFunction)((char*)0 + grabhexnumber(p)); // the contortions we go to to silence warnings
      cd->static_ability = grabbits(p, 32, "Ability");
      cd->extra_ability = grabbits(p, 32, "Flags");
      cd->rarity = grabnumber(p);
      cd->act_phases = grabbits(p, 8, "Activate/Play phases");
      cd->expansion = grabnumber(p);
      cd->unused = 0;
      cd->creature_rating = grabnumber_maybe_nl(p, 1);
      if (cd->creature_rating < -2 || cd->creature_rating > 3)
	{
	  warning("\"%s\": Creature Rating Mod set to %d; only -2..3 are valid", cd->name, cd->creature_rating);
	  cd->creature_rating = 0;
	}

      if (*l)
	fatal("Found junk after end of line");

      if (cp)	// specifically exclude the placeholder Dummy cards with csvid forced to -1
	validate_card(cd, cp);
    }

  my_fclose(CTCSV);
  linenum = -1;
  line = NULL;

  int* end_of_cards_data_alloc = (int*)(&cards_data[MAXCARDS]);
  memset(cd, 0, (int)(&cards_data[MAXCARDS]) - (int)cd);
  *end_of_cards_data_alloc = (int)cd - (int)cards_data;

#define SEARCH_LIMIT 0x600
#define MAGICEXE magicexe, "Magic.exe"
  FILE* magicexe;
  my_fopen(&MAGICEXE, "r+b");

  char* magicexe_contents = my_malloc(SEARCH_LIMIT + 1, "magicexe_contents");
  my_fread(magicexe_contents, SEARCH_LIMIT, MAGICEXE);

  char* cards = my_memmem(magicexe_contents, SEARCH_LIMIT, ".cards", 6);
  if (!cards)
    fatal("Couldn't find address of .cards section in Magic.exe header");

  char* offset_loc = cards + 20;
  int offset = *(int*)offset_loc + 16;

  my_fseek(MAGICEXE, offset, SEEK_SET);
  my_fread(magicexe_contents, 8, MAGICEXE);
  // Expect an unknown byte, followed by "Swamp\0"
  if (memcmp(magicexe_contents + 1, "Swamp", 6))
    fatal("Expected \"?Swamp\\0\" = ?? %2x %2x %2x %2x %2x %2x, got %2x %2x %2x %2x %2x %2x %2x",
	  'S', 'w', 'a', 'm', 'p', 0,
	  magicexe_contents[0], magicexe_contents[1], magicexe_contents[2], magicexe_contents[3],
	  magicexe_contents[4], magicexe_contents[5], magicexe_contents[6]);

  my_fseek(MAGICEXE, offset, SEEK_SET);
  fput_data(MAGICEXE, cards_data, 1, 4 + sizeof(card_data_t) * MAXCARDS);
  my_fclose(MAGICEXE);

  return 0;
}
