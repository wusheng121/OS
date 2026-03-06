#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>

#define MAX_CMD 1024
#define MAX_ARG 64

/* 去除字符串首尾空白 */
char *trim(char *s)
{
    while (*s == ' ' || *s == '\t') s++;
    char *end = s + strlen(s) - 1;
    while (end > s && (*end == ' ' || *end == '\t' || *end == '\n'))
        *end-- = '\0';
    return s;
}

/* 执行不含管道的命令（含重定向） */
void redirect_and_exec(char *cmd)
{
    char *args[MAX_ARG];
    char *infile = NULL, *outfile = NULL;
    int argc = 0;

    char *token = strtok(cmd, " ");
    while (token) {
        if (strcmp(token, "<") == 0) {
            infile = strtok(NULL, " ");
        } else if (strcmp(token, ">") == 0) {
            outfile = strtok(NULL, " ");
        } else {
            args[argc++] = token;
        }
        token = strtok(NULL, " ");
    }
    args[argc] = NULL;

    if (infile) {
        int fd = open(infile, O_RDONLY);
        if (fd < 0) {
            perror("open infile");
            exit(1);
        }
        dup2(fd, STDIN_FILENO);
        close(fd);
    }

    if (outfile) {
        int fd = creat(outfile, 0644);
        if (fd < 0) {
            perror("open outfile");
            exit(1);
        }
        dup2(fd, STDOUT_FILENO);
        close(fd);
    }

    execvp(args[0], args);
    perror("exec");
    exit(1);
}

/* 递归处理管道命令 */
void pipe_exec(char *cmd)
{
    char *left = trim(strtok(cmd, "|"));
    char *right = strtok(NULL, "");

    if (!right) {
        redirect_and_exec(left);
        return;
    }

    int fd[2];
    pipe(fd);

    pid_t pid = fork();
    if (pid == 0) {
        close(fd[0]);
        dup2(fd[1], STDOUT_FILENO);
        close(fd[1]);
        redirect_and_exec(left);
    } else {
        close(fd[1]);
        dup2(fd[0], STDIN_FILENO);
        close(fd[0]);
        waitpid(pid, NULL, 0);
        pipe_exec(right);
    }
}

int main()
{
    char cmd[MAX_CMD];

    while (1) {
        printf("myShell> ");
        fflush(stdout);

        if (!fgets(cmd, sizeof(cmd), stdin))
            break;

        if (strcmp(cmd, "exit\n") == 0)
            break;

        pid_t pid = fork();
        if (pid == 0) {
            pipe_exec(cmd);
            exit(0);
        } else {
            waitpid(pid, NULL, 0);
        }
    }
    return 0;
}

