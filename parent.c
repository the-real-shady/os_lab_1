#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void verbose_error(const char *msg) {
    perror(msg);
    exit(1);
}

int main(void) {
    int pipe1[2], pipe2[2];
    if (pipe(pipe1) == -1)
        verbose_error("pipe1");
    if (pipe(pipe2) == -1)
        verbose_error("pipe2");

    char *file1 = NULL, *file2 = NULL;

    size_t cap1 = 0, cap2 = 0;
    printf("Имя файла для child #1: ");
    fflush(stdout);
    if (getline(&file1, &cap1, stdin) < 1)
        return 0;
    printf("Имя файла для child #2: ");
    fflush(stdout);
    if (getline(&file2, &cap2, stdin) < 1)
        return 0;
    file1[strcspn(file1, "\n")] = 0;
    file2[strcspn(file2, "\n")] = 0;
    pid_t c1 = fork();
    if (c1 == -1)
        verbose_error("fork c1");
    if (c1 == 0) {
        int fd_out = open(file1, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd_out == -1)
            verbose_error("open file1");
        if (dup2(pipe1[0], STDIN_FILENO) == -1)
            verbose_error("dup2 pipe1");
        if (dup2(fd_out, STDOUT_FILENO) == -1)
            verbose_error("dup2 file1");
        close(fd_out);
        close(pipe1[0]);
        close(pipe1[1]);
        close(pipe2[0]);
        close(pipe2[1]);
        execl("./child", "child", (char *)NULL);
        verbose_error("exec child1");
    }
    pid_t c2 = fork();
    if (c2 == -1)
        verbose_error("fork c2");
    if (c2 == 0) {
        int fd_out = open(file2, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd_out == -1)
            verbose_error("open file2");
        if (dup2(pipe2[0], STDIN_FILENO) == -1)
            verbose_error("dup2 pipe2");
        if (dup2(fd_out, STDOUT_FILENO) == -1)
            verbose_error("dup2 file2");
        close(fd_out);
        close(pipe2[0]);
        close(pipe2[1]);
        close(pipe1[0]);
        close(pipe1[1]);
        execl("./child", "child", (char *)NULL);
        verbose_error("exec child2");
    }

    close(pipe1[0]);
    close(pipe2[0]);

    char *line = NULL;
    size_t cap = 0;
    ssize_t n;
    long idx = 0;

    while ((n = getline(&line, &cap, stdin)) != -1) {
        if (n == 1 && line[0] == '\n')
            break;
        ++idx;
        int fd = (idx % 2) ? pipe1[1] : pipe2[1];
        if (write(fd, line, n) != n)
            verbose_error("write");
    }

    free(line);
    free(file1);
    free(file2);

    close(pipe1[1]);
    close(pipe2[1]);

    int st;
    waitpid(c1, &st, 0);
    waitpid(c2, &st, 0);

    return 0;
}