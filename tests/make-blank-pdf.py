from pathlib import Path
import sys


def make_blank_pdf(path: Path, pages: int = 1) -> None:
    page_references = " ".join(f"{number} 0 R" for number in range(3, pages + 3))
    page = f"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 144 144] /Resources << >> /Contents {pages + 3} 0 R >>"
    objects = (
        b"<< /Type /Catalog /Pages 2 0 R >>",
        f"<< /Type /Pages /Kids [{page_references}] /Count {pages} >>".encode(),
        *([page.encode()] * pages),
        b"<< /Length 0 >>\nstream\n\nendstream",
    )
    data = bytearray(b"%PDF-1.4\n")
    offsets = []
    for number, obj in enumerate(objects, start=1):
        offsets.append(len(data))
        data.extend(f"{number} 0 obj\n".encode())
        data.extend(obj + b"\nendobj\n")
    xref = len(data)
    data.extend(f"xref\n0 {len(objects) + 1}\n0000000000 65535 f \n".encode())
    for offset in offsets:
        data.extend(f"{offset:010d} 00000 n \n".encode())
    data.extend(f"trailer\n<< /Size {len(objects) + 1} /Root 1 0 R >>\nstartxref\n{xref}\n%%EOF\n".encode())
    path.write_bytes(data)


if __name__ == "__main__":
    make_blank_pdf(Path(sys.argv[1]), int(sys.argv[2]) if len(sys.argv) > 2 else 1)
