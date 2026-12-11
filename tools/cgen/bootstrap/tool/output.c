/* output.c — generated from output.k by cgen, C11 profile. */
#include "output.h"
#line 1 "output.k"
























static bool output_force_write;

void output_force(bool on) { output_force_write = on; }

static bool output_same_content(const char *path, const char *data, size_t n) {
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


int output_write(const char *path, const char *data, size_t n) {
    if (path == NULL || strcmp(path, "-") == 0) {
        if (n && fwrite(data, 1, n, stdout) != n) goto stdout_failed;
        if (fflush(stdout) != 0) goto stdout_failed;
        return 0;
    }
    if (!output_force_write && output_same_content(path, data, n)) return 0;


    const char *slash = strrchr(path, '/');
    size_t dir = slash ? (size_t)(slash - path) + 1 : 0;
    char *tmp = malloc(dir + 40);
    if (!tmp) goto failed;
    snprintf(tmp, dir + 40, "%.*s.keel.%ld.tmp", (int)dir, path, (long)getpid());


    int fd = open(tmp, O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (fd < 0 && errno == EEXIST) {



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
