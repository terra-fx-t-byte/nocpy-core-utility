#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#define BUFSIZE 4096

typedef enum : int {
    FILE_DESCRIPTOR_FAULT = 1,
    WRONG_ARGUMENTS = 2,
    OBJ_ALREADY_EXISTS = 3,
    RIGHTS_ASSIGN_FAULT = 4,
    RESOURCE_FAULT = 5,
    FSTAT_FAULT = 6,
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

int main(int argc, char* argv[]) {

    char buffer[BUFSIZE] = {0};

    // reading the file and stats

    if (argc != 3) {
        fprintf(stderr, "Usage: %s <source> <destination>\n", argv[0]);
        return WRONG_ARGUMENTS;
    }

    int read_fd;

    if ((read_fd = open(argv[1], O_RDONLY)) == -1) {
        perror("could not open a file or it does not exist.");
        return FILE_DESCRIPTOR_FAULT;
    }
    struct stat empty_stat_reserve = {0};
    int read_stats_status = fstat(read_fd, &empty_stat_reserve);

    if (read_stats_status == -1) {
        fprintf(stderr,"%s", strerror(errno));
        close_fd(&read_fd);
        return FSTAT_FAULT;
    }
    // reading the file and stats

    
    int copy_fd;

    // check if file already exists
    copy_fd = open(argv[2], O_WRONLY | O_CREAT | O_EXCL, 0644);
    if (copy_fd == -1) {
        if (errno == EEXIST) {
            fprintf(stderr, "File already exists: %s\n", argv[2]);
            close_fd(&read_fd);
            return OBJ_ALREADY_EXISTS;
        } else {
            perror("open destination");
            close_fd(&read_fd);
            return FILE_DESCRIPTOR_FAULT;
        }
    }
    
    // assigning rights to the copied file

    if ((fchmod(copy_fd, empty_stat_reserve.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO))) == -1) {
        perror("Could not assign rights to copied file");
        close_fd(&copy_fd);
        close_fd(&read_fd);
        return RIGHTS_ASSIGN_FAULT;
    }

    // assigning rights to the copied file

    // copying process
    ssize_t nmRead = 0;
    while ((nmRead = read(read_fd, buffer, BUFSIZE)) > 0) {
        if ((file_write(copy_fd, buffer, nmRead)) != nmRead) {
            perror("Full file write failed!");
            close_fd(&copy_fd);
            close_fd(&read_fd);
            return RESOURCE_FAULT;
        }
    }
    
    if (nmRead == -1) {
        fprintf(stderr, " [ FD: %d ] Could not read a file", read_fd);
        close_fd(&copy_fd);
        close_fd(&read_fd);
        return FILE_DESCRIPTOR_FAULT;
    }
    close_fd(&copy_fd);
    close_fd(&read_fd);
    printf("File copying successful!\n");
    return 0;
}
