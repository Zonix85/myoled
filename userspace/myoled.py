
import os
from font import FONT_5X7, FONT_WIDTH, FONT_HEIGHT

class OLED:

    WIDTH = 128
    HEIGHT = 64
    FB_SIZE = WIDTH * HEIGHT // 8

    def __init__(self, path="/dev/myoled"):

        self.path = path

        self.framebuffer = bytearray(self.FB_SIZE)

        self.fd = os.open(path, os.O_WRONLY)

    def close(self):

        if self.fd is not None:

            os.close(self.fd)

            self.fd = None

    def __enter__(self):

        return self

    def __exit__(self, exc_type, exc_value, traceback):

        self.close()

    def clear(self):
        self.framebuffer[:] = bytes(self.FB_SIZE)

    def fill(self):
        self.framebuffer[:] = bytes([0xFF]) * self.FB_SIZE

    def pixel(self, x, y, enable=True):

        if not (0 <= x < self.WIDTH):
            return

        if not (0 <= y < self.HEIGHT):
            return

        index = (y // 8) * self.WIDTH + x

        bit = y % 8

        if enable:

            self.framebuffer[index] |= 1 << bit

        else:

            self.framebuffer[index] &= ~(1 << bit)

    def get_pixel(self, x, y):

        if not (0 <= x < self.WIDTH):
            return False

        if not (0 <= y < self.HEIGHT):
            return False

        index = (y // 8) * self.WIDTH + x

        bit = y % 8

        return bool(self.framebuffer[index] & (1 << bit))
    def show(self):

        if self.fd is None:
            raise RuntimeError("OLED device is closed")

        written = os.write(self.fd, self.framebuffer)

        if written != self.FB_SIZE:
            raise OSError("Incomplete framebuffer transfer")

    def hline(self, x, y, length, enable=True):

        for i in range(length):
            self.pixel(x + i, y, enable)



    def vline(self, x, y, length, enable=True):

        for i in range(length):
            self.pixel(x, y + i, enable)
    

    def line(self, x0, y0, x1, y1, enable=True):

        dx = abs(x1 - x0)
        dy = -abs(y1 - y0)

        sx = 1 if x0 < x1 else -1
        sy = 1 if y0 < y1 else -1

        err = dx + dy

        while True:

            self.pixel(x0, y0, enable)

            if x0 == x1 and y0 == y1:
                break

            e2 = 2 * err

            if e2 >= dy:
                err += dy
                x0 += sx

            if e2 <= dx:
                err += dx
                y0 += sy

    def rectangle(self, x, y, width, height, enable=True):

        if width <= 0 or height <= 0:
            return

        self.hline(x, y, width, enable)

        self.hline(x, y + height - 1, width, enable)

        self.vline(x, y, height, enable)

        self.vline(x + width - 1, y, height, enable)

    def fill_rectangle(self, x, y, width, height, enable=True):

        for row in range(height):
            self.hline(x, y + row, width, enable)


    def circle(self, cx, cy, radius, enable=True):

        if radius < 0:
            return

        x = radius
        y = 0

        err = 1 - radius

        while x >= y:

            self.pixel(cx + x, cy + y, enable)
            self.pixel(cx + y, cy + x, enable)

            self.pixel(cx - y, cy + x, enable)
            self.pixel(cx - x, cy + y, enable)

            self.pixel(cx - x, cy - y, enable)
            self.pixel(cx - y, cy - x, enable)

            self.pixel(cx + y, cy - x, enable)
            self.pixel(cx + x, cy - y, enable)

            y += 1

            if err < 0:
                err += 2 * y + 1

            else:
                x -= 1
                err += 2 * (y - x) + 1


    def fill_circle(self, cx, cy, radius, enable=True):

        if radius < 0:
            return

        x = radius
        y = 0

        err = 1 - radius

        while x >= y:

            self.hline(cx - x, cy + y, 2*x + 1, enable)
            self.hline(cx - x, cy - y, 2*x + 1, enable)

            self.hline(cx - y, cy + x, 2*y + 1, enable)
            self.hline(cx - y, cy - x, 2*y + 1, enable)

            y += 1

            if err < 0:
                err += 2*y + 1
            else:
                x -= 1
                err += 2*(y - x) + 1


    def bitmap(self, x, y, width, rows,
            scale=1, enable=True):

        if scale < 1:
            raise ValueError("Invalid scale")

        for row_index, row_data in enumerate(rows):

            for col in range(width):

                mask = 1 << (width - 1 - col)

                if row_data & mask:

                    self.fill_rectangle(
                        x + col * scale,
                        y + row_index * scale,
                        scale,
                        scale,
                        enable
                    )

    def draw_char(self, x, y, char,
              scale=1, enable=True):

        glyph = FONT_5X7.get(
            char.upper(),
            FONT_5X7["?"]
        )

        self.bitmap(
            x,
            y,
            FONT_WIDTH,
            glyph,
            scale,
            enable
        )


    def text(self, x, y, value,
            scale=1, spacing=1,
            enable=True, wrap=True):

        if scale < 1 or spacing < 0:
            raise ValueError("Invalid text settings")

        start_x = x

        char_width = FONT_WIDTH * scale
        char_height = FONT_HEIGHT * scale

        advance = (FONT_WIDTH + spacing) * scale
        line_height = (FONT_HEIGHT + 1) * scale

        for char in str(value):

            if char == "\n":

                x = start_x
                y += line_height
                continue

            if wrap and x + char_width > self.WIDTH:

                x = start_x
                y += line_height

            if y + char_height > self.HEIGHT:
                break

            self.draw_char(
                x, y, char, scale, enable
            )

            x += advance

    def text_width(self, value, scale=1, spacing=1):

        value = str(value)

        if not value:
            return 0

        return (
            len(value) * FONT_WIDTH
            + (len(value) - 1) * spacing
        ) * scale

    def centered_text(self, y, value, scale=1):

        width = self.text_width(value, scale)

        x = (self.WIDTH - width) // 2

        self.text(x, y, value, scale, wrap=False)

    def play_gif(self, path, *, loop=False, threshold=128, invert=False):
        """Play a GIF once, or repeat until interrupted if loop=True.

        Pillow is needed only for GIF playback. Frames are fitted to the
        display, preserving aspect ratio, with transparent pixels on black.
        """
        import time
        from PIL import Image, ImageOps

        if not 0 <= threshold <= 255:
            raise ValueError("threshold must be between 0 and 255")

        while True:
            # Reopen on each pass to reset GIF compositing/disposal state.
            with Image.open(path) as gif:
                if gif.format != "GIF":
                    raise ValueError("Expected a GIF file")

                for index in range(gif.n_frames):
                    started = time.monotonic()
                    gif.seek(index)
                    duration = max(20, gif.info.get("duration", 100) or 100)
                    rgba = gif.convert("RGBA")
                    background = Image.new("RGBA", rgba.size, (0, 0, 0, 255))
                    background.alpha_composite(rgba)
                    frame = ImageOps.contain(
                        background.convert("L"),
                        (self.WIDTH, self.HEIGHT),
                        Image.Resampling.LANCZOS,
                    )
                    canvas = Image.new("L", (self.WIDTH, self.HEIGHT))
                    canvas.paste(frame, (
                        (self.WIDTH - frame.width) // 2,
                        (self.HEIGHT - frame.height) // 2,
                    ))
                    pixels = canvas.load()
                    self.clear()
                    for y in range(self.HEIGHT):
                        for x in range(self.WIDTH):
                            if (pixels[x, y] >= threshold) != invert:
                                self.pixel(x, y)
                    self.show()
                    time.sleep(max(0, duration / 1000 -
                                   (time.monotonic() - started)))

            if not loop:
                break
