#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "utils.h"
#include "permissions.h"

static int validMode(const char *m) {
    size_t n = strlen(m);
    if (n == 0 || n > 30) return 0;
    if (strspn(m, "01234567") == n) return n == 3 || n == 4;

    const char *p = m;
    while (1) {
        p += strspn(p, "ugoa");
        if (*p != '+' && *p != '-' && *p != '=') return 0;
        p++;
        p += strspn(p, "rwxXst");
        if (*p == '\0') return 1;
        if (*p != ',') return 0;
        p++;
    }
}

static int askExistingPath(char *path, char *abs) {
    readNonEmpty("File/directory path: ", path, INPUT_LEN);
    if (!realpath(path, abs)) {
        printf("'%s' does not exist.\n", path);
        return 0;
    }
    if (!isInside(abs, BASE_DIR)) {
        printf("Access denied: only files inside %s can be managed.\n", BASE_DIR);
        return 0;
    }
    return 1;
}

void changePermissionsPrompt(void) {
    char path[INPUT_LEN], abs[PATH_MAX], mode[INPUT_LEN], cmd[CMD_LEN];
    if (!isAdmin()) {
        printf("Access denied: only the admin can change permissions.\n");
        return;
    }

    printf("1. Change who can read or edit a file or folder\n2. Show who can access a file or folder\n0. Back\n");
    int choice = readInt("Enter your choice: ", 0, 2);
    if (choice == 0) return;
    if (!askExistingPath(path, abs)) return;

    snprintf(cmd, sizeof(cmd), "ls -ld -- %s", q(abs));
    if (choice == 2) {
        runRoot(cmd);
        snprintf(cmd, sizeof(cmd), "getfacl -p -- %s", q(abs));
        runRoot(cmd);
        return;
    }

    printf("Current permissions:\n");
    runRoot(cmd);
    printf("Examples: 640, 755, 700, u+x, g-w, o=r\n");
    readNonEmpty("New permissions: ", mode, sizeof(mode));
    if (!validMode(mode)) {
        printf("Invalid permission value '%s'.\n", mode);
        return;
    }
    int recursive = askYesNo("Apply to everything inside (recursive)? (y/n): ");

    snprintf(cmd, sizeof(cmd), "chmod %s-- %s %s", recursive ? "-R " : "", mode, q(abs));
    if (runRoot(cmd) != 0) {
        printf("Failed to change permissions.\n");
        return;
    }
    printf("Permissions changed. New permissions:\n");
    snprintf(cmd, sizeof(cmd), "ls -ld -- %s", q(abs));
    runRoot(cmd);
}
