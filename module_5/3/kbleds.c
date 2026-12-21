#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/tty.h>
#include <linux/kd.h>
#include <linux/vt.h>
#include <linux/console_struct.h>
#include <linux/vt_kern.h>

#define SYSFS_DIRNAME "eltex_leds"
#define SYSFS_PERMS 0660
#define MAX_LED_MASK 0x07
#define RESTORE_LEDS 0xFF

static struct kobject *leds_kobj = NULL;
static struct tty_driver *my_driver = NULL;
static int led_mask = 0;

static ssize_t read_leds(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return sysfs_emit(buf, "%d\n", led_mask);
}

static ssize_t write_leds(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    int val;
    int ret;

    ret = kstrtoint(buf, 10, &val);
    if (ret < 0 || val < 0 || val > MAX_LED_MASK) {
        pr_err("kbleds: Invalid mask");
        return -EINVAL;
    }

    if (!vc_cons[fg_console].d || !vc_cons[fg_console].d->port.tty) {
        pr_err("kbleds: Active tty not found");
        return -ENODEV;
    }

    ret = (my_driver->ops->ioctl)(vc_cons[fg_console].d->port.tty, KDSETLED, val == 0 ? RESTORE_LEDS : val);
    if (ret < 0) {
        pr_err("kbleds: ioctl failed");
        return ret;
    }

    led_mask = val;
    return count;
}

static struct kobj_attribute leds_attr = __ATTR(led_mask, SYSFS_PERMS, read_leds, write_leds);

static int __init kbleds_init(void)
{
    int error;

    if (!vc_cons[fg_console].d || !vc_cons[fg_console].d->port.tty) {
        pr_err("kbleds: Active tty console not found");
        return -ENODEV;
    }

    my_driver = vc_cons[fg_console].d->port.tty->driver;
    if (!my_driver || !my_driver->ops || !my_driver->ops->ioctl) {
        pr_err("kbleds: tty driver ioctl not supported");
        return -ENOSYS;
    }

    leds_kobj = kobject_create_and_add(SYSFS_DIRNAME, kernel_kobj);
    if (!leds_kobj) {
        pr_err("kbleds: Failed to create eltex_leds");
        return -ENOMEM;
    }

    error = sysfs_create_file(leds_kobj, &leds_attr.attr);
    if (error) {
        pr_err("kbleds: Failed to create sysfs file");
        kobject_put(leds_kobj);
        return error;
    }

    return 0;
}

static void __exit kbleds_cleanup(void)
{
    if (my_driver && my_driver->ops && my_driver->ops->ioctl &&
        vc_cons[fg_console].d && vc_cons[fg_console].d->port.tty) {
        (my_driver->ops->ioctl)(vc_cons[fg_console].d->port.tty, KDSETLED, RESTORE_LEDS);
    }

    kobject_put(leds_kobj);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("KorotkovSasha");
MODULE_DESCRIPTION("Eltex module 5 task 3");

module_init(kbleds_init);
module_exit(kbleds_cleanup);
