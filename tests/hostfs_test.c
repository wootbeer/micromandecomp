/* hostfs_test.c: the port's file access on this system: folder names in other scripts (UTF-8),
 * names in another letter case, nested folders made at once, environment variables. Run by CI on
 * Windows and Linux (ctest). */
#include "hostfs.h"

#include <SDL.h>
#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

int main(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    char *base = SDL_GetPrefPath("", "MicroManTest");
    CHECK(base != NULL);
    if (!base)
        return 1;
    char root[1100], dir[1200], path[1300], found[1300];
    snprintf(root, sizeof root, "%sJösé 游戏 ü", base);
    snprintf(dir, sizeof dir, "%s%cGameFiles%cdeep", root, HOST_SEP, HOST_SEP);
    CHECK(hostfs_mkdirs(dir));
    CHECK(hostfs_is_dir(dir));
    CHECK(hostfs_writable(dir));

    snprintf(path, sizeof path, "%s%cMicro1.Exe", dir, HOST_SEP);
    FILE *f = hostfs_fopen(path, "wb");
    CHECK(f != NULL);
    if (f) {
        fputs("MZ", f);
        fclose(f);
    }
    CHECK(hostfs_is_file(path));
    CHECK(!hostfs_is_dir(path));
    CHECK(hostfs_find(dir, "MICRO1.EXE", found, sizeof found) && hostfs_is_file(found));
    CHECK(hostfs_find(dir, "micro1.exe", found, sizeof found) && hostfs_is_file(found));
    CHECK(!hostfs_find(dir, "MICRO1.IMG", found, sizeof found));
    /* the folder in another case too */
    CHECK(hostfs_find(root, "gamefiles", found, sizeof found) && hostfs_is_dir(found));
    f = hostfs_fopen(found, "rb");      /* a folder is not a file */
    if (f)
        fclose(f);

    /* SDL reads the same UTF-8 path */
    size_t n = 0;
    void *data = SDL_LoadFile(path, &n);
    CHECK(data && n == 2 && memcmp(data, "MZ", 2) == 0);
    SDL_free(data);

    CHECK(hostfs_getenv("MICROMAN_HOSTFS_TEST_UNSET") == NULL);
#ifdef _WIN32
    _wputenv(L"MICROMAN_HOSTFS_TEST=J\x00f6s\x00e9");
#else
    setenv("MICROMAN_HOSTFS_TEST", "J\xc3\xb6s\xc3\xa9", 1);
#endif
    const char *e = hostfs_getenv("MICROMAN_HOSTFS_TEST");
    CHECK(e && strcmp(e, "J\xc3\xb6s\xc3\xa9") == 0);

    CHECK(hostfs_remove(path));
    CHECK(!hostfs_is_file(path));
    SDL_free(base);
    printf(fails ? "%d failed\n" : "hostfs: all passed\n", fails);
    return fails != 0;
}
