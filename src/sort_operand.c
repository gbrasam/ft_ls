/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   sort_operand.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/15 16:37:54 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/01 12:55:38 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
 * qsort() comparator: compares two operands by name.
 * Safe for OPS_ERROR too: only the name is used, never st.
 */
static int	compare_operand_name(const void *a, const void *b)
{
	const t_operand_info	*operand_a;
	const t_operand_info	*operand_b;

	operand_a = (const t_operand_info *)a;
	operand_b = (const t_operand_info *)b;
	return (strcmp(operand_a->name, operand_b->name));
}

/*
 * qsort() comparator for -t: most recent mtime first, then tv_nsec,
 * then the name breaks the tie.
 *
 * stat_ok is checked before reading st: valid operands go first and
 * invalid ones (OPS_ERROR) are sorted by name. Fields are compared,
 * not subtracted, to avoid time_t to int range issues.
 * -r is applied after qsort(), so this always gives the normal order.
 */
static int compare_operand_time(const void *a, const void *b)
{
	const t_operand_info	*operand_a;
	const t_operand_info	*operand_b;

	operand_a = (const t_operand_info *)a;
	operand_b = (const t_operand_info *)b;
	if (operand_a->stat_ok == 1 && operand_b->stat_ok == 0)
		return (-1);
	if (operand_a->stat_ok == 0 && operand_b->stat_ok == 1)
		return (1);
	if (operand_a->stat_ok == 1 && operand_b->stat_ok == 1)
	{
		if (operand_a->st.st_mtim.tv_sec > operand_b->st.st_mtim.tv_sec)
			return (-1);
		if (operand_a->st.st_mtim.tv_sec < operand_b->st.st_mtim.tv_sec)
			return (1);
		if (operand_a->st.st_mtim.tv_nsec > operand_b->st.st_mtim.tv_nsec)
			return (-1);
		if (operand_a->st.st_mtim.tv_nsec < operand_b->st.st_mtim.tv_nsec)
			return (1);
	}
	return (compare_operand_name(a, b));
}

/*
 * Reverses the operands in place, swapping whole structures so that
 * each name keeps its metadata.
 */
static void	reverse_operands(t_operand_list *operand_list)
{
	t_operand_info	tmp;
	size_t			left_index;
	size_t			right_index;

	if (operand_list->count < 2)
		return ;
	left_index = 0;
	right_index = operand_list->count - 1;
	while (left_index < right_index)
	{
		tmp = operand_list->items[left_index];
		operand_list->items[left_index] = operand_list->items[right_index];
		operand_list->items[right_index] = tmp;
		left_index++;
		right_index--;
	}
}

/*
 * Sorts the argv operands: by name, or by mtime with -t;
 * -r reverses the result after qsort().
 *
 * Files and directories are not grouped here: handle_files() and
 * handle_directories() select them by kind.
 * The errors were already printed in argv order by handle_error(),
 * so neither the new order nor the qsort() instability affects them.
 */
void	sort_operands(t_ctx *ctx, t_operand_list *operand_list)
{
	if (operand_list->count < 2)
		return ;
	if (ctx->opts.t)
		qsort(operand_list->items,
			operand_list->count,
			sizeof(t_operand_info),
			compare_operand_time);
	else
		qsort(operand_list->items,
			operand_list->count,
			sizeof(t_operand_info),
			compare_operand_name);
	if (ctx->opts.r)
		reverse_operands(operand_list);
}
