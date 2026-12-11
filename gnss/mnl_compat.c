#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

static pthread_once_t resolve_mutex_destroy_once = PTHREAD_ONCE_INIT;
static int (*real_mutex_destroy)(pthread_mutex_t *);

static void resolve_mutex_destroy(void) {
    real_mutex_destroy = dlsym(RTLD_NEXT, "pthread_mutex_destroy");
}

int pthread_mutex_destroy(pthread_mutex_t *mutex) {
    // Only preloaded into the 32-bit MNLD. Its legacy library can destroy the
    // same mutex twice during stop. Android 11 Bionic marks it with 0xffff.
    uint16_t state;
    memcpy(&state, mutex, sizeof(state));
    if (state == UINT16_MAX) return EINVAL;
    pthread_once(&resolve_mutex_destroy_once, resolve_mutex_destroy);
    return real_mutex_destroy ? real_mutex_destroy(mutex) : ENOSYS;
}

// The MT6797 STP driver exposes /dev/stpgps for actual receiver I/O.
// The old daemon also expects these sysfs nodes for its own session state.
static const struct {
    const char *old_path;
    const char *state_path;
} attributes[] = {
    {"/sys/class/gpsdrv/gps/status", "/data/gps_mnl/driver-status"},
    {"/sys/class/gpsdrv/gps/state", "/data/gps_mnl/driver-state"},
    {"/sys/class/gpsdrv/gps/pwrctl", "/data/gps_mnl/driver-pwrctl"},
    {"/sys/class/gpsdrv/gps/suspend", "/data/gps_mnl/driver-suspend"},
    {"/sys/class/gpsdrv/gps/pwrsave", "/data/gps_mnl/driver-pwrsave"},
};

int open(const char *path, int flags, ...) {
    mode_t mode = 0;
    if ((flags & O_CREAT) || ((flags & O_TMPFILE) == O_TMPFILE)) {
        va_list args;
        va_start(args, flags);
        mode = va_arg(args, int);
        va_end(args);
    }
    int fd = openat(AT_FDCWD, path, flags, mode);
    if (fd >= 0 || errno != ENOENT) {
        return fd;
    }

    for (size_t i = 0; i < sizeof(attributes) / sizeof(attributes[0]); ++i) {
        if (strcmp(path, attributes[i].old_path) != 0) {
            continue;
        }
        const char *state = attributes[i].state_path;
        int initializer = openat(AT_FDCWD, state,
                O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        if (initializer >= 0) {
            const ssize_t written = TEMP_FAILURE_RETRY(write(initializer, "0", 1));
            const int error = errno;
            close(initializer);
            if (written != 1) {
                unlink(state);
                errno = error;
                return -1;
            }
        } else if (errno != EEXIST) {
            return -1;
        }
        return openat(AT_FDCWD, state, flags, mode);
    }
    errno = ENOENT;
    return -1;
}
