"""Restore the original left view and retain the supplied slide geometry."""

from pathlib import Path

from PIL import Image


def main():
    sources = Path(__file__).resolve().parent / "sources"
    original = Image.open(sources / "163-previous.png").convert("RGB")
    reference = Image.open(sources / "163-slide-reference.png").convert("RGB")
    if original.size != reference.size:
        raise ValueError("Water Slide sources must have the same dimensions")
    a, b = original.load(), reference.load()

    # Follow a low difference seam beside the end of the original curb.
    # Pixels to the left come directly from the original. Pixels to the
    # right come directly from the supplied reference.
    left, right = 1300, 1490
    width = right - left
    costs = [0.0] * width
    predecessors = []
    for y in range(original.height):
        next_costs, back = [], []
        for i in range(width):
            x = left + i
            difference = sum(abs(u - v) for u, v in zip(a[x, y], b[x, y])) / 3
            previous = min(range(max(0, i - 2), min(width, i + 3)),
                           key=lambda j: costs[j] + abs(i - j) * 2)
            next_costs.append(difference + abs(x - 1360) * 0.04
                              + costs[previous] + abs(i - previous) * 2)
            back.append(previous)
        costs = next_costs
        predecessors.append(back)
    i = min(range(width), key=costs.__getitem__)
    result = original.copy()
    for y in range(original.height - 1, -1, -1):
        x = left + i
        result.paste(reference.crop((x, y, reference.width, y + 1)), (x, y))
        i = predecessors[y][i]
    result.save(sources / "163.png")


if __name__ == "__main__":
    main()
