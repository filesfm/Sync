/*
 * Bundle launcher: <bundle>/<name> runs <bundle>/bin/<name> with the bundled
 * libraries on the path. It is compiled rather than a shell script because
 * file managers (Nautilus) run executable scripts inside a terminal window,
 * but start ELF executables directly.
 *
 * It also installs updates staged by the in-app updater: the updater unpacks
 * the new release into <bundle>.new/ and marks it complete, then quits and
 * runs "<bundle>/files_fm_sync --update <pid>". Only then does the launcher
 * wait for that pid to exit, swap <bundle>.new into place and start the new
 * version.
 */
#include <sys/auxv.h>
#include <sys/wait.h>
#include <errno.h>
#include <libgen.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void remove_tree(const char *path)
{
    pid_t pid;
    int status;

    if (access(path, F_OK) != 0)
        return;
    pid = fork();
    if (pid == 0) {
        execl("/bin/rm", "rm", "-rf", "--", path, (char *)NULL);
        _exit(127);
    }
    if (pid > 0)
        waitpid(pid, &status, 0);
}

static void wait_for_exit(pid_t pid)
{
    /* Up to 60 s: the old instance may still be finishing a sync. */
    for (int i = 0; i < 300; i++) {
        if (kill(pid, 0) != 0 && errno == ESRCH)
            return;
        usleep(200 * 1000);
    }
    fprintf(stderr, "launcher: process %d did not exit, updating anyway\n", (int)pid);
}

/* Replace <dir> with <dir>.new if a complete update is staged there. */
static void apply_staged_update(const char *dir)
{
    char staged[PATH_MAX], marker[PATH_MAX], old[PATH_MAX];

    snprintf(staged, sizeof(staged), "%s.new", dir);
    snprintf(marker, sizeof(marker), "%s/.complete", staged);
    snprintf(old, sizeof(old), "%s.old", dir);
    if (access(marker, F_OK) != 0)
        return;

    remove_tree(old);
    if (rename(dir, old) != 0) {
        perror("launcher: cannot move the current version aside");
        return;
    }
    if (rename(staged, dir) != 0) {
        perror("launcher: cannot move the update into place");
        rename(old, dir);   /* roll back */
        return;
    }
    snprintf(marker, sizeof(marker), "%s/.complete", dir);
    unlink(marker);
    remove_tree(old);
}

int main(int argc, char *argv[])
{
    char exe[PATH_MAX], real[PATH_MAX], dir[PATH_MAX], name[PATH_MAX];
    char target[PATH_MAX], libs[PATH_MAX * 2], helper[PATH_MAX];
    const char *old;

    if (elf_aux_info(AT_EXECPATH, exe, sizeof(exe)) != 0 || realpath(exe, real) == NULL) {
        fprintf(stderr, "launcher: cannot find own path\n");
        return 127;
    }
    /* dirname()/basename() may modify their argument: give each a copy. */
    strlcpy(dir, real, sizeof(dir));
    strlcpy(dir, dirname(dir), sizeof(dir));
    strlcpy(name, real, sizeof(name));
    strlcpy(name, basename(name), sizeof(name));

    /*
     * Only swap when the updater asks for it, after the old instance has
     * exited: any other run (a second launch, "--quit", files_fm_synccmd)
     * may happen while the old version is still running from <dir>.
     */
    if (argc >= 3 && strcmp(argv[1], "--update") == 0) {
        wait_for_exit((pid_t)strtol(argv[2], NULL, 10));
        apply_staged_update(dir);
        /* Drop "--update <pid>": the app itself does not know them. */
        argv[2] = argv[0];
        argv += 2;
    }

    old = getenv("LD_LIBRARY_PATH");
    if (old != NULL && *old != '\0')
        snprintf(libs, sizeof(libs), "%s/lib:%s", dir, old);
    else
        snprintf(libs, sizeof(libs), "%s/lib", dir);
    snprintf(helper, sizeof(helper), "%s/libexec/QtWebEngineProcess", dir);
    snprintf(target, sizeof(target), "%s/bin/%s", dir, name);
    setenv("LD_LIBRARY_PATH", libs, 1);
    setenv("QTWEBENGINEPROCESS_PATH", helper, 1);
    /* Tells the in-app updater where the bundle lives (like $APPIMAGE). */
    setenv("FILES_FM_SYNC_BUNDLE", dir, 1);

    argv[0] = target;
    execv(target, argv);
    perror(target);
    return 127;
}
