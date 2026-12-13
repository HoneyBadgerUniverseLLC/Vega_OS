# Vega shell

The native shell is inspired by Unix, not a port of GNU utilities or a POSIX implementation. Commands are case-insensitive; arguments retain their case. The prompt displays the current working directory, initially /DATA.

The shell's root is /VEGA on the SD card. Absolute and relative paths, quoted arguments, . and .. are supported. Existing Vega applications remain available. Writes are limited to /DATA; copies and moves never overwrite an existing file. rm requires -f and removes regular files only. rmdir removes empty directories only. There is no recursive deletion.

| Command | Behavior |
|---|---|
| ls [-l] [path] | Directory listing, optional type and size |
| cd [path], pwd | Change or show directory |
| cat, head, tail, wc, grep, uniq | Text viewing, line selection, counts, literal search, adjacent duplicate removal |
| nl file, rev file | Number lines or reverse characters in each line |\n| sort file | Lexical text sort; 8 KiB, 128 rows |
| cut -d delimiter -f N file | Select a single delimited field (1-100); pass undelimited lines through |
| tr from to file | Translate literal characters using equal-length sets; no ranges |
| find path [-name pattern] | Recursive FAT-name search, case-insensitive * and ? |
| tree [path] | Indented directory listing; traversal limited to 128 entries and four nested directory levels |
| cmp file file | Byte comparison, first difference; 64 KiB per file |
| checksum file | CRC-32, 64 KiB input |
| touch, mkdir, rmdir | Create file or directory, remove empty directory |
| cp, mv, rm -f | Copy, rename, explicitly remove a file |
| stat, du | File size or direct directory file sizes |
| basename, dirname | Normalized path components |
| echo, clear | Text and terminal controls |
| uname, hostname, whoami, env, date | Native system information; date requires a set clock |
| set NAME value, unset NAME, get NAME | Eight session variables, 15-character names and 63-byte values; HOME, SHELL and PWD are read-only |
| which, man | Builtin lookup and command overview |
| write file text, append file text | Create a new text file or append to an existing file under /DATA |
| source file | Execute a bounded native utility script |
| status | Show the last native utility result (0 success, 1 failure) |

Examples:

    vega:/DATA$ ls -l
    vega:/DATA$ cd /SYSTEM
    vega:/SYSTEM$ cat BOOT.TXT
    vega:/SYSTEM$ cd /DATA
    vega:/DATA$ cp /SYSTEM/BOOT.TXT DEMO.TXT
    vega:/DATA$ grep Vega DEMO.TXT

Text input is bounded to 64 KiB per file, display output to 8 KiB, text lines to 255 bytes and listings to 128 entries. FAT filename restrictions apply. Read-only utilities support a single spaced > destination under /DATA, with an 8 KiB PSRAM output buffer. Existing files are never overwritten; a failed command creates no file. Pipelines support a read-only source followed by up to three grep, head, tail, sort, uniq or wc filters (8 KiB output, 128 lines, 255 bytes per line). Example: cat INPUT.TXT | sort | uniq > OUT.TXT. Use spaces around operators; grep with no matches stops the pipeline. No temporary SD files are used. Append redirection, general glob expansion, Unix users, processes and executable loading are not yet supported. The host tests cover basic command behavior and write restrictions; physical SD qualification remains pending.

## Local scripts

Use `write` to create a new file without overwriting and `append` to add a line to an existing file.

    write DEMO.VSH "echo Hello Vega"
    append DEMO.VSH "ls -l"
    source DEMO.VSH
    status

Scripts are plain ASCII text, at most 4 KiB and 32 lines. Blank lines and lines beginning with # are ignored; CRLF and LF are accepted. Only native shell utilities are available, not hardware commands or apps. Scripts stop at the first failed or unrecognized command. Nested scripts are disabled; scripts share the current directory and have no rollback. The same /DATA write restriction applies. Status describes the last recognized native utility, not firmware applications. grep returns failure when no lines match. There is no startup script or control flow yet. $NAME expands in unquoted or double-quoted arguments, not single quotes or escaped dollars. Expansion stays literal, never becoming a new operator. Undefined variables expand to empty text. Variables are session-local.

Burrows is the planned graphical desktop environment. The shell remains usable without it.
