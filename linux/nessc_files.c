#include "nessc_common.h"
#include "nessc_files.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/inotify.h>
#include <sys/wait.h>
#include <unistd.h>
static int INO = -1;
static char ROOT[PATH_MAX];
void nessc_linux_run(const char *cmd, const char *arg) {
    pid_t p = fork();
    if (p == 0) {
        if (fork() == 0) { setsid(); execlp(cmd, cmd, arg, (char *)NULL); _exit(127); }
        _exit(0);
    }
    if (p > 0) waitpid(p, NULL, 0);
}
static int trash_info(const char *path, const char *info) {
    int fd = open(info, O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0600);
    FILE *f = fd >= 0 ? fdopen(fd, "w") : NULL;
    if (!f) return 0;
    char when[32];
    time_t t = time(NULL);
    strftime(when, sizeof when, "%Y-%m-%dT%H:%M:%S", localtime(&t));
    fputs("[Trash Info]\nPath=", f);
    for (const unsigned char *s = (const unsigned char *)path; *s; s++) fprintf(f, isalnum(*s) || strchr("/-_.~", *s) ? "%c" : "%%%02X", *s);
    fprintf(f, "\nDeletionDate=%s\n", when);
    return fclose(f) == 0;
}
int nessc_linux_trash(const char *path) {
    char parent[PATH_MAX], real[PATH_MAX], full[PATH_MAX + 320], can[PATH_MAX], info[PATH_MAX + 320], to[PATH_MAX + 320];
    const char *data = getenv("XDG_DATA_HOME"), *home = getenv("HOME"), *slash = strrchr(path, '/'), *name = slash ? slash + 1 : path;
    if (!*name || !home) return -1;
    snprintf(parent, sizeof parent, "%.*s", slash ? NESSC_MAX(1, (int)(slash - path)) : 1, slash ? path : ".");
    if (!realpath(parent, real)) return -1;
    snprintf(full, sizeof full, "%s/%.255s", strcmp(real, "/") ? real : "", name);
    nessc_app_support_dir(can, sizeof can);
    if (data && *data) snprintf(can, sizeof can, "%s/Trash", data);
    else snprintf(can, sizeof can, "%s/.local/share/Trash", home);
    mkdir(can, 0700);
    snprintf(to, sizeof to, "%s/files", can);
    mkdir(to, 0700);
    snprintf(to, sizeof to, "%s/info", can);
    mkdir(to, 0700);
    for (int i = 1; i < 1000; i++) {
        char n[16] = "";
        struct stat st;
        if (i > 1) snprintf(n, sizeof n, ".%d", i);
        snprintf(info, sizeof info, "%s/info/%.240s%s.trashinfo", can, name, n);
        snprintf(to, sizeof to, "%s/files/%.240s%s", can, name, n);
        if (lstat(to, &st) == 0) continue;
        if (!trash_info(full, info)) { if (errno == EEXIST) continue; return -1; }
        if (rename(full, to) == 0) return 0;
        unlink(info);
        return -1;
    }
    return -1;
}
int nessc_linux_resource(const char *name, char *out, size_t cap) {
    char exe[PATH_MAX] = { 0 };
    char *slash = readlink("/proc/self/exe", exe, sizeof exe - 1) > 0 ? strrchr(exe, '/') : NULL;
    static const char *const WHERE[] = { "/share", "", "/../share/" APP_NAME };
    if (!slash) return 0;
    *slash = 0;
    for (size_t i = 0; i < NESSC_COUNT_OF(WHERE); i++) {
        int n = snprintf(out, cap, "%s%s/%s", exe, WHERE[i], name);
        if (n > 0 && (size_t)n < cap && access(out, R_OK) == 0) return 1;
    }
    return 0;
}
static void watch_tree(const char *dir) {
    if (inotify_add_watch(INO, dir, IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO | IN_ONLYDIR | IN_DONT_FOLLOW) < 0) return;
    DIR *d = opendir(dir);
    for (struct dirent *de; d && (de = readdir(d));) {
        char p[PATH_MAX];
        struct stat st;
        if (!strcmp(de->d_name, ".") || !strcmp(de->d_name, "..") || !strcmp(de->d_name, ".git")) continue;
        if (snprintf(p, sizeof p, "%s/%s", dir, de->d_name) >= (int)sizeof p) continue;
        if (de->d_type == DT_DIR || (de->d_type == DT_UNKNOWN && !lstat(p, &st) && S_ISDIR(st.st_mode))) watch_tree(p);
    }
    if (d) closedir(d);
}
int nessc_linux_watch(const char *root) {
    if (INO >= 0) close(INO);
    INO = root && *root ? inotify_init1(IN_NONBLOCK | IN_CLOEXEC) : -1;
    if (INO < 0) return -1;
    snprintf(ROOT, sizeof ROOT, "%s", root);
    watch_tree(ROOT);
    return INO;
}
int nessc_linux_watch_read(void) {
    _Alignas(struct inotify_event) char buf[8192];
    int hit = 0, folder = 0;
    for (ssize_t n; (n = read(INO, buf, sizeof buf)) > 0;)
        for (ssize_t i = 0; i < n;) {
            const struct inotify_event *e = (const void *)(buf + i);
            hit = 1;
            folder |= e->mask & IN_ISDIR && e->mask & (IN_CREATE | IN_MOVED_TO);
            i += (ssize_t)(sizeof *e + e->len);
        }
    if (folder) watch_tree(ROOT);
    return hit;
}
