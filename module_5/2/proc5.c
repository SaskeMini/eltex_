#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#include <linux/slab.h>

#define PROC_FILENAME "eltex_proc"
#define PROC_PERMS 0666
#define MAX_WRITE_SIZE (1024 * 1024)

static size_t len = 0;
static size_t temp = 0;
static char *msg = NULL;

static ssize_t read_proc(struct file *filp, char __user *buf, size_t count, loff_t *offp)
{
    if (!msg || len == 0) {
        return 0;
    }

    if (count > temp) {
        count = temp;
    }
    temp = temp - count;

    if (copy_to_user(buf, msg + (len - temp - count), count)) {
        return -EFAULT;
    }

    if (count == 0) {
        temp = len;
    }
    return count;
}

static ssize_t write_proc(struct file *filp, const char __user *buf, size_t count, loff_t *offp)
{
    char *new_msg;

    if (count > MAX_WRITE_SIZE) {
        pr_err("proc5: Input too large\n");
        return -EINVAL;
    }
    
    new_msg = kmalloc(count + 1, GFP_KERNEL);
    if (!new_msg) {
        pr_err("proc5: Failed to allocate memory\n");
        return -ENOMEM;
    }

    if (copy_from_user(new_msg, buf, count)) {
        kfree(new_msg);
        return -EFAULT;
    }

    new_msg[count] = '\0';
    kfree(msg);
    msg = new_msg;
    len = count;
    temp = len;

    return count;
}

static const struct proc_ops proc_fops = {
    .proc_read = read_proc,
    .proc_write = write_proc,
};

static int __init proc_init(void)
{
    struct proc_dir_entry *entry;

    entry = proc_create(PROC_FILENAME, PROC_PERMS, NULL, &proc_fops);
    if (!entry) {
        pr_err("proc5: Failed to create /proc\n");
        return -ENOMEM;
    }

    return 0;
}

static void __exit proc_cleanup(void)
{
    remove_proc_entry(PROC_FILENAME, NULL);
    kfree(msg);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("KorotkovSasha");
MODULE_DESCRIPTION("Eltex module 5 task 2");

module_init(proc_init);
module_exit(proc_cleanup);
