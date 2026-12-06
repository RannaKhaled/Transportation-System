#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

#define BASE_DIR        "/transportation"
#define ADMIN_DIR       BASE_DIR "/admin"
#define DRIVERS_DIR     BASE_DIR "/drivers"
#define PASSENGERS_DIR  BASE_DIR "/passengers"
#define PUBLIC_DIR      BASE_DIR "/public"

#define GROUP_ADMIN     "tr_admins"
#define GROUP_DRIVER    "tr_drivers"
#define GROUP_PASSENGER "tr_passengers"
#define LINUX_PREFIX    "tr_"

#define INPUT_LEN    512
#define PATHBUF      4096
#define CMD_LEN      8192
#define RESOLVED_LEN (PATHBUF + INPUT_LEN)

typedef struct {
    char username[32];
    char linuxUser[40];
    char role[16];
    char home[256];
} User;

extern User currentUser;

void readLine(const char *prompt, char *buf, size_t size);
void readNonEmpty(const char *prompt, char *buf, size_t size);
int readInt(const char *prompt, int min, int max);
int askYesNo(const char *prompt);
void pressEnter(void);

const char *q(const char *s);

int runUser(const char *cmd);
int runUserShow(const char *display, const char *cmd);
int runRoot(const char *cmd);
int runRootQuiet(const char *cmd);
int userPathExists(const char *path);

int isAdmin(void);
int resolvePath(const char *path, char *out);
int isInside(const char *resolved, const char *base);
int checkWritePath(const char *path);
int checkNotProtected(const char *path);

void printHeader(const char *title);
void accessDenied(int option);

#endif
