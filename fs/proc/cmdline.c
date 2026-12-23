// SPDX-License-Identifier: GPL-2.0
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <asm/setup.h>

#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
extern int susfs_spoof_cmdline_or_bootconfig(struct seq_file *m);
#endif

#define EXTRA_CMDLINE_SPACE 4096 /* tune as needed */
static char *new_command_line;

static int cmdline_proc_show(struct seq_file *m, void *v)
{
#ifdef CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG
	if (!susfs_spoof_cmdline_or_bootconfig(m)) {
		seq_putc(m, '\n');
		return 0;
	}
#endif
	// seq_printf(m, "%s\n", saved_command_line);

	seq_puts(m, new_command_line);
	seq_putc(m, '\n');
	return 0;
}

static int cmdline_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, cmdline_proc_show, NULL);
}

static const struct file_operations cmdline_proc_fops = {
	.open		= cmdline_proc_open,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.release	= single_release,
};

static int patch_flag_safe(char *buf, size_t buf_size, const char *flag, const char *val)
{
	size_t flag_len = strlen(flag);
	size_t val_len = strlen(val);
	char *start, *end;
	size_t tail_len, used, free_space;

	start = strstr(buf, flag);
	if (!start)
		return -EINVAL;

	/* end = pointer to separator (space) or to '\0' */
	end = start + flag_len + strcspn(start + flag_len, " ");
	/* tail_len includes the trailing NUL */
	tail_len = strlen(end) + 1;

	used = (start - buf) + flag_len; /* bytes up to end of flag name */
	if (used > buf_size)
		return -EINVAL;

	/* available bytes after where new val will end (including final NUL) */
	if (buf_size <= used + val_len)
		return -EINVAL;

	free_space = buf_size - (used + val_len);

	/* ensure we can move the tail (min(tail_len, free_space)) */
	if (tail_len > free_space) {
		/* Not enough room to expand without overflow */
		pr_warn("patch_flag_safe: not enough space to replace flag '%s'\n", flag);
		return -EINVAL;
	}

	/* shift tail to the right to make room (memmove safe for overlap) */
	memmove(start + flag_len + val_len, end, tail_len);
	/* write new value */
	memcpy(start + flag_len, val, val_len);

	return 0;
}

static int __init proc_cmdline_init(void)
{
	size_t orig_len;
	size_t alloc_sz;

	if (!saved_command_line)
		return -EINVAL;

	orig_len = strnlen(saved_command_line, COMMAND_LINE_SIZE);
	alloc_sz = orig_len + EXTRA_CMDLINE_SPACE + 1;

	new_command_line = kmalloc(alloc_sz, GFP_KERNEL);
	if (!new_command_line)
		return -ENOMEM;

	/* copy safely */
	strlcpy(new_command_line, saved_command_line, alloc_sz);

	/* Try to patch; check return value to know if it succeeded */
	patch_flag_safe(new_command_line, alloc_sz,
		"androidboot.verifiedbootstate=",
		"green androidboot.vbmeta.digest=3fc93a877b0bc0e92e89cde9bb1f89444ff9cfb70a3cce3d2cd8a77e0f2ecab7 androidboot.vbmeta.hash_alg=sha256 androidboot.vbmeta.size=4096 androidboot.vbmeta.avb_version=1.1");

	patch_flag_safe(new_command_line, alloc_sz, "buildvariant=", "user");

	proc_create("cmdline", 0, NULL, &cmdline_proc_fops);
	return 0;
}
fs_initcall(proc_cmdline_init);
