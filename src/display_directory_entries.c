/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   display_directory_entries.c                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: gebravo <gebravo@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/16 12:09:45 by gebravo           #+#    #+#             */
/*   Updated: 2026/11/26 17:15:18 by gebravo          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "ft_ls.h"

/*
 * Prepara los anchos máximos del formato largo (-l) y acumula
 * los bloques de almacenamiento de las entradas de un directorio.
 *
 * Ambas operaciones se realizan en un único recorrido.
 *
 * FILTRADO DE ENTRADAS:
 *
 * directory_list ya contiene únicamente las entradas admitidas
 * por el filtro -a, aplicado en read_directory().
 *
 * Sin -a, se excluyen las entradas cuyo nombre empieza por '.'.
 * Con -a, se incluyen también las ocultas, '.' y '..'.
 *
 * No es necesario volver a comprobar su visibilidad.
 *
 * METADATOS:
 *
 * Solo se consideran entradas con stat_ok == 1, porque ambas
 * operaciones necesitan acceder a los campos de struct stat.
 *
 * Las entradas sin metadatos válidos no contribuyen
 * a los anchos ni al total de bloques.
 *
 * CÁLCULO DE ANCHOS:
 *
 * update_print_widths() calcula los anchos máximos de:
 *
 * - Número de enlaces duros (nlink).
 * - Nombre del propietario o UID (owner).
 * - Nombre del grupo o GID (group).
 * - Tamaño lógico del archivo (size).
 * - Identificadores de dispositivo (major y minor).
 *
 * Para dispositivos de caracteres o bloques se calculan
 * los anchos de major y minor en lugar del tamaño habitual.
 *
 * En esta fase se conservan los máximos individuales.
 *
 * Los anchos representan caracteres de la salida impresa,
 * no el tamaño de los datos en memoria.
 *
 * La alineación definitiva de la columna compartida por
 * size y major/minor se realiza posteriormente mediante
 * prepare_size_widths(), una vez terminado el recorrido.
 *
 * CÁLCULO DEL TOTAL:
 *
 * st_blocks es un campo de struct stat, de tipo blkcnt_t.
 * Indica el espacio de almacenamiento asignado al archivo.
 *
 * En Linux, se expresa en bloques de 512 bytes,
 * independientemente del tamaño lógico (st_size).
 *
 * Ejemplo:
 *   Archivo A: st_blocks = 8
 *   Archivo B: st_blocks = 7
 *   Archivo C: st_blocks = 1
 *
 *   Suma acumulada: 16 bloques de 512 bytes.
 *
 * Se acumulan los valores originales de st_blocks.
 * No se convierte ni redondea cada entrada individualmente.
 *
 * La conversión a las unidades mostradas por ls debe
 * realizarse una sola vez, después de completar la suma.
 *
 * IMPORTANTE:
 *
 * El total corresponde a las entradas del directorio,
 * no a los archivos pasados individualmente como operandos.
 * Por eso no se calcula en prepare_files_widths().
 *
 * INICIALIZACIÓN:
 *
 * display_directory_entries() inicializa previamente:
 *
 * - Los anchos mediante init_print_widths().
 * - El acumulador total a cero.
 *
 * Esta función recibe ambos resultados por puntero
 * y actualiza sus valores durante el recorrido.
 *
 * Cada directorio mantiene sus propios anchos y total,
 * sin acumular resultados de directorios anteriores.
 *
 * RESPONSABILIDAD:
 *
 * Calcula los anchos individuales y acumula los bloques.
 *
 * No realiza el ajuste definitivo de size/major/minor,
 * no imprime entradas, no convierte las unidades del total,
 * no aplica filtros de visibilidad ni ordena el listado.
 */
static void	prepare_entries_info(t_ctx *ctx, const t_directory_list *directory_list, t_print_widths *widths, blkcnt_t *total_blocks)
{
	size_t	i;

	i = 0;
	while (i < directory_list->count)
	{
		if (directory_list->items[i].stat_ok)
		{
			/* widths */
			update_print_widths(ctx, &directory_list->items[i].st, widths);
			/* total */
			*total_blocks += directory_list->items[i].st.st_blocks;													/* sumar los st_blocks de todas las entradas válidas del directorio*/
		}
		i++;
	}
}

/*
 * En formato largo (-l), debemos imprimir todas las entradas
 * almacenadas en directory_list, aunque lstat() haya fallado.
 *
 * - stat_ok == 1: imprimir con los metadatos válidos de st.
 * - stat_ok == 0: imprimir el tipo indicado por d_type
 *   (si se conoce) y '?' para los metadatos desconocidos.
 *
 * Nunca consultar st cuando stat_ok == 0.
 * 
 * fprintf(stderr, "DEBUG: name=%s, stat_ok=%d\n", directory_list->items[i].name, directory_list->items[i].stat_ok);
 */
static void	print_directory_entries(t_ctx *ctx, const t_directory_list *directory_list, const t_print_widths *widths)
{
	char	*path;
	size_t	i;

	i = 0;
	while (i < directory_list->count)
	{
		if (ctx->fatal != FATAL_NONE)
			return ;
		if (ctx->opts.l)
		{
			if (directory_list->items[i].stat_ok)
			{
				path = build_path(directory_list->directory_name, directory_list->items[i].name);
				if (!path)
				{
					ctx->fatal = FATAL_NOMEM;
					return ;
				}
				print_long_format(ctx, directory_list->items[i].name, path, &directory_list->items[i].st, widths);
				free(path);
			}
			else
				print_unknown_long_format(directory_list->items[i].name, directory_list->items[i].d_type, widths);
		}
		else
			printf("%s\n", directory_list->items[i].name);
		i++;
	}
}

/*
 * convert_to_kib_blocks()
 *
 * Convierte una cantidad de bloques de 512 bytes en bloques de 1 KiB
 * (1024 bytes), redondeando hacia arriba.
 *
 * CONTEXTO:
 * El campo st_blocks de struct stat indica el espacio de almacenamiento
 * asignado a un archivo, no su tamaño lógico (st_size).
 *
 * En Linux, st_blocks se expresa en unidades de 512 bytes.
 * En cambio, GNU ls -l muestra normalmente la línea "total N" en
 * unidades de 1024 bytes (1 KiB).
 *
 * CONVERSIÓN:
 * Como 1 KiB = 2 bloques de 512 bytes, dividimos total_blocks entre 2.
 * Si la división deja resto, añadimos 1 para redondear hacia arriba.
 *
 * Ejemplos:
 *   8 bloques de 512 B -> 4 bloques de 1 KiB
 *   7 bloques de 512 B -> 4 bloques de 1 KiB
 *   0 bloques de 512 B -> 0 bloques de 1 KiB
 *
 * USO:
 * La conversión se realiza después de sumar los st_blocks de todas
 * las entradas válidas del directorio, no individualmente por archivo.
 *
 * La función únicamente convierte y devuelve el valor.
 * La impresión de "total N" corresponde a display_directory_entries()
 * y solo se realiza cuando está activada la opción -l.
 *
 * Nota: GNU ls permite configurar las unidades mediante variables
 * de entorno como BLOCK_SIZE y LS_BLOCK_SIZE. Esta función utiliza
 * expresamente unidades de 1 KiB.
 */
static blkcnt_t	convert_to_kib_blocks(blkcnt_t total_blocks)
{
	blkcnt_t	total_kib_blocks;

	total_kib_blocks = total_blocks / 2;
	if (total_blocks % 2 != 0)
		total_kib_blocks++;
	return (total_kib_blocks);
}

/*
 * Coordina la preparación e impresión de las entradas
 * de un directorio previamente cargado y ordenado.
 *
 * ORDENACIÓN:
 *
 * Recibe directory_list ya ordenada por
 * sort_directory_entries(), llamada previamente desde
 * handle_directory_entries().
 *
 * Esta función no modifica el orden de las entradas.
 *
 * CON LA OPCIÓN -l:
 *
 * 1. Inicializa los anchos mediante init_print_widths()
 *    y el acumulador total a cero.
 *
 * 2. prepare_entries_info() recorre las entradas válidas,
 *    calcula los anchos máximos individuales y acumula
 *    los valores de st_blocks.
 *
 * 3. prepare_size_widths() ajusta los anchos definitivos
 *    de la columna compartida por size y major/minor.
 *
 * 4. Convierte el total acumulado a bloques de 1 KiB
 *    mediante convert_to_kib_blocks() y lo imprime.
 *
 * 5. print_directory_entries() imprime las entradas
 *    utilizando los anchos definitivos.
 *
 * SIN LA OPCIÓN -l:
 *
 * Imprime únicamente los nombres de las entradas,
 * sin calcular los anchos ni el total de bloques.
 *
 * INDEPENDENCIA ENTRE DIRECTORIOS:
 *
 * Cada directorio tiene sus propios anchos y total.
 * Se inicializan de nuevo en cada llamada para evitar
 * que los resultados de un directorio afecten a otro.
 *
 * TOTAL DE BLOQUES:
 *
 * total_blocks es de tipo blkcnt_t, igual que st_blocks.
 * Representa el espacio de almacenamiento asignado,
 * no el tamaño lógico del archivo (st_size).
 *
 * La conversión a las unidades mostradas por ls se realiza
 * después de acumular los bloques de todas las entradas.
 *
 * RESPONSABILIDAD:
 *
 * Coordina la preparación de anchos, el cálculo del total
 * y la impresión de las entradas.
 *
 * No abre directorios, no obtiene metadatos adicionales,
 * no ordena ni libera directory_list.
 */
static void	display_directory_entries(t_ctx *ctx, t_directory_list *directory_list)
{
	t_print_widths	widths;
	blkcnt_t		total_blocks;

	init_print_widths(&widths);
	total_blocks = 0;
	if (ctx->opts.l)
	{
		prepare_entries_info(ctx, directory_list, &widths, &total_blocks);
		prepare_size_widths(&widths);
		printf("total %jd\n", (intmax_t)convert_to_kib_blocks(total_blocks));
	}
	print_directory_entries(ctx, directory_list, &widths);
}

void	handle_directory_entries(t_ctx *ctx, t_directory_list *directory_list)
{
	sort_directory_entries(ctx, directory_list);
	display_directory_entries(ctx, directory_list);
}
