"""Check that source lag is removed and timing uncertainty remains visible."""
import unittest

from test_native_soak import calibrated_sync


class SyncCalibrationTest(unittest.TestCase):
    def test_removes_source_lag_from_media_gap(self):
        # Flash bracket is [1000, 1016] ms, device onset is 1340 ms.
        result = calibrated_sync(3.0, 3.34, (10_000_000, 10_160_000, 13_400_000))
        self.assertEqual(result['source_lag_ms'], 332.0)
        self.assertEqual(result['corrected_offset_ms'], 8.0)
        self.assertLess(result['worst_case_abs_ms'], 100)

    def test_does_not_hide_recorder_lag(self):
        result = calibrated_sync(3.0, 3.44, (10_000_000, 10_160_000, 13_400_000))
        self.assertGreater(result['worst_case_abs_ms'], 100)


if __name__ == '__main__':
    unittest.main()
