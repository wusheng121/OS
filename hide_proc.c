#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/cred.h>

int hidden_flag = 1;  // 默认允许隐藏

struct hidden_pid_node {
    pid_t pid;
    struct list_head list;
};

static LIST_HEAD(hidden_pid_list);
static DEFINE_SPINLOCK(hidden_lock);

void add_hidden_pid(pid_t pid)
{
    struct hidden_pid_node *node;
    unsigned long flags;

    spin_lock_irqsave(&hidden_lock, flags);
    list_for_each_entry(node, &hidden_pid_list, list) {
        if (node->pid == pid) {
            spin_unlock_irqrestore(&hidden_lock, flags);
            return;
        }
    }
    node = kmalloc(sizeof(*node), GFP_KERNEL);
    if (!node) {
        spin_unlock_irqrestore(&hidden_lock, flags);
        return;
    }
    node->pid = pid;
    list_add(&node->list, &hidden_pid_list);
    spin_unlock_irqrestore(&hidden_lock, flags);
}

void remove_hidden_pid(pid_t pid)
{
    struct hidden_pid_node *node, *tmp;
    unsigned long flags;

    spin_lock_irqsave(&hidden_lock, flags);
    list_for_each_entry_safe(node, tmp, &hidden_pid_list, list) {
        if (node->pid == pid) {
            list_del(&node->list);
            kfree(node);
            break;
        }
    }
    spin_unlock_irqrestore(&hidden_lock, flags);
}

static int hidden_show(struct seq_file *m, void *v)
{
    seq_printf(m, "%d\n", hidden_flag);
    return 0;
}

static int hidden_open(struct inode *inode, struct file *file)
{
    return single_open(file, hidden_show, NULL);
}

static ssize_t hidden_write(struct file *file, const char __user *buf,
                            size_t count, loff_t *ppos)
{
    char val;
    if (copy_from_user(&val, buf, 1))
        return -EFAULT;

    hidden_flag = (val == '1') ? 1 : 0;
    return count;
}

static const struct file_operations hidden_fops = {
    .owner = THIS_MODULE,
    .open = hidden_open,
    .read = seq_read,
    .write = hidden_write,
    .release = single_release,
};

/* hidden_process */
static int hidden_process_show(struct seq_file *m, void *v)
{
    struct hidden_pid_node *node;

    seq_puts(m, "Hidden PIDs: ");
    list_for_each_entry(node, &hidden_pid_list, list) {
        seq_printf(m, "%d ", node->pid);
    }
    seq_puts(m, "\n");
    return 0;
}

static int hidden_process_open(struct inode *inode, struct file *file)
{
    return single_open(file, hidden_process_show, NULL);
}

static const struct file_operations hidden_process_fops = {
    .owner = THIS_MODULE,
    .open = hidden_process_open,
    .read = seq_read,
    .release = single_release,
};

/* 注册 /proc 文件 */
static int __init hidden_proc_init(void)
{
    proc_create("hidden", 0666, NULL, &hidden_fops);
    proc_create("hidden_process", 0444, NULL, &hidden_process_fops);
    return 0;
}

fs_initcall(hidden_proc_init);

