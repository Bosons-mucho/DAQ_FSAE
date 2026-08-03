from pathlib import Path
import sys

from PIL import Image, ImageDraw, ImageFont


CELL_WIDTH = 16
CELL_HEIGHT = 32
FONT_PIXEL_SIZE = 32
GLYPHS = "0123456789"
THRESHOLD = 128


def render_glyph(font: ImageFont.FreeTypeFont, character: str) -> Image.Image:
    bbox = font.getbbox(character)
    width = bbox[2] - bbox[0]
    height = bbox[3] - bbox[1]

    source = Image.new("L", (width, height), 0)
    draw = ImageDraw.Draw(source)
    draw.text((-bbox[0], -bbox[1]), character, font=font, fill=255)

    # LT7580 half-width 32-pixel characters occupy a fixed 16x32 cell. Keep
    # the Figma/CSS 32 px vertical metrics and condense only when necessary.
    target_width = min(width, CELL_WIDTH - 1)
    if width != target_width:
        source = source.resize((target_width, height), Image.Resampling.LANCZOS)

    cell = Image.new("L", (CELL_WIDTH, CELL_HEIGHT), 0)
    x = (CELL_WIDTH - source.width) // 2
    y = (CELL_HEIGHT - source.height) // 2
    cell.paste(source, (x, y))
    return cell.point(lambda value: 255 if value >= THRESHOLD else 0)


def pack_lt7580_16x32(glyph: Image.Image) -> bytes:
    packed = bytearray()
    pixels = glyph.load()
    for y in range(CELL_HEIGHT):
        row = 0
        for x in range(CELL_WIDTH):
            if pixels[x, y] != 0:
                row |= 1 << (15 - x)  # MSB is the leftmost pixel.
        packed.extend(((row >> 8) & 0xFF, row & 0xFF))
    return bytes(packed)


def write_header(path: Path, packed_glyphs: list[bytes]) -> None:
    lines = [
        "#ifndef GAJRAJ_DIGITS_16X32_H_",
        "#define GAJRAJ_DIGITS_16X32_H_",
        "",
        "#include <stdint.h>",
        "",
        "#define GAJRAJ_DIGIT_WIDTH       16U",
        "#define GAJRAJ_DIGIT_HEIGHT      32U",
        "#define GAJRAJ_DIGIT_BYTES       64U",
        "#define GAJRAJ_DIGIT_COUNT       10U",
        "",
        "/* 1-bit LT7580 16x32 glyphs, rows top-to-bottom, MSB leftmost. */",
        "static const uint8_t gajraj_digits_16x32[GAJRAJ_DIGIT_COUNT][GAJRAJ_DIGIT_BYTES] =",
        "{",
    ]
    for character, data in zip(GLYPHS, packed_glyphs):
        lines.append(f"    /* '{character}' */")
        lines.append("    {")
        for offset in range(0, len(data), 8):
            chunk = ", ".join(f"0x{value:02X}U" for value in data[offset:offset + 8])
            lines.append(f"        {chunk},")
        lines.append("    },")
    lines.extend(("};", "", "#endif", ""))
    path.write_text("\n".join(lines), encoding="ascii")


def main() -> None:
    if len(sys.argv) != 3:
        raise SystemExit("usage: generate_lt7580_gajraj_digits.py FONT_TTF OUTPUT_DIR")

    font_path = Path(sys.argv[1])
    output_dir = Path(sys.argv[2])
    output_dir.mkdir(parents=True, exist_ok=True)

    font = ImageFont.truetype(str(font_path), FONT_PIXEL_SIZE)
    glyph_images = [render_glyph(font, character) for character in GLYPHS]
    packed_glyphs = [pack_lt7580_16x32(image) for image in glyph_images]

    (output_dir / "gajraj_digits_16x32.bin").write_bytes(b"".join(packed_glyphs))
    write_header(output_dir / "gajraj_digits_16x32.h", packed_glyphs)

    atlas = Image.new("RGB", (CELL_WIDTH * len(GLYPHS), CELL_HEIGHT), "black")
    for index, glyph in enumerate(glyph_images):
        white = Image.new("RGB", glyph.size, "white")
        atlas.paste(white, (index * CELL_WIDTH, 0), glyph)
    atlas.save(output_dir / "gajraj_digits_16x32_atlas.bmp")

    scale = 8
    preview = Image.new("RGB", (CELL_WIDTH * len(GLYPHS) * scale, CELL_HEIGHT * scale), "#202020")
    for index, glyph in enumerate(glyph_images):
        white = Image.new("RGB", glyph.size, "white")
        tile = Image.new("RGB", glyph.size, "#202020")
        tile.paste(white, mask=glyph)
        preview.paste(tile.resize((CELL_WIDTH * scale, CELL_HEIGHT * scale), Image.Resampling.NEAREST),
                      (index * CELL_WIDTH * scale, 0))
    preview.save(output_dir / "gajraj_digits_16x32_preview.bmp")

    (output_dir / "README.txt").write_text(
        "Gajraj One digits 0-9 for LT7580 custom half-width 16x32 mode.\n"
        "Each glyph is 64 bytes: 32 rows, two bytes per row, MSB leftmost.\n"
        "Glyph order and custom code indices: 0,1,2,3,4,5,6,7,8,9.\n"
        "The BIN is 640 bytes and contains no color information. Configure\n"
        "the LT7580 foreground color to RGB(255,255,255) for white text.\n",
        encoding="ascii",
    )


if __name__ == "__main__":
    main()
