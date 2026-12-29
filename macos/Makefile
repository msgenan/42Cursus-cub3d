CFLAGS	= -Wall -Wextra -Werror $(shell pkg-config --cflags sdl3)

libmlx.a: mlx_sdl.o
	ar rcs $@ $^

mlx_sdl.o: mlx_sdl.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f mlx_sdl.o libmlx.a

.PHONY: clean
