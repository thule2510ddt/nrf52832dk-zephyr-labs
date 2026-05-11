#!/usr/bin/env python3

import argparse
import signal
import sys
import time


def main() -> int:
    parser = argparse.ArgumentParser(description="Print SEGGER RTT channel to stdout.")
    parser.add_argument("--serial", required=True, type=int, help="J-Link serial number")
    parser.add_argument("--device", default="nRF52832_xxAA", help="J-Link target device")
    parser.add_argument("--interface", default="SWD", choices=("SWD", "JTAG"), help="Target interface")
    parser.add_argument("--speed", default=4000, type=int, help="Interface speed in kHz")
    parser.add_argument("--channel", default=0, type=int, help="RTT up-channel index")
    parser.add_argument("--address", type=lambda value: int(value, 0), help="RTT control block address")
    parser.add_argument("--no-reset", action="store_true", help="Do not reset target before reading RTT")
    parser.add_argument("--timeout", default=5.0, type=float, help="Seconds to wait for RTT control block")
    args = parser.parse_args()

    try:
        import pylink
        from pylink import enums
    except ImportError as exc:
        print(f"error: pylink is not installed in this Python environment: {exc}", file=sys.stderr)
        return 127

    running = True

    def stop(_signum, _frame):
        nonlocal running
        running = False

    signal.signal(signal.SIGINT, stop)
    signal.signal(signal.SIGTERM, stop)

    interface = enums.JLinkInterfaces.SWD
    if args.interface == "JTAG":
        interface = enums.JLinkInterfaces.JTAG

    jlink = pylink.JLink()

    try:
        jlink.open(serial_no=args.serial)
        jlink.set_tif(interface)
        jlink.connect(args.device, speed=args.speed, verbose=False)
        jlink.rtt_start(args.address)

        if not args.no_reset:
            jlink.reset(ms=10, halt=False)

        deadline = time.monotonic() + args.timeout
        while running and time.monotonic() < deadline:
            status = jlink.rtt_get_status()
            if status.NumUpBuffers > args.channel:
                break
            time.sleep(0.05)
        else:
            address = f"0x{args.address:08x}" if args.address is not None else "auto"
            print(f"error: RTT control block not found at {address}", file=sys.stderr)
            return 1

        while running:
            data = jlink.rtt_read(args.channel, 4096)
            if data:
                sys.stdout.write(bytes(data).decode("utf-8", errors="replace"))
                sys.stdout.flush()
            else:
                time.sleep(0.05)

    finally:
        try:
            jlink.rtt_stop()
        except Exception:
            pass
        try:
            jlink.close()
        except Exception:
            pass

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
