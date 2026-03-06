// kernel/hide.c
#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/sched.h>
#include <linux/pid.h>
#include <linux/rcupdate.h>
#include <linux/cred.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include <linux/list.h>
#include <linux/spinlock.h>
#include <linux/sched/signal.h>

extern int hidden_flag;

/* 在 hide_proc.c 中实现 */
extern void add_hidden_pid(pid_t pid);
extern void remove_hidden_pid(pid_t pid);

/*
 * 系统调用：按 PID 隐藏 / 取消隐藏单个进程
 */
SYSCALL_DEFINE2(hide, pid_t, pid, int, on)
{
    struct pid *pid_struct;
    struct task_struct *task;

    /* 仅 root 可调用 */
    if (!uid_eq(current_euid(), GLOBAL_ROOT_UID))
        return -EPERM;

    if (pid <= 0)
        return -EINVAL;

    rcu_read_lock();
    pid_struct = find_get_pid(pid);
    if (!pid_struct) {
        rcu_read_unlock();
        return -ESRCH;
    }

    task = pid_task(pid_struct, PIDTYPE_PID);
    if (!task) {
        put_pid(pid_struct);
        rcu_read_unlock();
        return -ESRCH;
    }

    get_task_struct(task);
    rcu_read_unlock();

    task_lock(task);
    task->hide = on ? 1 : 0;
    task_unlock(task);

    if (on)
        add_hidden_pid(pid);
    else
        remove_hidden_pid(pid);

    put_task_struct(task);
    put_pid(pid_struct);

    return 0;
}

/*
 * 系统调用：按 UID +（可选）进程名 批量隐藏 / 取消隐藏
 */
SYSCALL_DEFINE3(hide_user_process,
                uid_t, uid,
                const char __user *, binname,
                int, hide)
{
    struct task_struct *p;
    char kbin[TASK_COMM_LEN];
    bool has_bin = false;
    kuid_t target_kuid;

    /* 仅 root 可调用 */
    if (!uid_eq(current_euid(), GLOBAL_ROOT_UID))
        return -EPERM;

    if (hide != 0 && hide != 1)
        return -EINVAL;

    target_kuid = make_kuid(&init_user_ns, uid);

    /* 拷贝 binname（如有） */
    if (binname) {
        if (strncpy_from_user(kbin, binname, sizeof(kbin)) <= 0)
            return -EFAULT;
        kbin[TASK_COMM_LEN - 1] = '\0';
        has_bin = true;
    }

    /*
     * 遍历系统进程
     * 注意：
     * 1. 整个遍历过程保持在 RCU 读锁内
     * 2. 每一轮调用 cond_resched() 主动让出 CPU
     */
    rcu_read_lock();
    for_each_process(p) {
        const struct cred *cred;

        /* 防止长时间占用 CPU，导致系统假死 */
        cond_resched();

        cred = get_task_cred(p);
        if (!uid_eq(cred->uid, target_kuid)) {
            put_cred(cred);
            continue;
        }
        put_cred(cred);

        if (has_bin && strncmp(p->comm, kbin, TASK_COMM_LEN) != 0)
            continue;

        task_lock(p);
        p->hide = hide ? 1 : 0;
        task_unlock(p);

        if (hide)
            add_hidden_pid(p->pid);
        else
            remove_hidden_pid(p->pid);
    }
    rcu_read_unlock();

    return 0;
}

