/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/02 08:21:45 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/10 12:30:58 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
 * Parses the arguments and runs the listing if no option error
 * occurred.
 *
 * stdout errors are checked explicitly before exiting: a pending
 * buffered write could fail at exit, when the exit status can no
 * longer be updated.
 *
 * Returns ctx.status: 0 success, 1 minor errors, 2 serious or
 * fatal errors.
 */
int	main(int argc, char **argv)
{
	t_ctx		ctx;
	t_operands	ops;

	init_ctx(&ctx, argv[0]);
	if (parse_args(argc, argv, &ctx, &ops) == 0)
		run_ls(&ctx, &ops);
	check_stdout_error(&ctx);
	if (ctx.fatal != FATAL_NONE)
		report_fatal(&ctx);
	clean_all(&ctx, &ops);
	return (ctx.status);
}
