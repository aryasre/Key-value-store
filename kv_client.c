#include <sys/socket.h>
#include <sys/un.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define SOCKET_PATH "/tmp/uds-kv.sock" // Path to the Unix domain socket
#define BUF_SIZE 1024                    // Buffer size for reading/writing data

/*
 * Utility function to print error message and exit the program.
 */
static void die(const char *msg)
{
    perror(msg);
    exit(EXIT_FAILURE);
}

/*
 * Reads all available data from a file descriptor (fd) until either:
 *  - the buffer is full, or
 *  - a short read (<128 bytes) indicates the sender likely paused, or
 *  - EOF/error occurs.
 */
static ssize_t read_all_or_until_block(int fd, char *buf, size_t cap)
{
    ssize_t total = 0;

    for (;;)
    {
        ssize_t r = read(fd, buf + total, cap - (size_t)total);

        if (r > 0)
        {
            total += r;
            if ((size_t)total == cap)
                return total; // Buffer is full

            // Heuristic: stop reading if the last read was small (<128 bytes)
            if (r < 128)
                return total;
        }
        else if (r == 0)
        {
            // End of file — peer closed connection
            return total;
        }
        else
        {
            // Handle temporary read interruptions
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                return total;

            // Any other error
            return -1;
        }
    }
}

int main(void)
{
    /* Create a Unix domain socket */
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1)
        die("socket(AF_UNIX)");

    /* Prepare the socket address structure */
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    /* Connect to the server */
if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1)
    die("connect");


    printf("Connected to key-value server.\n");
    printf("Commands: SET key value | GET key | EXIT\n\n");

    char buf[BUF_SIZE];
    for (;;) {
        printf("> ");
        fflush(stdout);

        if (!fgets(buf, sizeof(buf), stdin))
            break;

        if (write(fd, buf, strlen(buf)) < 0)
            break;

        ssize_t n = read(fd, buf, sizeof(buf) - 1);
        if (n <= 0)
            break;

        buf[n] = '\0';
        printf("%s", buf);

        if (strncmp(buf, "BYE", 3) == 0)
            break;
    }

    close(fd);
    return 0;
}