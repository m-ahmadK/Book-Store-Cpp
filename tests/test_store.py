import os
from pathlib import Path
import secrets
import subprocess
import tempfile
import unittest

BINARY = Path(__file__).resolve().parents[1] / ('store.exe' if os.name == 'nt' else 'store')


class StoreTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.root = Path(directory.name)
        self.catalog = self.root / 'BOOKSTORE.txt'
        self.original = 'Example,Author,2.5,4\n'
        self.catalog.write_text(self.original)
        self.password = secrets.token_hex(16)

    def invoke(self, data, *args):
        result = subprocess.run([BINARY, *args], cwd=self.root, input=data,
                                text=True, capture_output=True, timeout=10, check=True)
        return result.stdout + result.stderr

    def test_login(self):
        self.invoke(self.password + '\n', '--setup')
        self.assertNotIn(self.password.encode(), (self.root / '.bookstore-admin').read_bytes())
        self.assertIn('Invalid credentials', self.invoke('1\nahmad\nwrong\n3\n'))
        self.assertIn('ADMIN INVENTORY', self.invoke(f'1\nahmad\n{self.password}\n7\n3\n'))

    def test_inventory_over_100(self):
        self.catalog.write_text(''.join(f'Title{i},Author,1,2\n' for i in range(101)))
        self.assertIn('Title100\t', self.invoke('2\n1\n4\n3\n'))

    def test_malformed_inventory(self):
        self.catalog.write_text('Example,Author,bad,4\n')
        self.assertIn('Malformed', self.invoke('2\n2\n4\n3\n'))
        self.assertEqual(self.catalog.read_text(), 'Example,Author,bad,4\n')

    def test_rejected_quantities(self):
        for number in ['0', '-1', '5', '3x', '9999999999999999999999']:
            self.assertIn('Invalid purchase', self.invoke(f'2\n2\nExample\n{number}\n4\n3\n'))
            self.assertEqual(self.catalog.read_text(), self.original)

    def test_sale(self):
        self.invoke('2\n2\nExample\n2\n4\n3\n')
        self.assertEqual(self.catalog.read_text(), 'Example,Author,2.5,2\n')
        self.assertEqual((self.root/'SALES_REPORT.txt').read_text(), 'Example,2,5\n')

    def test_failed_stage(self):
        (self.root/'BOOKSTORE.txt.new').mkdir()
        self.assertIn('write failed', self.invoke('2\n2\nExample\n2\n4\n3\n'))
        self.assertEqual(self.catalog.read_text(), self.original)
        self.assertFalse((self.root/'SALES_REPORT.txt').exists())

    def test_restart_after_inventory_replace(self):
        (self.root/'.purchase-pending').touch()
        (self.root/'SALES_REPORT.txt.new').write_text('Example,1,2.5\n')
        self.invoke('3\n')
        self.invoke('3\n')
        self.assertEqual((self.root/'SALES_REPORT.txt').read_text(), 'Example,1,2.5\n')

    def test_invalid_price(self):
        self.invoke(self.password + '\n', '--setup')
        self.invoke(f'1\nahmad\n{self.password}\n2\nExample\n-1\n7\n3\n')
        self.assertEqual(self.catalog.read_text(), self.original)
