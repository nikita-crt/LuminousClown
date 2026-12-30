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

    def test_split_speaker_fullwidth_and_jp_parents(self):
        sp, line = spt_compile._split_speaker_and_line("？？？\r\nGood morning!")
        self.assertEqual(sp, "???")
        self.assertEqual(line, "Good morning!")
        sp2, _ = spt_compile._split_speaker_and_line("Sadashimaの母\r\nHello.")
        self.assertEqual(sp2, "Sadashima's Mother")

    def test_resolve_bgm_prefers_main_loop(self):
        known = {"gss01_1", "gss01_2", "gss03a"}
        self.assertEqual(spt_compile._resolve_bgm_key("gss01", known), "gss01_2")
        self.assertEqual(spt_compile._resolve_bgm_key("gss03a", known), "gss03a")

    def test_compile_assign_and_if_rpn(self):
        w_assign = (10, 0x66660005, 0, 0xA0000000, 5, 0x80000132, 0x80000132, 0x80000145, 0xA000002D, 0xA000003D)
        self.assertEqual(spt_compile._compile_assign_rpn(w_assign), "132=v132,v145,-")
        w_if = (12, 0x66660002, 0x55560002, 0xA0000000, 7, 0x800002F0, 0x90000001, 0xA500003D, 0x800002F1, 0x90000001, 0xA500003D, 0xA300007C)
        self.assertEqual(spt_compile._compile_if_rpn(w_if), "rpn:v2f0,1,==,v2f1,1,==,||")

    def test_coalesce_drops_blackout_before_cg(self):
        ops = [
            (spt_compile.OP_BLACKOUT, [0]),
            (spt_compile.OP_CG, [1]),
            (spt_compile.OP_TEXT, [2, 3, 4]),
        ]
        out = spt_compile._coalesce_beat_ops(ops)
        self.assertFalse(any(o == spt_compile.OP_BLACKOUT for o, _ in out))
        self.assertTrue(any(o == spt_compile.OP_CG for o, _ in out))


if __name__ == "__main__":
    unittest.main()
