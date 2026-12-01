"""Готовит тестовые файлы для worker_test: короткий трек с кириллическим именем и длинный big.webm.

Использование: python make_media.py <ffmpeg> <папка>
"""
import pathlib
import subprocess
import sys

ffmpeg, out_dir = sys.argv[1], pathlib.Path(sys.argv[2])
out_dir.mkdir(parents=True, exist_ok=True)


def make(name: str, freq: int, seconds: int) -> None:
    base = [ffmpeg, "-loglevel", "error", "-y", "-f", "lavfi", "-i", f"sine=frequency={freq}:duration={seconds}", "-ac", "2"]
    target = str(out_dir / name)
    try:
        subprocess.run(base + ["-c:a", "libopus", "-b:a", "160k", target], check=True)
    except subprocess.CalledProcessError:
        # в сборке ffmpeg может не быть libopus — пусть выберет кодек для webm сам
        subprocess.run(base + [target], check=True)


make("Тестовый трек.webm", 440, 10)
make("big.webm", 220, 600)
print("media ready:", len(list(out_dir.iterdir())), "files")  # без кириллицы: консоль Windows может быть не UTF-8
