#!/usr/bin/env python3
"""Build a native English override tree for the TH08 H700 port.

The port reads archive resources through FileSystem::OpenFile and embedded
ANM textures through AnmManager::LoadTextureData.  When an `english/`
directory is present, files in it override the corresponding resources from
the user's th08.dat without modifying the archive.  This tool converts the
THPatch `lang_en` TH08 translation (the data thcrap applies at runtime) into
that override tree:

1. extracts the Japanese msg*.dat / end*.end / musiccmt.txt files from the
   user's own th08.dat (PBGZ + entry decryption) and applies the lang_en
   .jdiff message and ending patches;
2. writes English Music Room comments, spell-card names/owners/comments and
   the UI/help table used by the port;
3. copies the translated image overrides under their runtime texture names.

The generated tree is git-ignored and is not part of the source archive.
Release packages that ship a pre-generated copy include the THPatch lang_en
CC BY-SA 4.0 attribution/licence notices (see ENGLISH.md / licenses/).
"""

import argparse
import json
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from th08_pbgz import Archive  # noqa: E402

MSG_TAG_RE = re.compile(r"<[^>]*>")


def load_jsonish(path: Path):
    text = path.read_text(encoding="utf-8-sig")
    # THPatch JSON-ish files may contain comments and trailing commas.
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    text = re.sub(r"(?m)//.*$", "", text)
    text = re.sub(r",(\s*[}\]])", r"\1", text)
    return json.loads(text)


def _tag_text(match):
    inner = match.group(0)[1:-1]
    if "$" not in inner:
        return ""
    tail = inner.rsplit("$", 1)[1]
    # Ending color tags look like <c$Reimu:$12345678>; the text follows the tag.
    if re.fullmatch(r"[0-9a-fA-F]{8}\"?", tail):
        return ""
    return tail


def clean_text(text: str) -> str:
    # Translator notes (\x14NOTE: ...) are a thcrap/vpatch display feature; the
    # native port has no tlnote renderer, so keep only the translated line.
    text = text.split("\x14", 1)[0]
    text = MSG_TAG_RE.sub(_tag_text, text)
    text = text.replace("\r", " ").replace("\n", " ")
    text = text.replace("\xa0", " ")
    # TH08's English table is drawn inside narrow fixed-width slots; normalise
    # ideographic spaces to ordinary spaces to keep measurements predictable.
    text = text.replace("\u3000", " ")
    return text.strip(" \t")


def clean_plain(text: str) -> str:
    """English UI value without trimming meaningful format padding at the end."""
    text = clean_text(text)
    return text


def utf8_cap(text: str, limit: int) -> bytes:
    data = text.encode("utf-8")
    if len(data) <= limit:
        return data
    out = []
    total = 0
    for ch in text:
        b = ch.encode("utf-8")
        if total + len(b) > limit:
            break
        out.append(ch)
        total += len(b)
    return "".join(out).encode("utf-8")


# ---------------------------------------------------------------------------
# TH08 msg*.dat patcher (thcrap MSG_TH08 format, simple XOR 0x77 for text)
# ---------------------------------------------------------------------------

class MsgCmd:
    __slots__ = ("time", "type", "data", "pos")

    def __init__(self, time, type_, data, pos=None):
        self.time = time
        self.type = type_
        self.data = bytearray(data)
        self.pos = pos

    @property
    def length(self):
        return len(self.data)


def _xor77(data: bytes) -> bytes:
    return bytes(b ^ 0x77 for b in data)


# opcode -> (command kind, key type suffix)
MSG08_OPS = {
    3: ("hard", None),
    8: ("hard", "h1"),
    4: ("end", None),
    15: ("end", None),
    16: ("auto", None),
    19: ("auto", None),
    20: ("auto", None),
}


def patch_msg08(data: bytes, diff: dict) -> bytes:
    """Apply a THPatch msg08 .jdiff to a decrypted msg*.dat file.

    Mirrors thcrap_tsa/src/th06_msg.cpp's patch_msg()/process_op() state
    machine, including the extra-line insertion and hard-line key reset rules.
    """
    if len(data) < 4:
        raise ValueError("msg file too short")
    count = struct.unpack_from("<I", data, 0)[0]
    header_len = 4 + 4 * count
    if header_len > len(data):
        raise ValueError("msg header out of range")
    offsets_in = list(struct.unpack_from(f"<{count}I", data, 4))

    commands = []
    pos = header_len
    while pos + 4 <= len(data):
        time, typ, length = struct.unpack_from("<HBB", data, pos)
        if pos + 4 + length > len(data):
            raise ValueError(f"truncated msg command at {pos}")
        commands.append(MsgCmd(time, typ, data[pos + 4:pos + 4 + length], pos))
        pos += 4 + length

    output = []
    entry_index = {}  # entry number -> output command index
    state = {
        "entry": -1,
        "diff_entry": None,
        "diff_lines": None,
        "time": 0,
        "ind": 0,
        "cur_line": 0,
        "last_line_op": None,  # (kind, type suffix)
        "last_line_cmd": None,
        "box_time": None,
        "entry_new": True,
    }

    def diff_line_cur(extra_len: int):
        if not isinstance(state["diff_lines"], list):
            return None
        idx = state["cur_line"]
        if idx < 0 or idx >= len(state["diff_lines"]):
            return None
        line = state["diff_lines"][idx]
        if not isinstance(line, str):
            return None
        # thcrap validates TSA ruby syntax here; these patches contain plain
        # lines.  Trim to the byte budget of the command payload, preserving
        # whole UTF-8 codepoints.
        line = clean_text(line)
        return utf8_cap(line, 0xFF - 1 - extra_len)

    def replace_line(cmd: MsgCmd, kind: str, encoded_text: bytes):
        encrypted = _xor77(encoded_text + b"\0")
        if kind == "hard":
            prefix = bytearray(cmd.data[:4])
            if len(prefix) < 4:
                prefix.extend(b"\0" * (4 - len(prefix)))
            prefix[2:4] = struct.pack("<H", state["cur_line"] & 0xFFFF)
            cmd.data = prefix + encrypted
        else:
            cmd.data = bytearray(encrypted)

    def replace_next_diff_line(cmd: MsgCmd, cur_op, replacer_kind: str, extra_len: int, cur_type):
        nonlocal_state = state
        if cur_op and not isinstance(nonlocal_state["diff_lines"], list):
            nonlocal_state["ind"] += 1
            if cur_type:
                key = f"{nonlocal_state['time']}_{cur_type}_{nonlocal_state['ind']}"
            else:
                key = f"{nonlocal_state['time']}_{nonlocal_state['ind']}"
            entry = nonlocal_state["diff_entry"]
            value = entry.get(key) if isinstance(entry, dict) else None
            if isinstance(value, dict):
                value = value.get("lines")
            nonlocal_state["diff_lines"] = value if isinstance(value, list) else None
            nonlocal_state["box_time"] = nonlocal_state["time"]

        if isinstance(nonlocal_state["diff_lines"], list):
            text = diff_line_cur(extra_len)
            if text is not None:
                replace_line(cmd, replacer_kind, text)
                nonlocal_state["last_line_op"] = (cur_op, cur_type)
                nonlocal_state["last_line_cmd"] = cmd
                nonlocal_state["cur_line"] += 1
                return True
            nonlocal_state["cur_line"] += 1
            return False
        return True

    def box_end():
        if state["last_line_op"] is None:
            return
        while isinstance(state["diff_lines"], list) and state["cur_line"] < len(state["diff_lines"]):
            hard = state["last_line_op"][0] == "hard"
            kind = "hard" if hard else "auto"
            extra = 4 if hard else 0
            text = diff_line_cur(extra)
            if text is not None:
                last_cmd = state["last_line_cmd"]
                new_cmd = MsgCmd(last_cmd.time, last_cmd.type,
                                 bytearray(last_cmd.data[:4]) if hard else bytearray())
                # REP_HARD_LINE/REP_AUTO_LINE both set length to text+extra+1;
                # replace_line reconstructs the full payload from prefix/text.
                if not hard:
                    new_cmd.type = last_cmd.type
                # In thcrap the new command copies the header from
                # last_line_cmd, including its time/type bytes.
                new_cmd.time = last_cmd.time
                new_cmd.type = last_cmd.type
                replace_line(new_cmd, kind, text)
                # Insert immediately after the last line command.  At the
                # time box_end runs this is the tail of output, matching
                # thcrap's memmove insertion.
                insert_at = len(output)
                for i in range(len(output) - 1, -1, -1):
                    if output[i] is last_cmd:
                        insert_at = i + 1
                        break
                output.insert(insert_at, new_cmd)
                state["last_line_cmd"] = new_cmd
            state["cur_line"] += 1
        state["cur_line"] = 0
        state["diff_lines"] = None
        state["box_time"] = None

    def op_auto_end():
        if state["last_line_op"] is None or state["last_line_op"][0] == "auto":
            box_end()
        return True

    def process_op(cur_op, cur_type, kind):
        if kind == "auto":
            if state["last_line_op"] is not None and state["last_line_op"][0] == "hard":
                box_end()
            elif (isinstance(state["diff_lines"], list)
                  and state["box_time"] is not None
                  and state["box_time"] != state["time"]):
                # Some TH08 exchanges end a speaker turn without opcode 4
                # (for example msg5a time 133 -> 193).  The script has already
                # moved to a new time/box; close the old auto-line group so
                # the new time starts its own key lookup.
                box_end()
            return replace_next_diff_line(cur_cmd, cur_op, "auto", 0, cur_type)
        if kind == "hard":
            linenum = struct.unpack_from("<H", cur_cmd.data, 2)[0] if len(cur_cmd.data) >= 4 else 0
            if linenum == 0:
                box_end()
                if state["last_line_op"] is not None:
                    last_type = state["last_line_op"][1]
                    if ((last_type is None and last_type != cur_type)
                            or (last_type is not None and cur_type is None)
                            or (last_type is not None and cur_type is not None and last_type == cur_type)):
                        state["ind"] = -1
            state["cur_line"] = linenum
            return replace_next_diff_line(cur_cmd, cur_op, "hard", 4, cur_type)
        if kind == "end":
            return op_auto_end()
        return True

    for cmd in commands:
        if cmd.time == 0 and cmd.type == 0:
            state["entry_new"] = True
            box_end()

        if state["entry_new"] and cmd.type != 0:
            for i in range(count):
                if cmd.pos == offsets_in[i]:
                    state["entry"] = i
                    state["diff_entry"] = diff.get(str(i)) if isinstance(diff, dict) else None
                    entry_index[i] = len(output)
                    break
            state["entry_new"] = False
            state["time"] = -1

        if cmd.time != state["time"]:
            state["time"] = cmd.time
            state["ind"] = -1

        cur_cmd = MsgCmd(cmd.time, cmd.type, cmd.data)
        op_info = MSG08_OPS.get(cmd.type)
        advance = True
        if op_info is not None and isinstance(state["diff_entry"], dict):
            cur_op, cur_type = op_info
            advance = process_op(cur_op, cur_type, cur_op)
        if advance:
            output.append(cur_cmd)

    # Recompute entry offsets from the final command sequence.
    offsets_out = list(offsets_in)
    cursor_positions = []
    cursor = header_len
    for out_cmd in output:
        cursor_positions.append(cursor)
        cursor += 4 + len(out_cmd.data)
    for entry, out_idx in entry_index.items():
        offsets_out[entry] = cursor_positions[out_idx] if out_idx < len(cursor_positions) else cursor

    result = bytearray()
    result += struct.pack("<I", count)
    result += struct.pack(f"<{count}I", *offsets_out)
    for out_cmd in output:
        if len(out_cmd.data) > 255:
            raise ValueError("msg command body exceeds 255 bytes")
        result += struct.pack("<HBB", out_cmd.time, out_cmd.type, len(out_cmd.data))
        result += out_cmd.data
    return bytes(result)


# ---------------------------------------------------------------------------
# Endings (TH06-style end*.end text scripts)
# ---------------------------------------------------------------------------

def _is_at_sign(data: bytes, pos: int, begin: int = 0) -> bool:
    if pos >= len(data) or data[pos] != ord("@"):
        return False
    if pos > begin:
        return (data[pos - 1] & 0x80) == 0
    return True


def patch_end(data: bytes, diff: dict) -> bytes:
    out = bytearray()
    pos = 0
    lc = 0
    begin = 0
    n = len(data)

    while pos < n:
        if not _is_at_sign(data, pos, begin):
            patched = diff.get(str(lc)) if isinstance(diff, dict) else None
            lines = patched.get("lines") if isinstance(patched, dict) else None
            if not isinstance(lines, list):
                nul = data.find(b"\0", pos)
                if nul < 0:
                    out += data[pos:]
                    break
                line = data[pos:nul]
                out += line + b"\0"
                pos = nul + 1
                if pos < n and data[pos] == ord("\n"):
                    out += b"\n"
                    pos += 1
                elif pos < n and data[pos] == ord("\r"):
                    out += b"\r"
                    pos += 1
                    if pos < n and data[pos] == ord("\n"):
                        out += b"\n"
                        pos += 1
                lc += 1
                continue

            for line in lines:
                if isinstance(line, str):
                    out += utf8_cap(clean_text(line), 500) + b"\0\n"

            # Skip the original text block up to the next control line '@'
            # (excluding '@' bytes that are trail bytes of Shift_JIS).
            while pos < n:
                if _is_at_sign(data, pos, begin):
                    break
                if data[pos] == ord("\n"):
                    lc += 1
                pos += 1
            continue

        nl = data.find(b"\n", pos)
        if nl < 0:
            out += data[pos:]
            pos = n
        else:
            out += data[pos:nl + 1]
            pos = nl + 1
        lc += 1

    return bytes(out)


# ---------------------------------------------------------------------------
# Music Room comments and tables
# ---------------------------------------------------------------------------

def wrap_text(text: str, limit: int):
    text = " ".join(clean_text(text).split())
    if not text:
        return []
    if len(text.encode("utf-8")) <= limit:
        return [text]
    words = text.split(" ")
    lines = []
    cur = ""
    for word in words:
        candidate = word if not cur else cur + " " + word
        if len(candidate.encode("utf-8")) <= limit:
            cur = candidate
        else:
            if cur:
                lines.append(cur)
                cur = ""
            if len(word.encode("utf-8")) <= limit:
                cur = word
            else:
                piece = ""
                for ch in word:
                    if len((piece + ch).encode("utf-8")) > limit:
                        lines.append(piece)
                        piece = ""
                    piece += ch
                cur = piece
    if cur:
        lines.append(cur)
    return lines


def build_musiccmt(archive: Archive, patch_root: Path, themes: dict) -> bytes:
    original = archive.read("musiccmt.txt").decode("cp932", errors="replace")
    original = original.replace("\r\n", "\n").replace("\r", "\n")
    lines = original.split("\n")
    header_lines = []
    i = 0
    while i < len(lines) and not lines[i].startswith("@"):
        header_lines.append(lines[i])
        i += 1
    blocks = []
    while i < len(lines):
        if not lines[i].startswith("@"):
            i += 1
            continue
        path_line = lines[i][1:].strip()
        i += 1
        raw = []
        while i < len(lines) and not lines[i].startswith("@"):
            raw.append(lines[i])
            i += 1
        blocks.append((path_line, raw))

    musiccmt = load_jsonish(patch_root / "th08" / "musiccmt.js")
    out_lines = [header_lines[0] if header_lines else "Touhou 8 Music Room"]
    out_lines.append("")
    for idx, (path_line, raw) in enumerate(blocks, start=1):
        key = str(idx)
        arr = musiccmt.get(key, [])
        theme_key = f"th08_{idx:02d}"
        title = clean_text(themes.get(theme_key, ""))
        if not title:
            nonempty = [x.strip() for x in raw if x.strip()]
            title = nonempty[0] if nonempty else f"Track {idx}"
        out_lines.append("@" + path_line)
        out_lines.append("")
        out_lines.append(title)
        out_lines.append("")
        comments = arr[1:] if isinstance(arr, list) and arr and arr[0] == "@" else (arr if isinstance(arr, list) else [])
        text = " ".join(clean_text(str(c)) for c in comments if str(c).strip())
        wrapped = wrap_text(text, 64)
        if len(wrapped) > 7:
            # Should not happen with the current snapshot; keep the first
            # seven lines and mark the truncation rather than overflowing
            # TrackDescriptor's 7 display slots.
            wrapped = wrapped[:7]
            wrapped[-1] = wrapped[-1][:61].rstrip() + "..."
        for line in wrapped:
            out_lines.append(line)
            out_lines.append("")
        out_lines.append("")
    return "\n".join(out_lines).encode("utf-8")


def build_spells(patch_root: Path) -> bytes:
    spells = load_jsonish(patch_root / "th08" / "spells.js")
    out = []
    for key, value in sorted(spells.items(), key=lambda kv: int(kv[0])):
        if not isinstance(value, str):
            continue
        out.append(f"{int(key)}\t{clean_text(value)}".encode("utf-8"))
    return b"\n".join(out) + b"\n"


def build_spellcomments(patch_root: Path) -> bytes:
    comments = load_jsonish(patch_root / "th08" / "spellcomments.js")
    out = []
    for key, value in sorted(comments.items(), key=lambda kv: int(kv[0])):
        if not isinstance(value, dict):
            continue
        owner = clean_text(value.get("owner", "")) if isinstance(value.get("owner"), str) else ""
        lines = value.get("comment_1", [])
        if not isinstance(lines, list):
            lines = []
        text_lines = [clean_text(x) if isinstance(x, str) else "" for x in lines]
        line1 = text_lines[0] if len(text_lines) > 0 else ""
        line2 = text_lines[1] if len(text_lines) > 1 else ""
        # Keep TSV fields single-line.
        fields = [owner, line1, line2]
        fields = [re.sub(r"[\t\r\n]+", " ", f) for f in fields]
        out.append((f"{int(key)}\t" + "\t".join(fields)).encode("utf-8"))
    return b"\n".join(out) + b"\n"


MENU_KEYS = [
    "th07 Menu Start",
    "th07 Menu Extra Start",
    "th08 Menu Spell Practice",
    "th07 Menu Practice Start",
    "th07 Menu Replay",
    "th07 Menu Result",
    "th07 Menu Music Room",
    "th07 Menu Option",
    "th07 Menu Quit",
]
OPTION_KEYS = [
    "th07 Option Player",
    "th07 Option Graphic",
    "th07 Option BGM",
    "th08 Option BGM Volume",
    "th08 Option SE Volume",
    "th07 Option Window Mode",
    "th07 Option Slow Mode",
    "th07 Option Reset",
    "th07 Option Key Config",
    "th07 Option Quit",
]
KEYCONFIG_KEYS = [
    "th07 Key Shot",
    "th07 Key Bomb",
    "th07 Key Slow",
    "th07 Key Skip",
    "th07 Key Pause",
    "th07 Key Up",
    "th07 Key Down",
    "th07 Key Left",
    "th07 Key Right",
    "th07 Key ShotSlow",
    "th07 Key Reset",
    "th07 Key Quit",
]
CHAR_KEYS = [
    "th08 Stats Reimu & Yukari",
    "th08 Stats Marisa & Alice",
    "th08 Stats Sakuya & Remilia",
    "th08 Stats Youmu & Yuyuko",
    "th08 Stats Reimu",
    "th08 Stats Yukari",
    "th08 Stats Marisa",
    "th08 Stats Alice",
    "th08 Stats Sakuya",
    "th08 Stats Remilia",
    "th08 Stats Youmu",
    "th08 Stats Yuyuko",
    "th08 Stats Total (All Characters)",
]
DIFFICULTY_KEYS = [
    "th08 Spell Practice Easy Mode",
    "th08 Spell Practice Normal Mode",
    "th08 Spell Practice Hard Mode",
    "th08 Spell Practice Lunatic Mode",
    "th08 Spell Practice Extra Mode",
    "th08 Spell Practice Last Word",
]
BOMB_KEYS = [
    ("bomb.reimu", "th08 Bomb Reimu"),
    ("bomb.reimu_last", "th08 Bomb Reimu Last"),
    ("bomb.yukari", "th08 Bomb Yukari"),
    ("bomb.yukari_last", "th08 Bomb Yukari Last"),
    ("bomb.dissolve", "th08 Spell Dissolve"),
    ("bomb.alice", "th08 Bomb Alice"),
    ("bomb.alice_last", "th08 Bomb Alice Last"),
    ("bomb.marisa", "th06 Bomb Marisa B"),
    ("bomb.marisa_last", "th08 Bomb Marisa Last"),
    ("bomb.remilia", "th08 Bomb Remilia"),
    ("bomb.remilia_last", "th08 Bomb Remilia Last"),
    ("bomb.sakuya", "th07 Bomb Sakuya A focused"),
    ("bomb.sakuya_last", "th08 Bomb Sakuya Last"),
    ("bomb.youmu", "th08 Bomb Youmu"),
    ("bomb.youmu_last", "th08 Bomb Youmu Last"),
    ("bomb.yuyuko", "th08 Bomb Yuyuko"),
    ("bomb.yuyuko_last", "th08 Bomb Yuyuko Last"),
    ("bomb.resurrection", "th08 Spell Resurrection"),
]

# For Last Word unlock conditions, THPatch stores shared line-2 keys under a
# combined identifier.  Map the per-card number to the shared suffix.
LW_LINE2_KEY_SUFFIX = {
    205: "205",
    206: "206 207 209",
    207: "206 207 209",
    208: "208 211 217 220",
    209: "206 207 209",
    210: None,
    211: "208 211 217 220",
    212: "212",
    213: "213 214 222",
    214: "213 214 222",
    215: "215",
    216: "216",
    217: "208 211 217 220",
    218: None,
    219: None,
    220: "208 211 217 220",
    221: "221",
    222: "213 214 222",
}


def build_ui(patch_root: Path) -> bytes:
    sdefs = load_jsonish(patch_root / "stringdefs.js")

    def get(key, default=None):
        value = sdefs.get(key, default)
        if isinstance(value, str):
            return clean_plain(value)
        return default

    entries = []
    def add(key, value):
        if value is None:
            raise KeyError(f"missing translation for {key}")
        entries.append((key, value))

    for i, key in enumerate(MENU_KEYS):
        add(f"help.menu.{i}", get(key))
    for i, key in enumerate(OPTION_KEYS):
        add(f"help.options.{i}", get(key))
    for i, key in enumerate(KEYCONFIG_KEYS):
        add(f"help.keyconfig.{i}", get(key))
    for i, key in enumerate(CHAR_KEYS):
        add(f"char.{i}", get(key))
    for i, key in enumerate(DIFFICULTY_KEYS):
        add(f"spelldifficulty.{i}", get(key))

    add("result.total_time", get("th08 Stats Time Since Startup"))
    add("result.total_playtime", get("th08 Stats Total Playtime"))
    # The English lang_en entry for the play-count header only says "Play
    # Count"; keep the difficulty column labels from the original line so the
    # numeric columns remain readable.
    add("result.play_header", "Play Count       Easy    Norm    Hard    Luna   Extra   Total")
    add("result.clear_count", get("th08 Stats Clear Count"))
    add("result.continue_count", get("th08 Stats Continue"))
    add("result.practice_count", get("th08 Stats Practice"))
    add("result.spell_name", "%3d/%3d (Change Characters: Up/Down)")
    add("result.spell_unknown", "?????")

    add("spellpractice.stage_info", get("th08 Spell Practice Description"))
    add("spellpractice.capture_percentage", get("th08 Spell Practice Percentages"))
    add("spellpractice.card_info", get("th08 Spell Practice List Description"))
    add("spellpractice.card_available", "Challengers Wanted!")
    add("spellpractice.card_not_unlocked", "????????")
    add("spellpractice.capture_all_format", get("th08 Spell Practice Highscore Title"))
    add("spellpractice.owner_format", get("th08 Spell Practice Owner/Difficulty Line"))
    add("spellpractice.comment_title", get("th08 Spell Practice Comment"))
    add("spellpractice.last_suffix", get("th08 Spell Practice Last Spell"))
    add("spellpractice.number_name", "No.%s  %s")
    add("spellpractice.owner_unknown", "--------")
    add("spellpractice.comment_hidden", "---------")

    for keynum in range(205, 223):
        idx = keynum - 205
        add(f"lwcond1.{idx}", get(f"th08 Spell Condition Line 1 {keynum}"))
        suffix = LW_LINE2_KEY_SUFFIX[keynum]
        if suffix is None:
            add(f"lwcond2.{idx}", "")
        else:
            add(f"lwcond2.{idx}", get(f"th08 Spell Condition Line 2 {suffix}"))

    add("music.not_unlocked", "????????")
    for i in range(7):
        value = get(f"th08 Music Room spoiler {i + 1}")
        add(f"music.warn.{i}", value if value is not None else "")

    for key, source in BOMB_KEYS:
        add(key, get(source))

    out = []
    for key, value in entries:
        value = re.sub(r"[\r\n]+", " ", value)
        if "=" in key:
            raise ValueError(f"invalid UI key {key!r}")
        out.append(f"{key}={value}".encode("utf-8"))
    return b"\n".join(out) + b"\n"


def extract_archive_entries(game_dir: Path):
    dat = None
    for candidate in sorted(game_dir.glob("*.dat")):
        if candidate.name.lower() == "th08.dat":
            dat = candidate
            break
    if dat is None:
        raise FileNotFoundError(f"th08.dat not found in {game_dir}")
    return Archive(dat)


def copy_images(patch_root: Path, out_dir: Path):
    lang = patch_root / "th08"
    count = 0
    src_data = lang / "data"
    for src in sorted(src_data.rglob("*")):
        if not src.is_file() or src.suffix.lower() not in (".png", ".jpg", ".jpeg"):
            continue
        rel = src.relative_to(lang).as_posix()
        # THPatch's version-qualified title texture overrides the base
        # texture name used by the native loader.
        rel = rel.replace("data/title/title02.v1.00d.png", "data/title/title02.png")
        dst = out_dir / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(src.read_bytes())
        count += 1

    # Standalone archive images (info00.jpg..info02.jpg) are requested by the
    # game using their bare archive names.
    for name in ("info00.jpg", "info01.jpg", "info02.jpg"):
        src = lang / name
        if src.is_file():
            dst = out_dir / name
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_bytes(src.read_bytes())
            count += 1
    return count


def build(game_dir: Path, patch_root: Path, out_dir: Path, no_images: bool = False):
    lang = patch_root / "th08"
    if not (lang / "spells.js").is_file():
        raise FileNotFoundError(f"not a THPatch lang_en patch root: {patch_root}")
    archive = extract_archive_entries(game_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    # 1. Messages.
    msg_count = 0
    for diff_path in sorted(lang.glob("msg*.dat.jdiff")):
        name = diff_path.name[:-len(".jdiff")]
        source = archive.read(name)
        diff = load_jsonish(diff_path)
        patched = patch_msg08(source, diff)
        (out_dir / name).write_bytes(patched)
        print(f"  msg: {name} {len(source)} -> {len(patched)} bytes")
        msg_count += 1

    # 2. Endings.
    end_count = 0
    for diff_path in sorted(lang.glob("end*.end.jdiff")):
        name = diff_path.name[:-len(".jdiff")]
        source = archive.read(name)
        diff = load_jsonish(diff_path)
        patched = patch_end(source, diff)
        (out_dir / name).write_bytes(patched)
        print(f"  end: {name} {len(source)} -> {len(patched)} bytes")
        end_count += 1

    # 3. Music Room comments.
    themes = load_jsonish(patch_root / "themes.js")
    musiccmt = build_musiccmt(archive, patch_root, themes)
    music_path = out_dir / "sprt" / "musiccmt.txt"
    music_path.parent.mkdir(parents=True, exist_ok=True)
    music_path.write_bytes(musiccmt)
    print(f"  musiccmt: sprt/musiccmt.txt ({len(musiccmt)} bytes)")

    # 4. Spell names, comments/owners and UI strings.
    spells = build_spells(patch_root)
    (out_dir / "spells.dat").write_bytes(spells)
    (out_dir / "spellcomments.dat").write_bytes(build_spellcomments(patch_root))
    (out_dir / "ui.dat").write_bytes(build_ui(patch_root))
    print(f"  tables: spells.dat ({spells.count(chr(10).encode())} entries), spellcomments.dat, ui.dat")

    # 5. Images.
    image_count = 0
    if not no_images:
        image_count = copy_images(patch_root, out_dir)
        print(f"  images: {image_count} copied")
    print(f"English override tree written to {out_dir} ({msg_count} msg, {end_count} end, {image_count} images)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game-dir", default=".", help="directory containing th08.dat")
    parser.add_argument(
        "--patch-dir",
        default="thcrap/repos/thpatch/lang_en",
        help="THPatch lang_en directory (contains th08/, stringdefs.js and themes.js)",
    )
    parser.add_argument("--out", default=None, help="output directory (default: <game-dir>/english)")
    parser.add_argument("--no-images", action="store_true", help="skip image overrides")
    args = parser.parse_args()
    game_dir = Path(args.game_dir).resolve()
    patch_root = Path(args.patch_dir).resolve()
    out_dir = Path(args.out).resolve() if args.out else game_dir / "english"
    build(game_dir, patch_root, out_dir, args.no_images)


if __name__ == "__main__":
    main()
