# PETAL's mark: four petals (lenses) on a 2x2 grid, pointing out along the diagonals, one in the accent colour.
# Flat, monochrome, grid-built. Writes logo.svg (mark), and the device's mask (logo_mask.h).
import math
G = 8.0                        # the gap between the cells (of 100)
S = (100 - G) / 2              # a cell
INK, ACC, BG = "#ECEDEE", "#FF9A45", "#1E1F21"
def lens(x0, y0, flip):
    # a lens from corner to corner of the cell: (x0,y0)-(x0+S,y0+S), or the other diagonal when flip
    if not flip:
        a, b = (x0, y0), (x0 + S, y0 + S)
    else:
        a, b = (x0 + S, y0), (x0, y0 + S)
    return "M%.2f %.2f A%.2f %.2f 0 0 1 %.2f %.2f A%.2f %.2f 0 0 1 %.2f %.2f Z" % (a[0], a[1], S, S, b[0], b[1], S, S, a[0], a[1])
cells = [(0, 0, False, INK), (S + G, 0, True, ACC), (0, S + G, True, INK), (S + G, S + G, False, INK)]
paths = "".join('<path d="%s" fill="%s"/>' % (lens(x, y, f), c) for x, y, f, c in cells)
open("mark.svg", "w").write('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100" width="512" height="512">%s</svg>' % paths)
# the device: a mask of one petal (the top-left one, pointing up-left), N x N pixels; the others are its mirrors
def inside_lens(px, py, n):
    # cell 0..n, lens between (0,0) and (n,n): inside both circles of radius n centred at (n,0) and (0,n)
    return (px - n) ** 2 + py ** 2 <= n * n and px ** 2 + (py - n) ** 2 <= n * n
def mask(n):
    rows = []
    for y in range(n):
        bits = 0
        for x in range(n):
            # 4x supersampling: on if 2 or more of 4 samples are in
            c = sum(inside_lens(x + dx, y + dy, n) for dx in (0.25, 0.75) for dy in (0.25, 0.75))
            if c >= 2:
                bits |= 1 << x
        rows.append(bits)
    return rows
N = 26
rows = mask(N)
h = ["/* PETAL's mark (docs/images/logo.svg): one petal, %dx%d, bit x of row y; the others are its mirrors */" % (N, N),
     "#define LOGO_N %d" % N, "static const uint32_t LOGO_PETAL[LOGO_N] = {"]
h += ["    0x%07X," % r for r in rows]
h.append("};")
open("logo_mask.h", "w").write("\n".join(h) + "\n")
for r in rows: print("".join("#" if r >> x & 1 else "." for x in range(N)))
