import os
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import run_tests


class RunnerTest(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.source = Path(tmp.name) / 'test.c'

    def parse(self, source):
        self.source.write_text(source)
        return run_tests.parse_runs(self.source)

    def run_pair(self, native, wasm, directive='// CMD:'):
        run, = self.parse(directive)
        with patch('run_tests.os.path.isfile', return_value=True), patch(
            'run_tests.execute', side_effect=[(native, ''), (wasm, '')]
        ):
            return run_tests.run_test_case_execution('test', run, {}, False)[0]

    def test_matching_failures(self):
        for status in (1, 255, -11, None):
            with self.subTest(status=status):
                self.assertFalse(self.run_pair(status, status))

    def test_declared_outcomes_still_require_agreement(self):
        self.assertTrue(self.run_pair(42, 42, '// CMD: exit=42'))
        self.assertFalse(self.run_pair(0, 0, '// CMD: exit=42'))
        self.assertFalse(self.run_pair(0, 1, '// CMD: exit=0,1'))
        self.assertTrue(self.run_pair(1, 1, '// CMD: exit=0,1'))

    def test_case_directories(self):
        run, = self.parse('// CMD: setup="regular" args="regular"  # read a file')
        dirs = []

        def execute(cmd, hooks, run, env, cwd):
            self.assertEqual(cmd[-1], 'regular')
            self.assertEqual(run['setup'], ['regular'])
            self.assertEqual(os.listdir(cwd), [])
            (Path(cwd) / 'file').touch()
            dirs.append(cwd)
            return 0, ''

        with patch('run_tests.os.path.isfile', return_value=True), patch('run_tests.execute', execute):
            self.assertTrue(run_tests.run_test_case_execution('test', run, {}, False)[0])
        self.assertEqual(len(set(dirs)), 2)
        self.assertFalse(any(os.path.exists(d) for d in dirs))

    def test_duplicate_commands(self):
        with self.assertRaises(ValueError):
            self.parse('// CMD: args="1" # first\n// CMD: args="1" # second')

    def test_comments_and_binary_arguments(self):
        run, = self.parse(r"""// CMD: args="'#a\0b' ''" cleanup="'a\0b'" # don't pass this""")
        self.assertEqual(run['args'], [r'#a\0b', ''])
        self.assertEqual(run['cleanup'], [r'a\0b'])

    def test_quoted_arguments(self):
        run, = self.parse("""// CMD: args="'' 'a b'" env="K='a b=c'" """)
        self.assertEqual(run['args'], ['', 'a b'])
        self.assertEqual(run['env'], {'K': 'a b=c'})

    def test_cleanup_after_timeout(self):
        run, = self.parse('// CMD: setup="fixture"')
        timeout = run_tests.subprocess.TimeoutExpired('test', 1)
        with patch('run_tests.subprocess.run', side_effect=[timeout, None]) as process:
            status, _ = run_tests.execute(['test'], 'hooks', run, {}, None)
        self.assertIsNone(status)
        self.assertEqual(process.call_args.args[0], ['hooks', 'cleanup', 'fixture'])
