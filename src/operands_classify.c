/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   operands_classify.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo- <gebravo-@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 12:10:27 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/27 12:25:01 by gebravo-         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
 * Queries the metadata of an operand and classifies it into
 * t_operand_info (kind, err, st, stat_ok).
 *
 * 1. With -l, a symbolic link is OPS_FILE with its own lstat()
 *    metadata: it is shown as "link -> target", not followed.
 *    ("link/", with a trailing slash, forces it to be resolved.)
 * 2. stat() follows links:
 *    - directory -> OPS_DIRECTORY, keeps the stat() metadata.
 *    - otherwise -> lstat() gets the operand's own metadata:
 *      OPS_FILE, or OPS_ERROR if lstat() fails.
 * 3. If stat() fails, errno is saved first (lstat() may change it):
 *    - ENOENT (e.g. a broken symbolic link): lstat() checks
 *      whether the operand itself exists -> OPS_FILE, else OPS_ERROR.
 *    - Any other error (e.g. EACCES or ELOOP) -> OPS_ERROR,
 *      without retrying with lstat().
 *
 * OPS_DIRECTORY / OPS_FILE: stat_ok = 1, err = 0.
 * OPS_ERROR: stat_ok = 0, err = errno of the failing call.
 * Never read info->st when stat_ok == 0.
 */
static void	get_operand_info(t_ctx *ctx, t_operand_info	*info)
{
	int	error;

	if (ctx->opts.l && lstat(info->name, &info->st) == 0 && S_ISLNK(info->st.st_mode))
	{
		info->stat_ok = 1;
		info->err = 0;
		info->kind = OPS_FILE;
		return ;
	}

	if (stat(info->name, &info->st) == 0)
	{
		info->stat_ok = 1;
		info->err = 0;
		if (S_ISDIR(info->st.st_mode))
		{
			info->kind = OPS_DIRECTORY;
			return ;
		}
		if (lstat(info->name, &info->st) == 0)
		{
			info->kind = OPS_FILE;
			return ;
		}
		info->stat_ok = 0;
		info->err = errno;
		info->kind = OPS_ERROR;
		return ;
	}
	error = errno;
	if (error == ENOENT && lstat(info->name, &info->st) == 0)
	{
		info->stat_ok = 1;
		info->err = 0;
		info->kind = OPS_FILE;
		return ;
	}
	info->stat_ok = 0;
	info->err = error;
	info->kind = OPS_ERROR;
}

/*
 * Classifies every operand from parse_args() into operand_list,
 * whose memory was already allocated by run_ls().
 * With no explicit operand, "." is used.
 * The original argv order is kept: nothing is sorted or printed.
 */
void	classify_operands(t_ctx *ctx, t_operands *ops, t_operand_list *operand_list)
{
	size_t	i;

	i = 0;
	while (i < operand_list->count)
	{
		if (ops->count == 0)
			operand_list->items[i].name = ".";
		else
			operand_list->items[i].name = ops->items[i];
		get_operand_info(ctx, &operand_list->items[i]);
		i++;
	}
}
