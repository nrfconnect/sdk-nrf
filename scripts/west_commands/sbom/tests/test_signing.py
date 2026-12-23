#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

import base64
import hashlib
import json
import os

import pytest
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec
from nacl.secret import SecretBox
from sbom_reports import SPDX_TAG

PASSWORD = b'temporary test password'


def cosign_key(key):
    # Independently encode the cosign encrypted PKCS#8 envelope.
    der = key.private_bytes(
        serialization.Encoding.DER, serialization.PrivateFormat.PKCS8, serialization.NoEncryption()
    )
    salt = os.urandom(32)
    nonce = os.urandom(SecretBox.NONCE_SIZE)
    params = {'N': 32768, 'r': 8, 'p': 1}
    secret = hashlib.scrypt(
        PASSWORD, salt=salt, n=32768, r=8, p=1, maxmem=128 * 1024 * 1024, dklen=SecretBox.KEY_SIZE
    )

    def b64(data):
        return base64.b64encode(data).decode('ascii')

    envelope = {
        'kdf': {'name': 'scrypt', 'params': params, 'salt': b64(salt)},
        'cipher': {'name': 'nacl/secretbox', 'nonce': b64(nonce)},
        'ciphertext': b64(SecretBox(secret).encrypt(der, nonce).ciphertext),
    }
    body = base64.b64encode(json.dumps(envelope).encode())
    return (
        b'-----BEGIN ENCRYPTED COSIGN PRIVATE KEY-----\n'
        + body
        + b'\n-----END ENCRYPTED COSIGN PRIVATE KEY-----\n'
    )


@pytest.mark.parametrize(
    ('key_format', 'version', 'suffix'), [('pem', '2.3', 'spdx'), ('cosign', '3.0', 'jsonld')]
)
def test_sign_and_verify(case, key_format, version, suffix):
    key = ec.generate_private_key(ec.SECP256R1())
    private = case.path / 'test.key'
    public = case.path / 'test.pub'
    if key_format == 'cosign':
        private.write_bytes(cosign_key(key))
    else:
        private.write_bytes(
            key.private_bytes(
                serialization.Encoding.PEM,
                serialization.PrivateFormat.PKCS8,
                serialization.BestAvailableEncryption(PASSWORD),
            )
        )
    report = case.reports / f'signed.{suffix}'
    sign = ('--sign-key', private, '--public-key-out', public)
    env = {'COSIGN_PASSWORD': PASSWORD.decode()}
    case.sbom(*sign, env={'COSIGN_PASSWORD': 'wrong'}, error='passphrase')
    assert not public.exists()
    case.sbom(*sign, env=env)
    assert public.read_bytes() == key.public_key().public_bytes(
        serialization.Encoding.PEM, serialization.PublicFormat.SubjectPublicKeyInfo
    )
    source = case.path / 'input.c'
    source.write_text(f'// {SPDX_TAG}: MIT')
    case.sbom(
        *sign,
        '--input-files',
        source,
        '--license-detectors',
        'spdx-tag',
        '--output-spdx',
        report,
        '--spdx-version',
        version,
        env=env,
    )
    bundle = json.loads(report.with_suffix(f'.{suffix}.sigstore.json').read_bytes())
    signed = bundle['messageSignature']['messageDigest']
    assert signed['algorithm'] == 'SHA2_256'
    assert base64.b64decode(signed['digest']) == hashlib.sha256(report.read_bytes()).digest()
    key.public_key().verify(
        base64.b64decode(bundle['messageSignature']['signature']),
        report.read_bytes(),
        ec.ECDSA(hashes.SHA256()),
    )
    case.sbom('--verify-spdx', report, '--verify-key', public)
    other = case.path / 'other.pub'
    other.write_bytes(
        ec.generate_private_key(ec.SECP256R1())
        .public_key()
        .public_bytes(serialization.Encoding.PEM, serialization.PublicFormat.SubjectPublicKeyInfo)
    )
    case.sbom('--verify-spdx', report, '--verify-key', other, error='given key')
    with report.open('ab') as stream:
        stream.write(b'\n')
    case.sbom('--verify-spdx', report, '--verify-key', public, error='does not match the digest')
    before = report.read_bytes()
    case.sbom(
        '--input-files', source, '--output-html', report, '--output-spdx', report, error='same file'
    )
    assert report.read_bytes() == before
