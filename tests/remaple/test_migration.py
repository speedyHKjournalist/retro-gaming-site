"""The journal transfer never edits a base image or replaces a prior backup."""
import importlib.util
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

spec = importlib.util.spec_from_file_location('migration', Path(__file__).resolve().parents[2] / 'remaple/migrate.py')
migration = importlib.util.module_from_spec(spec)
spec.loader.exec_module(migration)


class Migration(unittest.TestCase):
    def test_round_trip_and_rollback(self):
        with TemporaryDirectory() as folder:
            base, modified, save, copy = [Path(folder) / name for name in ('base','modified','save','copy')]
            base.write_bytes(bytes(15360))
            modified.write_bytes(b'A' * 512 + bytes(14336) + b'B' * 512)
            migration.save_diff(base, modified, save)
            copy.write_bytes(base.read_bytes())
            migration.apply_save(copy, save)
            self.assertEqual(copy.read_bytes(), modified.read_bytes())
            with self.assertRaisesRegex(ValueError, 'Wrong base'):
                migration.apply_save(copy, save)
            with self.assertRaises(FileExistsError):
                migration.save_diff(base, modified, save)
            copy.write_bytes(base.read_bytes())
            save.write_bytes(save.read_bytes()[:-1])
            with self.assertRaisesRegex(ValueError, 'checksum'):
                migration.apply_save(copy, save)
            self.assertEqual(base.read_bytes(), bytes(15360))


if __name__ == '__main__':
    unittest.main()
