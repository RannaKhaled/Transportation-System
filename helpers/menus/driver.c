#include <stdio.h>
#include "../utils.h"
#include "../directory.h"
#include "../commands.h"
#include "driver.h"

int showDriverMenu(void) {
    printHeader("Driver");
    printf(" 1. List files/directories\n");
    printf(" 3. Make/delete files/directories (routes and schedules)\n");
    printf(" 6. Move files/directories (reorganize route schedules)\n");
    printf(" 8. Set and use aliases for common tasks\n");
    printf(" 9. View file content using cat, head, and tail\n");
    printf(" 0. Logout\n");

    int choice = readInt("Enter your choice: ", 0, 12);
    switch (choice) {
        case 0: return 0;
        case 1: listFilesPrompt(); break;
        case 3: createOrDeletePrompt(); break;
        case 6: moveFileOrDirectoryPrompt(); break;
        case 8: setAndUseAliases(); break;
        case 9: viewFileContentPrompt(); break;
        default: accessDenied(choice);
    }
    pressEnter();
    return 1;
}
