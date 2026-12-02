#
# Copyright (c) 2022 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

'''
Implementation of a detector based on an external tool - scancode-toolkit.
For more details see: https://scancode-toolkit.readthedocs.io/en/stable/
'''

import concurrent.futures
import importlib.util
import json
import os
import re
import shutil
from itertools import chain
from pathlib import Path
from tempfile import TemporaryDirectory

from args import args
from common import SbomException, command_execute
from data_structure import Data, FileInfo, License
from license_utils import is_spdx_license
from west import log

SCANCODE_DEFAULT_PARALLEL_WORKERS = 4
SCANCODE_BATCH_SIZE = 500


def _scancode_env() -> dict:
    '''Environment for the scancode subprocesses.'''
    env = dict(os.environ)
    # Scancode typecode dependency needs libmagic. On architectures where the
    # typecode-libmagic is not available the requirements file installs
    # pylibmagic instead which typecode cannot discover on its own.
    # The library and its compiled magic database only work as a matching pair, so inject
    # both or neither.
    if 'TYPECODE_LIBMAGIC_PATH' not in env and 'TYPECODE_LIBMAGIC_DB_PATH' not in env:
        spec = importlib.util.find_spec('pylibmagic')
        if spec is not None and spec.origin is not None:
            pylibmagic_dir = Path(spec.origin).parent
            db = pylibmagic_dir / 'magic.mgc'
            for lib_name in ('libmagic.dylib', 'libmagic.so'):
                lib = pylibmagic_dir / lib_name
                if lib.is_file() and db.is_file():
                    env['TYPECODE_LIBMAGIC_PATH'] = str(lib)
                    env['TYPECODE_LIBMAGIC_DB_PATH'] = str(db)
                    break
    # When libmagic comes from a fallback location (like Homebrew) typecode warns about it
    # on stderr for every scancode invocation. The warning is harmless for license detection
    # so silence that one.
    ignore = 'ignore:System libmagic found:UserWarning:typecode.magic2'
    existing = env.get('PYTHONWARNINGS')
    env['PYTHONWARNINGS'] = f'{existing},{ignore}' if existing else ignore
    return env


SCANCODE_ENV = _scancode_env()


def check_scancode():
    '''Checks if "scancode --version" works correctly. If not, raises exception with information
    for user.'''
    if shutil.which(args.scancode) is None:
        raise SbomException(f'Cannot find scancode executable "{args.scancode}".\n'
            'Install the SBOM requirements with:\n'
            '  pip3 install -r scripts/requirements-west-ncs-sbom.txt\n'
            'Use --force-reinstall --no-cache-dir options if it still fails\n'
            'Pass "--scancode=/path/to/scancode" if the scancode executable is '
            'not available on PATH.')
    try:
        command_execute(args.scancode, '--version', allow_stderr=True, env=SCANCODE_ENV)
    except Exception as ex:
        raise SbomException(f'Cannot execute scancode command "{args.scancode}".\n'
            f'Make sure that you have scancode-toolkit installed.\n'
            f'Pass "--scancode=/path/to/scancode" if the scancode executable is '
            f'not available on PATH.') from ex


def get_scancode_workers() -> int:
    '''Returns number of parallel scancode invocations.'''
    if args.processes > 0:
        return args.processes
    cpu_count = os.cpu_count()
    if cpu_count is None or cpu_count < 1:
        return 1
    # dont know why but using maximum cores makes the system or sbom tool unstable
    return min(cpu_count, SCANCODE_DEFAULT_PARALLEL_WORKERS)


def run_scancode(files: 'tuple[FileInfo, ...]') -> 'list[dict|None]':
    '''Scan batch of files with one scancode process. Return a result for each file, None on failure.'''
    results = [None] * len(files)
    with TemporaryDirectory() as temp_dir:
        input_dir = Path(temp_dir, 'input')
        output_path = Path(temp_dir, 'output.json')
        for index, file in enumerate(files):
            # Keep the end of a long name, with its extension, so that the prefix fits in the
            # 255 bytes allowed for one path component.
            # Characters that cannot be encoded are dropped.
            name = file.file_path.name.encode(errors='ignore')[-200:].decode(errors='ignore')
            copy = input_dir / str(index) / f'ncs-sbom-{name}'
            copy.parent.mkdir(parents=True)
            try:
                shutil.copyfile(file.file_path, copy)
            except OSError:
                # Remove a partial copy, so that it is not scanned. The file is skipped.
                shutil.rmtree(copy.parent, ignore_errors=True)
        command_execute(args.scancode, '-cl',
                        '--json', output_path,
                        '--license-text',
                        '--license-score', '100',
                        '--license-text-diagnostics',
                        '--quiet',
                        '--processes', '0',
                        input_dir,
                        allow_stderr=True,
                        return_error_code=True,
                        env=SCANCODE_ENV)
        # ---batch failed begin---
        try:
            entries = json.loads(output_path.read_text(encoding='utf-8'))['files']
        except (OSError, ValueError, KeyError):
            # No valid output means that scancode crashed so no file of the batch has a result.
            log.wrn(f'ScanCode produced no usable output for a batch of {len(files)} files '
                    f'(first: "{files[0].file_path}"). The whole batch will be skipped.')
            return results
        # ---batch failed end---
        for entry in entries:
            if entry['type'] == 'file' and not entry['scan_errors']:
                results[int(Path(entry['path']).parent.name)] = {'files': [entry]}
    return results


def apply_scancode_result(data: Data, file: FileInfo, result: dict):
    '''Parse one ScanCode result and update file/license structures.'''
    current = result['files'][0]
    licenses = current.get('license_detections')
    if licenses is None:
        licenses = current.get('licenses', [])

    for item in licenses:
        friendly_id = next((item.get(key) for key in (
            'spdx_license_key',
            'key',
            'license_expression_spdx',
            'license_expression',
        ) if item.get(key)), '')
        id = friendly_id.upper()
        if id in ('UNKNOWN-SPDX', 'LICENSEREF-SCANCODE-UNKNOWN-SPDX') or id == '':
            matched_text = item.get('matched_text')
            if matched_text is None:
                matched_text = next((
                    match.get('matched_text') for match in item.get('matches', [])
                    if isinstance(match, dict) and match.get('matched_text') is not None
                ), None)
            if matched_text:
                friendly_id = re.sub(
                    r'SPDX-License-Identifier:', '', matched_text, flags=re.I
                ).strip()
                friendly_id = friendly_id.rstrip('*/').strip()
                friendly_id = friendly_id.lstrip('/*').strip()
                id = friendly_id.upper()
        if id == '':
            log.wrn(f'Invalid response from scancode-toolkit, file: {file.file_path}')
            continue

        file.licenses.add(id)
        file.licenses_in_file.add(id)
        file.detectors.add('scancode-toolkit')

        if not is_spdx_license(id):
            name = item.get('name') or item.get('short_name')
            url = (
                item.get('spdx_url')
                or item.get('reference_url')
                or item.get('scancode_text_url')
            )
            if id in data.licenses:
                license = data.licenses[id]
                if license.is_expr:
                    continue
            else:
                license = License()
                data.licenses[id] = license
                license.id = id
                license.friendly_id = friendly_id
            if license.name is None:
                license.name = name
            if license.url is None:
                license.url = url
            license.detectors.add('scancode-toolkit')

    for item in current.get('copyrights', []):
        if not isinstance(item, dict):
            log.wrn(f'Invalid copyright response from scancode-toolkit, file: {file.file_path}')
            continue
        copyright_text = (item.get('copyright') or item.get('value') or '').strip()
        if copyright_text:
            file.copyright_texts.add(copyright_text)
            file.detectors.add('scancode-toolkit')


def detect(data: Data, optional: bool):
    '''License detection using scancode-toolkit.'''

    if optional:
        filtered = tuple(filter(lambda file: len(file.licenses_in_file) == 0, data.files))
    else:
        filtered = tuple(data.files)

    if len(filtered) > 0:
        check_scancode()

    workers = get_scancode_workers()
    batches = [filtered[start:start + SCANCODE_BATCH_SIZE]
               for start in range(0, len(filtered), SCANCODE_BATCH_SIZE)]
    skipped_files: list[FileInfo] = []
    log.dbg(f'Starting {workers} parallel threads for scancode-toolkit detector')
    with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as executor:
        results = chain.from_iterable(executor.map(run_scancode, batches))
        for result, file in zip(results, filtered, strict=True):
            if result is None:
                log.wrn(f'ScanCode failed for "{file.file_path}" and will be skipped.')
                skipped_files.append(file)
                continue
            apply_scancode_result(data, file, result)
    if len(skipped_files) > 0:
        log.wrn(f'ScanCode skipped {len(skipped_files)} file(s) due to errors.')
