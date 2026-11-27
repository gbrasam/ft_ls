/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/20 13:39:11 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/26 10:40:30 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
 * Builds the path "directory/entry" in allocated memory:
 *   ("src", "main.c")     -> "src/main.c"
 *   ("src////", "main.c") -> "src/main.c"
 *   ("/", "main.c")       -> "/main.c"
 *
 * Trailing slashes of name_directory are dropped, except when it is
 * made only of slashes, in which case it is kept as is.
 *
 * Returns the path, or NULL if malloc() fails or the size overflows
 * size_t.
 */
char	*build_path(const char *name_directory, const char *name_entry)
{
	char		*path;
	size_t		len_directory;
	size_t		len_entry;
	size_t		size;
	const char	*delimiter;

	len_directory = strlen(name_directory);
	len_entry = strlen(name_entry);

	/* drop the redundant trailing slashes, keeping the root '/' */
	while (len_directory > 1 && name_directory[len_directory - 1] == '/')
		len_directory--;

	/* keep the original path if it is made only of slashes */
	if (len_directory == 1 && name_directory[0] == '/')
		len_directory = strlen(name_directory);

	/* avoid overflow when adding the lengths, '/' and '\0' */
	if (len_entry > SIZE_MAX - 2 || len_directory > SIZE_MAX - len_entry - 2)
		return (NULL);
	
	if (len_directory > 0 && name_directory[len_directory - 1] == '/')
		delimiter = "";
	else
		delimiter = "/";

	size = len_directory + strlen(delimiter) + len_entry + 1;
	path = malloc(sizeof(char) * size);
	if (!path)
		return (NULL);
	memcpy(path, name_directory, len_directory);
	memcpy(path + len_directory, delimiter, strlen(delimiter));
	memcpy(path + len_directory + strlen(delimiter), name_entry, len_entry + 1);
	return (path);
}
