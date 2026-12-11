/*
   FILE: read_source.k
   DESC: Reads a source file into memory
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module read_source;

import_c <stdio.h>;
import_c <stdlib.h>;
import_c <errno.h>;
import_c <unistd.h>;
import_c <sys/stat.h>;
import_c <stdbool.h>;
import_c "tool/tool_types.h";

pub bool read(keel_arena *arena, const char *path, keel_buffer_char *out) {
    FILE *file = fopen(path, "rb");
    if (!file) {
        fprintf(stderr, "cgen: error: cannot open file '%s' [source-not-found]\n", path);
        return false;
    }

    int fd = fileno(file);
    if (fd == -1) {
        fclose(file);
        fprintf(stderr, "cgen: error: cannot get file descriptor for '%s' [source-not-found]\n", path);
        return false;
    }

    struct stat st;
    if (fstat(fd, &st) == -1) {
        fclose(file);
        fprintf(stderr, "cgen: error: cannot stat file '%s' [source-not-found]\n", path);
        return false;
    }

    if (st.st_size < 0) {
        fclose(file);
        fprintf(stderr, "cgen: error: invalid file size for '%s' [source-not-found]\n", path);
        return false;
    }

    size_t size = (size_t)st.st_size;

    char *buffer = cgen_alloc(arena, size ? size : 1, 1, 1, false, "source");
    if (!buffer) {
        fclose(file);
        return false;
    }

    size_t bytes_read = fread(buffer, 1, size, file);
    fclose(file);

    if (bytes_read != size) {
        fprintf(stderr, "cgen: error: short read from file '%s' [source-not-found]\n", path);
        return false;
    }

    out->ptr = buffer;
    out->len = size;
    out->cap = size;
    return true;
}