#define _POSIX_C_SOURCE 200112L
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

#define HELLO_PATH "/dev/phantom_hello"
#define HELLO_TEXT "Hello from PhantomStub resource manager\n"

static void *read_client(void *unused) {
    char buffer[sizeof(HELLO_TEXT)];
    size_t used = 0U;
    int fd;
    (void)unused;

    fd = open(HELLO_PATH, O_RDONLY);
    if (fd == -1) {
        perror("open");
        return PTHREAD_CANCELED;
    }
    while (used < sizeof(buffer) - 1U) {
        ssize_t count = read(fd, buffer + used, sizeof(buffer) - 1U - used);
        if (count < 0) {
            perror("read");
            (void)close(fd);
            return PTHREAD_CANCELED;
        }
        if (count == 0) {
            break;
        }
        used += (size_t)count;
    }
    buffer[used] = '\0';
    if (close(fd) == -1) {
        perror("close");
        return PTHREAD_CANCELED;
    }
    if (strcmp(buffer, HELLO_TEXT) != 0) {
        fprintf(stderr, "unexpected read: %s", buffer);
        return PTHREAD_CANCELED;
    }
    return NULL;
}

int main(void) {
    pthread_t clients[2];
    void *results[2];
    int i;

    for (i = 0; i < 2; i++) {
        if (pthread_create(&clients[i], NULL, read_client, NULL) != 0) {
            perror("pthread_create");
            return 1;
        }
    }
    for (i = 0; i < 2; i++) {
        if (pthread_join(clients[i], &results[i]) != 0) {
            perror("pthread_join");
            return 1;
        }
        if (results[i] != NULL) {
            return 1;
        }
    }
    puts("PASS: two concurrent clients read independent full greetings");
    return 0;
}
