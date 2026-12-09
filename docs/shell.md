# Vega shell

The native shell is inspired by Unix, not a port of GNU utilities or a POSIX implementation. Commands are case-insensitive; arguments retain their case. The prompt displays the current working directory, initially /DATA.

The shell's root is /VEGA on the SD card. Absolute and relative paths, quoted arguments, . and .. are supported. Existing Vega applications remain available. Writes are limited to /DATA; copies and moves never overwrite an existing file. rm requires -f and removes regular files only. rmdir removes empty directories only. There is no recursive deletion.

| Command | Behavior |
|---|---|
| ls [-l] [path] | Directory listing, optional type and size |
| cd [path], pwd | Change or show directory |
| cat, head, tail, wc, grep, uniq | Text viewing, line selection, counts, literal search, adjacent duplicate removal |
| touch, mkdir, rmdir | Create file or directory, remove empty directory |
| cp, mv, rm -f | Copy, rename, explicitly remove a file |
| stat, du | File size or direct directory file sizes |
| basename, dirname | Normalized path components |
| echo, clear | Text and terminal controls |
| uname, hostname, whoami, env, date | Native system information; date requires a set clock |
| which, man | Builtin lookup and command overview |

Examples:

    vega:/DATA$ ls -l
    vega:/DATA$ cd /SYSTEM
    vega:/SYSTEM$ cat BOOT.TXT
    vega:/SYSTEM$ cd /DATA
    vega:/DATA$ cp /SYSTEM/BOOT.TXT DEMO.TXT
    vega:/DATA$ grep Vega DEMO.TXT

Text input is bounded to 64 KiB per file, display output to 8 KiB, text lines to 255 bytes and listings to 128 entries. FAT filename restrictions apply. There are no pipes, redirection, glob expansion, Unix users, processes, executable loading or scripting yet. The host tests cover basic command behavior and write restrictions; physical SD qualification remains pending.

Burrows is the planned graphical desktop environment. The shell remains usable without it.
