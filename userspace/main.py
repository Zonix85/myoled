
from myoled import OLED

with OLED() as display:

    display.clear()

    display.centered_text(
        3, "SEPITAM", scale=2
    )

    display.hline(0, 21, 128)

    display.text(3, 26, "YASIN")
    display.text(3, 36, "PARSA")
    display.text(3, 46, "ILIYA")

    display.hline(0, 55, 128)

    display.text(3, 57, "STATUS: OK")

    display.show()
