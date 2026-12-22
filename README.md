# Transportation System

Operating Systems course project: a terminal menu program in C for Ubuntu. It has three roles: **Admin**, **Driver** and **Passenger**.
Every role is a real Linux user (`tr_<username>`) in a real Linux group, so file access is
enforced by Linux permissions and ACLs, not just by the menu.

## Example

A passenger books a ticket, then tries to open the admin's files. Linux itself refuses:

```
Booked ticket #1003:
TICKET #1003
Passenger: passenger1
Route: R2 Cairo -> Giza        09:30 - 10:15
Date: 2027-05-01
Seat: 4C

[tr_passenger1]$ cat -- '/transportation/admin/routes.txt'
cat: /transportation/admin/routes.txt: Permission denied
```

## Security

- Menu commands run as the signed-in user's own Linux account. Only the admin's permission changes run as root.
- Passwords are stored as salted SHA-512 hashes, in a file only root can read.
- File names are quoted before they are used in a command, so a name can't run extra commands.
- The admin can't set special permissions such as setuid, which could give someone root access.

## Folder structure (created automatically)

| Path | Owner / group | Mode | Who can access |
|---|---|---|---|
| `/transportation` | root | 755 | everyone can enter |
| `/transportation/admin` | root : tr_admins | 2770 | admins only (vehicles, routes, schedules) |
| `/transportation/drivers/<name>` | tr_\<name\> | 700 + ACL | that driver + admins |
| `/transportation/passengers/<name>` | tr_\<name\> | 700 + ACL | that passenger + admins |
| `/transportation/public` | root : tr_admins | 2775 | everyone reads, admins write (policies, common schedules) |

## Requirements

```bash
sudo apt update
sudo apt install gcc make acl
```

## Build and run

```bash
git clone https://github.com/RannaKhaled/Transportation-System.git
cd Transportation-System
make          # compile
make run      # same as: sudo ./transport_system
```

It must run with `sudo`, because it creates Linux users and groups and sets permissions.
Run it from the project folder: `credentials.csv` is created there on the first run.

`make reset` deletes `/transportation` and all `tr_` users and groups, for a clean demo.

## Demo accounts

These are created on the first run, for trying the program on your own machine.

| Username | Password | Role |
|---|---|---|
| admin | admin123 | admin |
| driver1 | 1234 | driver |
| passenger1 | 1234 | passenger |

New drivers and passengers can register from the main menu.

`credentials.csv` stores salted SHA-512 hashes, not the passwords, and it is not part of the repository.
Delete it to go back to the demo accounts.

## What each role can do

Each role only sees the options it is allowed to use, numbered from 1.
The table shows which menu option covers each task.

| # | Task | Admin | Driver | Passenger |
|---|---|:-:|:-:|:-:|
| 1 | List files/directories | 1 | 1 | 3 |
| 2 | Change permissions (chmod, view ACL) | 8 | | |
| 3 | Make/delete files/directories | 3 | 3 | |
| 4 | Create symbolic links | 9 | | |
| 5 | Copy files/directories | 4 | | 5 |
| 6 | Move files/directories | 5 | 4 | |
| 7 | Redirection `>` / `>>` | 6 | 6 | 6 |
| 8 | Aliases | 11 | 5 | |
| 9 | View with cat / head / tail | 2 | 2 | 4 |
| 10 | Find with find / grep | 7 | | 7 |
| | Assign a driver to a route | 10 | | |
| | See the schedule | | | 1 |
| | Book a ticket | | | 2 |

Drivers and passengers can only change files inside their own folder.
Trying to open another role's folder
(for example `ls /transportation/admin` as a driver) fails with Linux's own `Permission denied`.
The main folders and the users' home folders cannot be deleted or moved, even by the admin.
Copying or moving onto a file that already exists asks before replacing it.

Every command is printed before it runs, together with the Linux user that runs it, for example
`[tr_driver1]$ mv -- 'route_R1.txt' 'old_schedules/'`.

## Code structure

```
main.c                   welcome screen and sign-in loop
helpers/login.c          accounts, password hashing and registration
helpers/setup.c          creates the Linux groups, folders and demo files
helpers/permissions.c    chmod and ACLs
helpers/directory.c      list, create, delete, link, copy and move
helpers/commands.c       view, search, redirection and aliases
helpers/booking.c        tickets and driver assignments
helpers/menus/           one menu for each role
```

## Suggested demo

1. **driver1**: `1` show files, `2` read `schedule.txt` (head 2), `3` make directory `routes_2027`,
   `4` move `route_R1.txt` into `old_schedules/`, `5` alias `sched='cat schedule.txt'` then use it,
   `1` show `/transportation/admin` → Permission denied.
2. **passenger1**: `1` see the schedule, `2` book a ticket on `R2` (creates `tickets/ticket_1003.txt`
   and appends to `booking.txt`), `5` copy `tickets/ticket_1001.txt` to `ticket_backup.txt`,
   `6` append feedback to `booking.txt`, `7` find `ticket*` / grep `Cairo`,
   `4` read `/transportation/admin/routes.txt` → Permission denied.
3. **admin**: `8` chmod `routes.txt` to 640, and view the ACL of `/transportation/drivers/driver1`;
   `9` link `/transportation/public/policy.txt` → `/transportation/drivers/driver1/policy.txt`;
   `4` copy `routes.txt` to `archive/routes_backup.txt`; `7` grep `Cairo` in `/transportation`;
   `10` assign `driver1` to route `R2`.
4. Log in as **driver1** again and `2` read `policy.txt` (the symlink works) and `schedule.txt`
   (shows the new assignment).
