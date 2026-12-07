// -*- c-basic-offset:2 -*-

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include <windows.h>

#include "manalink.h"
OP_BITWISE(color_test_t);
OP_BITWISE(type_t);
#define TARGET_COLOR_TEST_MULTICOLORED (static_cast<color_test_t>(0x100))

struct choose_a_card_args_t
{
  color_test_t colors;
  type_t types;
  const char* prompt;
  test_definition_t* constraints;
  bool allow_cancel;
  int initial_btn_color;
  int initial_btn_type;
};

typedef std::pair<const char*, csvid_t> StrCsvid;

static std::vector<StrCsvid> choose_a_card_strcsvids;

static int last_btn_color = 0, last_btn_type = 0;

enum ChooseACardCtrl
{
  CTL_FULLCARD		= 0x406,

  CTL_ALL_COLORS	= 0x413,
  CTL_BLACK			= 0x408,
  CTL_BLUE			= 0x409,
  CTL_GREEN			= 0x40a,
  CTL_RED			= 0x40b,
  CTL_WHITE			= 0x40c,
  CTL_COLORLESS		= 0x748,
  CTL_MULTICOLOR	= 0x416,

  CTL_ALL_TYPES		= 0x414,
  CTL_CREATURES		= 0x40d,
  CTL_ARTIFACTS		= 0x40e,
  CTL_ENCHANTMENTS	= 0x40f,
  CTL_SORCERIES		= 0x410,
  CTL_INSTANTS		= 0x411,
  CTL_PLANESWALKERS	= 0x415,
  CTL_LANDS			= 0x412,

  CTL_LISTBOX		= 0x407,

  CTL_OK			= 0x1,
  CTL_CANCEL		= 0x2,
};

static int
dlgproc_choose_a_card_helper(HWND hwnd, color_test_t want_col, type_t want_type, test_definition_t* constraints)
{
  choose_a_card_strcsvids.clear();

  SendMessage(hwnd, LB_RESETCONTENT, 0, 0);
  csvid_t csvid;
  for (csvid.raw = 0; csvid.raw < available_slots; ++csvid.raw)
	{
	  if (!is_valid_card(csvid.raw))
		continue;

	  iid_t iid = csvid.iid();
	  type_t typs = get_type(-1, iid.raw);

	  if (!(typs & want_type))
		continue;

	  color_test_t cols;
	  if (!(typs & TYPE_LAND))
		cols = static_cast<color_test_t>(get_color_by_internal_id_no_hack(iid.raw));
	  else
		cols = static_cast<color_test_t>(cards_ptr[csvid.raw]->mana_source_colors);

	  if (cols & COLOR_TEST_ARTIFACT)
		cols |= COLOR_TEST_COLORLESS;
	  cols &= COLOR_TEST_ANY_COLORED | COLOR_TEST_COLORLESS;
	  if (cols == COLOR_TEST_0)
		cols = COLOR_TEST_COLORLESS;

	  if (!(cols & want_col))
		continue;

	  if ((want_col & TARGET_COLOR_TEST_MULTICOLORED)
		  && num_bits_set(cols & COLOR_TEST_ANY_COLORED) <= 1)
		continue;

	  if (constraints
		  && !new_make_test(HUMAN, iid.raw, -1, constraints))
		continue;

	  choose_a_card_strcsvids.push_back(StrCsvid(cards_data[iid.raw].name, csvid));
	}
  std::sort(choose_a_card_strcsvids.begin(), choose_a_card_strcsvids.end(),
			[](const StrCsvid& lhs, const StrCsvid& rhs){ return strcasecmp(lhs.first, rhs.first) < 0; });
  SendMessage(hwnd, LB_SETCOUNT, choose_a_card_strcsvids.size(), 0);
  return choose_a_card_strcsvids.size();
}

static INT_PTR __stdcall
dlgproc_choose_a_card(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
  static choose_a_card_args_t args{COLOR_TEST_0, TYPE_NONE, NULL, NULL, false, 0, 0};
  static color_test_t origcolors = COLOR_TEST_0;
  static type_t origtypes = TYPE_NONE;
  static HGDIOBJ winbk_chooseacard = NULL;

  /* So, something - I assume it's the hacked-up linking script, but haven't tried to check - is preventing
   * static-storage std::strings from being properly constructed (or maybe not allocating them storage at all?), and a
   * plain "static std::string keys_input;" segfaults.  bleh. */
  static std::string* keys_input_storage = NULL;
  if (!keys_input_storage)
	keys_input_storage = new std::string;
  std::string& keys_input = *keys_input_storage;

  static bool reset_keys_input = true;
  static int prev_selected = -1;
  static LRESULT prev_drawn_selected = -1;

  switch (msg)
	{
	  case WM_DRAWITEM:
		{
		  if (wparam != CTL_LISTBOX)
			return 0;
		  const DRAWITEMSTRUCT* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lparam);
		  if (dis->itemAction != ODA_FOCUS
			  && dis->itemAction != ODA_DRAWENTIRE
			  && dis->itemAction != ODA_SELECT)
			return 0;

		  COLORREF bk, fg;
		  if (dis->itemState & ODS_SELECTED)
			{
			  bk = COLOR_HIGHLIGHT;
			  fg = COLOR_HIGHLIGHTTEXT;
			}
		  else
			{
			  bk = COLOR_WINDOW;
			  fg = COLOR_WINDOWTEXT;
			}

		  COLORREF old_bk = SetBkColor(dis->hDC, GetSysColor(bk));
		  COLORREF old_fg = SetTextColor(dis->hDC, GetSysColor(fg));

		  ExtTextOut(dis->hDC, dis->rcItem.left, dis->rcItem.top, ETO_CLIPPED | ETO_OPAQUE, &dis->rcItem,
					 choose_a_card_strcsvids[dis->itemID].first, strlen(choose_a_card_strcsvids[dis->itemID].first),
					 NULL);

		  SetTextColor(dis->hDC, old_fg);
		  SetBkColor(dis->hDC, old_bk);

		  if (dis->itemState & ODS_SELECTED)
			{
			  /* Hack - whenever drawing the hilit item, if it's not the same item as the last time a hilit item
			   * was drawn, make sure the fullcard is updated.
			   * It's not quite enough to draw it at LBN_SELCHANGE, since that's only sent when lmb is released,
			   * and in particular, it makes it so dragging the selection around doesn't change the fullcard. */
			  LRESULT rs = SendDlgItemMessage(hwnd, CTL_LISTBOX, LB_GETCURSEL, 0, 0);
			  if (rs != prev_drawn_selected)
				{
				  int csvidraw = choose_a_card_strcsvids[rs].second.raw;
				  SendDlgItemMessage(hwnd, CTL_FULLCARD, WM_USER + 0x1, csvidraw, 0);
				  prev_drawn_selected = rs;
				}
			}
		  return 1;
		}

	  case WM_CHARTOITEM:
		{
		  int chr = LOWORD(wparam);
		  int sel = HIWORD(wparam);

		  keys_input += chr;

		  int newsel = -1;
		  for (unsigned int i = 0; i < choose_a_card_strcsvids.size(); ++i)
			if (!strncasecmp(keys_input.c_str(), choose_a_card_strcsvids[i].first, keys_input.size()))
			  {
				newsel = i;
				break;
			  }

		  reset_keys_input = false;
		  if (newsel >= 0)
			return (prev_selected = newsel);
		  else
			return (prev_selected = sel);
		}

	  case WM_QUERYNEWPALETTE:
	  case WM_PALETTEISCHANGING:
	  case WM_PALETTECHANGED:
		return handle_palette_msgs(hwnd, msg, wparam, lparam);

	  case WM_ERASEBKGND:
		{
		  if (!winbk_chooseacard)
			return 0;
		  set_palette_and_stretch_mode((HDC)wparam);
		  RECT rect;
		  GetClientRect(hwnd, &rect);
		  EnterCriticalSection(&critical_section_for_painting);
		  int savedc = SaveDC(dblbfr_hdc);
		  blt_pic(dblbfr_hdc, &rect, winbk_chooseacard);
		  RestoreDC(dblbfr_hdc, savedc);
		  GetClientRect(hwnd, &rect);
		  BitBlt((HDC)wparam, 0, 0, rect.right, rect.bottom, dblbfr_hdc, 0, 0, SRCCOPY);
		  LeaveCriticalSection(&critical_section_for_painting);
		  return 1;
		}

	  case WM_CTLCOLORSTATIC:
		if (!winbk_chooseacard)
		  return 0;
		SetBkMode((HDC)wparam, TRANSPARENT);
		return (INT_PTR)GetStockObject(NULL_BRUSH);

	  case WM_COMMAND:
		LRESULT lr;
		switch (LOWORD(wparam))
		  {
			case CTL_OK:
			  lr = SendDlgItemMessage(hwnd, CTL_LISTBOX, LB_GETCURSEL, 0, 0);
			  lr = choose_a_card_strcsvids[lr].second.raw;
			  if (winbk_chooseacard)
				{
				  DeleteObject(winbk_chooseacard);
				  winbk_chooseacard = NULL;
				}
			  EndDialog(hwnd, lr);
			  break;

			case CTL_CANCEL:
			  if (args.allow_cancel)
				{
				  if (winbk_chooseacard)
					{
					  DeleteObject(winbk_chooseacard);
					  winbk_chooseacard = NULL;
					}
				  EndDialog(hwnd, -1);
				}
			  break;

			case CTL_FULLCARD:
			  break;

			case CTL_LISTBOX:
			  if (HIWORD(wparam) == LBN_SELCHANGE)
				{
				  lr = SendDlgItemMessage(hwnd, CTL_LISTBOX, LB_GETCURSEL, 0, 0);
				  int csvidraw = choose_a_card_strcsvids[lr].second.raw;
				  SendDlgItemMessage(hwnd, CTL_FULLCARD, WM_USER + 0x1, csvidraw, 0);

				  if (reset_keys_input
					  && lr != prev_selected)
					keys_input.clear();
				  else
					reset_keys_input = true;

				  prev_selected = lr;
				}
			  else if (HIWORD(wparam) == LBN_DBLCLK)
				{
				  HWND hw = GetDlgItem(hwnd, 1);
				  SendMessage(hwnd, WM_COMMAND, 1, reinterpret_cast<LPARAM>(hw));
				}
			  break;

			case CTL_ALL_COLORS:
			case CTL_BLACK:
			case CTL_BLUE:
			case CTL_GREEN:
			case CTL_RED:
			case CTL_WHITE:
			case CTL_COLORLESS:
			case CTL_MULTICOLOR:
			  if (!HIWORD(wparam))
				{
				  keys_input.clear();
				  reset_keys_input = true;
				  prev_selected = -1;

				  args.colors = COLOR_TEST_0;

				  if (IsDlgButtonChecked(hwnd, CTL_ALL_COLORS))
					args.colors = origcolors;
				  else
					{
					  if (IsDlgButtonChecked(hwnd, CTL_WHITE)		&& (origcolors & COLOR_TEST_WHITE))
						args.colors |= COLOR_TEST_WHITE;
					  if (IsDlgButtonChecked(hwnd, CTL_BLUE)		&& (origcolors & COLOR_TEST_BLUE))
						args.colors |= COLOR_TEST_BLUE;
					  if (IsDlgButtonChecked(hwnd, CTL_BLACK)		&& (origcolors & COLOR_TEST_BLACK))
						args.colors |= COLOR_TEST_BLACK;
					  if (IsDlgButtonChecked(hwnd, CTL_RED)			&& (origcolors & COLOR_TEST_RED))
						args.colors |= COLOR_TEST_RED;
					  if (IsDlgButtonChecked(hwnd, CTL_GREEN)		&& (origcolors & COLOR_TEST_GREEN))
						args.colors |= COLOR_TEST_GREEN;
					  if (IsDlgButtonChecked(hwnd, CTL_COLORLESS)	&& (origcolors & COLOR_TEST_COLORLESS))
						args.colors = COLOR_TEST_COLORLESS;
					  if (IsDlgButtonChecked(hwnd, CTL_MULTICOLOR))
						args.colors = origcolors | TARGET_COLOR_TEST_MULTICOLORED;
					}
				  if (!(args.colors & (COLOR_TEST_ANY_COLORED | COLOR_TEST_COLORLESS)))
					args.colors |= COLOR_TEST_COLORLESS;

				  if (dlgproc_choose_a_card_helper(GetDlgItem(hwnd, CTL_LISTBOX), args.colors, args.types,
												   args.constraints) > 0)
					SetFocus(GetDlgItem(hwnd, CTL_LISTBOX));

				  if (IsDlgButtonChecked(hwnd, LOWORD(wparam)))
					last_btn_color = LOWORD(wparam);
				}
			  break;

			case CTL_ALL_TYPES:
			case CTL_CREATURES:
			case CTL_ARTIFACTS:
			case CTL_ENCHANTMENTS:
			case CTL_SORCERIES:
			case CTL_INSTANTS:
			case CTL_PLANESWALKERS:
			case CTL_LANDS:
			  if (!HIWORD(wparam))
				{
				  keys_input.clear();
				  reset_keys_input = true;
				  prev_selected = -1;

				  args.types = TYPE_NONE;

				  if (IsDlgButtonChecked(hwnd, CTL_ALL_TYPES))
					args.types = origtypes;
				  else
					{
					  if (IsDlgButtonChecked(hwnd, CTL_CREATURES)		&& (origtypes & TYPE_CREATURE))
						args.types |= TYPE_CREATURE;
					  if (IsDlgButtonChecked(hwnd, CTL_ARTIFACTS)		&& (origtypes & TYPE_ARTIFACT))
						args.types |= TYPE_ARTIFACT;
					  if (IsDlgButtonChecked(hwnd, CTL_ENCHANTMENTS)	&& (origtypes & TYPE_ENCHANTMENT))
						args.types |= TYPE_ENCHANTMENT;
					  if (IsDlgButtonChecked(hwnd, CTL_SORCERIES)		&& (origtypes & TYPE_SORCERY))
						args.types |= TYPE_SORCERY;
					  if (IsDlgButtonChecked(hwnd, CTL_INSTANTS)		&& (origtypes & TYPE_INSTANT))
						args.types |= TYPE_INSTANT;
					  if (IsDlgButtonChecked(hwnd, CTL_PLANESWALKERS)	&& (origtypes & TARGET_TYPE_PLANESWALKER))
						args.types |= TARGET_TYPE_PLANESWALKER;
					  if (IsDlgButtonChecked(hwnd, CTL_LANDS)			&& (origtypes & TYPE_LAND))
						args.types |= TYPE_LAND;
					}
				  if (args.types == TYPE_NONE)
					args.types = TYPE_CREATURE;

				  if (dlgproc_choose_a_card_helper(GetDlgItem(hwnd, CTL_LISTBOX), args.colors, args.types,
												   args.constraints) > 0)
					SetFocus(GetDlgItem(hwnd, CTL_LISTBOX));

				  if (IsDlgButtonChecked(hwnd, LOWORD(wparam)))
					last_btn_type = LOWORD(wparam);
				}
			  break;
		  }
		return 0;

	  case WM_INITDIALOG:
		{
		  char path[262];
		  sprintf(path, "%s\\WINBK_ChooseACard.pic", path_DuelArt);
		  winbk_chooseacard = read_graphics_file(path);
		}
		keys_input.clear();
		reset_keys_input = true;
		prev_selected = -1;
		prev_drawn_selected = -1;

		memcpy(&args, reinterpret_cast<choose_a_card_args_t*>(lparam), sizeof(choose_a_card_args_t));

		if (args.prompt)
		  SetWindowText(hwnd, args.prompt);

		SendDlgItemMessage(hwnd, CTL_FULLCARD, WM_USER + 0x1, -1, 0);
		SetWindowLong(GetDlgItem(hwnd, CTL_FULLCARD), 12, 1);

		args.types &= (TYPE_LAND | TYPE_CREATURE | TYPE_ENCHANTMENT | TYPE_SORCERY | TYPE_INSTANT | TYPE_ARTIFACT
					   | TARGET_TYPE_PLANESWALKER);
		if (args.types == TYPE_NONE)
		  args.types = TYPE_NONEFFECT;
		origtypes = args.types;

		if (args.colors == COLOR_TEST_0)
		  args.colors = COLOR_TEST_COLORLESS;
		args.colors &= (COLOR_TEST_ANY_COLORED | COLOR_TEST_COLORLESS);
		if (args.colors == COLOR_TEST_0)
		  args.colors = COLOR_TEST_ANY_COLORED | COLOR_TEST_COLORLESS;
		origcolors = args.colors;

#define SHOW_CTRL(ctrl, orig, val, field, initfield, dflt)		\
		do {													\
		  EnableWindow(GetDlgItem(hwnd, ctrl), !!(orig & val));	\
		  if (initfield == ctrl)								\
			{													\
			  if (orig & val)									\
				field = val;									\
			  else												\
				initfield = dflt;								\
			}													\
		} while (0)
#define SHOW_COLOR(ctrl, col)	SHOW_CTRL(ctrl, origcolors, col, args.colors, args.initial_btn_color, CTL_ALL_COLORS)
#define SHOW_TYPE(ctrl, typ)	SHOW_CTRL(ctrl, origtypes, typ, args.types, args.initial_btn_type, CTL_ALL_TYPES)

		EnableWindow(GetDlgItem(hwnd, CTL_ALL_COLORS), true);

		SHOW_COLOR(CTL_WHITE, COLOR_TEST_WHITE);
		SHOW_COLOR(CTL_BLUE, COLOR_TEST_BLUE);
		SHOW_COLOR(CTL_BLACK, COLOR_TEST_BLACK);
		SHOW_COLOR(CTL_RED, COLOR_TEST_RED);
		SHOW_COLOR(CTL_GREEN, COLOR_TEST_GREEN);
		SHOW_COLOR(CTL_COLORLESS, COLOR_TEST_COLORLESS);

		EnableWindow(GetDlgItem(hwnd, CTL_MULTICOLOR), true);
		if (args.initial_btn_color == CTL_MULTICOLOR)
		  args.colors = origcolors | TARGET_COLOR_TEST_MULTICOLORED;

		CheckDlgButton(hwnd, args.initial_btn_color, 1);
		last_btn_color = args.initial_btn_color;

		EnableWindow(GetDlgItem(hwnd, CTL_ALL_TYPES), true);

		SHOW_TYPE(CTL_CREATURES, TYPE_CREATURE);
		SHOW_TYPE(CTL_ARTIFACTS, TYPE_ARTIFACT);
		SHOW_TYPE(CTL_ENCHANTMENTS, TYPE_ENCHANTMENT);
		SHOW_TYPE(CTL_SORCERIES, TYPE_SORCERY);
		SHOW_TYPE(CTL_INSTANTS, TYPE_INSTANT);
		SHOW_TYPE(CTL_PLANESWALKERS, TARGET_TYPE_PLANESWALKER);
		SHOW_TYPE(CTL_LANDS, TYPE_LAND);

		CheckDlgButton(hwnd, args.initial_btn_type, 1);
		last_btn_type = args.initial_btn_type;

#undef SHOW_CTRL
#undef SHOW_COLOR
#undef SHOW_TYPE

		if (!args.allow_cancel)
		  ShowWindow(GetDlgItem(hwnd, CTL_CANCEL), SW_HIDE);

		if (dlgproc_choose_a_card_helper(GetDlgItem(hwnd, CTL_LISTBOX),
										 args.colors, args.types, args.constraints) > 0)
		  SetFocus(GetDlgItem(hwnd, CTL_LISTBOX));
		return 0;

	  default:
		return 0;
	}
}

#if defined(GENERATE_CHOOSE_A_CARD_DIALOG_AT_RUNTIME) || defined(GENERATE_CHOOSE_A_PACK_DIALOG_AT_RUNTIME)
#define GENERATE_DIALOG_TEMPLATE_AT_RUNTIME	1
#endif

#ifdef GENERATE_DIALOG_TEMPLATE_AT_RUNTIME
/* There's no way to insert a new button, or even reorder old buttons, into a templated dialog without breaking the
 * tabstop or grouping order, so we have to throw away the existing template and create a new (nearly-identical) one
 * in memory, which is horridly brittle and complex.  Hooray for w32api! */

#  define APPEND(...)	dlg_append(dlg, __VA_ARGS__)
#  define ALIGN(ment)	do { while (dlg.size() % ment) dlg.push_back(0x00); } while (0)
#  define BUTTON		0x80
#  define EDIT			0x81
#  define STATIC		0x82
#  define LISTBOX		0x83
#  define SCROLLBAR		0x84
#  define COMBOBOX		0x85

template<typename T> static void
dlg_append(std::string& dlg, const T* strct)
{
  unsigned int sz = dlg.size();
  dlg.append(reinterpret_cast<const char*>(strct), reinterpret_cast<const char*>(strct + 1));
  ASSERT(dlg.size() == sz + sizeof(T));
}

template<> void
dlg_append(std::string& dlg, const char* str)
{
  int l = MultiByteToWideChar(CP_UTF8, 0, str, -1, NULL, 0);
  wchar_t buf[l];
  MultiByteToWideChar(CP_UTF8, 0, str, -1, buf, l);
  dlg.append((char*)(&buf[0]), (char*)(&buf[0]) + 2 * l);
}

static void
dlg_append(std::string& dlg, short int val)
{
  unsigned int sz = dlg.size();
  dlg_append(dlg, &val);
  ASSERT(dlg.size() == sz + 2);
}

static void dlg_append(std::string& dlg, const char* title, WORD id, const char* classname,
					   DWORD style, short x, short y, short cx, short cy) __attribute__((__unused__));
static void
dlg_append(std::string& dlg, const char* title, WORD id, const char* classname,
		   DWORD style, short x, short y, short cx, short cy)
{
  ALIGN(4);
  DLGITEMTEMPLATE item{style, 0, x, y, cx, cy, id};
  APPEND(&item);

  ALIGN(2);
  APPEND(classname);

  ALIGN(2);
  if (title && *title)
	APPEND(title);
  else
	APPEND(0x0000);

  ALIGN(2);
  APPEND(0x0000);	// creation data

  ++dlg[8];
}

static void
dlg_append(std::string& dlg, const char* title, WORD id, short buttontype,
		   DWORD style, short x, short y, short cx, short cy)
{
  ALIGN(4);
  DLGITEMTEMPLATE item{style, 0, x, y, cx, cy, id};
  APPEND(&item);

  ALIGN(2);
  APPEND(0xffff);
  APPEND(buttontype);

  ALIGN(2);
  if (title)
	APPEND(title);
  else
	APPEND(0x0000);

  ALIGN(2);
  APPEND(0x0000);	// creation data

  ++dlg[8];
}
#endif

#ifdef GENERATE_CHOOSE_A_CARD_DIALOG_AT_RUNTIME
static LPCDLGTEMPLATE
generate_choose_a_card_dlg_template(void)
{
  // see comment at start of dlgproc_choose_a_card() for why this isn't just "static std::string dlg;"
  static std::string* dlgstorage = NULL;
  if (!dlgstorage)
	dlgstorage = new std::string;
  std::string& dlg = *dlgstorage;

  dlg.clear();
  DLGTEMPLATE tpl{WS_VISIBLE | DS_MODALFRAME | DS_CENTER | DS_SETFONT | WS_POPUP | WS_CAPTION | WS_SYSMENU,
				  0,		// exstyle
				  0,		// #/controls - will increase as we add them
				  0, 0,		// position
				  363, 258};	// size
  APPEND(&tpl);
  APPEND(0x0000);	// menu
  APPEND(0x0000);	// class
  APPEND(0x0000);	// title
  ALIGN(2);
  APPEND(8);	// font size (needs DS_SETFONT)
  APPEND("MS Sans Serif");	// font (needs DS_SETFONT)

  APPEND("",				CTL_FULLCARD,		"MAGICGAME_FullCardClass",
		 WS_VISIBLE|WS_CHILD|WS_GROUP|WS_MAXIMIZEBOX,							7, 7, 199, 244);

#define FLAGS_GROUPBOX	(WS_CHILD | WS_VISIBLE | BS_GROUPBOX)
#define FLAGS_RADIO		(WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_TABSTOP)

  APPEND("Color",			-1,					BUTTON,	FLAGS_GROUPBOX,			191, 7, 62, 101);
  APPEND("All",				CTL_ALL_COLORS,		BUTTON,	FLAGS_RADIO | WS_GROUP,	195, 17, 43, 10);
  APPEND("&Black",			CTL_BLACK,			BUTTON,	FLAGS_RADIO,			195, 28, 48, 10);
  APPEND("Bl&ue",			CTL_BLUE,			BUTTON,	FLAGS_RADIO,			195, 39, 44, 10);
  APPEND("&Green",			CTL_GREEN,			BUTTON,	FLAGS_RADIO,			195, 50, 49, 10);
  APPEND("&Red",			CTL_RED,			BUTTON,	FLAGS_RADIO,			195, 61, 43, 10);
  APPEND("&White",			CTL_WHITE,			BUTTON,	FLAGS_RADIO,			195, 72, 49, 10);
  APPEND("C&olorless",		CTL_COLORLESS,		BUTTON,	FLAGS_RADIO,			195, 83, 49, 10);
  APPEND("&Multicolor",		CTL_MULTICOLOR,		BUTTON,	FLAGS_RADIO,			195, 94, 49, 10);

  APPEND("Card type",		-2,					BUTTON,	FLAGS_GROUPBOX,			261, 7, 94, 101);
  APPEND("All",				CTL_ALL_TYPES,		BUTTON,	FLAGS_RADIO | WS_GROUP,	266, 17, 29, 10);
  APPEND("&Creatures",		CTL_CREATURES,		BUTTON,	FLAGS_RADIO,			266, 28, 46, 10);
  APPEND("&Artifacts",		CTL_ARTIFACTS,		BUTTON,	FLAGS_RADIO,			266, 39, 41, 10);
  APPEND("&Enchantments",	CTL_ENCHANTMENTS,	BUTTON,	FLAGS_RADIO,			266, 50, 61, 10);
  APPEND("&Sorceries",		CTL_SORCERIES,		BUTTON,	FLAGS_RADIO,			266, 61, 45, 10);
  APPEND("&Instants",		CTL_INSTANTS,		BUTTON,	FLAGS_RADIO,			266, 72, 61, 10);
  APPEND("&Planeswalkers",	CTL_PLANESWALKERS,	BUTTON,	FLAGS_RADIO,			266, 83, 61, 10);
  APPEND("&Land",			CTL_LANDS,			BUTTON,	FLAGS_RADIO,			266, 94, 32, 10);

#undef FLAGS_GROUPBOX
#undef FLAGS_RADIO

  APPEND("",				CTL_LISTBOX,		LISTBOX,
		 ((LBS_STANDARD|LBS_NOINTEGRALHEIGHT|WS_CHILD|WS_VISIBLE|WS_TABSTOP|WS_GROUP|LBS_NODATA|LBS_OWNERDRAWFIXED)
		  & ~(LBS_SORT|LBS_HASSTRINGS)),
		 191, 112, 164, 123);
  APPEND("OK",				CTL_OK,				BUTTON,	BS_DEFPUSHBUTTON|WS_CHILD|WS_VISIBLE|WS_TABSTOP,
		 214, 237, 50, 14);
  APPEND("Cancel",			CTL_CANCEL,			BUTTON,	BS_PUSHBUTTON   |WS_CHILD|WS_VISIBLE|WS_TABSTOP,
		 291, 237, 50, 14);

  std::string output;
  for (unsigned int i = 0; i < dlg.size(); ++i)
	{
	  char buf[20];
	  if (i % 8 == 0)
		output.push_back(i % 16 == 0 ? '\n' : ' ');
	  sprintf(buf, "0x%02x,", dlg[i] & 0xff);
	  output += buf;
	}
  fprintf(stderr, "%s\n", output.c_str());
  fflush(stderr);

  return reinterpret_cast<LPCDLGTEMPLATE>(dlg.data());
}
#else
static LPCDLGTEMPLATE
generate_choose_a_card_dlg_template(void)
{
  // this is generated from the other clause of the #ifdef.
  static unsigned char templ[] =
	{
	  0xc0,0x08,0xc8,0x90,0x00,0x00,0x00,0x00, 0x16,0x00,0x00,0x00,0x00,0x00,0x6b,0x01,
	  0x02,0x01,0x00,0x00,0x00,0x00,0x00,0x00, 0x08,0x00,0x4d,0x00,0x53,0x00,0x20,0x00,
	  0x53,0x00,0x61,0x00,0x6e,0x00,0x73,0x00, 0x20,0x00,0x53,0x00,0x65,0x00,0x72,0x00,
	  0x69,0x00,0x66,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x03,0x50,0x00,0x00,0x00,0x00,
	  0x07,0x00,0x07,0x00,0xc7,0x00,0xf4,0x00, 0x06,0x04,0x4d,0x00,0x41,0x00,0x47,0x00,
	  0x49,0x00,0x43,0x00,0x47,0x00,0x41,0x00, 0x4d,0x00,0x45,0x00,0x5f,0x00,0x46,0x00,
	  0x75,0x00,0x6c,0x00,0x6c,0x00,0x43,0x00, 0x61,0x00,0x72,0x00,0x64,0x00,0x43,0x00,
	  0x6c,0x00,0x61,0x00,0x73,0x00,0x73,0x00, 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
	  0x07,0x00,0x00,0x50,0x00,0x00,0x00,0x00, 0xbf,0x00,0x07,0x00,0x3e,0x00,0x65,0x00,
	  0xff,0xff,0xff,0xff,0x80,0x00,0x43,0x00, 0x6f,0x00,0x6c,0x00,0x6f,0x00,0x72,0x00,
	  0x00,0x00,0x00,0x00,0x09,0x00,0x03,0x50, 0x00,0x00,0x00,0x00,0xc3,0x00,0x11,0x00,
	  0x2b,0x00,0x0a,0x00,0x13,0x04,0xff,0xff, 0x80,0x00,0x41,0x00,0x6c,0x00,0x6c,0x00,
	  0x00,0x00,0x00,0x00,0x09,0x00,0x01,0x50, 0x00,0x00,0x00,0x00,0xc3,0x00,0x1c,0x00,
	  0x30,0x00,0x0a,0x00,0x08,0x04,0xff,0xff, 0x80,0x00,0x26,0x00,0x42,0x00,0x6c,0x00,
	  0x61,0x00,0x63,0x00,0x6b,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x09,0x00,0x01,0x50,
	  0x00,0x00,0x00,0x00,0xc3,0x00,0x27,0x00, 0x2c,0x00,0x0a,0x00,0x09,0x04,0xff,0xff,
	  0x80,0x00,0x42,0x00,0x6c,0x00,0x26,0x00, 0x75,0x00,0x65,0x00,0x00,0x00,0x00,0x00,
	  0x09,0x00,0x01,0x50,0x00,0x00,0x00,0x00, 0xc3,0x00,0x32,0x00,0x31,0x00,0x0a,0x00,
	  0x0a,0x04,0xff,0xff,0x80,0x00,0x26,0x00, 0x47,0x00,0x72,0x00,0x65,0x00,0x65,0x00,
	  0x6e,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x09,0x00,0x01,0x50,0x00,0x00,0x00,0x00,
	  0xc3,0x00,0x3d,0x00,0x2b,0x00,0x0a,0x00, 0x0b,0x04,0xff,0xff,0x80,0x00,0x26,0x00,
	  0x52,0x00,0x65,0x00,0x64,0x00,0x00,0x00, 0x00,0x00,0x00,0x00,0x09,0x00,0x01,0x50,
	  0x00,0x00,0x00,0x00,0xc3,0x00,0x48,0x00, 0x31,0x00,0x0a,0x00,0x0c,0x04,0xff,0xff,
	  0x80,0x00,0x26,0x00,0x57,0x00,0x68,0x00, 0x69,0x00,0x74,0x00,0x65,0x00,0x00,0x00,
	  0x00,0x00,0x00,0x00,0x09,0x00,0x01,0x50, 0x00,0x00,0x00,0x00,0xc3,0x00,0x53,0x00,
	  0x31,0x00,0x0a,0x00,0x48,0x07,0xff,0xff, 0x80,0x00,0x43,0x00,0x26,0x00,0x6f,0x00,
	  0x6c,0x00,0x6f,0x00,0x72,0x00,0x6c,0x00, 0x65,0x00,0x73,0x00,0x73,0x00,0x00,0x00,
	  0x00,0x00,0x00,0x00,0x09,0x00,0x01,0x50, 0x00,0x00,0x00,0x00,0xc3,0x00,0x5e,0x00,
	  0x31,0x00,0x0a,0x00,0x16,0x04,0xff,0xff, 0x80,0x00,0x26,0x00,0x4d,0x00,0x75,0x00,
	  0x6c,0x00,0x74,0x00,0x69,0x00,0x63,0x00, 0x6f,0x00,0x6c,0x00,0x6f,0x00,0x72,0x00,
	  0x00,0x00,0x00,0x00,0x07,0x00,0x00,0x50, 0x00,0x00,0x00,0x00,0x05,0x01,0x07,0x00,
	  0x5e,0x00,0x65,0x00,0xfe,0xff,0xff,0xff, 0x80,0x00,0x43,0x00,0x61,0x00,0x72,0x00,
	  0x64,0x00,0x20,0x00,0x74,0x00,0x79,0x00, 0x70,0x00,0x65,0x00,0x00,0x00,0x00,0x00,
	  0x09,0x00,0x03,0x50,0x00,0x00,0x00,0x00, 0x0a,0x01,0x11,0x00,0x1d,0x00,0x0a,0x00,
	  0x14,0x04,0xff,0xff,0x80,0x00,0x41,0x00, 0x6c,0x00,0x6c,0x00,0x00,0x00,0x00,0x00,
	  0x09,0x00,0x01,0x50,0x00,0x00,0x00,0x00, 0x0a,0x01,0x1c,0x00,0x2e,0x00,0x0a,0x00,
	  0x0d,0x04,0xff,0xff,0x80,0x00,0x26,0x00, 0x43,0x00,0x72,0x00,0x65,0x00,0x61,0x00,
	  0x74,0x00,0x75,0x00,0x72,0x00,0x65,0x00, 0x73,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
	  0x09,0x00,0x01,0x50,0x00,0x00,0x00,0x00, 0x0a,0x01,0x27,0x00,0x29,0x00,0x0a,0x00,
	  0x0e,0x04,0xff,0xff,0x80,0x00,0x26,0x00, 0x41,0x00,0x72,0x00,0x74,0x00,0x69,0x00,
	  0x66,0x00,0x61,0x00,0x63,0x00,0x74,0x00, 0x73,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
	  0x09,0x00,0x01,0x50,0x00,0x00,0x00,0x00, 0x0a,0x01,0x32,0x00,0x3d,0x00,0x0a,0x00,
	  0x0f,0x04,0xff,0xff,0x80,0x00,0x26,0x00, 0x45,0x00,0x6e,0x00,0x63,0x00,0x68,0x00,
	  0x61,0x00,0x6e,0x00,0x74,0x00,0x6d,0x00, 0x65,0x00,0x6e,0x00,0x74,0x00,0x73,0x00,
	  0x00,0x00,0x00,0x00,0x09,0x00,0x01,0x50, 0x00,0x00,0x00,0x00,0x0a,0x01,0x3d,0x00,
	  0x2d,0x00,0x0a,0x00,0x10,0x04,0xff,0xff, 0x80,0x00,0x26,0x00,0x53,0x00,0x6f,0x00,
	  0x72,0x00,0x63,0x00,0x65,0x00,0x72,0x00, 0x69,0x00,0x65,0x00,0x73,0x00,0x00,0x00,
	  0x00,0x00,0x00,0x00,0x09,0x00,0x01,0x50, 0x00,0x00,0x00,0x00,0x0a,0x01,0x48,0x00,
	  0x3d,0x00,0x0a,0x00,0x11,0x04,0xff,0xff, 0x80,0x00,0x26,0x00,0x49,0x00,0x6e,0x00,
	  0x73,0x00,0x74,0x00,0x61,0x00,0x6e,0x00, 0x74,0x00,0x73,0x00,0x00,0x00,0x00,0x00,
	  0x09,0x00,0x01,0x50,0x00,0x00,0x00,0x00, 0x0a,0x01,0x53,0x00,0x3d,0x00,0x0a,0x00,
	  0x15,0x04,0xff,0xff,0x80,0x00,0x26,0x00, 0x50,0x00,0x6c,0x00,0x61,0x00,0x6e,0x00,
	  0x65,0x00,0x73,0x00,0x77,0x00,0x61,0x00, 0x6c,0x00,0x6b,0x00,0x65,0x00,0x72,0x00,
	  0x73,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x09,0x00,0x01,0x50,0x00,0x00,0x00,0x00,
	  0x0a,0x01,0x5e,0x00,0x20,0x00,0x0a,0x00, 0x12,0x04,0xff,0xff,0x80,0x00,0x26,0x00,
	  0x4c,0x00,0x61,0x00,0x6e,0x00,0x64,0x00, 0x00,0x00,0x00,0x00,0x11,0x21,0xa3,0x50,
	  0x00,0x00,0x00,0x00,0xbf,0x00,0x70,0x00, 0xa4,0x00,0x7b,0x00,0x07,0x04,0xff,0xff,
	  0x83,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x01,0x00,0x01,0x50,0x00,0x00,0x00,0x00,
	  0xd6,0x00,0xed,0x00,0x32,0x00,0x0e,0x00, 0x01,0x00,0xff,0xff,0x80,0x00,0x4f,0x00,
	  0x4b,0x00,0x00,0x00,0x00,0x00,0x00,0x00, 0x00,0x00,0x01,0x50,0x00,0x00,0x00,0x00,
	  0x23,0x01,0xed,0x00,0x32,0x00,0x0e,0x00, 0x02,0x00,0xff,0xff,0x80,0x00,0x43,0x00,
	  0x61,0x00,0x6e,0x00,0x63,0x00,0x65,0x00, 0x6c,0x00,0x00,0x00,0x00,0x00,
	};
  return reinterpret_cast<LPCDLGTEMPLATE>(templ);
}
#endif

#ifdef GENERATE_CHOOSE_A_PACK_DIALOG_AT_RUNTIME
#define CTL_DDL1	1101
#define CTL_DDL2	1102
#define CTL_DDL3	1103
#define CTL_DDL4	1104
#define CTL_DDL5	1105
#define CTL_DDL6	1106
extern "C" { LPCDLGTEMPLATE generate_choose_a_pack_dlg_template(void); }
LPCDLGTEMPLATE
generate_choose_a_pack_dlg_template(void)
{
  // see comment at start of dlgproc_choose_a_card() for why this isn't just "static std::string dlg;"
  static std::string* dlgstorage = NULL;
  if (!dlgstorage)
	dlgstorage = new std::string;
  std::string& dlg = *dlgstorage;

  dlg.clear();
  DLGTEMPLATE tpl{WS_VISIBLE | DS_CENTER | DS_SETFONT | WS_POPUP | WS_BORDER,
				  0,		// exstyle
				  0,		// #/controls - will increase as we add them
				  0, 0,		// position
				  186, 116};	// size
  APPEND(&tpl);
  APPEND(0x0000);	// menu
  APPEND(0x0000);	// class
  APPEND(0x0000);	// title
  ALIGN(2);
  APPEND(10);	// font size (needs DS_SETFONT)
  APPEND("MS Sans Serif");	// font (needs DS_SETFONT)

  APPEND("",				CTL_DDL1,	COMBOBOX, (CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS
												   | WS_VSCROLL | WS_CHILD | WS_VISIBLE | WS_GROUP | WS_TABSTOP),
		 7, 5, 172, 72);
  APPEND("",				CTL_DDL2,	COMBOBOX, (CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS
												   | WS_VSCROLL | WS_CHILD | WS_VISIBLE | WS_GROUP | WS_TABSTOP),
		 7, 20, 172, 72);
  APPEND("",				CTL_DDL3,	COMBOBOX, (CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS
												   | WS_VSCROLL | WS_CHILD | WS_VISIBLE | WS_GROUP | WS_TABSTOP),
		 7, 35, 172, 72);
  APPEND("",				CTL_DDL4,	COMBOBOX, (CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS
												   | WS_VSCROLL | WS_CHILD | WS_VISIBLE | WS_GROUP | WS_TABSTOP),
		 7, 50, 172, 72);
  APPEND("",				CTL_DDL5,	COMBOBOX, (CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS
												   | WS_VSCROLL | WS_CHILD | WS_VISIBLE | WS_GROUP | WS_TABSTOP),
		 7, 65, 172, 72);
  APPEND("",				CTL_DDL6,	COMBOBOX, (CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS
												   | WS_VSCROLL | WS_CHILD | WS_VISIBLE | WS_GROUP | WS_TABSTOP),
		 7, 80, 172, 72);
  APPEND("OK",				CTL_OK,		BUTTON,	BS_OWNERDRAW | WS_CHILD | WS_VISIBLE | WS_TABSTOP,
		 38, 95, 50, 14);
  APPEND("Cancel",			CTL_CANCEL,	BUTTON,	BS_OWNERDRAW | WS_CHILD | WS_VISIBLE | WS_TABSTOP,
		 99, 95, 50, 14);

  std::string output;
  for (unsigned int i = 0; i < dlg.size(); ++i)
	{
	  char buf[20];
	  if (i % 8 == 0)
		output.push_back(i % 16 == 0 ? '\n' : ' ');
	  sprintf(buf, "0x%02x,", dlg[i] & 0xff);
	  output += buf;
	}
  fprintf(stderr, "%s\n", output.c_str());
  fflush(stderr);

  return reinterpret_cast<LPCDLGTEMPLATE>(dlg.data());
}
// else use the version in packs.c
#endif

/* The default cases for these four functions are the reason we don't just return the raw control numbers in
 * choose_a_card_get_last_options() */
static int
color_test_to_ctl(color_test_t col)
{
  switch (col)
	{
	  case COLOR_TEST_ANY:			return CTL_ALL_COLORS;
	  case COLOR_TEST_BLACK:		return CTL_BLACK;
	  case COLOR_TEST_BLUE:			return CTL_BLUE;
	  case COLOR_TEST_GREEN:		return CTL_GREEN;
	  case COLOR_TEST_RED:			return CTL_RED;
	  case COLOR_TEST_WHITE:		return CTL_WHITE;
	  case COLOR_TEST_COLORLESS:	return CTL_COLORLESS;
	  case COLOR_TEST_ANY_COLORED:	return CTL_MULTICOLOR;
	  default:						return CTL_ALL_COLORS;
	}
}

static color_test_t
ctl_to_color_test(int ctl)
{
  switch (ctl)
	{
	  case CTL_ALL_COLORS:	return COLOR_TEST_ANY;
	  case CTL_WHITE:		return COLOR_TEST_WHITE;
	  case CTL_BLUE:		return COLOR_TEST_BLUE;
	  case CTL_BLACK:		return COLOR_TEST_BLACK;
	  case CTL_RED:			return COLOR_TEST_RED;
	  case CTL_GREEN:		return COLOR_TEST_GREEN;
	  case CTL_COLORLESS:	return COLOR_TEST_COLORLESS;
	  case CTL_MULTICOLOR:	return COLOR_TEST_ANY_COLORED;
	  default:				return COLOR_TEST_ANY;
	}
}

static int
type_to_ctl(type_t typ)
{
  switch (typ)
	{
	  case TYPE_ANY:				return CTL_ALL_TYPES;
	  case TYPE_CREATURE:			return CTL_CREATURES;
	  case TYPE_ARTIFACT:			return CTL_ARTIFACTS;
	  case TYPE_ENCHANTMENT:		return CTL_ENCHANTMENTS;
	  case TYPE_SORCERY:			return CTL_SORCERIES;
	  case TYPE_INSTANT:			return CTL_INSTANTS;
	  case TARGET_TYPE_PLANESWALKER:return CTL_PLANESWALKERS;
	  case TYPE_LAND:				return CTL_LANDS;
	  default:						return CTL_ALL_TYPES;
	}
}

static type_t
ctl_to_type(int ctl)
{
  switch (ctl)
	{
	  case CTL_ALL_TYPES:		return TYPE_ANY;
	  case CTL_CREATURES:		return TYPE_CREATURE;
	  case CTL_ARTIFACTS:		return TYPE_ARTIFACT;
	  case CTL_ENCHANTMENTS:	return TYPE_ENCHANTMENT;
	  case CTL_SORCERIES:		return TYPE_SORCERY;
	  case CTL_INSTANTS:		return TYPE_INSTANT;
	  case CTL_PLANESWALKERS:	return TARGET_TYPE_PLANESWALKER;
	  case CTL_LANDS:			return TYPE_LAND;
	  default:					return TYPE_ANY;
	}
}

static csvid_t
choose_a_card_impl(int who_chooses, test_definition_t* constraints, const char* prompt,
				   color_test_t colors, type_t types, bool allow_cancel = false,
				   color_test_t initial_color = COLOR_TEST_ANY, type_t initial_type = TYPE_ANY)
{
  ASSERT(who_chooses == HUMAN);

  /* See exe implementation of Ring of Maruf at 0x44fe80 for how to get it working.
   * Basically you need to:
   * 1. never, ever call choose_a_card_impl() through an interface that doesn't set who_chooses properly (this is the
   *    non-trivial part)
   * 2. if who_chooses == HUMAN && (trace_mode & 2), send the chosen card in packet type 26
   * 3. if who_chooses != HUMAN && (trace_mode & 2), don't choose a card locally; instead receive the chosen card */
  ASSERT(!(trace_mode & 2) || !"calling choose_a_card() directly doesn't work in multiplayer");

  /* The case this is meant to prevent is getting a call through to choose_a_card() that's meant for the AI, or for
   * the human when the AI is simulating it.  Don't do that.  If you do, the symptom is that you get many, many popups
   * prompting you to choose a card.  Most interfaces to show_deck() do the same.
   *
   * The reason it's allowed if allow_cancel is that, when you use the debugging tools to add a card to your or the
   * opponent's hand or battlefield, it's called from the UI thread regardless of the current game state.  The AI may
   * well be speculating at that point.  (Mind, things will likely blow up horribly anyway if you manage to time that
   * in the middle of AI speculation.)  This is currently the only way to call this with allow_cancel == true. */
  ASSERT(allow_cancel || ai_is_speculating != 1);

  choose_a_card_args_t args;
  args.prompt = prompt ?: "Choose a card name.";
  args.colors = colors;
  args.types = types;
  args.constraints = constraints;
  args.allow_cancel = allow_cancel;
  args.initial_btn_color = color_test_to_ctl(initial_color);
  args.initial_btn_type = type_to_ctl(initial_type);

  csvid_t csvid;
  csvid.raw = DialogBoxIndirectParam(main_hinstance, generate_choose_a_card_dlg_template(), hwnd_MainClass,
									 dlgproc_choose_a_card, reinterpret_cast<LPARAM>(&args));

  choose_a_card_strcsvids.clear();
  return csvid;
}

/**************
* C interface *
**************/

/* Prompt for a card name, and returns it as a csvid.  Radio buttons for colors and types not in the given arguments
 * are disabled.  TYPE_INSTANT automatically includes interrupts, but TYPE_ENCHANTMENT does *not* include
 * planeswalkers - include TARGET_TYPE_PLANESWALKER for those.  Aborts in multiplayer games and during AI
 * speculation. */
int /*csvid_t*/
choose_a_card(const char* prompt, color_test_t colors, type_t types)
{
  return choose_a_card_impl(HUMAN, NULL, prompt, colors, types).raw;
}

/* as choose_a_card(), but allows cancelling (returning -1 if so); and sets the initial radio buttons to initial_color
 * and initial_type, as returned from choose_a_card_get_last_options(). */
int /*csvid_t*/
choose_a_card_allow_cancel_with_defaults(const char* prompt, color_test_t allowable_colors, type_t allowable_types,
										 color_test_t initial_color, type_t initial_type)
{
  return choose_a_card_impl(HUMAN, NULL, prompt, allowable_colors, allowable_types, true,
							initial_color, initial_type).raw;
}

// as choose_a_card(), but converts the result to an internal_card_id.  Avoid.
int /*iid_t*/
choose_a_card_iid(const char* prompt, color_test_t colors, type_t types)
{
  return choose_a_card_impl(HUMAN, NULL, prompt, colors, types).iid().raw;
}

/* as choose_a_card(), but doesn't even show cards that don't match constraints.  All color and type radio buttons are
 * enabled. */
int /*csvid_t*/
choose_a_card_test(const char* prompt, test_definition_t* constraints)
{
  return choose_a_card_impl(HUMAN, constraints, prompt,
							COLOR_TEST_ANY_COLORED | COLOR_TEST_COLORLESS, TYPE_ANY).raw;
}

// as choose_a_card_test(), but allow color/type radio buttons to be disabled as with choose_a_card().
int /*csvid_t*/
choose_a_card_test_ct(const char* prompt, test_definition_t* constraints, color_test_t colors, type_t types)
{
  return choose_a_card_impl(HUMAN, constraints, prompt, colors, types).raw;
}

// as choose_a_card_test_ct(), but allows cancelling (returning -1 if so)
int /*csvid_t*/
choose_a_card_test_ct_allow_cancel(const char* prompt, test_definition_t* constraints,
								   color_test_t colors, type_t types)
{
  return choose_a_card_impl(HUMAN, constraints, prompt, colors, types, true).raw;
}

/* Returns in cols and typs the radio buttons selected during the previous call to anything in the choose_a_card()
 * family.  Some non-intuitive values: All (colors) is COLOR_TEST_ANY, multicolored is COLOR_TEST_ANY_COLORED,
 * all (types) is TYPE_ANY. */
void
choose_a_card_get_last_options(color_test_t* cols /*out*/, type_t* typs /*out*/)
{
  if (cols)
	*cols = ctl_to_color_test(last_btn_color);

  if (typs)
	*typs = ctl_to_type(last_btn_type);
}
