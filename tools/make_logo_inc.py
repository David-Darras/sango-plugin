# Copyright (C) 2026  David Darras
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.
"""Makes lib/include/ui/data/logo.inc from the logo of Sango Studio.

    python tools/make_logo_inc.py <sango-studio>/app/assets/logo_512.png

The logo has 64 x 64 pixels of 16 bits (RGBA, 4 bits each).
"""

import os
import sys

from PIL import Image

SIZE = 64
OUTPUT = os.path.join(os.path.dirname(__file__), "..", "lib", "include", "ui",
                      "data", "logo.inc")


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    image = Image.open(sys.argv[1]).convert("RGBA")
    image = image.resize((SIZE, SIZE), Image.LANCZOS)
    values = []
    pixels = image.load()
    for y in range(SIZE):
        for x in range(SIZE):
            value = 0
            for channel in pixels[x, y]:
                value = (value << 4) | ((channel + 8) // 17)
            values.append(value if value & 0xF else 0)
    os.makedirs(os.path.dirname(OUTPUT), exist_ok=True)
    with open(OUTPUT, "w", newline="\n") as output:
        output.write("// Made by tools/make_logo_inc.py. Do not edit.\n")
        output.write("constexpr u32 kLogoSize = %d;\n" % SIZE)
        output.write("constexpr u16 kLogoPixels[kLogoSize * kLogoSize] = {\n")
        for start in range(0, len(values), 10):
            row = ", ".join("0x%04X" % v for v in values[start:start + 10])
            output.write("    %s,\n" % row)
        output.write("};\n")


if __name__ == "__main__":
    main()
