/* hostfs.h: the port's own file access, the same on every system.
 *
 * Paths are UTF-8 everywhere (on Windows they are converted for the wide-character calls, so a
 * folder named in any language works). Names are looked up in any letter case, as Windows and DOS
 * did, also on Linux, macOS and Android, whose file systems tell the case apart. Both '/' and '\'
 * separate folders. */
#ifndef HOSTFS_H
#define HOSTFS_H

#include <stddef.h>
#include <stdio.h>

#ifdef _WIN32
#define HOST_SEP '\\'
#else
#define HOST_SEP '/'
#endif

FILE *hostfs_fopen(const char *path, const char *mode);
int hostfs_is_file(const char *path);
int hostfs_is_dir(const char *path);
int hostfs_remove(const char *path);
int hostfs_rename(const char *from, const char *to);   /* fails if to is there (Windows) */
int hostfs_mkdirs(const char *path);              /* the folder and those above it; 1 if it is there */
int hostfs_writable(const char *dir);             /* a file can be made in it */

/* name in dir in any letter case: the path into buf and 1, or 0 (buf then holds dir/name) */
int hostfs_find(const char *dir, const char *name, char *buf, size_t size);

/* an environment variable, UTF-8 (NULL if unset); the result is valid until the next call */
const char *hostfs_getenv(const char *name);

#endif
