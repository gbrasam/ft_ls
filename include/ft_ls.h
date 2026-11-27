/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_ls.h                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo- <gebravo-@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/30 12:05:33 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/27 12:10:05 by gebravo-         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef FT_LS_H
#define FT_LS_H

#include <stdio.h>
#include <unistd.h>																			/* readlink() */
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <dirent.h>
#include <stdint.h>
#include <time.h>
#include <sys/types.h>
#include <pwd.h>																			/* getpwuid(): user information by UID */
#include <grp.h>																			/* getgrgid(): group information by GID */
#include <sys/sysmacros.h>																	/* major() and minor() */
#include <inttypes.h>																		/* printf() has no specifier for blkcnt_t: '%jd' with a cast to intmax_t prints it portably */
#include <stdbool.h>

#define ID_CACHE_CAPACITY 			32														/* total capacity (32 entries) */
#define DATE_BUFFER_SIZE			32
#define HALF_YEAR_SECONDS			(31556952 / 2)											/* GNU ls uses half an average Gregorian year (365.2425 days / 2) = 15,778,476 s, not 15,768,000 s (365 * 24 * 60 * 60 / 2) */
#define LINK_BUFFER_INITIAL_SIZE	128

/**
 * t_argkind is the kind of a command-line argument.
 * Used internally by parser.c.
 *
 * ARG_SHORT       (=0) -> short option: "-a", "-l", "-lat", etc.
 *
 * ARG_LONG        (=1) -> long option: "--something".
 *                         It is recognized as a separate category
 *                         so it can be rejected properly -> error.
 *
 * ARG_OPERAND     (=2) -> operand: "dir", "file", "-", "", etc.
 *
 * ARG_END_OPTIONS (=3) -> end of options: "--".
 *                         Everything after it is an operand.
 */
typedef enum e_argkind
{
	ARG_SHORT,
	ARG_LONG,
	ARG_OPERAND,
	ARG_END_OPTIONS
}	t_argkind;

typedef enum e_operand_kind
{
	OPS_FILE,
	OPS_DIRECTORY,
	OPS_ERROR
}	t_operand_kind;

/**
 * t_fatal identifies the errors that force processing to stop.
 *
 * FATAL_NONE   (=0) -> no fatal error
 * FATAL_OPTION (=1) -> invalid command-line option
 * FATAL_NOMEM  (=2) -> dynamic memory allocation failure
 * FATAL_CLOCK  (=3) -> failure reading the system clock
 * FATAL_WRITE  (=4) -> failure writing the output
 *
 * RECOVERABLE VS FATAL ERRORS
 *
 * Recoverable error:
 * - The error happened, but processing can continue.
 * - Does not set ctx->fatal.
 * - Updates ctx->status according to its severity (1 or 2).
 *
 * Examples:
 * - lstat() fails on an entry found with readdir():
 *   status = 1; continue with the remaining entries.
 * - An argv operand does not exist:
 *   status = 2; continue with the remaining operands.
 *
 * Fatal error:
 * - Prevents normal processing from continuing.
 * - Sets ctx->fatal to the cause of the error.
 * - report_fatal() sets status = 2 and prints the message.
 *
 * Examples:
 * - Invalid option: FATAL_OPTION.
 * - Memory failure: FATAL_NOMEM.
 * - Clock failure: FATAL_CLOCK.
 * - Output write failure: FATAL_WRITE.
 *
 * IMPORTANT:
 * status = 2 does not necessarily mean a fatal error.
 * ctx->status tells how severe the error is.
 * ctx->fatal tells whether we must stop, and why.
 */
typedef enum e_fatal
{
	FATAL_NONE,
	FATAL_OPTION,
	FATAL_NOMEM,
	FATAL_CLOCK,
	FATAL_WRITE
}	t_fatal;

/**
 * t_opts holds the state of the mandatory options (flags)
 * of the subject (Chapter V Mandatory Part).
 *
 * 1 = option enabled
 * 0 = option disabled
 *
 * For example, running:
 * ./ft_ls -la
 *
 * l     = 1
 * a     = 1
 * big_r = 0
 * r     = 0
 * t     = 0
 */
typedef struct s_opts
{
	int	l;
	int	big_r;																				/* -R */
	int	a;
	int	r;
	int	t;
}	t_opts;

typedef struct s_uid_cache_entry
{
	uid_t				uid;
	char				*name;
}	t_uid_cache_entry;

typedef struct s_uid_cache
{
	t_uid_cache_entry	items[ID_CACHE_CAPACITY];											/* total capacity: ID_CACHE_CAPACITY (32 entries) */
	size_t				count;																/* number of used entries (initially 0) */
}	t_uid_cache;

typedef struct s_gid_cache_entry
{
	gid_t				gid;
	char				*name;
}	t_gid_cache_entry;

typedef struct s_gid_cache
{
	t_gid_cache_entry	items[ID_CACHE_CAPACITY];											/* total capacity: ID_CACHE_CAPACITY (32 entries) */
	size_t				count;																/* number of used entries (initially 0) */
}	t_gid_cache;

/**
 * Execution context.
 *
 * opts     which options are enabled
 * *prog    program name, prefix of the error messages
 * invalid  points to the information of an unsupported option:
 *          - short option: points to the invalid character
 *          - long option: points to the whole argument
 *          It does not modify the original string or allocate memory.
 * status (*) exit code of the program (0, 1 or 2)
 *			0 = successful run, no errors
 *			1 = minor problem, e.g. a subdirectory cannot be accessed with -R
 *			2 = serious problem: invalid option, inaccessible argv operand, out of memory
 * printed  whether something (a block on stdout) has already been printed
 * headers  whether the directory name must be printed as a header
 * fatal    whether an error occurred that forces us to stop
 * now      current reference date and time (struct timespec).
 *          Initialized only once, in init_long_format_time(),
 *          and only with -l, to decide how to display the
 *          modification date of the files.
 *
 * IMPORTANT: status = 2 does not necessarily mean a fatal error.
 * A recoverable error can set status = 2 and processing
 * continues with the remaining operands.
 *
 * Member access:
 * - Through a pointer: t_ctx *ctx; -> ctx->prog
 *   (equivalent to (*ctx).prog)
 * - Through the struct:  t_ctx ctx;  -> ctx.prog
 *
 * (*) status
 * GNU ls distinguishes the severity of the errors:
 *
 * - status = 0: no errors occurred.
 * - status = 1: minor error while processing an entry found inside
 *   a directory (e.g. lstat() fails on an entry returned
 *   by readdir()).
 * - status = 2: serious error, e.g. an operand given directly
 *   in argv cannot be accessed.
 *
 * ctx->status is global to the whole ft_ls run; it does not belong
 * to each operand or to each directory entry.
 *
 * Therefore it must keep the most severe error found:
 * if it is already 2 because of a previous error, a later minor
 * error must not lower it to 1.
 *
 * status = 1 is set only when its current value is 0.
 * If it is already 1 or 2, it is kept.
 *
 * An lstat() failure is not fatal for processing:
 * the entry name is kept, stat_ok stays 0
 * and processing continues with the remaining directory entries.
 */
typedef struct s_ctx
{
	t_opts				opts;
	const char			*prog;
	const char			*invalid;
	t_uid_cache			uid_cache;
	t_gid_cache			gid_cache;
	t_argkind			invalid_kind;
	int					status;
	bool				printed;
	bool				headers;
	t_fatal				fatal;
	int					error_errno;													/* errno of the fatal error of the run */
	struct timespec		now;

}	t_ctx;

typedef struct s_operand_info
{
	const char			*name;
	t_operand_kind		kind;
	int					err;															/* errno of this operand's error */
	struct stat			st;
	int					stat_ok;														/* 1: st valid; 0: lstat() not called or failed */
}	t_operand_info;

typedef struct s_operand_list
{
	t_operand_info		*items;
	size_t				count;
}	t_operand_list;

/**
 * Stores the operands in their original order.
 * During parsing we must not lose the order in which the user
 * wrote the operands.
 *
 * Example:
 * ./ft_ls -a dir2 file dir1
 *
 * ctx->opts	a = 1, rest = 0
 * ops			["dir2", "file", "dir1"]
 *
 * The context holds the state the program needs to share,
 * while ops stores the parsing result for the operands:
 * which ones the user wrote and in what order.
 */
typedef struct s_operands
{
	char				**items;
	size_t				count;
}	t_operands;

/*
 * METADATA OF A DIRECTORY ENTRY: struct stat
 *
 * st is a structure that stores the file metadata.
 * When a function receives const struct stat *st, it receives
 * a pointer to that structure and cannot modify it through it.
 *
 * MAIN FIELDS OF struct stat (LINUX)
 *
 * Type             Field       Meaning                      Format   Conversion
 * -----------------------------------------------------------------------------------
 * mode_t           st_mode     File type and permissions    %jo      (uintmax_t) unsigned octal
 * off_t            st_size     Logical size in bytes        %jd      (intmax_t) signed decimal
 * dev_t            st_rdev     Device identifier            N/A      major() / minor()
 * struct timespec  st_mtim     Last modification            N/A      localtime_r()
 * uid_t            st_uid      Owner ID                     %ju      (uintmax_t) unsigned decimal
 * gid_t            st_gid      Group ID                     %ju      (uintmax_t) unsigned decimal
 * nlink_t          st_nlink    Number of hard links         %ju      (uintmax_t) unsigned decimal
 * blkcnt_t         st_blocks   512 B blocks (Linux)         %jd      (intmax_t) signed decimal
 *
 * %jd  -> Signed decimal integer (intmax_t).
 * %ju  -> Unsigned decimal integer (uintmax_t).
 * %jo  -> Unsigned octal integer (uintmax_t).
 *
 * <stdint.h> defines intmax_t and uintmax_t.
 * <inttypes.h> also provides the PRI... format macros.
 *
 * DATA TYPES AND DIGIT COUNTING
 *
 * Although the fields have different types, the same function
 * can count the digits of their non-negative integer values,
 * as long as the conversion to size_t is appropriate.
 *
 * st_size is of type off_t, usually signed.
 * A negative value must be handled explicitly
 * before converting it to size_t.
 *
 * st_mtim is a timespec structure, not an integer.
 * It is handled differently from the numeric fields.
 *
 * st_rdev is of type dev_t and represents a device
 * identifier, not a size in bytes.
 *
 * st_size VS st_blocks
 *
 * st_size:
 * - Logical size of the file in bytes.
 * - Used to compute the width of the size column
 *   in long format (-l).
 * - For device files, ls -l shows major, minor
 *   instead of st_size.
 *
 * st_blocks:
 * - Allocated space, in 512-byte units on Linux.
 * - Used to compute the total shown when listing
 *   directories with -l.
 *
 * Example:
 * A file may have:
 * - st_size = 1000 bytes.
 * - st_blocks = 8 blocks of 512 bytes = 4096 bytes allocated.
 *
 * SPECIAL DEVICES: st_rdev, major() and minor()
 *
 * On Linux, some files represent devices.
 * Their type is identified through st_mode:
 *
 * - S_ISCHR(st_mode): character device (c).
 * - S_ISBLK(st_mode): block device (b).
 *
 * For these files, ls -l does not show st_size.
 * Instead, it shows two numbers: major, minor.
 *
 * st_rdev:
 * - A struct stat field of type dev_t.
 * - Holds the identifier of the represented device.
 * - Not to be confused with st_dev, which identifies the
 *   device on which the file itself resides.
 *
 * major() and minor():
 * - They are not struct stat fields.
 * - They are macros that extract the components of st_rdev on Linux.
 * - major(): identifies the driver or device group.
 * - minor(): identifies the device within that group.
 *
 * On Linux they are declared in:
 *
 * #include <sys/sysmacros.h>
 *
 * Example:
 *
 * ls -l /dev/null
 * crw-rw-rw- 1 root root 1, 3 Oct  8 13:53 /dev/null
 *
 * - c: character device.
 * - 1: major.
 * - 3: minor.
 *
 * In C:
 *
 * major(st->st_rdev)
 * minor(st->st_rdev)
 *
 * To print their decimal values, cast them
 * to uintmax_t and use the %ju format.
 *
 * IMPORTANT FOR ft_ls:
 *
 * - Regular files: print st_size.
 * - Directories: print st_size.
 * - Symbolic links: print st_size of the link itself.
 * - Character devices: print major, minor.
 * - Block devices: print major, minor.
 *
 * Preparing the -l widths must take into account:
 *
 * - The maximum width of the sizes (st_size).
 * - The maximum width of major.
 * - The maximum width of minor.
 * - The total width needed to represent major, minor.
 *
 * The column shared by sizes and device identifiers
 * must have enough room for both formats.
 *
 * USE OF THE METADATA IN ft_ls
 *
 * -l: uses the file type, permissions, number of links,
 *     owner, group, size or device identifier
 *     (major, minor) and modification date to print
 *     the long format.
 *
 * -t: uses st_mtim to sort the files by their
 *     last modification date and time.
 *
 * -R: uses S_ISDIR(st.st_mode) to identify directories
 *     and decide whether to recurse into them, following
 *     the rules for symbolic links.
 *
 * GETTING THE METADATA: lstat()
 *
 * The metadata of each entry is obtained with lstat().
 *
 * lstat(const char *path, struct stat *buf):
 * - path: path of the entry to query.
 * - buf: address of the structure where the metadata is stored.
 * - Returns 0 on success.
 * - Returns -1 on failure and sets errno.
 *
 * To query a directory entry, its path is built
 * with build_path().
 *
 * Example:
 * - Directory: "src"
 * - Entry name: "clean.c"
 * - Built path: "src/clean.c"
 *
 * path = build_path(directory, entry->name);
 * lstat(path, &entry->st);
 *
 * IMPORTANT:
 * - lstat() queries the metadata of the file itself.
 * - If the entry is a symbolic link, it does not follow
 *   the link to its target.
 * - If lstat() succeeds, entry->st holds the metadata
 *   of the symbolic link itself, not of its target.
 * - The memory allocated by build_path() must be freed
 *   with free(path) once it is no longer needed.
 *
 * DIRECTORY ENTRIES VS OPERANDS
 *
 * Directory entries are queried with lstat().
 *
 * Operands received through argv are classified
 * differently, in get_operand_info(), which uses
 * stat() and lstat() depending on the case.
 *
 * Getting the metadata of an entry must therefore not be
 * confused with classifying the operands.
 *
 * ENTRY TYPE: d_type
 *
 * readdir() returns a pointer to struct dirent, which contains,
 * among other fields, the name (d_name) and the type (d_type).
 *
 * On Linux, d_type is of type unsigned char.
 * It is an unsigned integer value, not a text character.
 *
 * COMMON d_type VALUES:
 *
 *   DT_REG     Regular file                    (-)
 *   DT_DIR     Directory                       (d)
 *   DT_LNK     Symbolic link                   (l)
 *   DT_CHR     Character device                (c)
 *   DT_BLK     Block device                    (b)
 *   DT_FIFO    Named pipe (FIFO)               (p)
 *   DT_SOCK    Socket                          (s)
 *   DT_UNKNOWN Unknown type                    (?)
 *
 * The characters in parentheses are the ones that represent
 * these types in the first position of the long format (-l).
 * They are not the numeric values of the DT_* constants.
 *
 * LIMITATIONS OF d_type:
 *
 * d_type does not always tell the entry type.
 * Some file systems return DT_UNKNOWN.
 *
 * In addition, d_type holds no permissions, owner, group,
 * size or dates. lstat() is needed to get them.
 *
 * WHY IS d_type STORED?
 *
 * readdir() may find an entry, but lstat() may fail
 * afterwards, e.g. if another process removes
 * the file between both calls.
 *
 * If lstat() fails, st holds no valid metadata,
 * but the name and the type obtained earlier
 * through readdir() can be kept.
 *
 * That is why d_type is stored in t_directory_entry.
 *
 * The whole struct dirent is not stored:
 * only the needed data is copied.
 *
 * - name: copy of the name obtained from d_name.
 * - d_type: copy of the type reported by readdir().
 *
 * This allows ls -l to show the type when it is
 * known, even if the other fields are unknown.
 *
 * Example:
 *
 *   name    = "file.txt"
 *   d_type  = DT_REG
 *   stat_ok = 0
 *
 * readdir() found "file.txt" and identified it as a
 * regular file, but lstat() did not provide its metadata.
 *
 * '-' can be used as the type character and '?' to
 * represent the permissions and the other unknown data.
 *
 * If d_type == DT_UNKNOWN, the type is unknown too
 * and '?' is used in the first position.
 *
 * IMPORTANT:
 *
 * d_type reflects the information obtained by readdir().
 * It may become outdated if the entry changes.
 *
 * If lstat() succeeds, st_mode is used to determine
 * the actual type observed by that call.
 *
 * METADATA VALIDITY: stat_ok
 *
 * stat_ok tells whether the metadata of an entry
 * was obtained successfully with lstat().
 *
 * - stat_ok = 1:
 *   lstat() succeeded.
 *   entry->st holds valid metadata.
 *   Its fields can be read and the type taken from st_mode.
 *
 * - stat_ok = 0:
 *   lstat() has not run yet or has failed.
 *   The fields of entry->st must not be used.
 *   The name and d_type obtained from readdir() are kept.
 *
 * IMPORTANT:
 *
 * stat_ok does not tell whether readdir() found the entry.
 * It tells whether lstat() managed to get its metadata.
 *
 * Never use entry->st when stat_ok == 0.
 *
 * This especially affects the -l width computation,
 * sorting by date (-t) and recursion (-R).
 *
 * In long format (-l), if stat_ok == 0, d_type can be
 * used to represent the type when it is known,
 * and '?' for the unavailable metadata.
 */
typedef struct s_directory_entry
{
	char				*name;
	struct stat			st;
	int					stat_ok;														/* 1: st valid; 0: lstat() not called or failed */
	unsigned char		d_type;															/* type returned by readdir(); DT_UNKNOWN if unknown */
}	t_directory_entry;

typedef struct s_directory_list
{
	const char			*directory_name;
	t_directory_entry	*items;
	size_t				count;      													/* stored entries */
	size_t				capacity;   													/* allocated space, in number of entries */
}	t_directory_list;

/*
 * Stores the maximum column widths of the long format (-l).
 *
 * Only the widths of the columns whose length can vary between
 * files are stored: links, owner, group, size and major/minor.
 * Fixed-width columns (type, permissions and date) and the file
 * name do not need this computation.
 *
 * Widths are computed per listing, before printing its entries,
 * to keep the columns aligned.
 *
 * - OPS_FILE operands: the widths of the files received as
 *   arguments are computed, without printing the "total" line.
 *
 * - Directory entries (OPS_DIRECTORY operands):
 *   the widths and, separately, the total blocks of the
 *   entries to be shown are computed.
 *   Each directory has its own widths and its own total.
 *
 * Example: ls -l src/
 *
 * total 16
 * -rw-r--r-- 1 ana staff  800 oct 31 12:00 main.c
 * -rw-r--r-- 1 ana staff 2500 oct 30 10:00 utils.c
 *
 * "total" is neither the number of files nor the sum of st_size,
 * but the allocated disk blocks, computed from st_blocks.
 * On Linux, st_blocks is usually expressed in 512-byte units;
 * GNU ls usually shows the total in 1024-byte units by default,
 * although this may vary with the configuration.
 *
 * When files are listed directly (ls -l main.c utils.c),
 * "total" is not shown, because no directory is being listed.
 *
 * st->st_size → actual file size, in bytes for regular files
 * widths.size → maximum number of characters needed to print that size in the listing
 * st_size = 800	→ 3 characters widths.size = 3;
 * st_size = 2500	→ 4 characters widths.size = 4;
 * This reserves 'size' positions for the size column
 * and right-aligns the numbers.
 *
 * IMPORTANT: the width is the number of characters of the
 * printed representation, not the size of the data in memory.
 *
 * For example, st_nlink can be printed as 1, 12 or 125
 * (1, 2 or 3 characters), although its type has a fixed size
 * in memory. The same applies to st_size.
 *
 * That is why size_t is used: each field stores a number
 * of characters, not the original metadata value.
 */
typedef struct s_print_widths
{
	size_t				nlink;															/* max width of st_nlink (number of hard links) */
	size_t				size;															/* max width of st_size, in characters */
	size_t				owner;															/* max width of the owner (st_uid -> getpwuid()) */
	size_t				group;															/* max width of the group (st_gid -> getgrgid()) */
	size_t				major;															/* max width of the major number (first its max digits; then prepare_size_widths() adds the left padding that aligns it with st_size) - identifies the driver or device type managed by the kernel */
	size_t				minor;															/* max width of the minor number - identifies the specific device or unit handled by that driver */
}	t_print_widths;


/* init.c */
void	init_ctx(t_ctx *ctx, const char *prog);
void	init_ops(t_operands *ops);
void	init_operand_list(t_operand_list *operand_list);
void	init_long_format_time(t_ctx *ctx);
void	init_directory_list(const char *directory_name, t_directory_list *directory_list);
void	init_print_widths(t_print_widths *print_widths);

/* parser.c */
int		parse_args(int argc, char **argv, t_ctx *ctx, t_operands *ops);

/* run.c */
void	run_ls(t_ctx *ctx, t_operands *ops);

/* operands_classify.c */
void	classify_operands(t_ctx *ctx, t_operands *ops, t_operand_list *operand_list);

/* operands_handle.c */
/* operand level: walks operand_list
   and identifies the OPS_ERROR, OPS_FILE and OPS_DIRECTORY operands */
void	handle_operands(t_ctx *ctx, t_operand_list *operand_list);

/* directory_entries.c */
/* single directory level: life cycle of one directory */
void	list_directory(t_ctx *ctx, const char *directory_name, bool is_operand);

/* load_directory_entries.c (open, read and store) */
int		load_directory_entries(t_ctx *ctx, const char *directory_name, t_directory_list *directory_list, bool is_operand);

/* display_directory_entries.c */
/* sorts the entries and coordinates their display */
void	handle_directory_entries(t_ctx *ctx, t_directory_list *directory_list);

/* directory_entries_utils.c */
int		calculate_capacity(size_t capacity, size_t *new_capacity);
int		load_stat(t_ctx *ctx, const char *directory_name, t_directory_entry *directory_entry);
int		ensure_capacity(t_directory_list *directory_list);

/* sort_directory.c */
void	sort_directory_entries(t_ctx *ctx, t_directory_list *directory_list);

/* sort_operand.c */
void	sort_operands(t_ctx *ctx, t_operand_list *operand_list);

/* long_format.c */
/* phase 1: listing preparation */
void	update_print_widths(t_ctx *ctx, const struct stat *st, t_print_widths *widths);
void	prepare_size_widths(t_print_widths *widths);
/* phase 2: long format printing */
/* 2a.- valid metadata (st): print using the lstat() metadata */
void	print_long_format(t_ctx *ctx, const char *entry_name, const char *path, const struct stat *st, const t_print_widths *widths);
/* 2b.- invalid metadata (st): print d_type and '?' for the unknown metadata */
void	print_unknown_long_format(const char *entry_name, unsigned char d_type, const t_print_widths *widths);

/* id_cache.c */
const char	*get_user_name(t_ctx *ctx, uid_t uid);
const char	*get_group_name(t_ctx *ctx, gid_t gid);

/* long_format_utils.c */
size_t	count_digits(size_t value);
void	update_max_width(size_t width, size_t *max_width);
void	format_file_mode(mode_t mode, char permissions[11]);
void	print_file_owner(t_ctx *ctx, uid_t uid, size_t width);
void	print_file_group(t_ctx *ctx, gid_t gid, size_t width);
void	format_file_time(const struct stat *st, const struct timespec *now, char date[DATE_BUFFER_SIZE]);
char	*read_link_target(t_ctx *ctx, const char *path, const struct stat *st);

/* error.c */
void	report_fatal(t_ctx *ctx);
void	report_error(t_ctx *ctx, bool serious, const char *error_message, const char *path, int error_errno);
void	check_stdout_error(t_ctx *ctx);

/* clean.c */
void	clean_all(t_ctx *ctx, t_operands *ops);
void	clean_directory_list(t_directory_list *list);

/* utils.c */
char	*build_path(const char *name_directory, const char *name_entry);

#endif
