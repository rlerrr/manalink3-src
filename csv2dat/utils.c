#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//[[[ diagnostics
int linenum = -1;
const char* line = NULL;

void
warning(const char* fmt, ...)
{
  char buf[8000];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, 8000, fmt, args);
  va_end(args);

  fprintf(stderr, "%s\n", buf);
}

void
fatal(const char* fmt, ...)
{
  char buf[8000];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, 8000, fmt, args);
  va_end(args);

  fprintf(stderr, "%s\n", buf);
  if (linenum >= 0)
    fprintf(stderr, "At line %d%s\n", linenum, line ? ":" : "");
  if (line)
    fprintf(stderr, "%s\n", line);
  exit(1);
}

void
fatalerr(const char* fmt, ...)
{
  int e = errno;
  char buf[8000];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, 8000, fmt, args);
  va_end(args);

  fprintf(stderr, "%s: %s\n", buf, strerror(e));
  if (linenum >= 0)
    fprintf(stderr, "At line %d%s\n", linenum, line ? ":" : "");
  if (line)
    fprintf(stderr, "%s\n", line);
  exit(1);
}
//]]]

//[[[ memory
void*
my_malloc(int sz, const char* dest_name)
{
  void* mem = malloc(sz);
  if (!mem)
    fatal("Couldn't allocate %d bytes for %s", sz, dest_name);
  return mem;
}

void*
my_malloc0(int sz, const char* dest_name)
{
  void* mem = calloc(sz, 1);
  if (!mem)
    fatal("Couldn't allocate %d bytes for %s", sz, dest_name);
  return mem;
}

// memmem(), irritatingly, isn't in mingw's standard library.
void*
my_memmem(const void* haystack, size_t haystacklen, const void* needle, size_t needlelen)
{
  int needle_first;
  unsigned char* p = (void*)(int)haystack;
  size_t remaining_len = haystacklen;

  if (!needlelen)
    return NULL;

  needle_first = *(const unsigned char *)needle;

  while (remaining_len >= needlelen
	 && (p = memchr(p, needle_first, remaining_len - needlelen + 1)))
    {
      if (!memcmp(p, needle, needlelen))
	return p;

      ++p;
      remaining_len = haystacklen - (p - (const unsigned char*)haystack);
    }

  return NULL;
}
//]]]

//[[[ low-level io
void
my_fopen(FILE** f, const char* filename, const char* mode)
{
  *f = fopen(filename, mode);
  if (!*f)
    fatalerr("Couldn't open %s", filename);
}

void
my_fseek(FILE* f, const char* filename, long offset, int whence)
{
  if (fseek(f, offset, whence))
    fatalerr("Couldn't seek in %s", filename);
}

int
my_ftell(FILE* f, const char* filename)
{
  int rval = ftell(f);
  if (rval == -1)
    fatalerr("Couldn't ftell in %s", filename);
  return rval;
}

void
my_fclose(FILE* f, const char* filename)
{
  if (fclose(f))
    fatalerr("Couldn't close %s", filename);
}

void
my_fgets(char* buf, int sz, FILE* f, const char* filename)
{
  ++linenum;
  if (!fgets(buf, sz, f))
    {
      if (feof(f))
	buf[0] = 0;
      else
	fatalerr("Couldn't read from %s", filename);
    }
}

void
my_fread(void* buf, unsigned int sz, FILE* f, const char* filename)
{
  if (fread(buf, 1, sz, f) != sz)
    fatalerr("Couldn't read from %s", filename);
}

void
fput_str(FILE* f, const char* filename, const char* str)
{
  if (fputs(str, f) == EOF)
    fatalerr("Couldn't write to %s", filename);
}

void
fput_data(FILE* f, const char* filename, void* buf, size_t size, size_t count)
{
  if (fwrite(buf, size, count, f) != count)
    fatalerr("Couldn't write to %s", filename);
}

void
fput_dword(FILE* f, const char* filename, int dword)
{
  fput_data(f, filename, &dword, 4, 1);
}
//]]]

//[[[ high-level io
int
grabnumber_maybe_nl(const char** p, int expect_newline)
{
  const char* q = *p;
  int neg;
  if (*q == '-')
    {
      neg = -1;
      ++q;
    }
  else
    neg = 1;

  int tot = 0;
  while (*q >= '0' && *q <= '9')
    tot = (10 * tot) + (*q++ - '0');

  if (*q == ';')
    {
      if (expect_newline)
	fatal("Expected number to terminate line, found ';': \"%s\"", *p);
      ++q;
    }
  else if (expect_newline)
    {
      if ((*q == '\n' && q[1] == '\r')
	  || (*q == '\r' && q[1] == '\n'))
	q += 2;
      else if (*q == '\n' || *q == '\r')
	q += 1;
      else
	fatal("Expected number, got \"%s\"", *p);
    }
  else
    fatal("Expected number terminated by ';', got \"%s\"", *p);

  *p = q;
  return neg * tot;
}

int
grabnumber(const char** p)
{
  return grabnumber_maybe_nl(p, 0);
}

int
grabhexnumber(const char** p)
{
  int hex_seen = 0;

  const char* q = *p;
  if (*q == ';')
    {
      *p = q + 1;
      return 0;
    }

  if (*q == '0' && (q[1] == 'x' || q[1] == 'X'))
    {
      q += 2;
      hex_seen = 1;
    }	// otherwise, we'll require an 'h' at the end

  if (*q == '-' && q[1] == '1')
    {
      if (q[2] == ';')
	q += 3;
      else if (q[2] == '\n')
	q += 2;
      else
	fatal("Expected hex number, got \"%s\"", *p);

      *p = q;
      return -1;
    }

  if (*q == '0')
    {
      if (q[1] == ';')
	{
	  q += 2;
	  *p = q;
	  return 0;
	}
      else if (q[1] == '\n')
	{
	  q += 1;
	  *p = q;
	  return 0;
	}
    }

  int tot = 0;
  while (1)
    {
      char c = *q;
      if (c >= '0' && c <= '9')
	c -= '0';
      else if (c >= 'A' && c <= 'F')
	c -= 'A' - 10;
      else if (c >= 'a' && c <= 'f')
	c -= 'a' - 10;
      else if (c == 'h')
	{
	  if (q[1] == ';')
	    q += 2;
	  else if (q[1] == '\n')
	    q += 1;
	  else
	    fatal("Expected hex number, got \"%s\"", *p);

	  break;
	}
      else if ((c == ';' || c == '\n') && hex_seen)
	{
	  if (c == ';')
	    q += 1;
	  break;
	}
      else
	fatal("Expected hex number, got \"%s\"", *p);

      tot = (16 * tot) + c;
      ++q;
    }

  *p = q;
  return tot;
}

int
grabbits(const char** p, int num, const char* name)
{
  int i = 0;
  unsigned int tot = 0;
  for (i = 1; i <= num; ++i)
    {
      int bit = grabnumber(p);
      if (bit < 0 || bit > 3)
	fatal("Expected 0..1 for %s#%d, got %d", name, i, bit);
      tot = (tot << 1) | (unsigned int)bit;
    }
  return tot;
}

int
grabtriads(const char** p, int num, const char* name)
{
  int i, tot = 0;
  for (i = 1; i <= num; ++i)
    {
      int triad = grabnumber(p);
      if (triad < 0 || triad > 7)
	fatal("Expected 0..7 for %s#%d, got %d", name, i, triad);
      tot = (tot << 3) | triad;
    }
  return tot;
}

int
grabtaystes(const char** p, int num, const char* name)
{
  int i, tot = 0;
  for (i = 1; i <= num; ++i)
    {
      int tayste = grabnumber(p);
      if (tayste < 0 || tayste > 3)
	fatal("Expected 0..3 for %s#%d, got %d", name, i, tayste);
      tot = (tot | tayste) << 2;	// Can't possibly be right, but that's the assembly version does
    }
  return tot;
}

const char*
grabstring(const char** p, char* r)
{
  const char* q = *p;
  if (*q == '"')
    {
      ++q;
      while (1)
	switch (*r++ = *q++)
	  {
	    case '"':
	      if (*q == '"')
		++q;
	      else if (*q == ';')
		{
		  ++q;
		  --r;
		  goto epilogue;
		}
	      else if (*q == '\n')
		goto epilogue;
	      break;

	    case '\\':
	      if (*q == '\\' || *q == 'n')
		{
		  ++q;
		  r[-1] = '\n';	// Within quotes, both \\ and \n become newlines
		}
	      break;

	    case 0:
	      fatal("Expected quoted string, got \"%s\"", *p);
	  }
    }
  else
    {
      while (1)
	switch (*r++ = *q++)
	  {
	    case ';':
	    case '\n':
	      --r;
	      goto epilogue;
	    case 0:
	      goto epilogue;

	    case '\\':
	      if (*q == 'n')
		{
		  ++q;
		  r[-1] = '\n';	// Outside quotes, just \n does
		}
	      break;
	  }
    }

 epilogue:
  *p = q;
  *r = 0;
  return r;
}
//]]]
