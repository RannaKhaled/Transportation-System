#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "utils.h"
#include "directory.h"

void listFilesPrompt(void) {
    char path[INPUT_LEN], cmd[CMD_LEN];
    readLine("Directory to list (press Enter for current folder): ", path, sizeof(path));
    if (!path[0]) strcpy(path, ".");
    snprintf(cmd, sizeof(cmd), "ls -la -- %s", q(path));
    runUser(cmd);
}

void createOrDeletePrompt(void) {
    char name[INPUT_LEN], cmd[CMD_LEN];
    printf("1. Create a folder\n2. Create a file\n3. Delete a file or folder\n0. Back\n");
    int choice = readInt("Enter your choice: ", 0, 3);
    if (choice == 0) return;

    readNonEmpty(choice == 3 ? "Name/path to delete: " : "Name/path to create: ", name, sizeof(name));
    if (!checkWritePath(name)) return;

    if (choice == 3) {
        if (!checkNotProtected(name)) return;
        if (!userPathExists(name)) {
            printf("'%s' does not exist (or you are not allowed to see it).\n", name);
            return;
        }
        if (!askYesNo("Are you sure you want to delete it? (y/n): ")) {
            printf("Cancelled.\n");
            return;
        }
        snprintf(cmd, sizeof(cmd), "rm -rf -- %s", q(name));
        runUser(cmd);
        if (userPathExists(name)) printf("Could not delete '%s' (permission denied).\n", name);
        else printf("'%s' deleted.\n", name);
        return;
    }

    if (userPathExists(name)) {
        printf("'%s' already exists.\n", name);
        return;
    }
    if (choice == 1) snprintf(cmd, sizeof(cmd), "mkdir -p -- %s", q(name));
    else snprintf(cmd, sizeof(cmd), "touch -- %s", q(name));

    if (runUser(cmd) == 0) printf("%s '%s' created.\n", choice == 1 ? "Folder" : "File", name);
    else printf("Could not create '%s'.\n", name);
}

void createSymbolicLinkPrompt(void) {
    char target[INPUT_LEN], link[INPUT_LEN], abs[PATH_MAX], cmd[CMD_LEN];
    printf("Example: share %s/policy.txt  ->  put the link at %s/<driver>/policy.txt\n", PUBLIC_DIR, DRIVERS_DIR);
    readNonEmpty("File to share (e.g. the policy or common schedule): ", target, sizeof(target));
    if (!realpath(target, abs)) {
        printf("Target '%s' does not exist.\n", target);
        return;
    }
    if (!isInside(abs, BASE_DIR)) {
        printf("Access denied: the target must be inside %s.\n", BASE_DIR);
        return;
    }
    readNonEmpty("Where to put the link (name/path): ", link, sizeof(link));
    if (!checkWritePath(link)) return;

    snprintf(cmd, sizeof(cmd), "ln -s -- %s %s", q(abs), q(link));
    if (runUser(cmd) != 0) {
        printf("Could not create the link.\n");
        return;
    }
    snprintf(cmd, sizeof(cmd), "ls -l -- %s", q(link));
    runUser(cmd);
    printf("Link created.\n");
}

static int alreadyThere(const char *src, const char *dst) {
    char cmd[CMD_LEN];
    snprintf(cmd, sizeof(cmd), "place=%s; [ -d \"$place\" ] && place=\"$place/$(basename -- %s)\"; [ -e \"$place\" ]",
             q(dst), q(src));
    return runUserShow("", cmd) == 0;
}

static void copyOrMove(const char *tool, const char *doneMsg, int isMove) {
    char src[INPUT_LEN], dst[INPUT_LEN], cmd[CMD_LEN];
    readNonEmpty("Source file/directory: ", src, sizeof(src));
    if (!isAdmin() && !checkWritePath(src)) return;
    if (isMove && !checkNotProtected(src)) return;
    if (!userPathExists(src)) {
        printf("'%s' does not exist (or you are not allowed to see it).\n", src);
        return;
    }
    readNonEmpty("Destination path: ", dst, sizeof(dst));
    if (!checkWritePath(dst)) return;
    if (alreadyThere(src, dst) && !askYesNo("A file or folder with this name is already there. Replace it? (y/n): ")) {
        printf("Cancelled.\n");
        return;
    }

    snprintf(cmd, sizeof(cmd), "%s -- %s %s", tool, q(src), q(dst));
    if (runUser(cmd) == 0) printf("%s\n", doneMsg);
    else printf("Operation failed (check the names and your permissions).\n");
}

void copyFileOrDirectoryPrompt(void) {
    copyOrMove("cp -r", "Copied successfully.", 0);
}

void moveFileOrDirectoryPrompt(void) {
    copyOrMove("mv", "Moved successfully.", 1);
}
