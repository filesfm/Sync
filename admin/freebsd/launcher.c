/*
 * Bundle launcher: <bundle>/<name> runs <bundle>/bin/<name> with the bundled
 * libraries on the path. It is compiled rather than a shell script because
 * file managers (Nautilus) run executable scripts inside a terminal window,
 * but start ELF executables directly.
 */
#include <sys/auxv.h>
#include <libgen.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
    char exe[PATH_MAX], real[PATH_MAX], dir[PATH_MAX], name[PATH_MAX];
    char target[PATH_MAX], libs[PATH_MAX * 2], helper[PATH_MAX];
    const char *old;

    (void)argc;
    if (elf_aux_info(AT_EXECPATH, exe, sizeof(exe)) != 0 || realpath(exe, real) == NULL) {
        fprintf(stderr, "launcher: cannot find own path\n");
        return 127;
    }
    /* dirname()/basename() may modify their argument: give each a copy. */
    strlcpy(dir, real, sizeof(dir));
    strlcpy(dir, dirname(dir), sizeof(dir));
    strlcpy(name, real, sizeof(name));
    strlcpy(name, basename(name), sizeof(name));

    old = getenv("LD_LIBRARY_PATH");
    if (old != NULL && *old != '\0')
        snprintf(libs, sizeof(libs), "%s/lib:%s", dir, old);
    else
        snprintf(libs, sizeof(libs), "%s/lib", dir);
    snprintf(helper, sizeof(helper), "%s/libexec/QtWebEngineProcess", dir);
    snprintf(target, sizeof(target), "%s/bin/%s", dir, name);
    setenv("LD_LIBRARY_PATH", libs, 1);
    setenv("QTWEBENGINEPROCESS_PATH", helper, 1);

    argv[0] = target;
    execv(target, argv);
    perror(target);
    return 127;
}
