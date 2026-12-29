/*
** The part of MiniLibX that cub3d uses, on top of SDL3, so the game also runs
** on macOS without an X server. Linux builds keep using minilibx-linux.
*/

#include "../minilibx-linux/mlx.h"
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>

/* MiniLibX's own color name table, without the X11 headers of mlx_int.h. */
#define MLX_INT_H
struct s_col_name
{
	char	*name;
	int		color;
};
#include "../minilibx-linux/mlx_rgb.c"

#define FONT_SCALE 0.75f
#define FONT_ASCENT 10

typedef struct s_image
{
	SDL_Texture	*texture;
	char		*pixels;
	int			width;
	int			height;
}	t_image;

typedef struct s_mlx
{
	SDL_Window		*window;
	SDL_Renderer	*renderer;
	int				width;
	int				height;
	int				(*loop)(void *);
	void			*loop_param;
	int				(*key_press)(int, void *);
	int				(*key_release)(int, void *);
	int				(*motion)(int, int, void *);
	int				(*close)(void *);
	void			*param;
}	t_mlx;

static t_mlx	g_mlx;

void	*mlx_init(void)
{
	if (!SDL_Init(SDL_INIT_VIDEO))
		return (NULL);
	return (malloc(1));
}

void	*mlx_new_window(void *mlx, int width, int height, char *title)
{
	(void)mlx;
	g_mlx.width = width;
	g_mlx.height = height;
	if (!SDL_CreateWindowAndRenderer(title, width, height, 0,
			&g_mlx.window, &g_mlx.renderer))
		return (NULL);
	SDL_SetRenderVSync(g_mlx.renderer, 1);
	return (&g_mlx);
}

void	*mlx_new_image(void *mlx, int width, int height)
{
	t_image	*img;

	(void)mlx;
	img = calloc(1, sizeof(*img));
	if (!img)
		return (NULL);
	img->width = width;
	img->height = height;
	img->pixels = calloc((size_t)width * height, 4);
	if (!img->pixels)
		return (free(img), NULL);
	return (img);
}

char	*mlx_get_data_addr(void *img, int *bpp, int *line, int *endian)
{
	*bpp = 32;
	*line = ((t_image *)img)->width * 4;
	*endian = 0;
	return (((t_image *)img)->pixels);
}

/* Returns the next quoted string of the XPM file and moves past it. */
static char	*next_string(char **cursor)
{
	char	*start;
	char	*end;

	start = strchr(*cursor, '"');
	if (!start)
		return (NULL);
	end = strchr(++start, '"');
	if (!end)
		return (NULL);
	*end = '\0';
	*cursor = end + 1;
	return (start);
}

/* Reads "c #RRGGBB" or "c name". "None" is transparent, which is 0 here. */
static unsigned int	xpm_color(char *entry)
{
	int	i;

	entry += strspn(entry, " \t");
	if (*entry != 'c')
		return (0);
	entry++;
	entry += strspn(entry, " \t");
	if (*entry == '#')
		return ((unsigned int)strtoul(entry + 1, NULL, 16));
	i = 0;
	while (mlx_col_name[i].name && SDL_strcasecmp(mlx_col_name[i].name, entry))
		i++;
	if (mlx_col_name[i].color == -1)
		return (0);
	return (mlx_col_name[i].color);
}

static int	xpm_pixels(t_image *img, char *cursor, int colors, int cpp)
{
	char	**keys;
	char	*row;
	int		i;
	int		x;
	int		y;

	keys = calloc(colors, sizeof(char *));
	if (!keys)
		return (0);
	i = -1;
	while (++i < colors)
		if (!(keys[i] = next_string(&cursor)))
			return (free(keys), 0);
	y = -1;
	while (++y < img->height)
	{
		row = next_string(&cursor);
		if (!row || (int)strlen(row) < img->width * cpp)
			return (free(keys), 0);
		x = -1;
		while (++x < img->width)
		{
			i = 0;
			while (i < colors && strncmp(keys[i], row + x * cpp, cpp))
				i++;
			if (i < colors)
				((unsigned int *)img->pixels)[y * img->width + x]
					= xpm_color(keys[i] + cpp);
		}
	}
	return (free(keys), 1);
}

void	*mlx_xpm_file_to_image(void *mlx, char *path, int *width, int *height)
{
	char	*file;
	char	*cursor;
	char	*header;
	int		size[4];
	t_image	*img;

	file = SDL_LoadFile(path, NULL);
	if (!file)
		return (NULL);
	cursor = file;
	header = next_string(&cursor);
	img = NULL;
	if (header && SDL_sscanf(header, "%d %d %d %d", &size[0], &size[1],
			&size[2], &size[3]) == 4)
		img = mlx_new_image(mlx, size[0], size[1]);
	if (img && !xpm_pixels(img, cursor, size[2], size[3]))
	{
		mlx_destroy_image(mlx, img);
		img = NULL;
	}
	SDL_free(file);
	if (img)
	{
		*width = size[0];
		*height = size[1];
	}
	return (img);
}

int	mlx_put_image_to_window(void *mlx, void *win, void *image, int x, int y)
{
	t_image		*img;
	SDL_FRect	dst;

	(void)mlx;
	(void)win;
	img = image;
	if (!img->texture)
		img->texture = SDL_CreateTexture(g_mlx.renderer, SDL_PIXELFORMAT_XRGB8888,
				SDL_TEXTUREACCESS_STREAMING, img->width, img->height);
	if (!img->texture)
		return (0);
	SDL_UpdateTexture(img->texture, NULL, img->pixels, img->width * 4);
	dst = (SDL_FRect){x, y, img->width, img->height};
	SDL_RenderTexture(g_mlx.renderer, img->texture, NULL, &dst);
	return (0);
}

int	mlx_string_put(void *mlx, void *win, int x, int y, int color, char *text)
{
	(void)mlx;
	(void)win;
	SDL_SetRenderDrawColor(g_mlx.renderer, color >> 16 & 255, color >> 8 & 255,
		color & 255, 255);
	SDL_SetRenderScale(g_mlx.renderer, FONT_SCALE, FONT_SCALE);
	SDL_RenderDebugText(g_mlx.renderer, x / FONT_SCALE,
		(y - FONT_ASCENT) / FONT_SCALE, text);
	SDL_SetRenderScale(g_mlx.renderer, 1, 1);
	return (0);
}

int	mlx_loop_hook(void *mlx, int (*f)(), void *param)
{
	(void)mlx;
	g_mlx.loop = (int (*)(void *))f;
	g_mlx.loop_param = param;
	return (0);
}

int	mlx_hook(void *win, int event, int mask, int (*f)(), void *param)
{
	(void)win;
	(void)mask;
	g_mlx.param = param;
	if (event == 2)
		g_mlx.key_press = (int (*)(int, void *))f;
	else if (event == 3)
		g_mlx.key_release = (int (*)(int, void *))f;
	else if (event == 6)
		g_mlx.motion = (int (*)(int, int, void *))f;
	else if (event == 17)
		g_mlx.close = (int (*)(void *))f;
	return (0);
}

/* Letters are physical keys, so WASD works on every keyboard layout. */
static int	x11_key(SDL_Scancode key)
{
	if (key >= SDL_SCANCODE_A && key <= SDL_SCANCODE_Z)
		return ('a' + key - SDL_SCANCODE_A);
	if (key == SDL_SCANCODE_ESCAPE)
		return (65307);
	if (key == SDL_SCANCODE_TAB)
		return (65289);
	if (key == SDL_SCANCODE_LEFT)
		return (65361);
	if (key == SDL_SCANCODE_RIGHT)
		return (65363);
	return (0);
}

static void	dispatch(SDL_Event *event)
{
	if (event->type == SDL_EVENT_QUIT && g_mlx.close)
		g_mlx.close(g_mlx.param);
	else if (event->type == SDL_EVENT_KEY_DOWN && !event->key.repeat
		&& g_mlx.key_press)
		g_mlx.key_press(x11_key(event->key.scancode), g_mlx.param);
	else if (event->type == SDL_EVENT_KEY_UP && g_mlx.key_release)
		g_mlx.key_release(x11_key(event->key.scancode), g_mlx.param);
	else if (event->type == SDL_EVENT_MOUSE_MOTION && g_mlx.motion
		&& SDL_GetWindowRelativeMouseMode(g_mlx.window))
		g_mlx.motion(g_mlx.width / 2 + (int)event->motion.xrel,
			g_mlx.height / 2, g_mlx.param);
}

int	mlx_loop(void *mlx)
{
	SDL_Event	event;

	(void)mlx;
	while (1)
	{
		while (SDL_PollEvent(&event))
			dispatch(&event);
		if (g_mlx.loop)
			g_mlx.loop(g_mlx.loop_param);
		SDL_RenderPresent(g_mlx.renderer);
	}
	return (0);
}

/* Relative mode hides and holds the cursor, so there is nothing to warp. */
int	mlx_mouse_hide(void *mlx, void *win)
{
	(void)mlx;
	(void)win;
	if (!SDL_GetWindowRelativeMouseMode(g_mlx.window))
		SDL_SetWindowRelativeMouseMode(g_mlx.window, true);
	return (0);
}

int	mlx_mouse_show(void *mlx, void *win)
{
	(void)mlx;
	(void)win;
	SDL_SetWindowRelativeMouseMode(g_mlx.window, false);
	return (0);
}

int	mlx_mouse_move(void *mlx, void *win, int x, int y)
{
	(void)mlx;
	(void)win;
	(void)x;
	(void)y;
	return (0);
}

int	mlx_destroy_image(void *mlx, void *image)
{
	t_image	*img;

	(void)mlx;
	img = image;
	SDL_DestroyTexture(img->texture);
	free(img->pixels);
	free(img);
	return (0);
}

int	mlx_destroy_window(void *mlx, void *win)
{
	(void)mlx;
	(void)win;
	SDL_DestroyRenderer(g_mlx.renderer);
	SDL_DestroyWindow(g_mlx.window);
	return (0);
}

int	mlx_destroy_display(void *mlx)
{
	(void)mlx;
	SDL_Quit();
	return (0);
}
