#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../defs.h"
#include "utils.h"

void fatal(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void fatalerr(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

const char no_accents[] = ("E_,f\".||^%S<E_Z_"
			   "_''\"\".---_s>e_zY"
			   "_!cL_Y|_\"_a<--_-"
			   "_+23'u_.,1o>___?"
			   "AAAAAAECEEEEIIII"
			   "DNOOOOOxOUUUUY_S"
			   "aaaaaaeceeeeiiii"
			   "dnooooo:ouuuuy_y");

char rarities[256];
void
setup_rarities(void)
{
  int i;
  for (i = 0; i < 256; ++i)
    rarities[i] = -1;
  rarities[(int)('-')] = 0;
  rarities[(int)('C')] = 1;
  rarities[(int)('U')] = 2;
  rarities[(int)('R')] = 3;
  rarities[(int)('M')] = 4;
  rarities[(int)('L')] = 5;
  rarities[(int)('S')] = 6;
}

char* txt;
void
setup_txt(void)
{
  txt = my_malloc(16 * 1024 * 1024, "text buffer");
  txt[0] = 0;
}

int curr_txt = 0;

char*
copy_string(const char** p)
{
  int pos = curr_txt;
  const char* end = grabstring(p, &txt[pos]);
  curr_txt = end - txt + 1;
  return (char*)pos;
}

char*
copy_string_with_str(const char** p, const char** str_out)
{
  int pos = curr_txt;
  const char* end = grabstring(p, &txt[pos]);
  if (str_out)
    *str_out = &txt[pos];
  curr_txt = end - txt + 1;
  return (char*)pos;
}

char coded_table[MAXCARDS] = {0};
card_ptr_t bah[MAXCARDS] = {{0}};
char* bah3[MAXCARDS][5] = {{0}};

int
main(int argc, char** argv)
{
  setup_rarities();
  setup_txt();

#define CR "\r\n"

  char linebuf[8192];
  linebuf[0] = 0;
  line = linebuf;

#define MLCSV mlcsv, "Manalink.csv"
  FILE* mlcsv;
  my_fopen(&MLCSV, "rb");
  linenum = 0;

  my_fgets(linebuf, 8192, MLCSV);	// skip the columns line

#define CARDID cardid, "card_id.h"
  FILE* cardid;
  my_fopen(&CARDID, "wb");

  fput_str(CARDID, "#ifndef CARD_ID_H" CR "#define CARD_ID_H" CR CR "typedef enum" CR "{" CR);

#define DBINFO dbinfo, "DBinfo.dat"
  FILE* dbinfo;
  my_fopen(&DBINFO, "wb");

  fput_dword(DBINFO, 0);

#define RARITYDAT raritydat, "Rarity.dat"
  FILE* raritydat;
  my_fopen(&RARITYDAT, "wb");

  fput_dword(RARITYDAT, 0);
  fput_dword(RARITYDAT, EXPANSIONS);

  int csvid = 0;

  char rarityline[(((EXPANSIONS * 3) + 7) / 8) + 5] = {0};

  while (my_fgets(linebuf, 8192, MLCSV), linebuf[0] && linebuf[0] != '\n' && linebuf[0] != '#')
    {
      const char* l = linebuf;
      const char** p = &l;
      if (grabnumber(p) != csvid)
	fatal("csvid mismatch: expected %d", csvid);

      card_ptr_t* cp = &bah[csvid];

      const char* str_out;
      cp->full_name = copy_string_with_str(p, &str_out);

      if (strcmp(str_out, "None") && strcmp(str_out, "Empty"))
	{
	  char cid_line[160];
	  char* c = cid_line + sprintf(cid_line, "  CARD_ID_");
	  const char* s = str_out;
	  unsigned char ch;
	  while ((ch = *s++))
	    {
	      if (ch >= 0x80)
		ch = no_accents[ch - 0x80];

	      if (ch == '\'')
		continue;

	      if (ch >= 'a' && ch <= 'z')
		ch += 'A' - 'a';
	      else if (!(ch >= 'A' && ch <= 'Z')
		       && !(ch >= '0' && ch <= '9'))
		{
		  ch = '_';
		  if (c[-1] == '_')
		    continue;
		}
	      *c++ = ch;
	    }
	  *c = 0;

	  int any_underscores_reaped = 0;
	  while (c[-1] == '_')
	    {
	      *--c = 0;
	      any_underscores_reaped = 1;
	    }
	  /* Special case for UST cards Monkey- and Rhino-, which would otherwise conflict with the Monkey and Rhino
	   * tokens - if the last character in the unaltered name is -, then retain the trailing underscore. */
	  if (any_underscores_reaped
	      && str_out[strlen(str_out) - 1] == '-')
	    *c++ = '_';

	  while (c - cid_line < 40)
	    *c++ = ' ';

	  sprintf(c, "=%5d," CR, csvid);
	  fput_str(CARDID, cid_line);
	}

      int coded = grabnumber(p);
      if (coded < 0 || coded > 1)
	fatal("Bad value for CODED CARD: %d", coded);
      coded_table[csvid] = coded;

      cp->id = csvid;
      cp->name = copy_string(p);
      cp->mana_cost_text = copy_string(p);
      cp->expansion = grabhexnumber(p);
      cp->color = grabnumber(p);
      cp->card_type = grabnumber(p);
      cp->rarity = grabnumber(p);
      cp->req_colorless = grabnumber(p);
      cp->req_black = grabnumber(p);
      cp->req_blue = grabnumber(p);
      cp->req_green = grabnumber(p);
      cp->req_red = grabnumber(p);
      cp->req_white = grabnumber(p);
      cp->num_pics = grabnumber(p);
      cp->expansion_rarity = grabhexnumber(p);
      cp->power = grabnumber(p);
      cp->toughness = grabnumber(p);
      cp->sleight_color = grabnumber(p);
      cp->sleight_color = 0;	/* bug-for-bug compatibility with csv2dat.exe - it's overwritten later in the
				 * ai_dependencies assignment */
      cp->hack_colors = grabnumber(p);
      cp->currently_zero_for_all_cards = 0;
      cp->enchant_type = 0;
      cp->hack_mode = grabnumber(p);

      int enchant_type_own = grabnumber(p);
      int enchant_type_opp = grabnumber(p);
      cp->enchant_type = enchant_type_own | (enchant_type_opp << 4);

      int i;
      for (i = 0; i < 7; ++i)
	cp->types[i] = grabhexnumber(p);

      cp->subtype1 = grabnumber(p);
      cp->subtype2 = grabnumber(p);
      cp->mana_source_colors = grabnumber(p);
      cp->type_text = copy_string(p);
      cp->rules_text = copy_string(p);
      cp->flavor_text = copy_string(p);

      for (i = 0; i < 5; ++i)	// Damage Text, Effect Title Text, Effect Text, Legacy Title Text, Legacy Text
	bah3[csvid][i] = copy_string(p);

      cp->ai_modifiers1 = grabtriads(p, 10, "ai_modifiers1");
      cp->ai_modifiers2 = grabtriads(p, 10, "ai_modifiers2");
      cp->ai_inc_power = grabnumber(p);
      cp->ai_inc_toughness = grabnumber(p);
      cp->ai_power = grabnumber(p);
      cp->ai_toughness = grabnumber(p);
      cp->ai_base_value = grabnumber(p);
      cp->ai_dependencies = grabtriads(p, 3, "ai_dependencies");
      cp->ai_against_color = grabtaystes(p, 5, "ai_against_color");
      cp->ai_for_color = grabtaystes(p, 5, "ai_for_color");
      cp->ai_counts_as_color = grabtaystes(p, 5, "ai_counts_as_color");
      cp->ai_against_land = grabtaystes(p, 5, "ai_against_land");
      cp->ai_for_land = grabtaystes(p, 5, "ai_for_land");
      cp->ai_counts_as_land = grabtaystes(p, 5, "ai_counts_as_land");
      cp->ai_abilities = grabtriads(p, 6, "ai_abilities");
      cp->inflatable = grabnumber(p);

      char dbline[16];
      int n = grabnumber(p);	// DB Card Type 2
      memcpy(dbline, &n, 4);
      n = grabnumber(p);	// Num of DB Abilities
      memcpy(&dbline[4], &n, 4);
      for (i = 0; i < 8; ++i)
	dbline[8 + i] = grabnumber(p);	// DBA1..DBA8
      fput_data(DBINFO, dbline, 1, 16);

      cp->flags = grabhexnumber(p);

      int bits = 0;
      int offset = 0;

      char* r = rarityline;
      for (i = EXPANSIONS; i > 0; --i)
	{
	  int rarity = rarities[(int)(*l++)];
	  if (rarity < 0)
	    fatal("Unknown rarity \"%c\"", l[-1]);
	  rarity <<= offset;
	  bits |= rarity;
	  offset += 3;
	  if (offset >= 8)
	    {
	      *r++ = (unsigned char)(bits & 0xff);
	      bits >>= 8;
	      offset -= 8;
	    }
	  if (i != 1)
	    {
	      char ch = *l++;
	      if (ch != ';')
		fatal("Expected ';' after rarity, got '%c'", ch);
	    }
	}
      *r++ = (unsigned char)(bits & 0xff);
      if (*l && *l != '\n' && *l != '\r')
	fatal("Excess characters after last rarity: \"%s\"", l);

      int proper_len = ((EXPANSIONS * 3) + 7) / 8;
      while (r - rarityline < proper_len)
	*r++ = 0;
      if (r - rarityline > proper_len)
	fatal("rarityline should be %d bytes, was %d", r - rarityline, proper_len);

      fput_data(RARITYDAT, rarityline, 1, proper_len);

      ++csvid;
    }

  my_fclose(MLCSV);
  linenum = -1;
  line = NULL;

  int lenn = csvid;

  my_fseek(DBINFO, 0, SEEK_SET);
  fput_dword(DBINFO, lenn);
  my_fclose(DBINFO);

  my_fseek(RARITYDAT, 0, SEEK_SET);
  fput_dword(RARITYDAT, lenn);
  my_fclose(RARITYDAT);

  csvid = 0;
  char coded_table2[(MAXCARDS + 7) / 8];
  int coded_table2_len = (lenn + 7) / 8;
  char* ct2 = coded_table2;
  int bytes;
  for (bytes = coded_table2_len; bytes > 0; --bytes)
    {
      csvid += 8;
      int bits = 0;
      int i;
      for (i = 0; i < 8; ++i)
	{
	  bits <<= 1;
	  bits |= coded_table[--csvid];
	}

      *ct2++ = bits;
      csvid += 8;
    }

#define CARDSDAT cardsdat, "Cards.dat"
  FILE* cardsdat;
  my_fopen(&CARDSDAT, "wb");

  fput_dword(CARDSDAT, lenn);
  fput_dword(CARDSDAT, curr_txt);

  fput_data(CARDSDAT, bah, sizeof(card_ptr_t), lenn);
  fput_data(CARDSDAT, txt, 1, curr_txt);

  fput_dword(CARDSDAT, coded_table2_len);
  fput_data(CARDSDAT, coded_table2, 1, coded_table2_len);

  fput_data(CARDSDAT, bah3, 5 * sizeof(int), lenn);
  my_fclose(CARDSDAT);

  my_fseek(CARDID, -3, SEEK_CUR);
  fput_str(CARDID, CR "} card_id_t;" CR CR "#endif" CR);
  my_fclose(CARDID);

  return 0;
}
