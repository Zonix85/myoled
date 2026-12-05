#include <linux/module.h>
#include <linux/export-internal.h>
#include <linux/compiler.h>

MODULE_INFO(name, KBUILD_MODNAME);

__visible struct module __this_module
__section(".gnu.linkonce.this_module") = {
	.name = KBUILD_MODNAME,
	.init = init_module,
#ifdef CONFIG_MODULE_UNLOAD
	.exit = cleanup_module,
#endif
	.arch = MODULE_ARCH_INIT,
};



static const struct modversion_info ____versions[]
__used __section("__versions") = {
	{ 0x92997ed8, "_printk" },
	{ 0xa7fb13f4, "i2c_register_driver" },
	{ 0x1ef2d6c9, "i2c_del_driver" },
	{ 0x4dfa8d4b, "mutex_lock" },
	{ 0x22adbf50, "nonseekable_open" },
	{ 0x3213f038, "mutex_unlock" },
	{ 0xa65c6def, "alt_cb_patch_nops" },
	{ 0x0296695f, "refcount_warn_saturate" },
	{ 0x6c364e6d, "i2c_transfer_buffer_flags" },
	{ 0xf0fdf6cb, "__stack_chk_fail" },
	{ 0x4829a47e, "memcpy" },
	{ 0x1c9e978f, "memdup_user" },
	{ 0x037a0cba, "kfree" },
	{ 0x9524ab9d, "misc_deregister" },
	{ 0x40b8f921, "_dev_info" },
	{ 0x3d56347b, "_dev_warn" },
	{ 0x4706e464, "kmalloc_caches" },
	{ 0x950c3596, "__kmalloc_cache_noprof" },
	{ 0xcefb0c9f, "__mutex_init" },
	{ 0x68467527, "device_property_read_u32_array" },
	{ 0xb8342c83, "__kmalloc_noprof" },
	{ 0xdcb764ad, "memset" },
	{ 0x4eb96a25, "misc_register" },
	{ 0x38022ea8, "module_layout" },
};

MODULE_INFO(depends, "");

MODULE_ALIAS("of:N*T*Ccustom,myoled");
MODULE_ALIAS("of:N*T*Ccustom,myoledC*");

MODULE_INFO(srcversion, "AB353879EE024E2ABBC6B83");
