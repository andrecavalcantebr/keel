/*
   FILE: output.k
   DESC: Where a phase that stops before the C compiler writes
   AUTHOR: Andre Cavalcante with AI Partner
   DATE: Dec, 2026
   LICENSE: GPL v3
 */
module output;
/* tool/output.k — where a phase that stops before the C compiler writes
 * (cgen-tool-spec §4.2): `stdout`, or the file of `-o` as gcc reads it with
 * `-E`; `-o -` is `stdout`. The file follows the writing rules of §6: an
 * identical file is not touched (unless `-f`: then it is written, and its timestamp moves), and the bytes go to a temporary in the same
 * directory that is then renamed over it. */
import_c <stdio.h>;
import_c <stdlib.h>;
import_c <string.h>;
import_c <unistd.h>;
import_c <fcntl.h>;
import_c <errno.h>;
import_c <sys/stat.h>;
import_c <stdbool.h>;
import_c <stddef.h>;
import_c "tool/tool_types.h";

priv bool force_write;   /* -f: write even when the content is the same (cgen-tool-spec §4.1) */

pub void force(bool on) { force_write = on; }

priv bool same_content(const char *path, const char *data, size_t n) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    bool same = true;
    char buf[4096];
    size_t seen = 0, got;
    while (same && (got = fread(buf, 1, sizeof buf, f)) > 0) {
        if (seen + got > n || memcmp(buf, data + seen, got) != 0) same = false;
        seen += got;
    }
    fclose(f);
    return same && seen == n;
}

/* Returns 0, or 2 after reporting write-failure. */
pub int write(const char *path, const char *data, size_t n) {
    if (path == NULL || strcmp(path, "-") == 0) {
        if (n && fwrite(data, 1, n, stdout) != n) goto stdout_failed;
        if (fflush(stdout) != 0) goto stdout_failed;
        return 0;
    }
    if (!force_write && same_content(path, data, n)) return 0;
    /* a short name in the same directory, so that it never adds to the length of the file's own name
       (the file systems take 255 bytes per component, E01) */
    const char *slash = strrchr(path, '/');
    size_t dir = slash ? (size_t)(slash - path) + 1 : 0;
    char *tmp = malloc(dir + 40);
    if (!tmp) goto failed;
    snprintf(tmp, dir + 40, "%.*s.keel.%ld.tmp", (int)dir, path, (long)getpid());
    /* O_EXCL: never follow a symlink or reuse a file planted under the
       predictable temporary name. */
    int fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (fd < 0 && errno == EEXIST) {
        /* the leftover of a cgen that crashed between open and rename, with the same pid (pid reuse,
           small container namespaces). Only a regular file of our own is a leftover: a symlink or a
           file of someone else is what O_EXCL is there to refuse, and stays refused. */
        struct stat st;
        if (lstat(tmp, &st) == 0 && S_ISREG(st.st_mode) && st.st_uid == geteuid() && unlink(tmp) == 0)
            fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0666);
    }
    FILE *f = fd < 0 ? NULL : fdopen(fd, "wb");
    if (!f) { if (fd >= 0) { close(fd); remove(tmp); } free(tmp); goto failed; }
    bool ok = (n == 0 || fwrite(data, 1, n, f) == n);
    ok = (fclose(f) == 0) && ok;
    if (!ok || rename(tmp, path) != 0) { remove(tmp); free(tmp); goto failed; }
    free(tmp);
    return 0;
failed:
    fprintf(stderr, "cgen: error: cannot write '%s' [write-failure]\n", path);
    return 2;
stdout_failed:
    fprintf(stderr, "cgen: error: cannot write the standard output [write-failure]\n");
    return 2;
}
