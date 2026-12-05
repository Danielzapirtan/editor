#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  char **lines;
  size_t count;
  size_t capacity;
} Document;

static int read_line(FILE *stream, char **line) {
  size_t length = 0;
  size_t capacity = 128;
  char *buffer = malloc(capacity);
  if (!buffer)
    return -1;

  int ch;
  while ((ch = fgetc(stream)) != EOF && ch != '\n') {
    if (length + 1 >= capacity) {
      if (capacity > (size_t)-1 / 2) {
        free(buffer);
        return -1;
      }
      capacity *= 2;
      char *grown = realloc(buffer, capacity);
      if (!grown) {
        free(buffer);
        return -1;
      }
      buffer = grown;
    }
    buffer[length++] = (char)ch;
  }

  if (ch == EOF && ferror(stream)) {
    free(buffer);
    return -1;
  }
  if (ch == EOF && length == 0) {
    free(buffer);
    return 0;
  }
  if (length > 0 && buffer[length - 1] == '\r')
    length--;
  buffer[length] = '\0';
  *line = buffer;
  return 1;
}

static char *copy_string(const char *text) {
  size_t length = strlen(text) + 1;
  char *copy = malloc(length);
  if (copy)
    memcpy(copy, text, length);
  return copy;
}

static int reserve_lines(Document *document, size_t needed) {
  if (needed <= document->capacity)
    return 0;

  size_t capacity = document->capacity ? document->capacity : 16;
  while (capacity < needed) {
    if (capacity > (size_t)-1 / 2)
      return -1;
    capacity *= 2;
  }
  if (capacity > (size_t)-1 / sizeof(*document->lines))
    return -1;

  char **lines = realloc(document->lines, capacity * sizeof(*lines));
  if (!lines)
    return -1;
  document->lines = lines;
  document->capacity = capacity;
  return 0;
}

static int insert_line(Document *document, size_t index, const char *text) {
  char *line = copy_string(text);
  if (!line)
    return -1;
  if (reserve_lines(document, document->count + 1) != 0) {
    free(line);
    return -1;
  }

  memmove(&document->lines[index + 1], &document->lines[index],
          (document->count - index) * sizeof(*document->lines));
  document->lines[index] = line;
  document->count++;
  return 0;
}

static int load_document(Document *document, const char *path) {
  FILE *file = fopen(path, "r");
  if (!file) {
    if (errno == ENOENT)
      return 0;
    perror(path);
    return -1;
  }

  char *line;
  int result;
  while ((result = read_line(file, &line)) == 1) {
    if (insert_line(document, document->count, line) != 0) {
      free(line);
      fprintf(stderr, "editor: out of memory while loading %s\n", path);
      fclose(file);
      return -1;
    }
    free(line);
  }

  if (result < 0) {
    fprintf(stderr, "editor: could not read %s\n", path);
    fclose(file);
    return -1;
  }
  if (fclose(file) != 0) {
    perror(path);
    return -1;
  }
  return 0;
}

static int save_document(const Document *document, const char *path) {
  FILE *file = fopen(path, "w");
  if (!file) {
    perror(path);
    return -1;
  }

  for (size_t i = 0; i < document->count; i++) {
    if (fprintf(file, "%s\n", document->lines[i]) < 0) {
      perror(path);
      fclose(file);
      return -1;
    }
  }
  if (fclose(file) != 0) {
    perror(path);
    return -1;
  }
  return 0;
}

static void print_lines(const Document *document, size_t first, size_t last) {
  for (size_t i = first; i < last; i++)
    printf("%zu\t%s\n", i + 1, document->lines[i]);
}

static void print_help(void) {
  puts("Commands:");
  puts("  p [N [M]]  print all lines or the inclusive range N through M");
  puts("  a          append lines");
  puts("  i N        insert lines before line N (or at end with N = count + 1)");
  puts("  r N        replace line N");
  puts("  d N [M]    delete line N or the inclusive range N through M");
  puts("  w          save");
  puts("  q          quit (save first if there are unsaved changes)");
  puts("  q!         quit and discard unsaved changes");
  puts("  h          show this help");
  puts("Enter a single . on its own line to finish adding or replacing text.");
}

static int parse_number(const char *text, size_t *number) {
  char *end;
  errno = 0;
  long value = strtol(text, &end, 10);
  if (errno || *text == '\0' || *end != '\0' || value < 1)
    return -1;
  *number = (size_t)value;
  return 0;
}

static int collect_lines(Document *document, size_t index, int replace,
                         int *changed) {
  char *line;
  puts("Enter text; a single . ends input.");
  for (;;) {
    int result = read_line(stdin, &line);
    if (result < 0) {
      fprintf(stderr, "editor: could not read input\n");
      return -1;
    }
    if (result == 0) {
      fprintf(stderr, "editor: input ended before the . terminator\n");
      return -1;
    }
    if (strcmp(line, ".") == 0) {
      free(line);
      break;
    }
    if (replace) {
      free(document->lines[index]);
      document->lines[index] = line;
      replace = 0;
      *changed = 1;
      index++;
    } else {
      if (insert_line(document, index, line) != 0) {
        free(line);
        fprintf(stderr, "editor: out of memory\n");
        return -1;
      }
      free(line);
      index++;
      *changed = 1;
    }
  }
  return 0;
}

static void free_document(Document *document) {
  for (size_t i = 0; i < document->count; i++)
    free(document->lines[i]);
  free(document->lines);
}

int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : "/tmp/untitled.txt";
  if (argc > 2) {
    fprintf(stderr, "usage: %s [file]\n", argv[0]);
    return 2;
  }

  Document document = {0};
  if (load_document(&document, path) != 0) {
    free_document(&document);
    return 1;
  }

  print_lines(&document, 0, document.count);
  int changed = 0;
  int status = 0;
  char *input;
  for (;;) {
    printf("editor> ");
    fflush(stdout);
    int result = read_line(stdin, &input);
    if (result < 0) {
      fprintf(stderr, "editor: could not read command\n");
      status = 1;
      break;
    }
    if (result == 0) {
      if (changed) {
        fprintf(stderr, "editor: unsaved changes; use w before quitting\n");
        status = 1;
      }
      break;
    }

    char *tokens[4];
    size_t token_count = 0;
    char *token = strtok(input, " \t");
    while (token && token_count < 4) {
      tokens[token_count++] = token;
      token = strtok(NULL, " \t");
    }

    if (token_count == 0) {
      free(input);
      continue;
    }

    int done = 0;
    if (strcmp(tokens[0], "h") == 0 && token_count == 1) {
      print_help();
    } else if (strcmp(tokens[0], "p") == 0 && token_count <= 3) {
      size_t first = 1, last = document.count;
      if (token_count >= 2) {
        if (parse_number(tokens[1], &first) != 0)
          first = 0;
        else if (token_count == 2)
          last = first;
      }
      if (token_count == 3 && parse_number(tokens[2], &last) != 0)
        last = 0;
      if (first == 0 || last == 0 || first > last ||
          last > document.count) {
        fprintf(stderr, "editor: invalid line range\n");
      } else {
        print_lines(&document, first - 1, last);
      }
    } else if ((strcmp(tokens[0], "a") == 0 && token_count == 1) ||
               (strcmp(tokens[0], "i") == 0 && token_count == 2)) {
      size_t index = document.count;
      if (strcmp(tokens[0], "i") == 0) {
        size_t number;
        if (parse_number(tokens[1], &number) != 0 ||
            number > document.count + 1) {
          fprintf(stderr, "editor: insertion line must be from 1 to %zu\n",
                  document.count + 1);
          free(input);
          continue;
        }
        index = number - 1;
      }
      if (collect_lines(&document, index, 0, &changed) == 0)
        print_lines(&document, 0, document.count);
    } else if (strcmp(tokens[0], "r") == 0 && token_count == 2) {
      size_t number;
      if (parse_number(tokens[1], &number) != 0 ||
          number > document.count) {
        fprintf(stderr, "editor: line number must be from 1 to %zu\n",
                document.count);
      } else if (collect_lines(&document, number - 1, 1, &changed) == 0) {
        print_lines(&document, 0, document.count);
      }
    } else if (strcmp(tokens[0], "d") == 0 && token_count <= 3 &&
               token_count >= 2) {
      size_t first, last;
      if (parse_number(tokens[1], &first) != 0 ||
          (token_count == 3 && parse_number(tokens[2], &last) != 0)) {
        fprintf(stderr, "editor: invalid line range\n");
      } else {
        if (token_count == 2)
          last = first;
        if (first > last || last > document.count) {
          fprintf(stderr, "editor: invalid line range\n");
        } else {
          for (size_t i = first - 1; i < last; i++)
            free(document.lines[i]);
          memmove(&document.lines[first - 1], &document.lines[last],
                  (document.count - last) * sizeof(*document.lines));
          document.count -= last - first + 1;
          changed = 1;
          print_lines(&document, 0, document.count);
        }
      }
    } else if (strcmp(tokens[0], "w") == 0 && token_count == 1) {
      if (save_document(&document, path) == 0) {
        changed = 0;
        printf("saved %s\n", path);
      }
    } else if (strcmp(tokens[0], "q") == 0 && token_count == 1) {
      if (changed)
        fprintf(stderr, "editor: unsaved changes; use w or q! to quit\n");
      else
        done = 1;
    } else if (strcmp(tokens[0], "q!") == 0 && token_count == 1) {
      done = 1;
    } else {
      fprintf(stderr, "editor: unknown command or invalid arguments (h for help)\n");
    }

    free(input);
    if (done)
      break;
  }

  free_document(&document);
  return status;
}
