// -*- tab-width:4; c-basic-offset:2; -*-
// Drawcardlib: display card and mana cost graphics.
// drawmanatext.c: parse rules text; draw mana cost graphics

#include "drawcardlib.h"

#define MANA_SYMBOLS 65
#define REDUNDANT_MANA_SYMBOLS 20	// 10 reversed hybrid, 10 reversed phyrexian hybrid
static signed char mana_tags[(MANA_SYMBOLS + REDUNDANT_MANA_SYMBOLS) * 4 + 4] =
{
  // 3 letter tags must be checked before double
#define MANA_TAG_PHYREXIAN_HYBRID_MAX -48
  -48, 'P', 'W', 'U', -48, 'P', 'U', 'W',
  -49, 'P', 'W', 'B', -49, 'P', 'B', 'W',
  -50, 'P', 'U', 'B', -50, 'P', 'B', 'U',
  -51, 'P', 'U', 'R', -51, 'P', 'R', 'U',
  -52, 'P', 'B', 'R', -52, 'P', 'R', 'B',
  -53, 'P', 'B', 'G', -53, 'P', 'G', 'B',
  -54, 'P', 'R', 'G', -54, 'P', 'G', 'R',
  -55, 'P', 'R', 'W', -55, 'P', 'W', 'R',
  -56, 'P', 'G', 'W', -56, 'P', 'W', 'G',
  -57, 'P', 'G', 'U', -57, 'P', 'U', 'G',
#define MANA_TAG_PHYREXIAN_HYBRID_MIN -57

  // 2 letter tags must be checked before single
#define MANA_TAG_HYBRID_MAX -38
  -38, 'W', 'U', 0,   -38, 'U', 'W', 0,
  -39, 'W', 'B', 0,   -39, 'B', 'W', 0,
  -40, 'U', 'B', 0,   -40, 'B', 'U', 0,
  -41, 'U', 'R', 0,   -41, 'R', 'U', 0,
  -42, 'B', 'R', 0,   -42, 'R', 'B', 0,
  -43, 'B', 'G', 0,   -43, 'G', 'B', 0,
  -44, 'R', 'G', 0,   -44, 'G', 'R', 0,
  -45, 'R', 'W', 0,   -45, 'W', 'R', 0,
  -46, 'G', 'W', 0,   -46, 'W', 'G', 0,
  -47, 'G', 'U', 0,   -47, 'U', 'G', 0,
#define MANA_TAG_HYBRID_MIN -47

#define MANA_TAG_TWO_NUMBER_MAX -12
  -12, '1', '0', 0,
  -13, '1', '1', 0,
  -14, '1', '2', 0,
  -15, '1', '3', 0,
  -16, '1', '4', 0,
  -17, '1', '5', 0,
  -18, '1', '6', 0,
  -19, '1', '7', 0,
  -20, '1', '8', 0,
  -21, '1', '9', 0,
  -22, '2', '0', 0,
#define MANA_TAG_TWO_NUMBER_MIN -22

#define MANA_TAG_MONO_HYBRID_MAX -58
  -58, '2', 'B', 0,
  -59, '2', 'U', 0,
  -60, '2', 'G', 0,
  -61, '2', 'R', 0,
  -62, '2', 'W', 0,
#define MANA_TAG_MONO_HYBRID_MIN -62

#define MANA_TAG_PHYREXIAN_MAX -25
  -25, 'P', 'B', 0,
  -26, 'P', 'U', 0,
  -27, 'P', 'G', 0,
  -28, 'P', 'R', 0,
  -29, 'P', 'W', 0,
#define MANA_TAG_PHYREXIAN_MIN -29

#define MANA_TAG_X -1
   -1, 'X', 0,   0,

#define MANA_TAG_ONE_NUMBER_MAX -2
   -2, '0', 0,   0,
   -3, '1', 0,   0,
   -4, '2', 0,   0,
   -5, '3', 0,   0,
   -6, '4', 0,   0,
   -7, '5', 0,   0,
   -8, '6', 0,   0,
   -9, '7', 0,   0,
  -10, '8', 0,   0,
  -11, '9', 0,   0,
#define MANA_TAG_ONE_NUMBER_MIN -11

#define MANA_TAG_SNOW -23
  -23, 'I', 0,   0,

#define MANA_TAG_CHAOS -24
  -24, 'A', 0,   0,

#define MANA_TAG_COLORLESS -30
  -30, 'C', 0,   0,

#define MANA_TAG_COLOR_MAX -31
  -31, 'B', 0,   0,
  -32, 'U', 0,   0,
  -33, 'G', 0,   0,
  -34, 'R', 0,   0,
  -35, 'W', 0,   0,
#define MANA_TAG_COLOR_MIN -35

#define MANA_TAG_TAP -36
  -36, 'T', 0,   0,

#define MANA_TAG_UNTAP -37
  -37, 'Q', 0,   0,

#define MANA_TAG_OR -63
  -63, '/', 0,   0,

#define MANA_TAG_ENERGY -64
  -64, 'E', 0,   0,

#define MANA_TAG_PLANESWALKER -65
  -65, 'L', 0,   0,

  0, 0, 0, 0
};

CountColors mana_tag_to_count_colors[255] = { 0 };
char is_rescale[255] = {0};

#define RESCALE(v, scale) ((int64_t)v * scale / 100)
#define IS_RESCALE(tag)	(is_rescale[((uint8_t)tag)])

void
init_mana_tags(void)
{
  CountColors single_mana[256] = { 0 };
  single_mana[(uint8_t)'B'] = COUNT_COLOR_BLACK;
  single_mana[(uint8_t)'U'] = COUNT_COLOR_BLUE;
  single_mana[(uint8_t)'G'] = COUNT_COLOR_GREEN;
  single_mana[(uint8_t)'R'] = COUNT_COLOR_RED;
  single_mana[(uint8_t)'W'] = COUNT_COLOR_WHITE;

  int i;
  for (i = 0; mana_tags[i]; i += 4)
	switch (mana_tags[i])
	  {
		case MANA_TAG_COLOR_MIN ... MANA_TAG_COLOR_MAX:
		  mana_tag_to_count_colors[(uint8_t)mana_tags[i]] = single_mana[(uint8_t)mana_tags[i + 1]] | COUNT_COLOR_MONO;
		  break;

		case MANA_TAG_MONO_HYBRID_MIN ... MANA_TAG_MONO_HYBRID_MAX:
		case MANA_TAG_PHYREXIAN_MIN ... MANA_TAG_PHYREXIAN_MAX:
		  mana_tag_to_count_colors[(uint8_t)mana_tags[i]] = single_mana[(uint8_t)mana_tags[i + 2]] | COUNT_COLOR_MONO;
		  is_rescale[(uint8_t)mana_tags[i]] = 1;
		  break;

		case MANA_TAG_HYBRID_MIN ... MANA_TAG_HYBRID_MAX:
		  mana_tag_to_count_colors[(uint8_t)mana_tags[i]] = (single_mana[(uint8_t)mana_tags[i + 1]]
															 | single_mana[(uint8_t)mana_tags[i + 2]]
															 | COUNT_COLOR_HYBRID);
		  is_rescale[(uint8_t)mana_tags[i]] = 1;
		  break;

		case MANA_TAG_PHYREXIAN_HYBRID_MIN ... MANA_TAG_PHYREXIAN_HYBRID_MAX:
		  mana_tag_to_count_colors[(uint8_t)mana_tags[i]] = (single_mana[(uint8_t)mana_tags[i + 2]]
															 | single_mana[(uint8_t)mana_tags[i + 3]]
															 | COUNT_COLOR_HYBRID);
		  is_rescale[(uint8_t)mana_tags[i]] = 1;
		  break;
	  }
}

int
draw_mana_symbol(HDC hdc, char c, int x, int y, int wid, int hgt, int rescale_phyrexian, Config* cfg_for_phy_rescale)
{
  if (rescale_phyrexian && IS_RESCALE(c))
	{
	  if (!cfg_for_phy_rescale)
		cfg_for_phy_rescale = &configs[CFG_BASE];

	  int new_wid = RESCALE(wid, cfg_for_phy_rescale->hybrid_size);
	  int new_hgt = RESCALE(hgt, cfg_for_phy_rescale->hybrid_size);
	  x -= (new_wid - wid);
	  y -= (new_hgt - hgt) / 2;
	  wid = new_wid;
	  hgt = new_hgt;
	}

  if (!hdc)
	return wid;

  if ((uint8_t)c < (uint8_t)(-MANA_SYMBOLS))
	return wid;

  make_gpic_from_pic(MANASYMBOLS);

  UINT src_hgt;
  GdipGetImageHeight(gpics[MANASYMBOLS], &src_hgt);

  int src_x = (-(int)c - 1) * src_hgt /*sic*/;
  int src_y = 0;

  if (wid < 0)
	wid = src_hgt /*sic*/;
  if (hgt < 0)
	hgt = src_hgt;

  GpGraphics* gfx;
  GdipCreateFromHDC(hdc, &gfx);
  GdipSetInterpolationMode(gfx, InterpolationModeHighQuality);

  /* Gdi+ prefilters an image before scaling it, so even with a fully-transparent borders around each subimage, it'll still sometimes pick up edges from
   * adjacent subimages.  So what I do is first crop the image to a secondary bitmap (which does not interpolate), then blt with interpolation from *that*
   * to the final image. */

  GpBitmap* cropped = NULL;
  GdipCloneBitmapAreaI(src_x, src_y, src_hgt /*sic*/, src_hgt, PixelFormat32bppARGB, gpics[MANASYMBOLS], &cropped);

  GdipDrawImageRectI(gfx, cropped, x, y, wid, hgt);

  GdipDisposeImage(cropped);
  GdipDeleteGraphics(gfx);

  return wid;
}

CountColors
manacost_to_count_colors(const card_ptr_t* cp)
{
  if (!cp)
	return 0;

  CountColors rval = 0;

  if (cp->mana_cost_text)
	{
	  const char* q = cp->mana_cost_text;
	  while (*q)
		if (*q != '|')
		  ++q;
		else
		  rval |= mana_tag_to_count_colors[convert_initial_mana_tag(&q)];
	}
  else
	{
	  // old style calculated from card_ptr_t values
	  if (cp->req_black > 0)
		rval |= COUNT_COLOR_MONO | COUNT_COLOR_BLACK;
	  if (cp->req_blue > 0)
		rval |= COUNT_COLOR_MONO | COUNT_COLOR_BLUE;
	  if (cp->req_green > 0)
		rval |= COUNT_COLOR_MONO | COUNT_COLOR_GREEN;
	  if (cp->req_red > 0)
		rval |= COUNT_COLOR_MONO | COUNT_COLOR_RED;
	  if (cp->req_white > 0)
		rval |= COUNT_COLOR_MONO | COUNT_COLOR_WHITE;
	}

  return rval;
}

/* This takes a pointer to a string.  If it starts with a mana tag, it advances the pointer to the next char after the
 * tag and returns the mana tag's code.
 * If it starts with "||" or "| ", return 0 - the former is undoubled later, and the latter passed through.
 * If it starts with a | but not a valid mana tag, it advances the pointer by one and returns 0.
 * If it doesn't start with a mana tag, it just returns 0. */
int
convert_initial_mana_tag(const char** src_string)
{
  const char* p = *src_string;

  if (*p != '|')
	return 0;
  if (p[1] == '|' || p[1] == ' ')	// "| " or "||" should be output as just '|'
	return 0;

  ++p;

  const int8_t* needle = (const int8_t*)p;

  signed char mana_tag_tag;
  signed char* mana_tag_entry;
  for (mana_tag_entry = mana_tags; ((mana_tag_tag = *mana_tag_entry)); mana_tag_entry += 4)
	{
	  if (mana_tag_entry[3])	// 3-letter combination
		{
		  if (needle[0] == mana_tag_entry[1]
			  && needle[1] == mana_tag_entry[2]
			  && needle[2] == mana_tag_entry[3])
			{
			  p += 3;
			  break;
			}
		}
	  else if (mana_tag_entry[2])	// 2-letter combination
		{
		  if (needle[0] == mana_tag_entry[1]
			  && needle[1] == mana_tag_entry[2])
			{
			  p += 2;
			  break;
			}
		}
	  else	// 1-letter code
		{
		  if (needle[0] == mana_tag_entry[1])
			{
			  p += 1;
			  break;
			}
		}
	}

  *src_string = p;

  return (unsigned char)mana_tag_tag;
}

int
calc_draw_mana_text(HDC hdc, const RECT* rect, const char* str, int rules_text_flag, int no_additional_space, LoyaltyCost* loyalty)
{
  if (!hdc || !rect || !str)
	return 0;

  int savedc = SaveDC(hdc);

  IntersectClipRect(hdc, 0, 0, 1, 1);
  int rval = draw_mana_text(hdc, rect, str, 0, rules_text_flag, no_additional_space, loyalty);
  RestoreDC(hdc, savedc);

  return rval;
}

/* drawflag values:
 * 0: do nothing but return width/height
 * |1: draw everything
 * |2: draw everything except symbols
 * |4: draw symbols at full ascent+descent height of glyph, not 3/4 ascent+descent+leading
 * |8: find proper aspect ratio via DPtoLP()/LPtoDP(), not via the bigcard/smallcard heuristics
 * |16: compress the horizontal separation between mana symbols to 1/4 normal */
int
draw_mana_text(HDC hdc, const RECT* dest_rect, const char* str, int drawflag, int rules_text_flag,
			   int no_additional_space, LoyaltyCost* loyalty)
{
  if (!hdc || !dest_rect || !str || !*str)
	return 0;

  int savedc = SaveDC(hdc);

  TEXTMETRIC metrics;
  GetTextMetrics(hdc, &metrics);
  int font_line_hgt = metrics.tmHeight;
  int font_line_leading = (drawflag & 4) ? metrics.tmInternalLeading : 0;

  int drawing_on_fullcard = GetMapMode(hdc) == MM_ISOTROPIC;

  RECT rect;
  int line_hgt;
  rect.bottom = line_hgt = font_line_hgt - (drawing_on_fullcard ? 8 : 2);
  rect.top = rect.left = rect.right = 0;
  LPtoDP(hdc, (POINT*)(&rect), 2);

  rect.right = rect.bottom - rect.top;
  rect.bottom = rect.left = rect.top = 0;
  DPtoLP(hdc, (POINT*)(&rect), 2);

  /* now a very crude hack to draw proper symbols on a fullcard as GDI+ does not support GDI's map mode and I don't
   * want to mess with transformation matrixes atm -Mok */

  int sym_ext_wid, sym_ext_wid_phy, sym_wid, sym_wid_phy, sym_hgt, sym_hgt_phy;
  {
	if (drawflag & 4)
	  sym_hgt = metrics.tmHeight - metrics.tmInternalLeading;
	else
	  sym_hgt = (int64_t)(font_line_hgt) * 75 / 100;

	int phy_size = configs[CFG_BASE].hybrid_size;

	sym_hgt_phy = RESCALE(sym_hgt, phy_size);

	if (drawflag & 8)
	  {
		// Go through hoops just in case DPtoLP() and/or LPtoDP() decide to move the origin
		POINT p[2];
		p[0].x = 0;
		p[0].y = 0;
		p[1].x = sym_hgt;
		p[1].y = sym_hgt;

		// convert "logical" units to sanity
		LPtoDP(hdc, p, 2);

		// translate origin back to 0
		p[1].x -= p[0].x;
		p[1].y -= p[0].y;

		p[1].x = p[1].y;	// the point: same width as height

		// translate origin back to where it was
		p[1].x += p[0].x;
		p[1].y += p[0].y;

		// convert sanity back to "logical" units
		DPtoLP(hdc, p, 2);
		// and translate origin
		p[1].x -= p[0].x;

		sym_wid = p[1].x;
	  }
	else
	  {
		int w = drawing_on_fullcard ? font_line_hgt : (rect.right - rect.left);
		sym_wid = (int64_t)w * 75 / 100;
	  }

	sym_wid_phy = RESCALE(sym_wid, phy_size);

	int spacing = (drawflag & 16) ? 31 : 34;

	sym_ext_wid = (int64_t)sym_wid * spacing / 30;	// canonically, w*.75 => w*.85
	sym_ext_wid_phy = sym_wid_phy + (sym_ext_wid - sym_wid);
  }

  IntersectClipRect(hdc, dest_rect->left, dest_rect->top, dest_rect->right + 1, dest_rect->bottom);

  GdiFlush();

  SelectObject(hdc, GetStockObject(BLACK_BRUSH));
  SelectObject(hdc, GetStockObject(NULL_PEN));

  LoyaltyCost partial_loyalty;
  *partial_loyalty.txt = 0;
  partial_loyalty.top = INT_MIN;
  partial_loyalty.bottom = INT_MIN;

  if (loyalty)
	loyalty->top = INT_MIN;

  char buf[3000];
  SIZE word_wid;
  int posx = dest_rect->left;
  int posy = dest_rect->top;
  int max_wid = 0;
  int after_nl = 1;

#define END_LOYALTY_TEXT(foo) do {					\
  if (loyalty && partial_loyalty.top != INT_MIN)	\
	{												\
	  strcpy(loyalty->txt, partial_loyalty.txt);	\
	  loyalty->top = partial_loyalty.top;			\
	  loyalty->bottom = posy + line_hgt;			\
	  ++loyalty;									\
	  loyalty->top = INT_MIN;						\
	  partial_loyalty.top = INT_MIN;				\
	}												\
} while (0)

  while (*str)
	{
	  if (*str == '\n')
		{
		  END_LOYALTY_TEXT(foo);

		  after_nl = 1;
		  ++str;
		  int h = line_hgt;
		  if (!no_additional_space)
			h += h >> 2;
		  posy += h;
		  posx = dest_rect->left;

		  if (*str == '\r')
			++str;

		  continue;
		}

	  if (after_nl && loyalty)
		{
		  const char* end_of_loyalty_cost = NULL;
		  if (!strncmp(str, "0: ", 3))
			end_of_loyalty_cost = str + 3;
		  else if (str[0] == '+' || str[0] == '-')
			{
			  if (!strncmp(str + 1, "X: ", 3))
				end_of_loyalty_cost = str + 4;
			  else
				{
				  const char* p = str + 1;
				  while (*p && *p >= '0' && *p <= '9')
					++p;
				  if (p > str + 1
					  && !strncmp(p, ": ", 2))
					end_of_loyalty_cost = p + 2;
				}
			}

		  if (end_of_loyalty_cost)
			{
			  char txt[LOYALTY_MOD_TXT_LEN];
			  strncpy(txt, str, LOYALTY_MOD_TXT_LEN);
			  txt[LOYALTY_MOD_TXT_LEN - 1] = 0;
			  char* q = strchr(txt, ':');
			  assert(q && "Loyalty cost too long");
			  *q = 0;
			  END_LOYALTY_TEXT(foo);
			  strcpy(partial_loyalty.txt, txt);
			  partial_loyalty.top = posy;
			  str = end_of_loyalty_cost;

			  after_nl = 0;
			  continue;
			}
		}

	  after_nl = 0;

	  if (*str == ' ')
		{
		  after_nl = 0;
		  while (*++str == ' ')	{}

		  *buf = ' ';
		  *(buf + 1) = 0;

		  GetTextExtentPoint32(hdc, buf, 1, &word_wid);	// width of space char
		  posx += word_wid.cx;
		  continue;
		}

	  {
		int buf_len = 0;
		int tot_wid = 0;
		{
		  char* p = buf;
		  int tag;

		  while ((tag = convert_initial_mana_tag(&str)))
			{
			  *p++ = tag;
			  if (IS_RESCALE(tag))
				tot_wid += sym_ext_wid_phy;
			  else
				tot_wid += sym_ext_wid;
			  ++buf_len;
			}
		}
		if (buf_len)
		  {
			if (tot_wid + posx > dest_rect->right)	// symbols fit into current line?
			  {
				// nope
				int w = posx - dest_rect->left;
				if (w > max_wid)
				  max_wid = w;
				posy += line_hgt;	// move to next line
				posx = dest_rect->left;
			  }

			char* p = buf;
			for (; buf_len; --buf_len)
			  {
				if (IS_RESCALE(*p))
				  {
					if (drawflag & 1)	// otherwise, calculating size or drawing shadow, so no symbols needed
					  draw_mana_symbol(hdc, *p++,
									   posx + (sym_ext_wid_phy - sym_wid_phy) / 2,
									   (posy + font_line_leading
										+ ((font_line_hgt - font_line_leading) - sym_hgt_phy) / 2),
									   sym_wid_phy, sym_hgt_phy, 0, NULL);
					posx += sym_ext_wid_phy;
				  }
				else
				  {
					if (drawflag & 1)	// otherwise, calculating size or drawing shadow, so no symbols needed
					  draw_mana_symbol(hdc, *p++,
									   posx + (sym_ext_wid - sym_wid) / 2,
									   (posy + font_line_leading
										+ ((font_line_hgt - font_line_leading) - sym_hgt) / 2),
									   sym_wid, sym_hgt, 0, NULL);
					posx += sym_ext_wid;
				  }
			  }

			if (*str == '.' || *str == ':' || *str == ',')
			  {
				*buf = *str;
				*(buf + 1) = 0;
				++str;

				GetTextExtentPoint32(hdc, buf, 1, &word_wid);
				if (drawflag & 3)
				  TextOut(hdc, posx, posy, buf, 1);

				posx += word_wid.cx;
			  }

			continue;
		  }
	  }

	  {
		char* p = buf;
		int buf_len = 0;
		int switch_back = 0;
		while (*str && *str != ' ' && *str != '\n')
		  {
			if (str[0] == '|')
			  {
				if (str[1] == '|')
				  {
					str += 2;
					*p++ = '|';
					++buf_len;
					continue;
				  }
				else if (str[1] == ' ')
				  {
					str += 1;
					*p++ = '|';
					++buf_len;
					continue;
				  }
				else
				  break;
			  }

			if (*str == '(' && rules_text_flag)
			  {
				if (buf_len)
				  break;

				SelectObject(hdc, fonts[FLAVOR_FONT]);
			  }

			if (*str == '-'
				&& (str[1] < '0' || str[1] > '9')
				&& str[1] != 'X')
			  {
				str++;
				*p++ = '-';
				++buf_len;
				break;
			  }

			char c = *str++;
			if (c == '\r')
			  continue;

			*p++ = c;
			++buf_len;

			if (c == ')' && rules_text_flag)
			  {
				switch_back = 1;	// switch back to normal font after draw
				break;
			  }
		  }
		*p = 0;

		GetTextExtentPoint32(hdc, buf, buf_len, &word_wid);

		if (word_wid.cx + posx > dest_rect->right)
		  {
			if (posx - dest_rect->left > max_wid)
			  max_wid = posx - dest_rect->left;

			posy += line_hgt;
			posx = dest_rect->left;
		  }
		if (drawflag & 3)
		  TextOut(hdc, posx, posy, buf, buf_len);

		posx += word_wid.cx;

		if (switch_back)
		  {
			switch_back = 0;
			SelectObject(hdc, fonts[BIGCARDTEXT_FONT]);
		  }
	  }
	}

  END_LOYALTY_TEXT(foo);

  if (posx - dest_rect->left > max_wid)
	max_wid = posx - dest_rect->left;

  int max_hgt = line_hgt + posy - dest_rect->top;

  RestoreDC(hdc, savedc);
  return (max_hgt << 16) | (max_wid & 0xffff);
#undef END_LOYALTY_TEXT
}

int
CalcDrawManaText(HDC hdc, const RECT* rect, const char* str)
{
  EnterCriticalSection(critical_section_for_drawing);
  int rval = calc_draw_mana_text(hdc, rect, str, 0, 0, NULL);
  LeaveCriticalSection(critical_section_for_drawing);
  return rval;
}

int
DrawManaText(HDC hdc, const RECT* dest_rect, const char* str, int drawflag)
{
  EnterCriticalSection(critical_section_for_drawing);
  int rval = draw_mana_text(hdc, dest_rect, str, drawflag, 0, 0, NULL);
  LeaveCriticalSection(critical_section_for_drawing);
  return rval;
}
