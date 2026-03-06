#include <stdio.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <stdlib.h>

#define __NR_hide 440   // 根据你设置的系统调用号

int main(int argc, char *argv[]) {
    if (argc != 3) {
        printf("Usage: %s <pid> <0/1>\n", argv[0]);
        printf("1 = hide, 0 = unhide\n");
        return -1;
    }

    pid_t pid = atoi(argv[1]);
    int on = atoi(argv[2]);

    long ret = syscall(__NR_hide, pid, on);
    printf("sys_hide(%d, %d) -> ret=%ld\n", pid, on, ret);

    return ret;
}

