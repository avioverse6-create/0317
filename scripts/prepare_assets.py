#!/usr/bin/env python3
"""Download the project's redistributable CC0 runtime assets for CI builds."""
from pathlib import Path
from urllib.request import Request, urlopen
from zipfile import ZipFile
from io import BytesIO

ROOT = Path(__file__).resolve().parents[1]
ASSET_DIR = ROOT / "assets"
CHARACTER_DIR = ASSET_DIR / "characters"
TEXTURE_DIR = ASSET_DIR / "textures"

def download(url: str) -> bytes:
    request = Request(url, headers={"User-Agent": "0317-game-build/1.0"})
    with urlopen(request, timeout=90) as response:
        return response.read()

def main() -> None:
    CHARACTER_DIR.mkdir(parents=True, exist_ok=True)
    TEXTURE_DIR.mkdir(parents=True, exist_ok=True)

    model = CHARACTER_DIR / "casual-walker.glb"
    if not model.exists() or model.stat().st_size == 0:
        data = download("https://tevy.dev/models/casual-walker/v1/lod0.glb")
        if not data.startswith(b"glTF"):
            raise RuntimeError("Downloaded character is not a valid binary glTF file")
        model.write_bytes(data)

    for asset_id, output_name in (
        ("Asphalt004", "ground.png"),
        ("Concrete049", "wall.png"),
    ):
        output = TEXTURE_DIR / output_name
        if output.exists() and output.stat().st_size > 0:
            continue
        archive = download(f"https://ambientcg.com/get?file={asset_id}_1K-PNG.zip")
        with ZipFile(BytesIO(archive)) as bundle:
            matches = [
                name for name in bundle.namelist()
                if name.lower().endswith(".png")
                and asset_id.lower() in name.lower()
                and "color" in name.lower()
            ]
            if not matches:
                available = ", ".join(
                    name for name in bundle.namelist()
                    if name.lower().endswith(".png")
                )
                raise RuntimeError(
                    f"{asset_id}: base-colour PNG not found. PNG entries: {available}"
                )
            png = bundle.read(matches[0])
            if not png.startswith(b"\x89PNG\r\n\x1a\n"):
                raise RuntimeError(f"{asset_id}: downloaded file is not a PNG")
            output.write_bytes(png)
        print(f"Prepared {output.relative_to(ROOT)} ({output.stat().st_size} bytes)")

    print("All CC0 runtime assets are ready.")

if __name__ == "__main__":
    main()
