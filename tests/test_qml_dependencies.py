# SPDX-License-Identifier: GPL-3.0-or-later
"""Every Qt QML module imported by PiOS must be a declared package dependency.

A missing module only shows up on a clean device: the application window never
opens. Development machines usually have the module installed anyway.
"""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMPORT = re.compile(r'^\s*import\s+(Qt[A-Za-z.]*)', re.MULTILINE)


def package_for(module):
    return 'qml6-module-' + module.lower().replace('.', '-')


class QmlDependencyTest(unittest.TestCase):
    maxDiff = None

    def test_imported_qt_modules_are_declared(self):
        control = (ROOT / 'packaging/debian/control').read_text(encoding='utf-8')
        declared = set(re.findall(r'qml6-module-[a-z0-9-]+', control))
        missing = {}
        for qml in sorted(ROOT.glob('src/**/*.qml')):
            for module in IMPORT.findall(qml.read_text(encoding='utf-8')):
                package = package_for(module)
                if package not in declared:
                    missing.setdefault(package, []).append(str(qml.relative_to(ROOT)))
        self.assertEqual(missing, {}, 'QML modules without a package dependency')


if __name__ == '__main__':
    unittest.main()
