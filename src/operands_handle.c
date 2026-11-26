/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   operands_handle.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/15 16:09:05 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/26 17:15:15 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/* ----------------------------------------------------------- handle_error ----------------------------------------------------------- */

/*
 * Gestiona los operandos clasificados como OPS_ERROR.
 *
 * Se ejecuta antes de sort_operands() para conservar el
 * orden original de argv en los mensajes de error.
 *
 * Recorre operand_list y muestra por stderr un mensaje
 * por cada operando cuyo kind sea OPS_ERROR.
 *
 * ctx->status = 2 indica que se ha producido un error.
 * No detiene el procesamiento de los operandos válidos.
 *
 * Las opciones de ordenación (-r y -t) no modifican
 * el orden de los errores mostrados, porque estos
 * se procesan antes de reorganizar el array.
 *
 * Los operandos OPS_ERROR permanecen en el array,
 * pero handle_files() y handle_directories() los omiten.
 */
static void handle_error(t_ctx *ctx, t_operand_list *operand_list)
{
	size_t	i;

	i = 0;
	while (i < operand_list->count)
	{
		if (operand_list->items[i].kind == OPS_ERROR)
			report_error(ctx, true, "cannot access", operand_list->items[i].name, operand_list->items[i].err);
		i++;
	}
}

/* ----------------------------------------------------------- operand widths ----------------------------------------------------------- */

/*
 * Calcula los anchos para imprimir los operandos con -l.
 *
 * Incluye los metadatos de todos los operandos válidos,
 * tanto OPS_FILE como OPS_DIRECTORY.
 *
 * Aunque los directorios no se imprimen en el bloque
 * de archivos, sus metadatos influyen en los anchos
 * de las columnas de ese bloque.
 *
 * OPS_ERROR queda excluido porque stat_ok == 0.
 * Esta función solo calcula anchos; no imprime nada.
 */
static void	prepare_operand_widths(t_ctx *ctx, const t_operand_list *operand_list, t_print_widths *widths)
{
	size_t	i;

	i = 0;
	while (i < operand_list->count)
	{
		if (operand_list->items[i].stat_ok)
			update_print_widths(ctx, &operand_list->items[i].st, widths);
		i++;
	}
}

/* ------------------------------------------------------------ handle_files ------------------------------------------------------------ */

/*
 * Imprime únicamente los operandos OPS_FILE.
 *
 * En los operandos, name contiene la ruta original recibida
 * por argumentos y también es el nombre que se muestra.
 *
 * Con -l utiliza los anchos calculados previamente,
 * que incluyen los metadatos de OPS_FILE y OPS_DIRECTORY.
 */
static void	print_files(t_ctx *ctx, const t_operand_list *operand_list, const t_print_widths *widths)
{
	size_t	i;

	i = 0;
	while (i < operand_list->count)
	{
		if (ctx->fatal != FATAL_NONE)
			return ;
		if (operand_list->items[i].kind == OPS_FILE)
		{
			if (ctx->opts.l)
				print_long_format(ctx, operand_list->items[i].name, operand_list->items[i].name, &operand_list->items[i].st, widths);
			else
				fprintf(stdout, "%s\n", operand_list->items[i].name);
			if (ctx->fatal != FATAL_NONE)
				return ;
			ctx->printed = true;
		}
		i++;
	}
}

static bool	has_directory_operand(const t_operand_list *operand_list)
{
	size_t	i;

	i = 0;
	while (i < operand_list->count)
	{
		if (operand_list->items[i].kind == OPS_DIRECTORY)
			return (true);
		i++;
	}
	return (false);
}

static void	handle_files(t_ctx *ctx, t_operand_list *operand_list)
{
	t_print_widths	widths;

	init_print_widths(&widths);
	if (ctx->opts.l)
	{
		prepare_operand_widths(ctx, operand_list, &widths);
		prepare_size_widths(&widths);
	}
	print_files(ctx, operand_list, &widths);
	if (ctx->fatal != FATAL_NONE || !ctx->printed)
		return ;
	if (has_directory_operand(operand_list))
	{
		putchar('\n');
		ctx->printed = false;
	}
}

/* -------------------------------------------------------- handle_directories -------------------------------------------------------- */

/*
 * handle_directories() — nivel de operandos.
 *
 * Gestiona los directorios recibidos como argumentos de ft_ls
 *
 * - Recorre operand_list en el orden establecido
 * - Procesa únicamente los operandos OPS_DIRECTORY
 * - Si existe un error fatal, detiene el recorrido
 * - Llama a list_directory() para procesar cada directorio
 *
 * El tercer argumento de list_directory() es 'is_operand'
 * indica de dónde procede el directorio que estamos procesando:
 *
 * - true: el directorio procede directamente de argv
 * - false: es un subdirectorio descubierto durante -R
 *
 * Aquí siempre pasamos true porque estamos recorriendo
 * los directorios originales indicados por el usuario
 *
 * Esta distinción permite determinar la gravedad de
 * los errores de opendir(), readdir() y closedir():
 *
 * - Operando original (true): error → ctx->status = 2.
 * - Subdirectorio recursivo (false): error → ctx->status = 1, salvo que ya sea 2
 *   ¡! Nunca se rebaja un status = 2 anterior
 *
 * Los subdirectorios descubiertos mediante -R se procesan
 * desde handle_subdirectories(), que pasa is_operand = false
 * 
 * 'is_operand' no indica si una entrada es un directorio (eso ya lo indica OPS_DIRECTORY)
 * Indica si ese directorio viene de los argumentos del usuario o de la recursión,
 * para aplicar la gravedad correcta a sus errores
 */
static void	handle_directories(t_ctx *ctx, t_operand_list *operand_list)
{
	size_t	i;

	i = 0;
	while (i < operand_list->count)
	{
		if (ctx->fatal != FATAL_NONE)
			return ;
		if (operand_list->items[i].kind == OPS_DIRECTORY)
			list_directory(ctx, operand_list->items[i].name, true);
		i++;
	}
}

/* --------------------------------------------------------- handle_operands --------------------------------------------------------- */

/*
 * [GNU ls]	presenta los operandos no directorio antes de listar los directorios,
 * 			independientemente del orden de los argumentos
 * [GNU ls]	informa de todos los errores primero, luego muestra los archivos
 *			y por último los directorios
 *
 * Con handle_error() antes de sort_operands() se resuelve la falta de estabilidad de qsort
 * sin necesidad de un índice ni de un algoritmo estable:
 * los errores ya están impresos en el orden de argv cuando el array se reordena
 */
void	handle_operands(t_ctx *ctx, t_operand_list *operand_list)
{
	if (ctx->fatal != FATAL_NONE)
		return ;
	/*
	 * Determina si deben mostrarse cabeceras en los directorios.
	 *
	 * - true: varios operandos o la opción -R activada.
	 * - false: un único operando sin -R.
	 *
	 * Los operandos con error también cuentan, porque permanecen
	 * en operand_list y forman parte de operand_list->count.
	 *
	 * ctx->printed, inicializado a false en init_ctx(),
	 * controlará los separadores entre bloques,
	 * no todos los saltos de línea de stdout.
 	*/
	ctx->headers = (operand_list->count > 1 || ctx->opts.big_r);
	handle_error(ctx, operand_list);

	if (ctx->fatal != FATAL_NONE)
		return ;
	init_long_format_time(ctx);												/* inicializa ctx->now (clock_gettime()) solo si está activada la opción -l */

	if (ctx->fatal != FATAL_NONE)
		return ;
	sort_operands(ctx, operand_list);

	if (ctx->fatal != FATAL_NONE)
		return ;
	handle_files(ctx, operand_list);

	if (ctx->fatal != FATAL_NONE)
		return ;
	handle_directories(ctx, operand_list);
}
