/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   error.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/02 15:08:11 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/10 12:35:15 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
 * Reports the fatal error stored in ctx->fatal and sets status = 2.
 *
 * - FATAL_CLOCK and FATAL_WRITE use ctx->error_errno as the cause.
 * - FATAL_WRITE with error_errno == 0: an earlier write error was
 *   detected through ferror(stdout), but its errno is unknown, so
 *   only a generic "write error" is printed.
 *
 * [GNU] Invalid option messages follow GNU ls, including the help hint.
 */
void	report_fatal(t_ctx *ctx)
{
	ctx->status = 2;
	if (ctx->fatal == FATAL_OPTION)
	{
		if (ctx->invalid_kind == ARG_LONG)
			fprintf(stderr, "%s: unrecognized option '%s'\n", ctx->prog, ctx->invalid);
		else
			fprintf(stderr, "%s: invalid option -- '%c'\n", ctx->prog, ctx->invalid[0]);
		
		fprintf(stderr, "Try '%s --help' for more information.\n", ctx->prog);
	}
	else if (ctx->fatal == FATAL_NOMEM)
		fprintf(stderr, "%s: memory exhausted\n", ctx->prog);
	else if (ctx->fatal == FATAL_CLOCK)
		fprintf(stderr, "%s: clock_gettime: %s\n", ctx->prog, strerror(ctx->error_errno));
	else if (ctx->fatal == FATAL_WRITE)
	{
		if (ctx->error_errno != 0)
			fprintf(stderr, "%s: write error: %s\n", ctx->prog, strerror(ctx->error_errno));
		else
			fprintf(stderr, "%s: write error\n", ctx->prog);
	}
}

/*
 * Reports a non-fatal error on stderr and updates ctx->status.
 *
 * - fflush(stdout) runs first, to keep stdout and stderr messages
 *   in order when both share the same destination.
 * - error_errno is passed in because fflush() may change errno.
 * - serious == true: status = 2 (e.g. an argv operand, or a
 *   directory with is_operand == true).
 * - serious == false: status = 1 (e.g. lstat() or readlink() of an
 *   entry, or a subdirectory found with -R).
 *   A previous status = 2 is never lowered.
 */
void	report_error(t_ctx *ctx, bool serious, const char *error_message, const char *path, int error_errno)
{
	fflush(stdout);
	fprintf(stderr, "%s: %s '%s': %s\n", ctx->prog, error_message, path, strerror(error_errno));
	if (serious)
		ctx->status = 2;
	else if (ctx->status != 2)
		ctx->status = 1;
}

/*
 * Checks for stdout write errors before exiting, while ctx->status
 * can still be updated.
 *
 * printf() may only fill a buffer, so a write error can show up later
 * (e.g. ./ft_ls > /dev/full).
 * - fflush(stdout) writes the pending data; on failure its errno is
 *   saved right away in flush_error.
 * - ferror(stdout) also detects earlier write errors, whose errno
 *   is unknown (error_errno stays 0).
 *
 * FATAL_WRITE is set only if no other fatal error was registered.
 */
void	check_stdout_error(t_ctx *ctx)
{
	int	flush_error;

	flush_error = 0;
	if (fflush(stdout) == EOF)
		flush_error = errno;
	if ((flush_error != 0 || ferror(stdout)) && ctx->fatal == FATAL_NONE)
	{
		ctx->fatal = FATAL_WRITE;
		ctx->error_errno = flush_error;
	}
}
