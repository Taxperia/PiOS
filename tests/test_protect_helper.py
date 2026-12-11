#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""The PiProtect root helper accepts only its fixed actions."""
import importlib.machinery
import importlib.util
import os
import tempfile
import unittest
from pathlib import Path
from unittest import mock

SOURCE = Path(__file__).resolve().parents[1] / 'src/protect/protect-helper'


def load():
    loader = importlib.machinery.SourceFileLoader('protect_helper', str(SOURCE))
    spec = importlib.util.spec_from_loader('protect_helper', loader)
    module = importlib.util.module_from_spec(spec)
    loader.exec_module(module)
    return module


class ProtectHelperTest(unittest.TestCase):
    def setUp(self):
        self.helper = load()

    def test_requires_root(self):
        with mock.patch.object(os, 'geteuid', return_value=1000, create=True):
            self.assertEqual(self.helper.main(['drop-caches']), 2)

    def test_rejects_unknown_and_path_like_actions(self):
        called = []
        actions = {name: (lambda n=name: called.append(n)) for name in self.helper.ACTIONS}
        with mock.patch.object(os, 'geteuid', return_value=0, create=True), mock.patch.dict(self.helper.ACTIONS, actions):
            for arguments in ([], ['rm'], ['/bin/sh'], ['apt-clean', '--option'], ['apt-clean;id']):
                self.assertEqual(self.helper.main(arguments), 2, arguments)
            self.assertEqual(called, [])
            self.assertEqual(self.helper.main(['apt-clean', 'apt-clean', 'drop-caches']), 0)
            self.assertEqual(called, ['apt-clean', 'drop-caches'])

    def test_old_logs_keeps_current_logs_journal_and_symlink_targets(self):
        with tempfile.TemporaryDirectory() as directory, tempfile.TemporaryDirectory() as outside:
            root = Path(directory)
            (root / 'journal').mkdir(); (root / 'journal/system.journal.1').write_text('j')
            (root / 'apt').mkdir(); (root / 'apt/history.log.1.gz').write_text('o')
            (root / 'syslog').write_text('c'); (root / 'syslog.1').write_text('o')
            target = Path(outside, 'secret.1'); target.write_text('s')
            (root / 'link.1').symlink_to(target)
            real_path = self.helper.Path
            with mock.patch.object(self.helper, 'Path', side_effect=lambda *a: real_path(directory) if a == ('/var/log',) else real_path(*a)):
                self.helper.old_logs()
            self.assertTrue((root / 'syslog').exists())
            self.assertFalse((root / 'syslog.1').exists())
            self.assertFalse((root / 'apt/history.log.1.gz').exists())
            self.assertTrue((root / 'journal/system.journal.1').exists())
            self.assertTrue(target.exists())


if __name__ == '__main__':
    unittest.main()
