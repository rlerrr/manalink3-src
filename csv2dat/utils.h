#ifndef UTILS_H
#define UTILS_H 1

#include <stdio.h>

// Highest usable number in expansions.h is 8 less than this, because of the 8 format expansions
#define EXPANSIONS	219

// not alterable; there's a variable expected immediately after the end of cards_data
#define MAXCARDS	30000

// diagnostics
extern int linenum;	// set to 0 to begin tracking, -1 to stop
extern const char* line;	// set to a buffer to begin tracking, NULL to stop

void warning(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void fatal(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void fatalerr(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

// memory
void* my_malloc(int sz, const char* dest_name);
void* my_malloc0(int sz, const char* dest_name);
void* my_memmem(const void* haystack, size_t haystacklen, const void* needle, size_t needlelen);

// low-level io
void my_fopen(FILE** f, const char* filename, const char* mode);
void my_fseek(FILE* f, const char* filename, long offset, int whence);
int my_ftell(FILE* f, const char* filename);
void my_fclose(FILE* f, const char* filename);
void my_fgets(char* buf, int sz, FILE* f, const char* filename);
void my_fread(void* buf, unsigned int sz, FILE* f, const char* filename);
void fput_str(FILE* f, const char* filename, const char* str);
void fput_data(FILE* f, const char* filename, void* buf, size_t size, size_t count);
void fput_dword(FILE* f, const char* filename, int dword);

// high-level io
int grabnumber_maybe_nl(const char** p, int expect_newline);
int grabnumber(const char** p);
int grabhexnumber(const char** p);
int grabbits(const char** p, int num, const char* name);
int grabtriads(const char** p, int num, const char* name);
int grabtaystes(const char** p, int num, const char* name);
const char* grabstring(const char** p, char* r);

#endif
