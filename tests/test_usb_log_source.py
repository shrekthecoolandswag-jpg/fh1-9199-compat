from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[1]


class UsbLogSourceTests(unittest.TestCase):
    def test_logger_uses_synchronous_kernel_file_io(self):
        source = (ROOT / "probe" / "usb_log.c").read_text(encoding="utf-8")
        self.assertIn(r"\\Device\\Mass0\\fh1_9199_probe.log", source)
        self.assertIn("NtCreateFile(", source)
        self.assertIn("NtWriteFile(", source)
        self.assertIn("NtClose(", source)
        self.assertIn("FILE_OVERWRITE_IF", source)
        self.assertIn("FILE_OPEN_IF", source)
        self.assertIn("end_of_file.QuadPart = -1", source)
        self.assertIn("FH1UsbLogOpenAppend", source)
        self.assertIn("FILE_SYNCHRONOUS_IO_NONALERT", source)
        self.assertIn("FILE_NON_DIRECTORY_FILE", source)

    def test_probe_no_longer_uses_notifications_or_debug_output(self):
        source = (ROOT / "probe" / "retail9199_export_probe.c").read_text(
            encoding="utf-8"
        )
        self.assertNotIn("XNotifyQueueUI", source)
        self.assertNotIn("DbgPrint", source)
        self.assertNotIn("g_notify", source)
        self.assertIn("FH1UsbLogOpenAppend()", source)
        self.assertIn("FH1UsbLogWrite(text)", source)
        self.assertIn("FH1UsbLogClose()", source)


if __name__ == "__main__":
    unittest.main()
