#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include "helpers/utils.h"
#include "helpers/login.h"
#include "helpers/setup.h"
#include "helpers/menus/admin.h"
#include "helpers/menus/driver.h"
#include "helpers/menus/passenger.h"

static void userSession(void) {
    int running = 1;
    while (running) {
        if (!strcmp(currentUser.role, "admin")) running = showAdminMenu();
        else if (!strcmp(currentUser.role, "driver")) running = showDriverMenu();
        else running = showPassengerMenu();
    }
    printf("Logged out. Goodbye %s!\n", currentUser.username);
}

int main(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);

    if (geteuid() != 0) {
        printf("This system creates Linux users, groups and permissions, so it needs root.\n");
        printf("Run it with:  sudo ./transport_system\n");
        return 1;
    }
    if (system("command -v setfacl >/dev/null 2>&1 && command -v runuser >/dev/null 2>&1") != 0) {
        printf("Missing tools. Install them with:  sudo apt install acl util-linux\n");
        return 1;
    }

    char startDir[PATH_MAX];
    if (!getcwd(startDir, sizeof(startDir))) {
        perror("getcwd");
        return 1;
    }
    initCredentials();
    setupSystem();

    while (1) {
        printf("\n==================================================\n");
        printf("        Welcome to the Transportation System\n");
        printf("==================================================\n");
        printf("   1. Log in\n");
        printf("   2. Create a new account (driver or passenger)\n");
        printf("\n   0. Exit\n");

        int choice = readInt("What would you like to do? ", 0, 2);
        if (choice == 0) break;

        User u;
        int ok = choice == 1 ? loginUser(&u) : registerUser(&u);
        if (!ok) continue;

        currentUser = u;
        if (!prepareUser(&currentUser)) continue;
        if (chdir(currentUser.home) != 0) {
            perror("chdir");
            continue;
        }

        userSession();
        if (chdir(startDir) != 0) perror("chdir");
    }

    printf("Thank you for using the Transportation System.\n");
    return 0;
}
