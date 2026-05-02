#include <asm-generic/errno-base.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <unistd.h>
#include <sys/stat.h>

#define BUFSIZE 4096

#define NUM_TRIES 3

typedef enum : int {
    SUCCESS = 0,
    FILE_DESCRIPTOR_FAULT = 1,
    WRONG_ARGUMENTS = 2,
    OBJ_ALREADY_EXISTS = 3,
    RIGHTS_ASSIGN_FAULT = 4,
    RESOURCE_FAULT = 5,
    FSTAT_FAULT = 6,
    SYNC_FAULT = 7,
} ERROR_FAULT;

void close_fd(int* fd) {
    if (fd != NULL && *fd != -1) {
        if (close(*fd) == -1) {
            fprintf(stderr, "Close error on fd: %d: %s\n", *fd, strerror(errno));
        }
        *fd = -1;
    }
}

ssize_t file_write(int fd, const char* buffer, size_t count) {
    size_t remaining = count;
    while (remaining > 0) {
        ssize_t nmWrite = write(fd, buffer, remaining);
        if (nmWrite == -1) {
            if (errno == EINTR) continue;
            return -1;
        }
        remaining -= nmWrite;
        buffer += nmWrite;
    }
    return count;
}

[[noreturn]] void break_program(int status, int amount, ...) {
    va_list args;
    va_start(args, amount);
    for (int i = 0; i < amount; ++i) {
        int fd = va_arg(args, int);
        close_fd(&fd);
    }
    va_end(args);
    exit(status);
} 

int main(int argc, char* argv[]) {

    char buffer[BUFSIZE] = {0};
    // reading the file and stats

    if (argc != 3) {
        fprintf(stderr, "Usage: %s <source> <destination>\n", argv[0]);
        return WRONG_ARGUMENTS;
    }

    int read_fd;
    int num_read_tries = NUM_TRIES;

    do {
        read_fd = open(argv[1], O_RDONLY);
        num_read_tries--;
    } while (read_fd == -1 && num_read_tries > 0);
    if (read_fd == -1) {
        perror("could not open a file or it does not exist");
        return FILE_DESCRIPTOR_FAULT;
    }

    struct stat empty_stat_reserve = {0};
    int read_stats_status = fstat(read_fd, &empty_stat_reserve);

    if (read_stats_status == -1) {
        fprintf(stderr,"%s", strerror(errno));
        break_program(FSTAT_FAULT, 1, read_fd);
    }
    // reading the file and stats

    
    int copy_fd;

    int copy_enter_tries = NUM_TRIES;

    // check if file already exists
    
    do {
        copy_fd = open(argv[2], O_WRONLY | O_CREAT | O_EXCL, 0644);
        copy_enter_tries--;
        usleep(1000);
    } while (copy_fd == -1 && copy_enter_tries > 0);

    if (copy_fd == -1) {
        if (errno == EEXIST) {
            fprintf(stderr, "File already exists: %s\n", argv[2]);
            break_program(OBJ_ALREADY_EXISTS, 1, read_fd);
        } else {
            perror("open destination");
            break_program(FILE_DESCRIPTOR_FAULT, 1, read_fd);
        }
    }
    
    // assigning rights to the copied file

    if ((fchmod(copy_fd, empty_stat_reserve.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO))) == -1) {
        perror("Could not assign rights to copied file");
        break_program(RIGHTS_ASSIGN_FAULT, 2, copy_fd, read_fd);
    }

    struct timespec timestamp_copy[2] = {0};

    timestamp_copy[0] = empty_stat_reserve.st_atim;
    timestamp_copy[1] = empty_stat_reserve.st_mtim;
    if (futimens(copy_fd, timestamp_copy) == -1) {
        fprintf(stderr, "Warning: could not set timestamps: %s\n", strerror(errno));
    }

    if (fchown(copy_fd, empty_stat_reserve.st_uid, empty_stat_reserve.st_gid) == -1) {
        if (errno != EPERM) {
            fprintf(stderr, "Warning: chown failed: %s\n", strerror(errno));
        }
    }
    // assigning rights to the copied file

    // copying process
    ssize_t nmRead = 0;
    while (1) {
        nmRead = read(read_fd, buffer, BUFSIZE);
        if (nmRead > 0) {
            if (file_write(copy_fd, buffer, nmRead) != nmRead) {
                perror("Full file write failed!");
                break_program(RESOURCE_FAULT, 2, copy_fd, read_fd);
            }
        } else if (nmRead == 0) {
            break;
        } else if (errno == EINTR) {
            continue;
        } else {
            perror("read error");
            break_program(FILE_DESCRIPTOR_FAULT, 2, read_fd, copy_fd);
        }
    }
    // copying process


    //sync
    int sync_enter_tries = NUM_TRIES;
    int sync_result = -1;

    do {
        sync_result = fsync(copy_fd);
        sync_enter_tries--;
        usleep(1000);
    } while (sync_result == -1 && sync_enter_tries > 0);
    if (sync_result == -1) break_program(SYNC_FAULT, 2, copy_fd, read_fd);
    // sync

    // endpoint
    break_program(SUCCESS, 2, read_fd, copy_fd);
}