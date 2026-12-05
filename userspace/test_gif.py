import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from PIL import Image
from myoled import OLED


class GIFTests(unittest.TestCase):
    def test_framebuffer_and_timing(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "test.gif"
            first = Image.new("RGB", (128, 64))
            first.putpixel((3, 9), (255, 255, 255))
            second = Image.new("RGB", (128, 64))
            second.putpixel((7, 63), (255, 255, 255))
            first.save(path, save_all=True, append_images=[second],
                       duration=[100, 200], loop=0)
            frames = []
            with patch("myoled.os.open", return_value=42), \
                 patch("myoled.os.close"), \
                 patch("myoled.os.write", side_effect=lambda fd, data:
                       frames.append(bytes(data)) or len(data)), \
                 patch("time.monotonic", return_value=0), \
                 patch("time.sleep") as sleep:
                with OLED() as display:
                    display.play_gif(path)
            expected = bytearray(1024)
            expected[128 + 3] = 2
            self.assertEqual(frames[0], expected)
            expected = bytearray(1024)
            expected[7 * 128 + 7] = 128
            self.assertEqual(frames[1], expected)
            self.assertEqual(len(frames), 2)
            self.assertEqual([c.args[0] for c in sleep.call_args_list],
                             [0.1, 0.2])


if __name__ == "__main__":
    unittest.main()
