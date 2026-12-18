#include <stdio.h>
#include "../utils.h"
#include "../directory.h"
#include "../permissions.h"
#include "../commands.h"
#include "../booking.h"
#include "admin.h"

int showAdminMenu(void) {
    printHeader("Admin");
    printf(" 1. List files/directories\n");
    printf(" 2. Change permissions of files/directories\n");
    printf(" 3. Make/delete files/directories\n");
    printf(" 4. Create symbolic link files\n");
    printf(" 5. Copy files/directories (archive route files)\n");
    printf(" 6. Move files/directories\n");
    printf(" 7. Use redirection to create or update files\n");
    printf(" 8. Set and use aliases for common tasks\n");
    printf(" 9. View file content using cat, head, and tail\n");
    printf("10. Find files or directories using find or grep\n");
    printf("11. Assign a driver to a schedule\n");
    printf(" 0. Logout\n");

    int choice = readInt("Enter your choice: ", 0, 12);
    switch (choice) {
        case 0: return 0;
        case 1: listFilesPrompt(); break;
        case 2: changePermissionsPrompt(); break;
        case 3: createOrDeletePrompt(); break;
        case 4: createSymbolicLinkPrompt(); break;
        case 5: copyFileOrDirectoryPrompt(); break;
        case 6: moveFileOrDirectoryPrompt(); break;
        case 7: useRedirectionPrompt(); break;
        case 8: setAndUseAliases(); break;
        case 9: viewFileContentPrompt(); break;
        case 10: findFilesOrDirectoriesPrompt(); break;
        case 11: assignDriverPrompt(); break;
        default: accessDenied(choice);
    }
    pressEnter();
    return 1;
}
