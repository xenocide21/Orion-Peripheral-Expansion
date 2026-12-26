#!/usr/bin/env python3
"""Estimate how long the Nintendo 64's Parallel Interface (PI) needs for a transfer.

The formula is the one ares uses (ares/n64/pi/dma.cpp, dmaDuration, commit
620acad1). It is a model, not a measurement: OPX has not been run on a console.

    python3 tools/pi_timing.py            table used in the feasibility report
    python3 tools/pi_timing.py 96 5 12 13 2     bytes LAT PWD PGS RLS
"""
import sys

RCP_MHZ = 62.5
DOMAINS = {
    # name: (LAT, PWD, PGS, RLS) as written to the PI_BSD_DOMx registers
    "Domain 2, libdragon SRAM values": (0x05, 0x0C, 0x0D, 0x02),
    "Domain 1, common ROM header 0x80371240": (0x40, 0x12, 0x07, 0x03),
}


def strobes_ns(lat, pwd, rls):
    """Address-to-strobe wait, strobe width and gap between strobes, in ns."""
    return tuple((v + 1) * 1000 / RCP_MHZ for v in (lat, pwd, rls))


def dma_us(length, lat, pwd, pgs, rls, address=0):
    """Microseconds for a DMA from the PI bus into memory."""
    page = 1 << (pgs + 2)
    last = address + length - 2
    first_page, last_page = address // page, last // page
    pages = last_page - first_page + 1
    buffers = partial = 0
    if first_page == last_page:
        if length == 128:
            buffers = 1
        else:
            partial = length
    else:
        if address % page:
            partial += page - address % page
        else:
            buffers += 1
        if (last + 2) % page:
            partial += last % page + 2
        else:
            buffers += 1
        buffers += max(0, pages - 2) * page // 128
    cycles = (14 + lat + 1) * pages + (pwd + 1 + rls + 1) * length / 2
    return (cycles + buffers * 28 + partial) / RCP_MHZ


def main(argv):
    if argv:
        length, lat, pwd, pgs, rls = (int(a, 0) for a in argv)
        print(f"{dma_us(length, lat, pwd, pgs, rls):.1f} us")
        return
    for name, (lat, pwd, pgs, rls) in DOMAINS.items():
        wait, strobe, gap = strobes_ns(lat, pwd, rls)
        print(f"{name}: wait {wait:.0f} ns, strobe {strobe:.0f} ns, gap {gap:.0f} ns")
        for label, size in (("1 device", 96), ("2 devices", 160), ("4 devices", 288),
                            ("8 devices", 544), ("64 KiB block", 65536)):
            t = dma_us(size, lat, pwd, pgs, rls)
            print(f"  {label:13} {size:6} bytes {t:9.1f} us  {t / 16683 * 100:6.2f} % of a 59.94 Hz field")


if __name__ == "__main__":
    main(sys.argv[1:])
