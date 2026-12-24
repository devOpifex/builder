#ifndef SOURCEMAP_H
#define SOURCEMAP_H

// Where a line starts or ends: in plain code, or inside a string that
// continues on the next line. Start each file with an empty one: {0}.
typedef struct {
  char quote;  // ' " or `, 0 outside strings
  char close;  // ) ] or } of a raw string, 0 for other strings
  int dashes;  // in r"---(...)---"
} StringState;

char *add_sourcemap(char *line, int line_number, char *filename, StringState *state);

#endif
