#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "utils.h"
#include "commands.h"

#define ALIAS_CMD_MAX 200

void useRedirectionPrompt(void) {
    char file[INPUT_LEN], input[INPUT_LEN], cmd[CMD_LEN], display[CMD_LEN];
    printf("What do you want to save?\n1. Text that I type\n2. The result of a command\n0. Back\n");
    int source = readInt("Enter your choice: ", 0, 2);
    if (source == 0) return;

    if (source == 1) {
        readNonEmpty("Text to save (e.g. your feedback): ", input, sizeof(input));
    } else {
        printf("Examples: ls -la | cat booking.txt | grep -rn Cairo .\n");
        readNonEmpty("Command: ", input, sizeof(input));
    }

    readNonEmpty("Where to save it (file name or full path, e.g. booking.txt): ", file, sizeof(file));
    if (!checkWritePath(file)) return;

    printf("1. Replace what is in the file\n2. Add to the end of the file\n");
    const char *op = readInt("Enter your choice: ", 1, 2) == 1 ? ">" : ">>";

    if (source == 1) {
        snprintf(cmd, sizeof(cmd), "printf '%%s\\n' %s %s %s", q(input), op, q(file));
        snprintf(display, sizeof(display), "echo %s %s %s", q(input), op, q(file));
    } else {
        snprintf(cmd, sizeof(cmd), "{ %s\n} %s %s", input, op, q(file));
        snprintf(display, sizeof(display), "%s %s %s", input, op, q(file));
    }
    if (runUserShow(display, cmd) != 0) {
        printf("Could not save to '%s'.\n", file);
        return;
    }
    printf("Saved. '%s' now contains:\n", file);
    snprintf(cmd, sizeof(cmd), "cat -- %s", q(file));
    runUser(cmd);
}

void viewFileContentPrompt(void) {
    char file[INPUT_LEN], cmd[CMD_LEN];
    readNonEmpty("File to view: ", file, sizeof(file));
    printf("1. Show the whole file\n2. Show only the first lines\n3. Show only the last lines\n");
    int mode = readInt("Enter your choice: ", 1, 3);

    if (mode == 1) {
        snprintf(cmd, sizeof(cmd), "cat -- %s", q(file));
    } else {
        int lines = readInt("How many lines? (1-1000): ", 1, 1000);
        snprintf(cmd, sizeof(cmd), "%s -n %d -- %s", mode == 2 ? "head" : "tail", lines, q(file));
    }
    if (runUser(cmd) != 0) printf("Could not read '%s'.\n", file);
}

void findFilesOrDirectoriesPrompt(void) {
    char dir[INPUT_LEN + 2], pattern[INPUT_LEN], display[CMD_LEN], cmd[CMD_LEN];
    printf("1. Find files or folders by name\n2. Find files that contain some text\n0. Back\n");
    int choice = readInt("Enter your choice: ", 0, 2);
    if (choice == 0) return;

    readLine("Folder to search in (press Enter for current folder): ", dir, INPUT_LEN);
    if (!dir[0]) strcpy(dir, ".");
    if (dir[0] == '-') {
        memmove(dir + 2, dir, strlen(dir) + 1);
        dir[0] = '.';
        dir[1] = '/';
    }

    if (choice == 1) {
        readNonEmpty("Name to find (wildcards allowed, e.g. *.txt, ticket*): ", pattern, sizeof(pattern));
        snprintf(display, sizeof(display), "find %s -name %s", q(dir), q(pattern));
        snprintf(cmd, sizeof(cmd),
                 "out=$(find %s -name %s); if [ -n \"$out\" ]; then echo \"$out\"; else echo 'No matching files found.'; fi",
                 q(dir), q(pattern));
    } else {
        readNonEmpty("Text to search for: ", pattern, sizeof(pattern));
        snprintf(display, sizeof(display), "grep -rn %s %s", q(pattern), q(dir));
        snprintf(cmd, sizeof(cmd), "grep -rn -- %s %s || echo 'No matches found.'", q(pattern), q(dir));
    }
    runUserShow(display, cmd);
}

static int validAliasName(const char *s) {
    if (strlen(s) > 30 || !(isalpha((unsigned char)*s) || *s == '_')) return 0;
    for (; *s; s++)
        if (!isalnum((unsigned char)*s) && *s != '_' && *s != '-') return 0;
    return 1;
}

void setAndUseAliases(void) {
    char file[PATHBUF], name[INPUT_LEN], value[INPUT_LEN], args[INPUT_LEN];
    char line[CMD_LEN], cmd[CMD_LEN], display[2 * INPUT_LEN + 8];
    snprintf(file, sizeof(file), "%s/.aliases_%s", currentUser.home, currentUser.username);

    printf("1. Save a new shortcut\n2. Run a shortcut\n3. Show my shortcuts\n4. Delete a shortcut\n0. Back\n");
    int choice = readInt("Enter your choice: ", 0, 4);
    if (choice == 0) return;

    if (choice == 3) {
        snprintf(cmd, sizeof(cmd), "if [ -s %s ]; then source %s; alias; else echo 'You have no shortcuts yet.'; fi",
                 q(file), q(file));
        runUserShow("alias", cmd);
        return;
    }

    readNonEmpty("Shortcut name (letters, digits, _ or -): ", name, sizeof(name));
    if (!validAliasName(name)) {
        printf("Invalid shortcut name. Start with a letter and use only letters, digits, _ or -.\n");
        return;
    }

    if (choice == 1) {
        printf("Examples: ls -la | cat schedule.txt | grep -rn Cairo .\n");
        readNonEmpty("Command the shortcut runs: ", value, sizeof(value));
        if (strlen(value) > ALIAS_CMD_MAX) {
            printf("Command is too long (max %d characters).\n", ALIAS_CMD_MAX);
            return;
        }
        snprintf(line, sizeof(line), "alias %s=%s", name, q(value));
        snprintf(cmd, sizeof(cmd), "touch %s && sed -i '/^alias %s=/d' %s && echo %s >> %s",
                 q(file), name, q(file), q(line), q(file));
        if (runUserShow(line, cmd) == 0) printf("Shortcut '%s' saved. Choose 2 to run it.\n", name);
        else printf("Could not save the shortcut.\n");
        return;
    }

    snprintf(cmd, sizeof(cmd), "grep -q '^alias %s=' %s 2>/dev/null", name, q(file));
    if (runUserShow("", cmd) != 0) {
        printf("Shortcut '%s' not found. Choose 3 to see your shortcuts.\n", name);
        return;
    }

    if (choice == 2) {
        readLine("Extra arguments (optional, press Enter to skip): ", args, sizeof(args));
        snprintf(display, sizeof(display), "%s%s%s", name, args[0] ? " " : "", args);
        snprintf(cmd, sizeof(cmd), "shopt -s expand_aliases\nsource %s\n%s\n", q(file), display);
        runUserShow(display, cmd);
    } else {
        snprintf(display, sizeof(display), "unalias %s", name);
        snprintf(cmd, sizeof(cmd), "sed -i '/^alias %s=/d' %s", name, q(file));
        if (runUserShow(display, cmd) == 0) printf("Shortcut '%s' deleted.\n", name);
        else printf("Could not delete the shortcut.\n");
    }
}
