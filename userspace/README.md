# GIF playback

Install Pillow on Raspberry Pi OS:

    sudo apt install python3-pil

From the repository root:

    sudo python3 userspace/play_gif.py animation.gif
    sudo python3 userspace/play_gif.py animation.gif --loop
    sudo python3 userspace/play_gif.py animation.gif --threshold 100 --invert

Requires Pillow 9.1 or later. Alternatively install requirements.txt in a virtual environment and use that environment's Python with device access.

The default device is /dev/myoled (driver permissions 0600). Ctrl+C stops playback, leaving the last frame visible. GIFs play once by default; --loop repeats indefinitely regardless of embedded loop metadata. Frames are centered, aspect-ratio preserved, and converted to monochrome. Actual frame rate is limited by I2C throughput; no frames are dropped.

Python API:

    from myoled import OLED

    with OLED() as display:
        display.play_gif("animation.gif", loop=True)

No kernel or device-tree changes are needed.
