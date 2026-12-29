import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools"))
import spt_compile


class TestSptCompile(unittest.TestCase):
    def test_decode_spt_inverts_bytes(self):
        plain = b"SPTHEADER0"
        enc = bytes(b ^ 0xFF for b in plain)
        self.assertEqual(spt_compile.decode_spt(enc), plain)

    def test_ascii_stem_char_prefix_is_stable_and_safe(self):
        a = spt_compile.ascii_stem("ta0101a笑顔", is_char=True)
        b = spt_compile.ascii_stem("ta0101aあわて", is_char=True)
        self.assertEqual(a[:4], b[:4])
        self.assertNotEqual(a[0], "c")
        self.assertNotEqual(a, b)

    def test_encode_lrvn_roundtrip(self):
        st = spt_compile.StrTab()
        ops = [(spt_compile.OP_TEXT, [st.intern(""), st.intern(""), st.intern("Hello")])]
        blob = spt_compile.encode_lrvn(ops, st)
        magic, ver, nops, _stsz = struct.unpack_from("<4sIII", blob, 0)
        self.assertEqual(magic, b"LRVN")
        self.assertEqual(ver, 1)
        self.assertEqual(nops, 1)


if __name__ == "__main__":
    unittest.main()
