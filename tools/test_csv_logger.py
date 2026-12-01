import unittest

from csv_logger import parse_measurement


class TestParseMeasurement(unittest.TestCase):

    def test_valid_measurement(self):
        result = parse_measurement("DATA,1,22.85,77.63,1004.13")
        self.assertEqual(result, (1, 22.85, 77.63, 1004.13))

    def test_invalid_messages(self):
        messages = [
            "DATA,1,22.85",
            "DATA,abc,22.85,77.63,1004.13",
            "DATA,1,abc,77.63,1004.13",
            "DATA,1,nan,77.63,1004.13",
            "DATA,1,22.85,77.63,inf",
            "ERROR,SENSOR_READ",
            "ERROR,SENSOR_INIT",
            "HELLO",
            "",
        ]

        for message in messages:
            with self.subTest(message=message):
                self.assertIsNone(parse_measurement(message))

    def test_sample_id_boundaries(self):
        for sample_id in (0, 4294967295):
            with self.subTest(sample_id=sample_id):
                result = parse_measurement(
                    f"DATA,{sample_id},22.85,77.63,1004.13"
                )
                self.assertEqual(
                    result, (sample_id, 22.85, 77.63, 1004.13)
                )

    def test_invalid_sample_id(self):
        for sample_id in (-1, 4294967296):
            with self.subTest(sample_id=sample_id):
                result = parse_measurement(
                    f"DATA,{sample_id},22.85,77.63,1004.13"
                )
                self.assertIsNone(result)


if __name__ == "__main__":
    unittest.main()