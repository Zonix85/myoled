import argparse
from myoled import OLED


def main():
    parser = argparse.ArgumentParser(description="Play a GIF on /dev/myoled")
    parser.add_argument("gif", help="Path to GIF file")
    parser.add_argument("--loop", action="store_true", help="Repeat until Ctrl+C")
    parser.add_argument("--threshold", type=int, choices=range(256),
                        metavar="0-255", default=128)
    parser.add_argument("--invert", action="store_true")
    parser.add_argument("--device", default="/dev/myoled")
    args = parser.parse_args()
    try:
        with OLED(args.device) as display:
            display.play_gif(args.gif, loop=args.loop,
                             threshold=args.threshold, invert=args.invert)
    except KeyboardInterrupt:
        return
    except (OSError, ValueError, ImportError) as exc:
        parser.exit(1, f"GIF playback failed: {exc}\n")


if __name__ == "__main__":
    main()
