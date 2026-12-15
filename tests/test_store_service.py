#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
import importlib.machinery
import importlib.util
import json
from pathlib import Path
import subprocess
import unittest
from unittest.mock import patch


loader = importlib.machinery.SourceFileLoader(
    'store_service', str(Path(__file__).resolve().parents[1] / 'src/store/store-service')
)
spec = importlib.util.spec_from_loader(loader.name, loader)
helper = importlib.util.module_from_spec(spec)
loader.exec_module(helper)


class StoreServiceTest(unittest.TestCase):
    def test_install_binds_to_loopback_and_uses_the_official_image_and_named_volume(self):
        with (
            patch.object(helper, 'owned_container', return_value=None),
            patch.object(helper, 'podman') as podman,
            patch.object(helper, 'wait_for_service') as wait,
        ):
            helper.manage('install')
        args = podman.call_args.args
        self.assertEqual(args[0], 'run')
        self.assertEqual(args[args.index('--publish') + 1], '127.0.0.1:3001:3001')
        self.assertEqual(args[args.index('--volume') + 1], 'pios-uptime-kuma-data:/app/data')
        self.assertEqual(args[-1], 'docker.io/louislam/uptime-kuma:2')
        self.assertNotIn('--privileged', args)
        wait.assert_called_once()

    def test_retries_without_recreating_the_container_and_keeps_data_on_remove(self):
        record = {'Id': 'fixture', 'State': {'Running': False}}
        with (
            patch.object(helper, 'owned_container', return_value=record),
            patch.object(helper, 'podman') as podman,
            patch.object(helper, 'wait_for_service'),
        ):
            helper.manage('install')
            podman.assert_called_once_with('start', 'fixture')
            podman.reset_mock()
            helper.manage('remove')
            podman.assert_called_once_with('rm', '--force', 'fixture')

    def test_keeps_a_same_named_container_that_was_created_outside_store(self):
        result = subprocess.CompletedProcess(['podman'], 0)
        details = subprocess.CompletedProcess(
            ['podman'], 0, stdout=json.dumps([{'Config': {'Labels': {}}, 'Id': 'someone-else'}])
        )
        with patch.object(helper, 'podman', side_effect=[result, details]) as podman:
            with self.assertRaisesRegex(RuntimeError, 'outside the Store'):
                helper.manage('remove')
            self.assertEqual(podman.call_count, 2)


if __name__ == '__main__':
    unittest.main()
