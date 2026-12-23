// SPDX-License-Identifier: GPL-2.0
/* ringbuf.c - /dev/ringbuf: a circular buffer exposed as a misc device */

#include <linux/module.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/mutex.h>
#include <linux/uaccess.h>

/* ---- State ---- */
#define RB_SIZE 4096

static char rb_buf[RB_SIZE];
static size_t rb_head, rb_tail, rb_count;
/* Mutex, not spinlock: the user-copy functions can sleep. */
static DEFINE_MUTEX(rb_lock);

/* ---- file_operations ---- */
static ssize_t rb_read(struct file *f, char __user *ubuf, size_t len, loff_t *off)
{
	size_t n, first;
	int ret;

	if (mutex_lock_interruptible(&rb_lock))
		return -ERESTARTSYS;

	if (rb_count == 0) {
		mutex_unlock(&rb_lock);
		return 0;
	}

	n = min(len, rb_count);
	first = min(n, RB_SIZE - rb_tail);

	ret = copy_to_user(ubuf, &rb_buf[rb_tail], first);
	if (ret) {
		mutex_unlock(&rb_lock);
		return -EFAULT;
	}

	if (n > first) {
		ret = copy_to_user(ubuf + first, rb_buf, n - first);
		if (ret) {
			mutex_unlock(&rb_lock);
			return -EFAULT;
		}
	}

	rb_tail = (rb_tail + n) % RB_SIZE;
	rb_count -= n;

	mutex_unlock(&rb_lock);
	return n;
}

static ssize_t rb_write(struct file *f, const char __user *ubuf, size_t len, loff_t *off)
{
	size_t n, space, first;
	int ret;

	if (mutex_lock_interruptible(&rb_lock))
		return -ERESTARTSYS;

	space = RB_SIZE - rb_count;
	if (space == 0) {
		mutex_unlock(&rb_lock);
		return -ENOSPC;
	}

	n = min(len, space);
	first = min(n, RB_SIZE - rb_head);

	ret = copy_from_user(&rb_buf[rb_head], ubuf, first);
	if (ret) {
		mutex_unlock(&rb_lock);
		return -EFAULT;
	}

	if (n > first) {
		ret = copy_from_user(rb_buf, ubuf + first, n - first);
		if (ret) {
			mutex_unlock(&rb_lock);
			return -EFAULT;
		}
	}

	rb_head = (rb_head + n) % RB_SIZE;
	rb_count += n;

	mutex_unlock(&rb_lock);
	return n;
}


static const struct file_operations rb_fops = {
	.owner = THIS_MODULE,
	.read  = rb_read,
	.write = rb_write,
};

static struct miscdevice rb_dev = {
	.minor = MISC_DYNAMIC_MINOR,
	.name  = "ringbuf",
	.fops  = &rb_fops,
	.mode  = 0666,
};

/* ---- module init / exit ---- */
static int __init rb_init(void)
{
	int ret = misc_register(&rb_dev);
	if (ret) {
		pr_err("ringbuf: register failed: %d\n", ret);
		return ret;
	}
	pr_info("ringbuf: loaded\n");
	return 0;
}

static void __exit rb_exit(void)
{
	misc_deregister(&rb_dev);
	pr_info("ringbuf: unloaded\n");
}

module_init(rb_init);
module_exit(rb_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Circular buffer char device");
