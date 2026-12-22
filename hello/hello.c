#include <linux/module.h>
#include <linux/init.h>

static char *name = "world";
module_param(name, charp, 0444);         
MODULE_PARM_DESC(name, "who to greet");

static int __init hello_init(void)
{
	pr_info("hello: Hello, %s\n", name);
	return 0;                      
}

static void __exit hello_exit(void)
{
	pr_info("hello: Goodbye, %s\n", name);                      
}

module_init(hello_init);
module_exit(hello_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Peninah Deichman");
MODULE_DESCRIPTION("Hello world module with a parameter");

