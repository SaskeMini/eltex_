#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

static int device_open(struct inode *, struct file *);
static int device_release(struct inode *, struct file *);
static ssize_t device_read(struct file *, char __user *, size_t, loff_t *);
static ssize_t device_write(struct file *, const char __user *, size_t, loff_t *);

#define SUCCESS 0
#define DEVICE_NAME "chardev"
#define MAX_BUF_LEN 4096

static int major;
enum {
    CDEV_NOT_USED = 0,
    CDEV_EXCLUSIVE_OPEN = 1,
};

static atomic_t already_open = ATOMIC_INIT(CDEV_NOT_USED);
static char *msg = NULL;
static size_t msg_len = 0;
static struct class *cls;

static struct file_operations chardev_fops = {
    .owner = THIS_MODULE,
    .read = device_read,
    .write = device_write,
    .open = device_open,
    .release = device_release,
};

static int __init chardev_init(void) {
    struct device *dev_ret;
    const char *init_str = "Default message\n";

    msg_len = strlen(init_str);
    msg = kmalloc(msg_len + 1, GFP_KERNEL);
    if (!msg) {
        pr_err("Failed to allocate memory\n");
        return -ENOMEM;
    }
    memcpy(msg, init_str, msg_len + 1);

    major = register_chrdev(0, DEVICE_NAME, &chardev_fops);
    if (major < 0) {
        pr_err("Registering char device failed with %d\n", major);
        kfree(msg);
        return major;
    }

    cls = class_create(DEVICE_NAME);
    if (IS_ERR(cls)) {
        pr_err("Failed to create class\n");
        unregister_chrdev(major, DEVICE_NAME);
        kfree(msg);
        return PTR_ERR(cls);
    }

    dev_ret = device_create(cls, NULL, MKDEV(major, 0), NULL, DEVICE_NAME);
    if (IS_ERR(dev_ret)) {
        pr_err("Failed to create device\n");
        class_destroy(cls);
        unregister_chrdev(major, DEVICE_NAME);
        kfree(msg);
        return PTR_ERR(dev_ret);
    }

    return SUCCESS;
}

static void __exit chardev_exit(void) {
    device_destroy(cls, MKDEV(major, 0));
    class_destroy(cls);
    unregister_chrdev(major, DEVICE_NAME);
    kfree(msg);
}

static int device_open(struct inode *inode, struct file *file) {
    if (atomic_cmpxchg(&already_open, CDEV_NOT_USED, CDEV_EXCLUSIVE_OPEN))
        return -EBUSY;
    return SUCCESS;
}

static int device_release(struct inode *inode, struct file *file) {
    atomic_set(&already_open, CDEV_NOT_USED);
    return SUCCESS;
}

static ssize_t device_read(struct file *filp, char __user *buffer, size_t length, loff_t *offset) {
    int bytes_read = 0;
    const char *msg_ptr = msg;

    if (!msg || *offset >= msg_len || !*(msg_ptr + *offset)) {
        *offset = 0;
        return 0;
    }

    msg_ptr += *offset;

    while (length && *msg_ptr) {
        if (put_user(*(msg_ptr++), buffer++))
            return -EFAULT;
        length--;
        bytes_read++;
    }

    *offset += bytes_read;
    return bytes_read;
}

static ssize_t device_write(struct file *filp, const char __user *buff, size_t len, loff_t *off) {
    char *tmp_buf;
    char *new_msg;
    size_t bytes_to_copy;
    size_t i;

    if (len == 0)
        return 0;

    bytes_to_copy = (len > MAX_BUF_LEN) ? MAX_BUF_LEN : len;

    tmp_buf = kmalloc(bytes_to_copy, GFP_KERNEL);
    if (!tmp_buf)
        return -ENOMEM;

    if (copy_from_user(tmp_buf, buff, bytes_to_copy)) {
        kfree(tmp_buf);
        return -EFAULT;
    }

    new_msg = kmalloc(bytes_to_copy + 1, GFP_KERNEL);
    if (!new_msg) {
        kfree(tmp_buf);
        return -ENOMEM;
    }

    for (i = 0; i < bytes_to_copy; i++)
        new_msg[i] = tmp_buf[bytes_to_copy - 1 - i];
    new_msg[bytes_to_copy] = '\0';

    kfree(tmp_buf);
    kfree(msg);
    msg = new_msg;
    msg_len = bytes_to_copy;

    return bytes_to_copy;
}

module_init(chardev_init);
module_exit(chardev_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("KorotkovSasha");
ODULE_DESCRIPTION("eltex module 5 task 4");

