#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef char ch;
typedef signed s;
typedef unsigned u;

#define LINELEN 80
#define INBUFLEN 4096
#define BUFSIZE 4194304
#define NEWLINE 10

ch buf[BUFSIZE];
ch currline[LINELEN];
ch inbuf[INBUFLEN];

extern void readline(void);
extern void append(void);
extern void insert(void);
extern void delete(void);
extern void search(void);

void readline(void) {
  ch *p = (ch *) inbuf;
  for (s i = 0; i < INBUFLEN - 1; i++) {
    if (feof(stdin))
      break;
    ch x = fgetc(stdin);
    if (x == NEWLINE)
      break;
    (*p++) = x;
  }
  (*p++) = 0;
}

void parse(const ch *fname) {
  ch *p = (ch *) buf;
  FILE *g = fopen(fname, "r");
  while (!feof(g)) {
    ch x = fgetc(g);
    (*p++) = x;
  }
  (*p++) = EOF;
  fclose(g);
}

s findlastline(void) {
  ch *p = (ch *) buf;
  s oldix = 0;
  s newix = 0;
  for (s ix = 0; ix < BUFSIZE; ix++) {
    if (p[ix] == EOF)
      break;
    if (p[ix] == 0 || p[ix] == NEWLINE) {
      oldix = newix;
      newix = ix;
    }
  }
  return oldix;
}

void backline(const ch *fname) {
  parse(fname);
  s lastline = findlastline();
  FILE *g = fopen(fname, "w");
  for (s i = 0; i < lastline; i++) {
    fputc(buf[i], stdout);
    fputc(buf[i], g);
  }
  fputc(NEWLINE, stdout);
  fclose(g);
}

int main(void) {
  const ch fname[] = "/tmp/untitled.txt";
  FILE *f = fopen(fname, "a");
  while (!feof(stdin)) {
    readline();
    if (!strcmp(inbuf, ".")) {
      fclose(f);
      backline(fname);
      f = fopen(fname, "a");
      fprintf(f, "\n");
      continue;
    }
    if (strlen(inbuf) > 1)
    fprintf(f, "%s\n", inbuf);
  }
  fclose(f);
  return 0;
}

