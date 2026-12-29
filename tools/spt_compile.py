#!/usr/bin/env python3
"""Pure-Python Black Cyc (System-nnn) SPT (^0xFF) -> LRVN v1 bytecode compiler (MIT License).

Decodes bitwise-inverted SPT files and walks the exact uint32-length-prefixed VM bytecode
to emit clean LRVN v1 scripts containing:
  - Dialogue & speaker names (cmd=6, 0x22220001 -> msg_tbl -> OP_TEXT + OP_HITRET)
  - Choice menus (cmd=6, 0x22220006 -> str_tbl -> OP_ADD_SELECT + OP_START_SELECT)
  - BGM cues (cmd=7, 0x33330007 -> bgmlist.xtx -> OP_BGM / OP_STOP_BGM)
  - Voice cues (cmd=7, 0x33330008 -> str_tbl -> attached to OP_TEXT)
  - SE cues (cmd=7, 0x33330009 -> selist.xtx -> OP_SE)
  - Backgrounds / Event CGs / Standing sprites (cmd=7, 0x33330015 -> str_tbl -> OP_CG / OP_CHAR)
  - Clear sprites (cmd=7, 0x33330011 -> OP_CLEAR_CHAR)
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
OP_ADD_SELECT = 16
OP_START_SELECT = 17
OP_FLASH = 22
OP_CAMERA = 27
OP_TONE = 28
OP_SHAKE = 32
OP_ZOOM = 33
OP_TRANSITION = 35

SAFE_LEAD = "abdefghijklmnopqrstuvwxyz"  # excludes 'c' for 4-char char_slot_key()
ASSET_NAME_RE = re.compile(r"^[A-Za-z0-9_.\-]+$")
VOICE_RE = re.compile(r"^[a-z]{2}\d{6}$")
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
    s = re.sub(r"[\x00-\x1f\x7f\ufffd]+", "", s)
    s = re.sub(r"\s{2,}", " ", s).strip()
    return s


def decode_spt(raw: bytes) -> bytes:
    """Invert every byte (^ 0xFF) to decrypt Black Cyc SPT."""
    return bytes(b ^ 0xFF for b in raw)


def _read_cstr(dec: bytes, byte_off: int) -> str:
    if byte_off < 0 or byte_off >= len(dec):
        return ""
    end = dec.find(b"\x00", byte_off)
    if end == -1:
        end = len(dec)
    return dec[byte_off:end].decode("cp932", errors="replace")


def _resolve_bgm_key(raw_key: str, known_bgm: Set[str]) -> str:
    k = raw_key.strip().lower()
    if not k:
        return ""
    if k in known_bgm:
        return k
    base = k.replace("gsstxt", "gss")
    if base in known_bgm:
        return base
    for cand in (f"{base}_1", f"{base}_2"):
        if cand in known_bgm:
            return cand
    return ""


def _split_speaker_and_line(raw_msg: str) -> Tuple[str, str]:
    """Split System-nnn 'Speaker\\r\\nDialogue' messages into (speaker, line)."""
    parts = [p.strip() for p in re.split(r"\r?\n", raw_msg) if p.strip()]
    if len(parts) >= 2:
        first = clean_str(parts[0])
        if 1 <= len(first) <= 22 and not first.startswith(('"', "'", "(")):
            if all(ord(c) < 128 for c in first) and re.fullmatch(r"[A-Za-z][A-Za-z0-9 .'\-?]{0,21}", first):
                return first, clean_str(" ".join(parts[1:]))
    cleaned = clean_str(raw_msg)
    ms = SPEAKER_RE.match(cleaned)
    if ms and len(ms.group(1)) <= 22:
        return ms.group(1).strip(), ms.group(2).strip()
    return "", cleaned


def _coalesce_beat_ops(ops: List[Tuple[int, List[int]]]) -> List[Tuple[int, List[int]]]:
    """Keep only the final effective CG, BGM, and char sprites per dialogue beat.

    System-nnn scripts emit many superseded LOADPIC/BGM/SE cues between two dialogue lines
    (up to 26 back-to-back in op1.spt). Coalescing eliminates redundant IMG_Load() PNG decodes
    on PSP Memory Stick, making every X advance instantaneous.
    """
    out: List[Tuple[int, List[int]]] = []
    beat: List[Tuple[int, List[int]]] = []

    def flush_beat() -> None:
        if not beat:
            return
        last_cg: Optional[Tuple[int, List[int]]] = None
        last_cg_arg: Optional[int] = None
        cg_seq: List[Tuple[int, List[int]]] = []
        last_bgm: Optional[Tuple[int, List[int]]] = None
        last_chars: Dict[int, Tuple[int, List[int]]] = {}
        seen_se: Set[int] = set()
        seen_fx: Set[int] = set()
        other: List[Tuple[int, List[int]]] = []
        for idx, (op, args) in enumerate(beat):
            if op == OP_CG and args:
                # Deduplicate consecutive identical OP_CG while preserving distinct prologue beats.
                if args[0] != last_cg_arg:
                    if len(cg_seq) >= 3:
                        cg_seq.pop(0)
                    cg_seq.append((op, args))
                    last_cg_arg = args[0]
                last_cg = (op, args)
                last_chars.clear()
            elif op == OP_CLEAR_CHAR:
                if not last_chars:
                    continue
                last_chars.clear()
            elif op == OP_CHAR and args:
                last_chars[args[0]] = (op, args)
            elif op in (OP_BGM, OP_STOP_BGM):
                last_bgm = (op, args)
            elif op == OP_SE and args:
                if args[0] not in seen_se and len(seen_se) < 2:
                    seen_se.add(args[0])
                    other.append((op, args))
            elif op in (OP_FLASH, OP_BLACKOUT, OP_SHAKE, OP_ZOOM, OP_TRANSITION, OP_CAMERA, OP_TONE):
                if op not in seen_fx:
                    seen_fx.add(op)
                    other.append((op, args))
            else:
                other.append((op, args))
        if last_cg is not None:
            out.append((OP_CLEAR_CHAR, []))
            out.extend(cg_seq)
        if last_bgm is not None:
            out.append(last_bgm)
        for ch_op in last_chars.values():
            out.append(ch_op)
        out.extend(other)
        beat.clear()

    for op, args in ops:
        if op in (OP_TEXT, OP_HITRET, OP_START_SELECT, OP_ADD_SELECT, OP_CHANGE):
            flush_beat()
            out.append((op, args))
        else:
            beat.append((op, args))
    flush_beat()
    return out


def compile_spt(
    raw: bytes,
    known_bgs: Set[str],
    known_cgs: Set[str],
    char_map: Dict[str, str],
    known_bgm: Set[str],
    known_se: Set[str],
    known_voices: Set[str],
    next_scenario: Optional[str] = None,
    bgm_list: Optional[List[str]] = None,
    se_list: Optional[List[str]] = None,
) -> Optional[Tuple[List[Tuple[int, List[int]]], StrTab, Dict[str, int]]]:
    if len(raw) < 80:
        return None
    dec = decode_spt(raw)
    if b"SPTHEADER" not in dec[:64]:
        return None

    hdr = struct.unpack_from("<20I", dec, 0)
    code_end = hdr[17] * 4
    msg_cnt, msg_tbl_off = hdr[4], hdr[5] * 4
    str_cnt, str_tbl_off = hdr[6], hdr[7] * 4
    if code_end <= 80 or code_end > len(dec):
        return None
    if msg_tbl_off + msg_cnt * 4 > len(dec) or str_tbl_off + str_cnt * 4 > len(dec):
        return None

    msgs = [
        _read_cstr(dec, struct.unpack_from("<I", dec, msg_tbl_off + i * 4)[0] * 4)
        for i in range(msg_cnt)
    ]
    strs = [
        _read_cstr(dec, struct.unpack_from("<I", dec, str_tbl_off + i * 4)[0] * 4)
        for i in range(str_cnt)
    ]

    st = StrTab()
    ops: List[Tuple[int, List[int]]] = []
    stats = {"lines": 0, "voices": 0, "bgs": 0, "cgs": 0, "chars": 0, "bgm": 0, "se": 0, "choices": 0}
    pending_voice = ""
    hitret_id = 1
    last_bgm = ""

    def emit(op: int, *args: str) -> None:
        ops.append((op, [st.intern(str(a)) for a in args]))

    def _norm_choice(s: str) -> str:
        return re.sub(r"[^a-z0-9]", "", s.lower())[:28]

    deferred_choices: Dict[str, List[str]] = {}
    pos = 0
    while pos + 8 <= code_end:
        n = struct.unpack_from("<I", dec, pos)[0]
        if n < 2 or n > 512 or pos + n * 4 > len(dec):
            break
        w = struct.unpack_from(f"<{n}I", dec, pos)
        pos += n * 4
        if (w[1] >> 16) != 0x6666:
            break
        cmd = w[1] & 0xFFFF
        sub = w[2] if len(w) > 2 else 0

        # Print dialogue message (cmd=6, 0x22220001, msg_idx, ...)
        if cmd == 6 and sub == 0x22220001 and len(w) >= 4:
            mi = w[3]
            if mi < len(msgs):
                raw_msg = msgs[mi]
                if raw_msg.strip().lower() == "text":
                    continue
                speaker, line = _split_speaker_and_line(raw_msg)
                if not line:
                    continue
                lk = _norm_choice(line)
                if lk in deferred_choices:
                    for opt in deferred_choices.pop(lk):
                        emit(OP_ADD_SELECT, opt)
                    emit(OP_START_SELECT)
                    stats["choices"] += 1
                emit(OP_TEXT, speaker, pending_voice, line)
                emit(OP_HITRET, str(hitret_id))
                hitret_id += 1
                stats["lines"] += 1
                if pending_voice:
                    stats["voices"] += 1
                    pending_voice = ""
            continue

        # Choice menu (cmd=6, 0x22220006, count, str_idx_0, str_idx_1, ...)
        # System-nnn places prologue route/debug SELECT jump-tables at the very top of each SPT
        # before any real dialogue line; skip them until the scenario has actually started.
        if cmd == 6 and sub == 0x22220006 and len(w) >= 5:
            cnt = min(w[3], len(w) - 4, 8)
            opts = [clean_str(strs[w[4 + j]]) for j in range(cnt) if 0 <= w[4 + j] < len(strs)]
            opts = [o for o in opts if o]
            if stats["lines"] == 0:
                if len(opts) >= 2:
                    ck = _norm_choice(opts[0])
                    if ck and (ck not in deferred_choices or len(opts) > len(deferred_choices[ck])):
                        deferred_choices[ck] = opts
                continue
            added = 0
            for opt in opts:
                emit(OP_ADD_SELECT, opt)
                added += 1
            if added > 0:
                emit(OP_START_SELECT)
                stats["choices"] += 1
            continue

        if cmd != 7 or (sub >> 16) != 0x3333:
            continue
        sub_lo = sub & 0xFFFF

        # BGM (0x33330007, argc, track_idx)
        if sub_lo == 0x0007 and len(w) >= 5:
            idx = struct.unpack("<i", struct.pack("<I", w[4]))[0]
            if idx < 0:
                if last_bgm:
                    emit(OP_STOP_BGM, "400")
                    last_bgm = ""
            elif bgm_list and 1 <= idx <= len(bgm_list):
                bk = _resolve_bgm_key(bgm_list[idx - 1], known_bgm)
                if bk and bk != last_bgm:
                    emit(OP_BGM, bk, "450")
                    last_bgm = bk
                    stats["bgm"] += 1
            continue

        # Voice cue (0x33330008, argc, str_idx, ...)
        if sub_lo == 0x0008 and len(w) >= 5:
            si = struct.unpack("<i", struct.pack("<I", w[4]))[0]
            if 0 <= si < len(strs):
                vk = strs[si].strip().lower()
                if vk in known_voices or VOICE_RE.match(vk):
                    pending_voice = vk
            continue

        # SE cue (0x33330009, argc, se_idx, ...)
        if sub_lo == 0x0009 and len(w) >= 5:
            idx = struct.unpack("<i", struct.pack("<I", w[4]))[0]
            if se_list and 1 <= idx <= len(se_list):
                sk = se_list[idx - 1].strip().lower()
                if sk in known_se:
                    emit(OP_SE, sk, "0")
                    stats["se"] += 1
            continue

        # Clear screen / sprites (0x33330011)
        if sub_lo == 0x0011:
            emit(OP_CLEAR_CHAR, "")
            continue

        # Screen FX & transitions (0x33330013, argc, layer, mode, ...)
        if sub_lo == 0x0013 and len(w) >= 6:
            argc = w[3]
            mode = w[5]
            if argc == 6 and mode == 54 and len(w) >= 10:
                frames = max(6, min(90, w[6]))
                ms = str(frames * 16)
                cr, cg, cb = w[7] & 0xFF, w[8] & 0xFF, w[9] & 0xFF
                if cr == 0 and cg == 0 and cb == 0:
                    emit(OP_BLACKOUT, ms)
                elif cr >= 200 and cg >= 200 and cb >= 200:
                    emit(OP_FLASH, "white", ms)
                else:
                    emit(OP_FLASH, "red" if cr > cg + 40 else "white", ms)
            elif mode in (10, 11) and len(w) >= 10:
                frames = max(6, min(90, w[6]))
                ms = str(frames * 16)
                cr, cg, cb = w[7] & 0xFF, w[8] & 0xFF, w[9] & 0xFF
                if cr == 0 and cg == 0 and cb == 0:
                    emit(OP_BLACKOUT, ms)
                else:
                    emit(OP_FLASH, "red" if cr > cg + 40 else "white", ms)
            elif mode == 65 and len(w) >= 13:
                frames = max(8, min(180, w[6]))
                sx0 = max(60, min(200, w[9]))
                sx1 = max(60, min(200, w[11]))
                if sx0 != sx1:
                    emit(OP_ZOOM, str(sx0), str(sx1), str(frames * 16))
            elif mode == 27 and len(w) >= 7:
                emit(OP_TRANSITION, "mosaic", "480")
            elif mode in (55, 29) and len(w) >= 7:
                emit(OP_TRANSITION, "noise", "420")
            elif mode == 17 and len(w) >= 7:
                frames = max(12, min(90, w[6]))
                emit(OP_TRANSITION, "slide_l", str(frames * 16))
            continue

        # Load picture / BG / CG / sprite (0x33330015, layer, str_idx)
        if sub_lo == 0x0015 and len(w) >= 5:
            layer = w[3]
            si = w[4]
            if si < len(strs):
                raw_name = strs[si].strip()
                low = raw_name.lower()
                if low in known_bgs:
                    emit(OP_CLEAR_CHAR, "")
                    emit(OP_CG, low)
                    stats["bgs"] += 1
                elif low in known_cgs:
                    emit(OP_CLEAR_CHAR, "")
                    emit(OP_CG, low)
                    stats["cgs"] += 1
                elif low in char_map and re.match(r"^ta\d{2}", low):
                    # Only real standing character sprites (ta01..ta20*); skip ta_* UI/BG/FX overlays.
                    emit(OP_CHAR, char_map[low], "0", "0", str(max(1, min(4, layer))))
                    stats["chars"] += 1
            continue

    if stats["lines"] == 0:
        return None
    if next_scenario:
        emit(OP_CHANGE, next_scenario)
    return _coalesce_beat_ops(ops), st, stats
