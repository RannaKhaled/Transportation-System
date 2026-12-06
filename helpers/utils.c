#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <limits.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include "utils.h"

#define QUOTE_LEN 4096

User currentUser;

static void trim(char *s) {
    char *p = s;
    while (isspace((unsigned char)*p)) p++;
    memmove(s, p, strlen(p) + 1);
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
}

void readLine(const char *prompt, char *buf, size_t size) {
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        if (!fgets(buf, size, stdin)) {
            printf("\nInput closed. Goodbye!\n");
            exit(0);
        }
        if (!strchr(buf, '\n') && !feof(stdin)) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF);
            printf("Input is too long (max %zu characters). Try again.\n", size - 2);
            continue;
        }
        trim(buf);
        return;
    }
}

void readNonEmpty(const char *prompt, char *buf, size_t size) {
    while (1) {
        readLine(prompt, buf, size);
        if (buf[0]) return;
        printf("This field cannot be empty.\n");
    }
}

int readInt(const char *prompt, int min, int max) {
    char buf[64];
    while (1) {
        readLine(prompt, buf, sizeof(buf));
        if (!buf[0]) {
            printf("Input cannot be empty. Please enter a number.\n");
            continue;
        }
        if (buf[0] == '-' && isdigit((unsigned char)buf[1])) {
            printf("Negative numbers are not allowed.\n");
            continue;
        }
        int digitsOnly = 1;
        for (char *p = buf; *p; p++)
            if (!isdigit((unsigned char)*p)) digitsOnly = 0;
        if (!digitsOnly) {
            printf("Invalid input: please enter digits only (no letters or symbols).\n");
            continue;
        }
        long value = strlen(buf) > 9 ? -1 : atol(buf);
        if (value < min || value > max) {
            printf("Please enter a number between %d and %d.\n", min, max);
            continue;
        }
        return (int)value;
    }
}

int askYesNo(const char *prompt) {
    char buf[16];
    while (1) {
        readLine(prompt, buf, sizeof(buf));
        if (!strcasecmp(buf, "y") || !strcasecmp(buf, "yes")) return 1;
        if (!strcasecmp(buf, "n") || !strcasecmp(buf, "no")) return 0;
        printf("Please answer y or n.\n");
    }
}

void pressEnter(void) {
    char buf[INPUT_LEN];
    readLine("\nPress Enter to continue...", buf, sizeof(buf));
}

const char *q(const char *s) {
    static char pool[8][QUOTE_LEN];
    static int next = 0;
    char *out = pool[next];
    next = (next + 1) % 8;

    size_t n = 0;
    out[n++] = '\'';
    for (; *s && n < QUOTE_LEN - 6; s++) {
        if (*s == '\'') {
            memcpy(out + n, "'\\''", 4);
            n += 4;
        } else {
            out[n++] = *s;
        }
    }
    out[n++] = '\'';
    out[n] = '\0';
    return out;
}

static int execCmd(int asRoot, const char *display, const char *cmd) {
    if (!display) display = cmd;
    if (display[0]) {
        int color = isatty(STDOUT_FILENO);
        if (asRoot)
            printf("%s[root]# %s%s\n", color ? "\033[1;33m" : "", display, color ? "\033[0m" : "");
        else
            printf("%s[%s]$ %s%s\n", color ? "\033[1;36m" : "", currentUser.linuxUser, display, color ? "\033[0m" : "");
    }
    fflush(stdout);

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return -1;
    }
    if (pid == 0) {
        int fd = open("/dev/null", O_RDONLY);
        if (fd >= 0) {
            dup2(fd, STDIN_FILENO);
            close(fd);
        }
        if (asRoot)
            execlp("bash", "bash", "-c", cmd, (char *)NULL);
        else
            execlp("runuser", "runuser", "-u", currentUser.linuxUser, "--", "bash", "-c", cmd, (char *)NULL);
        perror("exec");
        _exit(127);
    }

    int status;
    while (waitpid(pid, &status, 0) < 0)
        if (errno != EINTR) return -1;
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

int runUser(const char *cmd) { return execCmd(0, NULL, cmd); }
int runUserShow(const char *display, const char *cmd) { return execCmd(0, display, cmd); }
int runRoot(const char *cmd) { return execCmd(1, NULL, cmd); }
int runRootQuiet(const char *cmd) { return execCmd(1, "", cmd); }

int userPathExists(const char *path) {
    char cmd[CMD_LEN];
    snprintf(cmd, sizeof(cmd), "test -e %s || test -L %s", q(path), q(path));
    return execCmd(0, "", cmd) == 0;
}

int isAdmin(void) {
    return strcmp(currentUser.role, "admin") == 0;
}

static int prependPart(char *rest, size_t size, const char *part) {
    size_t a = strlen(part), b = strlen(rest);
    if (a + b >= size) return 0;
    memmove(rest + a, rest, b + 1);
    memcpy(rest, part, a);
    return 1;
}

int resolvePath(const char *path, char *out) {
    char work[RESOLVED_LEN], rest[RESOLVED_LEN] = "", real[PATH_MAX], cwd[PATH_MAX];
    struct stat st;

    if (path[0] == '/') {
        snprintf(work, sizeof(work), "%s", path);
    } else {
        if (!getcwd(cwd, sizeof(cwd)) || strlen(cwd) + strlen(path) + 2 > sizeof(work)) return 0;
        snprintf(work, sizeof(work), "%s/%s", cwd, path);
    }
    size_t n = strlen(work);
    while (n > 1 && work[n - 1] == '/') work[--n] = '\0';

    if (lstat(work, &st) == 0 && S_ISLNK(st.st_mode)) {
        char *slash = strrchr(work, '/');
        prependPart(rest, sizeof(rest), slash);
        if (slash == work) slash[1] = '\0';
        else *slash = '\0';
    }

    while (!realpath(work, real)) {
        char *slash = strrchr(work, '/');
        if (!slash || !strcmp(slash + 1, "..")) return 0;
        if (slash[1] && strcmp(slash + 1, ".") && !prependPart(rest, sizeof(rest), slash)) return 0;
        if (slash == work) slash[1] = '\0';
        else *slash = '\0';
    }

    if (!strcmp(real, "/")) real[0] = '\0';
    if (strlen(real) + strlen(rest) >= RESOLVED_LEN) return 0;
    strcpy(out, real);
    strcat(out, rest);
    if (!out[0]) strcpy(out, "/");
    return 1;
}

int isInside(const char *resolved, const char *base) {
    size_t n = strlen(base);
    return strncmp(resolved, base, n) == 0 && (resolved[n] == '\0' || resolved[n] == '/');
}

int checkWritePath(const char *path) {
    char resolved[RESOLVED_LEN];
    if (!resolvePath(path, resolved)) {
        printf("Invalid path: %s\n", path);
        return 0;
    }
    const char *base = isAdmin() ? BASE_DIR : currentUser.home;
    if (!isInside(resolved, base)) {
        printf("Access denied: %s users can only work inside %s\n", currentUser.role, base);
        return 0;
    }
    return 1;
}

int checkNotProtected(const char *path) {
    char resolved[RESOLVED_LEN], parent[RESOLVED_LEN];
    if (!resolvePath(path, resolved)) {
        printf("Invalid path: %s\n", path);
        return 0;
    }
    snprintf(parent, sizeof(parent), "%s", resolved);
    char *slash = strrchr(parent, '/');
    if (slash) *slash = '\0';

    const char *systemDirs[] = {BASE_DIR, ADMIN_DIR, DRIVERS_DIR, PASSENGERS_DIR, PUBLIC_DIR, ADMIN_DIR "/archive"};
    int isSystem = 0;
    for (int i = 0; i < 6; i++)
        if (!strcmp(resolved, systemDirs[i])) isSystem = 1;
    if (!strcmp(parent, DRIVERS_DIR) || !strcmp(parent, PASSENGERS_DIR)) isSystem = 1;

    if (isSystem) {
        printf("Not allowed: '%s' is a system or user home folder and cannot be deleted or moved.\n", path);
        return 0;
    }
    return 1;
}

void printHeader(const char *title) {
    char cwd[PATHBUF];
    if (!getcwd(cwd, sizeof(cwd))) strcpy(cwd, "?");
    printf("\n==================================================\n");
    printf("   Transportation System - %s Menu\n", title);
    printf("==================================================\n");
    printf(" User: %s (%s) | Linux user: %s\n", currentUser.username, currentUser.role, currentUser.linuxUser);
    printf(" Current folder: %s\n", cwd);
    printf("--------------------------------------------------\n");
}

void accessDenied(int option) {
    printf("Access denied: option %d is not allowed for the %s role.\n", option, currentUser.role);
}
