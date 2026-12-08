#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static void print_text(const char *text) {
    fwrite(text, 1, strlen(text), stderr);
}

static void print_error(const char *program, const char *before, const char *name,
                        const char *after, int error) {
    print_text(program);
    print_text(before);
    print_text(name);
    print_text(after);
    print_text(strerror(error));
    print_text("\n");
}

static int write_all(const char *data, size_t length) {
    size_t done = 0;
    while (done < length) {
        ssize_t written = write(STDOUT_FILENO, data + done, length - done);
        if (written == -1) {
            return -1;
        }
        if (written == 0) {
            errno = EIO;
            return -1;
        }
        done += (size_t)written;
    }
    return 0;
}

static off_t find_start(int fd) {
    char byte;
    if (read(fd, &byte, 1) == -1) {
        return -1;
    }

    off_t size = lseek(fd, 0, SEEK_END);
    if (size == -1) {
        return -1;
    }

    int lines = 0;
    for (off_t pos = size - 2; pos >= 0; --pos) {
        if (lseek(fd, pos, SEEK_SET) == -1) {
            return -1;
        }
        ssize_t count = read(fd, &byte, 1);
        if (count == -1) {
            return -1;
        }
        if (count == 1 && byte == '\n') {
            ++lines;
            if (lines == 10) {
                return pos + 1;
            }
        }
    }
    return 0;
}

static int copy_file(const char *program, const char *name, int fd) {
    char buffer[4096];
    ssize_t count = read(fd, buffer, sizeof(buffer));
    while (count > 0) {
        if (write_all(buffer, (size_t)count) == -1) {
            print_error(program, ": error writing '", "standard output", "': ", errno);
            return -1;
        }
        count = read(fd, buffer, sizeof(buffer));
    }
    if (count == -1) {
        print_error(program, ": error reading '", name, "': ", errno);
        return -1;
    }
    return 0;
}

static int print_header(const char *name, int first) {
    if (!first && write_all("\n", 1) == -1) {
        return -1;
    }
    if (write_all("==> ", 4) == -1) {
        return -1;
    }
    if (write_all(name, strlen(name)) == -1) {
        return -1;
    }
    return write_all(" <==\n", 5);
}

int main(int argc, char const *argv[]) {
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        print_error(argv[0], ": error writing '", "standard output", "': ", errno);
        return 1;
    }

    int status = 0;
    int first = 1;
    for (int i = 1; i < argc; ++i) {
        const char *name = argv[i];
        int fd = open(name, O_RDONLY);
        if (fd == -1) {
            print_error(argv[0], ": cannot open '", name, "' for reading: ", errno);
            status = 1;
            continue;
        }

        off_t start = find_start(fd);
        if (start == -1 || lseek(fd, start, SEEK_SET) == -1) {
            print_error(argv[0], ": error reading '", name, "': ", errno);
            status = 1;
        } else if (argc > 2 && print_header(name, first) == -1) {
            print_error(argv[0], ": error writing '", "standard output", "': ", errno);
            status = 1;
        } else {
            first = 0;
            if (copy_file(argv[0], name, fd) == -1) {
                status = 1;
            }
        }

        if (close(fd) == -1) {
            print_error(argv[0], ": error closing '", name, "': ", errno);
            status = 1;
        }
    }
    return status;
}
