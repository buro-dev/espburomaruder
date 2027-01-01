#!/usr/bin/env python3
"""
BURO Marauder — All-in-One Python Setup, Build & Flash Manager
==============================================================
Automates:
  1. arduino-cli discovery (or download hint/auto-install on Windows)
  2. ESP32 Arduino Core 3.3.12 installation + platform.txt -Wl,-zmuldefs patch
  3. All required Arduino libraries (pinned versions, zero conflicts)
  4. Safe target selection (configs.h + TFT_eSPI User_Setup_*.h sync & restore)
  5. Compilation -> out/<port_id>/{bootloader,partitions,boot_app0,firmware}.bin
  6. Serial port detection, flashing (upload), and 115200-baud monitor

Zero third-party Python dependencies (standard library only).
"""

from __future__ import annotations

import argparse
import hashlib
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
import urllib.request
import zipfile
from dataclasses import dataclass
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SKETCH_DIR = ROOT / "esp32_marauder"
CONFIGS_H = SKETCH_DIR / "configs.h"
OUT_DIR = ROOT / "out"
ESP32_CORE_VERSION = "3.3.12"
ESP32_INDEX_URL = "https://espressif.github.io/arduino-esp32/package_esp32_index.json"
ARDUINO_CLI_WIN_ZIP = (
    "https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Windows_64bit.zip"
)

REGISTRY_LIBS = [
    "TFT_eSPI@2.5.43",
    "NimBLE-Arduino@2.6.1",
    "ArduinoJson@6.21.5",
    "LinkedList@1.3.3",
    "MicroNMEA@2.0.6",
    "EspSoftwareSerial@8.1.0",
    "JPEGDecoder@2.0.0",
    "XPT2046_Touchscreen@1.4.0",
    "Adafruit BusIO@1.17.4",
    "Adafruit NeoPixel@1.16.0",
    "Adafruit MAX1704X@1.0.3",
]

GIT_LIBS = [
    ("AsyncTCP", "https://github.com/ESP32Async/AsyncTCP.git", "v3.4.8"),
    (
        "ESPAsyncWebServer",
        "https://github.com/ESP32Async/ESPAsyncWebServer.git",
        "v3.8.1",
    ),
    ("ESP32Ping", "https://github.com/marian-craciunescu/ESP32Ping.git", "1.6"),
]


@dataclass(frozen=True)
class PortConfig:
    id: str
    name: str
    flag: str
    fqbn: str
    setup_header: str


PORTS: dict[str, PortConfig] = {
    "buro_full": PortConfig(
        "buro_full",
        "BURO Full S3 (ST7735 128x160 + Joy + MPU6050 + DS1302 + Buzzer)",
        "MARAUDER_CUSTOM_S3",
        "esp32:esp32:esp32s3:PartitionScheme=huge_app",
        "User_Setup_custom_s3.h",
    ),
    "cardputer": PortConfig(
        "cardputer",
        "M5Stack Cardputer",
        "MARAUDER_CARDPUTER",
        "esp32:esp32:esp32s3:PartitionScheme=min_spiffs,FlashSize=8M,PSRAM=disabled",
        "User_Setup_marauder_m5cardputer.h",
    ),
    "cardputer_adv": PortConfig(
        "cardputer_adv",
        "M5Stack Cardputer ADV",
        "MARAUDER_CARDPUTER_ADV",
        "esp32:esp32:esp32s3:PartitionScheme=min_spiffs,FlashSize=8M,PSRAM=disabled",
        "User_Setup_marauder_m5cardputer_adv.h",
    ),
    "m5stickc_plus": PortConfig(
        "m5stickc_plus",
        "M5StickC Plus",
        "MARAUDER_M5STICKC",
        "esp32:esp32:m5stack_stickc_plus:PartitionScheme=min_spiffs",
        "User_Setup_marauder_m5stickc.h",
    ),
    "m5stickc_plus2": PortConfig(
        "m5stickc_plus2",
        "M5StickC Plus2",
        "MARAUDER_M5STICKCP2",
        "esp32:esp32:m5stack_stickc_plus2:PartitionScheme=min_spiffs",
        "User_Setup_marauder_m5stickcp2.h",
    ),
    "m5stack_core2": PortConfig(
        "m5stack_core2",
        "M5Stack Core2 for AWS",
        "MARAUDER_M5STACK_CORE2_AWS",
        "esp32:esp32:m5stack_core2:PartitionScheme=default",
        "User_Setup_m5stack_core2_aws.h",
    ),
    "cyd_2432s028": PortConfig(
        "cyd_2432s028",
        "CYD 2432S028 (2.8\" ILI9341)",
        "MARAUDER_CYD_MICRO",
        "esp32:esp32:d32:PartitionScheme=min_spiffs",
        "User_Setup_cyd_micro.h",
    ),
    "cyd_2usb": PortConfig(
        "cyd_2usb",
        "CYD 2432S028 2USB",
        "MARAUDER_CYD_2USB",
        "esp32:esp32:d32:PartitionScheme=min_spiffs",
        "User_Setup_cyd_2usb.h",
    ),
    "cyd_35": PortConfig(
        "cyd_35",
        "CYD 3.5 inch",
        "MARAUDER_CYD_3_5_INCH",
        "esp32:esp32:d32:PartitionScheme=min_spiffs",
        "User_Setup_cyd_3_5_inch.h",
    ),
    "cyd_guition": PortConfig(
        "cyd_guition",
        "CYD Guition 2.4 inch",
        "MARAUDER_CYD_GUITION",
        "esp32:esp32:d32:PartitionScheme=min_spiffs",
        "User_Setup_cyd_guition.h",
    ),
    "marauder_mini": PortConfig(
        "marauder_mini",
        "ESP32 Marauder Mini",
        "MARAUDER_MINI",
        "esp32:esp32:d32:PartitionScheme=min_spiffs",
        "User_Setup_marauder_mini.h",
    ),
    "marauder_v6": PortConfig(
        "marauder_v6",
        "ESP32 Marauder v6",
        "MARAUDER_V6",
        "esp32:esp32:d32:PartitionScheme=min_spiffs",
        "User_Setup_og_marauder.h",
    ),
    "marauder_v7": PortConfig(
        "marauder_v7",
        "ESP32 Marauder v7",
        "MARAUDER_V7",
        "esp32:esp32:d32:PartitionScheme=min_spiffs",
        "User_Setup_dual_nrf24.h",
    ),
}


def run_cmd(cmd: list[str], cwd: Path | None = None, check: bool = True) -> int:
    print(f"\n$ {' '.join(cmd)}")
    proc = subprocess.run(cmd, cwd=str(cwd) if cwd else None)
    if check and proc.returncode != 0:
        raise RuntimeError(f"Komut başarısız oldu (exit={proc.returncode}): {' '.join(cmd)}")
    return proc.returncode


def capture_cmd(cmd: list[str]) -> str:
    proc = subprocess.run(cmd, capture_output=True, text=True)
    return (proc.stdout or "") + (proc.stderr or "")


def find_arduino_cli() -> str | None:
    on_path = shutil.which("arduino-cli")
    if on_path:
        return on_path

    candidates: list[Path] = []
    if platform.system() == "Windows":
        local_app = os.environ.get("LOCALAPPDATA", "")
        if local_app:
            candidates.append(
                Path(local_app)
                / "Programs"
                / "Arduino IDE"
                / "resources"
                / "app"
                / "lib"
                / "backend"
                / "resources"
                / "arduino-cli.exe"
            )
        candidates.append(ROOT / "tools" / "bin" / "arduino-cli.exe")
        candidates.append(Path.home() / "bin" / "arduino-cli.exe")
    else:
        candidates.append(ROOT / "tools" / "bin" / "arduino-cli")
        candidates.append(Path.home() / "bin" / "arduino-cli")

    for c in candidates:
        if c.is_file():
            return str(c)
    return None


def install_arduino_cli() -> str:
    existing = find_arduino_cli()
    if existing:
        return existing

    bin_dir = ROOT / "tools" / "bin"
    bin_dir.mkdir(parents=True, exist_ok=True)
    if platform.system() == "Windows":
        print("[BURO] arduino-cli indiriliyor (Windows 64-bit)...")
        with tempfile.TemporaryDirectory() as tmp:
            zpath = Path(tmp) / "arduino-cli.zip"
            urllib.request.urlretrieve(ARDUINO_CLI_WIN_ZIP, zpath)
            with zipfile.ZipFile(zpath) as zf:
                zf.extractall(bin_dir)
        exe = bin_dir / "arduino-cli.exe"
        if not exe.is_file():
            raise RuntimeError("arduino-cli.exe arşiv içinde bulunamadı!")
        return str(exe)

    print("[BURO] arduino-cli indiriliyor (Unix/macOS)...")
    run_cmd(
        [
            "sh",
            "-c",
            f"curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | BINDIR='{bin_dir}' sh",
        ]
    )
    exe = bin_dir / "arduino-cli"
    if not exe.is_file():
        raise RuntimeError("arduino-cli kurulumu tamamlanamadı!")
    return str(exe)


def arduino_libraries_dir() -> Path:
    if platform.system() == "Windows":
        docs = Path.home() / "Documents" / "Arduino" / "libraries"
        if docs.exists() or (Path.home() / "Documents").exists():
            return docs
    return Path.home() / "Arduino" / "libraries"


def esp32_platform_root() -> Path:
    if platform.system() == "Windows":
        local_app = os.environ.get("LOCALAPPDATA", "")
        return Path(local_app) / "Arduino15" / "packages" / "esp32" / "hardware" / "esp32"
    if platform.system() == "Darwin":
        return Path.home() / "Library" / "Arduino15" / "packages" / "esp32" / "hardware" / "esp32"
    return Path.home() / ".arduino15" / "packages" / "esp32" / "hardware" / "esp32"


def find_build_path(port_id: str) -> Path:
    if port_id == "buro_full" and platform.system() == "Windows":
        ide_cache = (
            Path(os.environ.get("LOCALAPPDATA", ""))
            / "arduino"
            / "sketches"
            / "5C814A88B8E87CD90A3A8BC91CAD3B21"
        )
        if ide_cache.exists():
            return ide_cache
    return ROOT / "build" / port_id


def patch_platform_txt() -> int:
    root = esp32_platform_root()
    if not root.exists():
        print(f"[UYARI] ESP32 core dizini bulunamadı: {root}")
        return 0
    patched = 0
    for ptxt in root.rglob("platform.txt"):
        text = ptxt.read_text(encoding="utf-8", errors="replace")
        if "-Wl,-zmuldefs" in text:
            print(f"[OK] platform.txt zaten yamalı: {ptxt}")
            continue
        new_text = re.sub(
            r"^(compiler\.c\.elf\.extra_flags=.*)$",
            r"\1-Wl,-zmuldefs ",
            text,
            count=1,
            flags=re.M,
        )
        if new_text != text:
            ptxt.write_text(new_text, encoding="utf-8")
            print(f"[YAMA] -Wl,-zmuldefs eklendi: {ptxt}")
            patched += 1
    return patched


def sync_tft_espi(setup_header: str) -> None:
    tft_dir = arduino_libraries_dir() / "TFT_eSPI"
    if not tft_dir.exists():
        raise RuntimeError(f"TFT_eSPI kütüphanesi bulunamadı: {tft_dir}")

    # Copy all User_Setup*.h files from repo root
    for src in ROOT.glob("User_Setup*.h"):
        shutil.copy2(src, tft_dir / src.name)

    # Ensure only the requested setup header is active in User_Setup_Select.h
    sel_path = tft_dir / "User_Setup_Select.h"
    if not sel_path.is_file():
        repo_sel = SKETCH_DIR / "libraries" / "TFT_eSPI" / "User_Setup_Select.h"
        shutil.copy2(repo_sel, sel_path)

    sel_text = sel_path.read_text(encoding="utf-8", errors="replace")
    lines = []
    found_target = False
    for line in sel_text.splitlines():
        m = re.match(r"^\s*(?://\s*)?#include\s+<(User_Setup[^>]*\.h)>(.*)$", line)
        if m:
            hdr, tail = m.group(1), m.group(2)
            if hdr == setup_header:
                lines.append(f"#include <{hdr}>{tail}")
                found_target = True
            else:
                lines.append(f"//#include <{hdr}>{tail}")
        else:
            lines.append(line)
    if not found_target:
        lines.insert(0, f"#include <{setup_header}>")
    sel_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"[OK] TFT_eSPI senkronlandı -> aktif: {setup_header}")


def setup_environment(cli: str) -> None:
    print("\n=== [1/4] ESP32 Core Kurulumu ===")
    run_cmd([cli, "core", "update-index", "--additional-urls", ESP32_INDEX_URL])
    run_cmd(
        [
            cli,
            "core",
            "install",
            f"esp32:esp32@{ESP32_CORE_VERSION}",
            "--additional-urls",
            ESP32_INDEX_URL,
        ]
    )

    print("\n=== [2/4] platform.txt Linker Yaması ===")
    patch_platform_txt()

    print("\n=== [3/4] Arduino Kütüphaneleri Kurulumu ===")
    lib_dir = arduino_libraries_dir()
    lib_dir.mkdir(parents=True, exist_ok=True)

    # Remove conflicting duplicate folder if present
    dup = lib_dir / "ESP_Async_WebServer"
    if dup.exists():
        print(f"[TEMİZLİK] Çakışan kopya siliniyor: {dup}")
        shutil.rmtree(dup)

    for spec in REGISTRY_LIBS:
        run_cmd([cli, "lib", "install", spec], check=True)

    # Git-pinned libraries
    git_bin = shutil.which("git")
    for folder, url, ref in GIT_LIBS:
        dst = lib_dir / folder
        if dst.exists():
            print(f"[OK] Mevcut kütüphane korundu: {dst.name}")
            continue
        if not git_bin:
            raise RuntimeError(f"git bulunamadı; {folder} ({url}) kurulamadı.")
        run_cmd([git_bin, "clone", "--depth", "1", "--branch", ref, url, str(dst)])

    # Local repo library: Adafruit_TCA8418
    tca_src = ROOT / "libraries" / "Adafruit_TCA8418"
    tca_dst = lib_dir / "Adafruit_TCA8418"
    if tca_src.exists() and not tca_dst.exists():
        shutil.copytree(tca_src, tca_dst)
        print(f"[OK] Repo kütüphanesi kopyalandı: {tca_dst.name}")

    print("\n=== [4/4] TFT_eSPI Varsayılan Senkron ===")
    sync_tft_espi(PORTS["buro_full"].setup_header)
    print("\n[TAMAM] Tüm kurulum adımları başarıyla tamamlandı!")


def select_config_flag(flag: str) -> str:
    original = CONFIGS_H.read_text(encoding="utf-8")
    updated = original
    # Comment out all known port defines that are currently active
    for p in PORTS.values():
        updated = re.sub(
            rf"^(\s*)#define\s+{re.escape(p.flag)}\b",
            rf"\1//#define {p.flag}",
            updated,
            flags=re.M,
        )
    # Uncomment target flag
    updated = re.sub(
        rf"^(\s*)//\s*#define\s+{re.escape(flag)}\b",
        rf"\1#define {flag}",
        updated,
        count=1,
        flags=re.M,
    )
    CONFIGS_H.write_text(updated, encoding="utf-8")
    return original


def find_boot_app0() -> Path | None:
    root = esp32_platform_root()
    if not root.exists():
        return None
    for p in root.rglob("boot_app0.bin"):
        return p
    return None


def build_firmware(cli: str, port_cfg: PortConfig) -> Path:
    print(f"\n=== DERLEME BAŞLIYOR: {port_cfg.id} ({port_cfg.name}) ===")
    build_dir = find_build_path(port_cfg.id)
    build_dir.mkdir(parents=True, exist_ok=True)
    export_dir = OUT_DIR / port_cfg.id
    export_dir.mkdir(parents=True, exist_ok=True)

    original_configs = select_config_flag(port_cfg.flag)
    tft_sel = arduino_libraries_dir() / "TFT_eSPI" / "User_Setup_Select.h"
    original_sel = tft_sel.read_text(encoding="utf-8", errors="replace") if tft_sel.exists() else None
    try:
        sync_tft_espi(port_cfg.setup_header)
        run_cmd(
            [
                cli,
                "compile",
                "--fqbn",
                port_cfg.fqbn,
                "--build-path",
                str(build_dir),
                str(SKETCH_DIR),
            ]
        )
    finally:
        # Always restore configs.h & User_Setup_Select.h so repo stays clean
        CONFIGS_H.write_text(original_configs, encoding="utf-8")
        if original_sel is not None and tft_sel.exists():
            tft_sel.write_text(original_sel, encoding="utf-8")

    # Export binaries for flashing / Web Flasher
    mapping = {
        "esp32_marauder.ino.bootloader.bin": "bootloader.bin",
        "esp32_marauder.ino.partitions.bin": "partitions.bin",
        "esp32_marauder.ino.bin": "firmware.bin",
    }
    for src_name, dst_name in mapping.items():
        src = build_dir / src_name
        if src.is_file():
            shutil.copy2(src, export_dir / dst_name)
    boot_app0 = find_boot_app0()
    if boot_app0:
        shutil.copy2(boot_app0, export_dir / "boot_app0.bin")

    print(f"\n[OK] Derleme tamam! Çıktılar: {export_dir}")
    for f in sorted(export_dir.glob("*.bin")):
        print(f"  - {f.name:18s} {f.stat().st_size / 1024:8.1f} KB")
    return build_dir


def detect_serial_ports(cli: str | None) -> list[str]:
    ports: list[str] = []
    if cli:
        out = capture_cmd([cli, "board", "list"])
        for line in out.splitlines():
            m = re.match(r"^(COM\d+|/dev/tty[\w.-]+|/dev/cu\.[\w.-]+)\b", line.strip())
            if m and m.group(1) not in ports:
                ports.append(m.group(1))
    if not ports and platform.system() == "Windows":
        out = capture_cmd(
            ["powershell", "-NoProfile", "-Command", "[System.IO.Ports.SerialPort]::GetPortNames()"]
        )
        for line in out.splitlines():
            s = line.strip()
            if s.startswith("COM") and s not in ports:
                ports.append(s)
    return ports


def choose_serial_port(cli: str, explicit: str | None) -> str:
    if explicit:
        return explicit
    ports = detect_serial_ports(cli)
    if not ports:
        raise RuntimeError(
            "Bağlı seri port bulunamadı! Kartı UART köprü portundan (CH340/CP2102) takıp tekrar deneyin."
        )
    if len(ports) == 1:
        print(f"[OK] Otomatik port seçildi: {ports[0]}")
        return ports[0]
    print("\nBulunan seri portlar:")
    for i, p in enumerate(ports, 1):
        print(f"  [{i}] {p}")
    idx = int(input("Port numarası: ").strip()) - 1
    return ports[idx]


def flash_firmware(cli: str, port_cfg: PortConfig, serial_port: str | None) -> None:
    target_port = choose_serial_port(cli, serial_port)
    build_dir = find_build_path(port_cfg.id)
    if not (build_dir / "esp32_marauder.ino.bin").is_file():
        raise RuntimeError(
            f"Derlenmiş firmware bulunamadı: {build_dir / 'esp32_marauder.ino.bin'}\n"
            "Önce Derleme (Compile) adımını çalıştırın."
        )
    print(f"\n=== FLASHLAMA BAŞLIYOR: {port_cfg.id} -> {target_port} ===")
    print("[NOT] GPIO 20 (RTC_GND) dahili USB D+ pinidir; UART portu üzerinden yükleyin!")
    run_cmd(
        [
            cli,
            "upload",
            "-p",
            target_port,
            "--fqbn",
            port_cfg.fqbn,
            "--input-dir",
            str(build_dir),
            str(SKETCH_DIR),
        ]
    )
    print("\n[OK] Yükleme tamamlandı!")


def open_monitor(cli: str, serial_port: str | None) -> None:
    target_port = choose_serial_port(cli, serial_port)
    print(f"\n=== SERIAL MONITOR ({target_port} @ 115200) — Çıkış: Ctrl+C ===")
    run_cmd([cli, "monitor", "-p", target_port, "-c", "baudrate=115200"], check=False)


def show_status() -> None:
    print("\n=== BURO MARAUDER ORTAM DURUMU ===")
    cli = find_arduino_cli()
    print(f"  arduino-cli : {cli or 'BULUNAMADI (--setup ile kurulabilir)'}")
    print(f"  git         : {shutil.which('git') or 'BULUNAMADI'}")
    print(f"  Python      : {sys.version.split()[0]}")
    print(f"  Repo root   : {ROOT}")

    lib_dir = arduino_libraries_dir()
    print(f"  Lib dizini  : {lib_dir} ({'VAR' if lib_dir.exists() else 'YOK'})")
    tft_dir = lib_dir / "TFT_eSPI"
    if tft_dir.exists():
        u1 = ROOT / "User_Setup_custom_s3.h"
        u2 = tft_dir / "User_Setup_custom_s3.h"
        if u1.is_file() and u2.is_file():
            h1 = hashlib.sha256(u1.read_bytes().replace(b"\r\n", b"\n")).hexdigest()[:12]
            h2 = hashlib.sha256(u2.read_bytes().replace(b"\r\n", b"\n")).hexdigest()[:12]
            print(f"  TFT_eSPI sync: {'OK' if h1 == h2 else 'FARKLI'} ({h1} vs {h2})")
        else:
            print("  TFT_eSPI sync: User_Setup_custom_s3.h eksik")
    else:
        print("  TFT_eSPI    : KURULU DEĞİL")

    eroot = esp32_platform_root()
    ptxts = list(eroot.rglob("platform.txt")) if eroot.exists() else []
    if ptxts:
        patched = all("-Wl,-zmuldefs" in p.read_text(encoding="utf-8", errors="replace") for p in ptxts)
        print(f"  ESP32 Core  : VAR ({len(ptxts)} platform.txt, -zmuldefs={'OK' if patched else 'EKSİK'})")
    else:
        print("  ESP32 Core  : KURULU DEĞİL")

    ports = detect_serial_ports(cli)
    print(f"  Seri portlar: {', '.join(ports) if ports else 'Yok'}")


def choose_target_interactive() -> PortConfig:
    items = list(PORTS.values())
    print("\nHedef kart seçin:")
    for i, p in enumerate(items, 1):
        default_mark = " (varsayılan)" if p.id == "buro_full" else ""
        print(f"  [{i:2d}] {p.id:15s} — {p.name}{default_mark}")
    raw = input("Seçim [1]: ").strip()
    if not raw:
        return PORTS["buro_full"]
    idx = int(raw) - 1
    if 0 <= idx < len(items):
        return items[idx]
    raise ValueError("Geçersiz kart seçimi!")


def interactive_menu() -> None:
    while True:
        print("\n" + "=" * 56)
        print("  BURO MARAUDER — Python Build & Flash Manager")
        print("  Modded by Burak (buro-dev)")
        print("=" * 56)
        print("  [1] Kurulum (arduino-cli + ESP32 3.3.12 + kütüphaneler)")
        print("  [2] Derle (Compile -> out/<kart>/*.bin)")
        print("  [3] Flashla (Upload)")
        print("  [4] Hepsi (Kur -> Derle -> Flashla)")
        print("  [5] Serial Monitor (115200 baud)")
        print("  [6] Ortam Durumu Kontrol Et")
        print("  [0] Çıkış")
        choice = input("\nSeçim: ").strip()

        try:
            if choice == "0":
                return
            if choice == "6":
                show_status()
            elif choice == "1":
                cli = install_arduino_cli()
                setup_environment(cli)
            elif choice == "2":
                cli = install_arduino_cli()
                cfg = choose_target_interactive()
                build_firmware(cli, cfg)
            elif choice == "3":
                cli = install_arduino_cli()
                cfg = choose_target_interactive()
                flash_firmware(cli, cfg, None)
            elif choice == "4":
                cli = install_arduino_cli()
                setup_environment(cli)
                cfg = choose_target_interactive()
                build_firmware(cli, cfg)
                flash_firmware(cli, cfg, None)
            elif choice == "5":
                cli = install_arduino_cli()
                open_monitor(cli, None)
            else:
                print("[UYARI] Geçersiz seçim!")
        except Exception as exc:
            print(f"\n[HATA] {exc}")


def main() -> int:
    parser = argparse.ArgumentParser(
        description="BURO Marauder Python Setup, Build & Flash Manager"
    )
    parser.add_argument("--setup", action="store_true", help="arduino-cli, ESP32 3.3.12 ve tüm kütüphaneleri kur")
    parser.add_argument("--build", action="store_true", help="Seçili kartı derle ve out/<kart>/ içine aktar")
    parser.add_argument("--flash", action="store_true", help="Derlenmiş firmware'i porta yükle")
    parser.add_argument("--all", action="store_true", help="Kur + Derle + Flashla")
    parser.add_argument("--monitor", action="store_true", help="115200 baud Serial Monitor aç")
    parser.add_argument("--status", action="store_true", help="Ortam ve kütüphane durumunu göster")
    parser.add_argument("--list-ports", action="store_true", help="Desteklenen kart profillerini listele")
    parser.add_argument("--target", default="buro_full", choices=sorted(PORTS.keys()), help="Hedef kart (varsayılan: buro_full)")
    parser.add_argument("--port", default=None, help="Seri port (ör. COM5 veya /dev/ttyUSB0)")
    args = parser.parse_args()

    if args.list_ports:
        for p in PORTS.values():
            print(f"{p.id:15s}  {p.name}")
        return 0

    if args.status:
        show_status()
        return 0

    if not any([args.setup, args.build, args.flash, args.all, args.monitor]):
        interactive_menu()
        return 0

    cli = install_arduino_cli()
    cfg = PORTS[args.target]
    if args.setup or args.all:
        setup_environment(cli)
    if args.build or args.all:
        build_firmware(cli, cfg)
    if args.flash or args.all:
        flash_firmware(cli, cfg, args.port)
    if args.monitor:
        open_monitor(cli, args.port)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
