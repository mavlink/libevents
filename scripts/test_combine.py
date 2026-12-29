"""Test combining event definitions with an empty group."""

import json
from pathlib import Path
import subprocess
import sys
import tempfile


def test_group_without_events():
    """An empty group contributes no events in either input order."""
    scripts = Path(__file__).resolve().parent
    definitions = scripts.parent / 'libs' / 'test.json'
    expected = json.loads(definitions.read_text(encoding='utf-8'))

    with tempfile.TemporaryDirectory() as directory:
        empty = Path(directory) / 'empty.json'
        empty.write_text(json.dumps({
            "version": 2,
            "components": {"1": {"namespace": "test", "event_groups": {"default": {}}}}
        }), encoding='utf-8')
        for first, second in ((empty, definitions), (definitions, empty)):
            output = Path(directory) / ('combined-' + first.name)
            subprocess.run([sys.executable, scripts / 'combine.py', first, second, '-o', output],
                           check=True)
            assert json.loads(output.read_text(encoding='utf-8')) == expected


if __name__ == "__main__":
    test_group_without_events()
