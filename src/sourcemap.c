#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <ctype.h>

#include "log.h"
#include "sourcemap.h"

// Opening of a raw string whose quote is at p, such as r"---(
// Returns its length from the quote, 0 if it is not a raw string.
static int open_raw(const char *line, const char *p, StringState *state)
{
  if(*p == '`' || p == line || (p[-1] != 'r' && p[-1] != 'R')) return 0;
  // the r must not be the end of a name
  if(p - 1 > line && (isalnum((unsigned char)p[-2]) || p[-2] == '_' || p[-2] == '.')) return 0;

  const char *q = p + 1;
  int dashes = 0;
  while(*q == '-') {
    dashes++;
    q++;
  }

  char close = *q == '(' ? ')' : *q == '[' ? ']' : *q == '{' ? '}' : 0;
  if(close == 0) return 0;

  state->quote = *p;
  state->close = close;
  state->dashes = dashes;
  return q - p + 1;
}

// Moves state to the end of the line.
// Returns 1 if the line has a comment.
static int scan_line(const char *line, StringState *state)
{
  const char *p = line;
  while(*p != '\0') {
    if(state->quote == 0) {
      if(*p == '#') return 1;
      if(*p == '"' || *p == '\'' || *p == '`') {
        int raw = open_raw(line, p, state);
        if(raw > 0) {
          p += raw;
          continue;
        }
        state->quote = *p;
        state->close = 0;
      }
      p++;
      continue;
    }

    if(state->close != 0) {
      if(*p == state->close) {
        const char *q = p + 1;
        int dashes = 0;
        while(dashes < state->dashes && *q == '-') {
          dashes++;
          q++;
        }
        if(dashes == state->dashes && *q == state->quote) {
          state->quote = 0;
          state->close = 0;
          p = q;
        }
      }
      p++;
      continue;
    }

    if(*p == '\\' && p[1] != '\0') {
      p += 2;
      continue;
    }
    if(*p == state->quote) state->quote = 0;
    p++;
  }
  return 0;
}

char *add_sourcemap(char *line, int line_number, char *filename, StringState *state)
{
  // there's a special comment in the R code that we don't want to touch
  if(scan_line(line, state)) {
    return line;
  }

  // the line ends inside a string: a comment would become part of its value
  if(state->quote != 0) {
    return line;
  }

  char *p = line;
  while(*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
  if(*p == '\0') {
    return line;
  }

  char *line_str = NULL;
  int line_ast = asprintf(&line_str, "# %s:%d", filename, line_number);
  if(line_ast == -1) {
    LOG_ERROR("Failed to allocate memory");
    return NULL;
  }

  size_t len = strlen(line);
  int add_new_line = (len == 0 || line[len - 1] != '\n') ? 1 : 0;

  char *new_line = malloc(strlen(line) + strlen(line_str) + 2 + add_new_line);
  snprintf(new_line, strlen(line) + strlen(line_str) + 2 + add_new_line, "%s %s", line, line_str);
  if(add_new_line) {
    strcat(new_line, "\n");
  }
  free(line);
  free(line_str);
  return new_line;
}
