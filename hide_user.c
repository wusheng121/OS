#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/syscall.h>
#include <unistd.h>

#define SYS_HIDE_USER_PROCESS 441   /* 请确保与内核中 syscall 编号一致 */

int main(int argc, char *argv[])
{
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <uid> <name_or_-for-NULL> <0|1>\n", argv[0]);
        fprintf(stderr, "  name: binary name to match (exact). Use '-' or 'NULL' to pass NULL.\n");
        fprintf(stderr, "  flag: 1 = hide, 0 = unhide\n");
        return 2;
    }

    int uid = atoi(argv[1]);
    const char *name_arg = argv[2];
    const char *binname = NULL;
    int flag = atoi(argv[3]);

    if (flag != 0 && flag != 1) {
        fprintf(stderr, "flag must be 0 or 1\n");
        return 2;
    }

    /* 当用户输入 '-' 或 'NULL' 时，向内核传 NULL */
    if (strcmp(name_arg, "-") != 0 && strcasecmp(name_arg, "NULL") != 0) {
        binname = name_arg;
    } else {
        binname = NULL;  // <- 关键修复
    }

    /* 调用内核 syscall */
    long ret = syscall(SYS_HIDE_USER_PROCESS, uid, binname, flag);

    if (ret < 0) {
        fprintf(stderr, "sys_hide_user_process(%d, %s, %d) -> ret=%ld errno=%d (%s)\n",
                uid, binname ? binname : "NULL", flag, ret, errno, strerror(errno));
    } else {
        printf("sys_hide_user_process(%d, %s, %d) -> ret=%ld\n",
               uid, binname ? binname : "NULL", flag, ret);
    }

    return (ret < 0) ? 1 : 0;
}

