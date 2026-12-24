#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "buffer.h"
#include "deconstruct.h"
#include "file.h"

static Var *create_var(char *value)
{
  Var *f = (Var*)malloc(sizeof(Var));
  if(f == NULL) {
    return NULL;
  }

  f->value = (char*)malloc(strlen(value) + 1);
  strcpy(f->value, value);
  f->next = NULL;

  return f;
}

static void push_var(Var **head, char *value)
{
  Var *new = create_var(value);

  // create if it doesn't exist
  if(*head == NULL) {
    *head = new;
    return;
  }

  Var *curr = *head;
  while(curr->next != NULL) {
    curr = curr->next;
  }

  curr->next = new;
}

static void free_var(Var *f)
{
  if(f == NULL) {
    return;
  }

  Var *next = f->next;
  free(f->value);
  free(f);
  free_var(next);  // Recursively free the rest
}


char *deconstruct_replace(char *line)
{
  if(line == NULL) {
    return NULL;
  }

  char *trimmed = remove_leading_spaces(line);
  if(strncmp(trimmed, ".[", 2) != 0) {
    return line;
  }

  // names between .[ and the first ]
  char *names = trimmed + 2;
  char *close = strchr(names, ']');
  if(close == NULL) {
    return line;
  }

  // it is only destructuring if an assignment follows
  char *arrow = remove_leading_spaces(close + 1);
  if(strncmp(arrow, "<-", 2) != 0) {
    return line;
  }

  Var *vars = NULL;
  char *name = malloc(close - names + 1);
  int name_len = 0;
  for(char *p = names; p <= close; p++) {
    if(*p == ' ' || *p == '\t') continue;

    if(*p == ',' || p == close) {
      name[name_len] = '\0';
      name_len = 0;
      push_var(&vars, name);
      continue;
    }

    name[name_len++] = *p;
  }
  free(name);

  // First: assign RHS to temp variable (evaluated once)
  Buffer *buf = buffer_init();
  buffer_append(buf, ".destructure_tmp_ ");
  size_t len = strlen(arrow);
  if(len > 0 && arrow[len - 1] == '\n') {
    arrow[len - 1] = '\0';
  }
  buffer_append(buf, arrow);

  // Then: extract each element from the temp variable
  int i = 1;
  for(Var *current = vars; current != NULL; current = current->next) {
    char str[48];
    snprintf(str, sizeof(str), " <- .destructure_tmp_[[%d]]", i);
    buffer_append(buf, "\n");
    buffer_append(buf, current->value);
    buffer_append(buf, str);
    i++;
  }

  char *result = strdup(buf->data);
  buffer_free(buf);
  free_var(vars);
  return result;
}
