#!/usr/bin/env python3
"""Pure-Python Black Cyc SPT (^0xFF) -> LRVN v1 compiler for Gore Screaming Show (MIT License).

Decodes bitwise-inverted SPT files and emits clean LRVN v1 scripts containing:
  - English dialogue & speaker names (OP_TEXT + OP_HITRET)
  - Backgrounds (bg0), Event CGs (ev0), Standing sprites (ta0)
  - Voice cues (cdvaw/*.vpk), BGM cues (wgq/*.wgq), SE cues (vaw/se/*.vaw)
  - Scenario chaining (OP_CHANGE)
"""

from __future__ import annotations

import re
import struct
import zlib
from typing import Dict, List, Optional, Set, Tuple

OP_TEXT = 1
OP_HITRET = 2
OP_CG = 3
OP_CHAR = 4
OP_CLEAR_CHAR = 5
OP_BGM = 7
OP_STOP_BGM = 8
OP_SE = 9
OP_BLACKOUT = 11
OP_CHANGE = 12
OP_FLASH = 22

SAFE_LEAD = "abdefghijklmnopqrstuvwxyz"  # excludes 'c' for 4-char char_slot_key()
ASSET_NAME_RE = re.compile(r"^[A-Za-z0-9_.\-]+$")
VOICE_RE = re.compile(r"^[a-z]{2}\d{6}$")
BG_RE = re.compile(r"bg[0-9a-z_]{3,16}", re.I)
EV_RE = re.compile(r"(?:ev[a-z0-9_]{2,10}|\d{4}[a-z0-9]{1,3})", re.I)
TA_RE = re.compile(r"ta\d{4}[a-z]?", re.I)
SPEAKER_RE = re.compile(r"^([A-Za-z][A-Za-z0-9 .'\-]{0,24}):\s*(.+)$")


def ascii_stem(raw_name: str, is_char: bool = False) -> str:
    """Convert a CP932/Unicode asset stem into a PSP-safe lowercase ASCII stem."""
    s = raw_name.strip().lower()
    if not s:
        return ""
    if not is_char and ASSET_NAME_RE.match(s):
        return s[:40]
    crc = zlib.crc32(raw_name.encode("utf-8", errors="replace")) & 0xFFFFFFFF
    if is_char:
        # Derive stable 4-char prefix from base character ID (e.g. ta0101a -> t01a)
        m = re.match(r"^(ta\d{2})", s)
        base = m.group(1) if m else s[:4]
        h = zlib.crc32(base.encode("utf-8", errors="replace")) & 0xFFFFFFFF
        lead = SAFE_LEAD[h % len(SAFE_LEAD)]
        b36 = ""
        v = (h >> 5) & 0xFFFFFF
        chars = "0123456789abcdefghijklmnopqrstuvwxyz"
        for _ in range(3):
            b36 += chars[v % 36]
            v //= 36
        return f"{lead}{b36}_{crc:08x}"
    return f"a_{crc:08x}"


class StrTab:
    def __init__(self) -> None:
        self.items: List[str] = []
        self.idx: Dict[str, int] = {}

    def intern(self, s: str) -> int:
        if s not in self.idx:
            self.idx[s] = len(self.items)
            self.items.append(s)
        return self.idx[s]


def encode_lrvn(ops: List[Tuple[int, List[int]]], st: StrTab) -> bytes:
    st_bytes = bytearray(struct.pack("<I", len(st.items)))
    for s in st.items:
        b = s.encode("utf-8", errors="replace")[:65535]
        st_bytes += struct.pack("<H", len(b)) + b
    out = bytearray(struct.pack("<4sIII", b"LRVN", 1, len(ops), len(st_bytes)))
    for op, args in ops:
        out += struct.pack("<BBH", op, len(args), 0)
        for a in args:
            out += struct.pack("<I", a)
    out += st_bytes
    return bytes(out)


def clean_str(s: str) -> str:
    s = (
        s.replace("\u201c", '"')
        .replace("\u201d", '"')
        .replace("\u2018", "'")
        .replace("\u2019", "'")
        .replace("\u2026", "...")
        .replace("\u2014", "--")
        .replace("\u2013", "-")
        .replace("\u00a0", " ")
        .replace("\u3000", " ")
        .replace("\u300c", '"')
        .replace("\u300d", '"')
        .replace("\r", " ")
        .replace("\n", " ")
    )
    # Strip Black Cyc inline control bytes / replacement chars before cleaning.
    s = re.sub(r"[\x00-\x1f\x7f\ufffd]+", "", s)
    s = re.sub(r"\s{2,}", " ", s).strip()
    return s


def decode_spt(raw: bytes) -> bytes:
    """Invert every byte (^ 0xFF) to decrypt Black Cyc SPT."""
    return bytes(b ^ 0xFF for b in raw)


def _find_string_table_start(dec: bytes) -> int:
    """Locate the start of the NUL-terminated dialogue string pool inside decrypted SPT."""
    # Look for SPTHEADER0 and scan forward for the first run of printable ASCII prose.
    m = re.search(rb"[A-Z][A-Za-z0-9 ,.'\"!?\-]{18,}\x00", dec)
    if not m:
        return -1
    # Walk back to the previous NUL boundary.
    p = m.start()
    while p > 0 and dec[p - 1] != 0:
        p -= 1
    return p


def _looks_like_dialogue(s: str) -> bool:
    if len(s) < 2:
        return False
    # Filter pure asset tokens / numeric junk / script tags
    if re.fullmatch(r"[0-9a-zA-Z_+\-./@=,]+", s) and (" " not in s):
        return False
    if s.startswith(("$", "#", "@", "%")):
        return False
    # Must contain at least one ASCII letter
    return any("a" <= c <= "z" or "A" <= c <= "Z" for c in s)


def compile_spt(
    raw: bytes,
    known_bgs: Set[str],
    known_cgs: Set[str],
    char_map: Dict[str, str],
    known_bgm: Set[str],
    known_se: Set[str],
    known_voices: Set[str],
    next_scenario: Optional[str] = None,
) -> Optional[Tuple[List[Tuple[int, List[int]]], StrTab, Dict[str, int]]]:
    if len(raw) < 64:
        return None
    dec = decode_spt(raw)
    if b"SPTHEADER" not in dec[:64]:
        return None

    str_start = _find_string_table_start(dec)
    if str_start == -1:
        return None

    st = StrTab()
    ops: List[Tuple[int, List[int]]] = []
    stats = {"lines": 0, "voices": 0, "bgs": 0, "cgs": 0, "chars": 0, "bgm": 0, "se": 0}
    pending_voice = ""
    pending_speaker = ""
    hitret_id = 1

    def emit(op: int, *args: str) -> None:
        ops.append((op, [st.intern(str(a)) for a in args]))

    # Extract sequential NUL-terminated strings from the string pool.
    tokens = dec[str_start:].split(b"\x00")
    for raw_tok in tokens:
        if not raw_tok:
            continue
        s = raw_tok.decode("cp932", errors="replace").strip()
        if not s:
            continue
        low = s.lower()

        # Voice reference (e.g. "oiaa030004" or "aa030004")
        mv = re.search(r"([a-z]{2}\d{6})$", low)
        if mv and mv.group(1) in known_voices:
            pending_voice = mv.group(1)
            # Some voice tokens embed the short speaker name right before the ID.
            prefix = s[: len(s) - 8].strip(" _-0123456789")
            if prefix and len(prefix) <= 20 and all(ord(c) < 128 for c in prefix) and prefix[0].isupper():
                pending_speaker = prefix
            continue

        # BG reference
        if low in known_bgs:
            emit(OP_CLEAR_CHAR, "")
            emit(OP_CG, low)
            stats["bgs"] += 1
            continue
        mb = BG_RE.search(low)
        if mb and mb.group(0) in known_bgs and len(s) <= 24:
            emit(OP_CLEAR_CHAR, "")
            emit(OP_CG, mb.group(0))
            stats["bgs"] += 1
            continue

        # Event CG reference
        if low in known_cgs:
            emit(OP_CLEAR_CHAR, "")
            emit(OP_CG, low)
            stats["cgs"] += 1
            continue

        # Standing sprite reference (mapped via raw CP932 name -> ascii_stem)
        ch_key = None
        if low in char_map:
            ch_key = char_map[low]
        else:
            for raw_k in (low.lstrip("_abcdefghijklmnopqrstuvwxyz") if low.startswith(("a_b", "m_d", "_b", "oi")) else ""):
                if raw_k in char_map:
                    ch_key = char_map[raw_k]
                    break
        if ch_key:
            emit(OP_CHAR, ch_key, "0", "0", "1")
            stats["chars"] += 1
            continue

        # BGM / SE exact token match
        if low in known_bgm:
            emit(OP_BGM, low, "450")
            stats["bgm"] += 1
            continue
        if low in known_se:
            emit(OP_SE, low, "0")
            stats["se"] += 1
            continue

        # Dialogue / narration text
        cleaned = clean_str(s)
        if not _looks_like_dialogue(cleaned):
            continue
        # Skip internal SPT script labels with Japanese control prefixes
        if any(ord(c) > 0x3000 for c in cleaned[:3]) and len(cleaned) < 16:
            continue

        speaker = pending_speaker
        line = cleaned
        ms = SPEAKER_RE.match(cleaned)
        if ms and len(ms.group(1)) <= 22:
            speaker = ms.group(1).strip()
            line = ms.group(2).strip()

        emit(OP_TEXT, speaker, pending_voice, line)
        emit(OP_HITRET, str(hitret_id))
        hitret_id += 1
        stats["lines"] += 1
        if pending_voice:
            stats["voices"] += 1
            pending_voice = ""
        pending_speaker = ""

    if stats["lines"] == 0:
        return None
    if next_scenario:
        emit(OP_CHANGE, next_scenario)
    return ops, st, stats
