#
# Copyright (c) 2026 Nordic Semiconductor ASA
#
# SPDX-License-Identifier: LicenseRef-Nordic-5-Clause

'''Generate a CycloneDX 1.7 JSON report from the preprocessed SBOM inventory.'''

import re
from pathlib import Path
from uuid import UUID

from cyclonedx.contrib.license.factories import LicenseFactory
from cyclonedx.exception import CycloneDxException
from cyclonedx.model import (
    AttachedText,
    ExternalReference,
    ExternalReferenceType,
    HashAlgorithm,
    HashType,
    Property,
    XsUri,
)
from cyclonedx.model.bom import Bom
from cyclonedx.model.component import Component, ComponentType
from cyclonedx.model.component_evidence import ComponentEvidence
from cyclonedx.model.contact import OrganizationalEntity
from cyclonedx.model.license import (
    LicenseAcknowledgement,
    LicenseExpression,
    LicenseExpressionDetails,
)
from cyclonedx.output import make_outputter
from cyclonedx.schema import OutputFormat, SchemaVersion
from cyclonedx.spdx import fixup_id
from data_structure import Data, FileInfo, Package
from output_template import (
    adjust_identifier,
    get_ncs_version,
    group_by,
    log_output_written,
    package_roots,
    spdx_file_name,
)
from packageurl import PackageURL
from sbom_exceptions import SbomException


def _license(data: Data, identifier: str, *, concluded: bool):
    '''Preserve custom license definitions as well as SPDX expressions containing them.'''
    acknowledgment = LicenseAcknowledgement.CONCLUDED if concluded else None
    info = data.licenses.get(identifier) or data.licenses.get(identifier.upper())
    value = adjust_identifier(info.friendly_id if info else identifier)
    value = value.replace(' +', '+').replace('( ', '(').replace(' )', ')')
    # The detectors uppercase exception identifiers as well as license IDs.
    value = re.sub(r'[\w.-]+', lambda m: fixup_id(m[0]) or m[0], value)
    if info and info.is_expr and info.valid and 'LicenseRef-' in value:
        # The library's license factory treats expressions with LicenseRef as plain names.
        details = []
        for key in info.licenses:
            lic = data.licenses[key]
            if concluded and lic.custom and (lic.text or lic.url):
                details.append(
                    LicenseExpressionDetails(
                        lic.friendly_id,
                        text=AttachedText(content=lic.text) if lic.text else None,
                        url=XsUri(lic.url) if lic.url else None,
                    )
                )
        return LicenseExpression(value, acknowledgement=acknowledgment, details=details)

    custom = concluded and info and not info.is_expr and info.custom
    return LicenseFactory().make_from_string(
        value,
        license_acknowledgement=acknowledgment,
        license_text=AttachedText(content=info.text) if custom and info.text else None,
        license_url=XsUri(info.url) if custom and info.url else None,
    )


def _file_component(data: Data, file: FileInfo, roots: dict, index: int) -> Component:
    licenses = []
    if file.license_expr not in ('', 'NONE', 'NOASSERTION'):
        licenses.append(_license(data, file.license_expr, concluded=True))
    observed = [
        _license(data, key, concluded=False)
        for key in sorted(file.licenses_in_file)
        if key.upper() not in ('', 'NONE', 'NOASSERTION')
    ]
    # CycloneDX accepts a list of individual licenses or a single expression.
    if len(observed) > 1 and any(isinstance(item, LicenseExpression) for item in observed):
        values = [i.value if isinstance(i, LicenseExpression) else i.id or i.name for i in observed]
        observed = [LicenseExpression(' AND '.join(f'({value})' for value in values))]
    component = Component(
        type=ComponentType.FILE,
        bom_ref=f'file-{index}',
        name=spdx_file_name(file, roots),
        hashes=[HashType(alg=HashAlgorithm.SHA_1, content=file.sha1)],
        licenses=licenses,
        evidence=ComponentEvidence(licenses=observed) if observed else None,
        copyright='\n'.join(sorted(file.copyright_texts)) or None,
    )
    if file.local_modifications:
        component.properties.add(Property(name='ncs:modified', value='true'))
    return component


def _package_component(package: Package, index: int, files: list[Component]) -> Component:
    application = package.primary_package_purpose == 'APPLICATION'
    component = Component(
        type=ComponentType.APPLICATION if application else ComponentType.LIBRARY,
        bom_ref=f'package-{index}',
        name=package.name or package.url or 'unknown-package',
        version=None if package.version in ('NoneVersion', 'UNKNOWN') else package.version,
        supplier=OrganizationalEntity(name=package.supplier) if package.supplier else None,
        purl=PackageURL.from_string(package.purl) if package.purl else None,
        cpe=package.cpe,
        components=files,
    )
    if package.url:
        # Git also accepts scp-style remotes, which are not URIs.
        url = re.sub(r'^git@([^:]+):', r'ssh://git@\1/', package.url)
        component.external_references.add(
            ExternalReference(type=ExternalReferenceType.VCS, url=XsUri(url))
        )
    if package.browser_url:
        component.external_references.add(
            ExternalReference(type=ExternalReferenceType.WEBSITE, url=XsUri(package.browser_url))
        )
    if package.built_date:
        component.properties.add(Property(name='ncs:builtDate', value=package.built_date))
    # Keep upstream identifiers separate from the identity of the fork in this build.
    for _, kind, locator in package.external_refs:
        name = 'ncs:upstream:purl' if kind == 'purl' else 'ncs:upstream:cpe'
        component.properties.add(Property(name=name, value=locator))
    return component


def _build_bom(data: Data) -> Bom:
    bom = Bom(serial_number=UUID(data.report_uuid))
    bom.metadata.tools.components.add(
        Component(
            type=ComponentType.APPLICATION,
            bom_ref='tool',
            name='west-ncs-sbom',
            version=get_ncs_version(),
        )
    )
    roots = package_roots(data)
    by_package = group_by(data.files, 'package')
    packages = {}
    file_index = 0
    for index, key in enumerate(data.packages_sorted, start=1):
        files = []
        for file in by_package.get(key, []):
            file_index += 1
            files.append(_file_component(data, file, roots, file_index))
        packages[key] = _package_component(data.packages[key], index, files)

    applications = [p for p in packages.values() if p.type == ComponentType.APPLICATION]
    if len(applications) == 1:
        bom.metadata.component = applications[0]
    for key, component in packages.items():
        if component is not bom.metadata.component:
            bom.components.add(component)
        dependencies = [packages[d] for d in data.packages[key].dependencies if d in packages]
        if dependencies:
            bom.register_dependency(component, dependencies)
    return bom


def generate(data: Data, output_file: 'Path|str'):
    '''Write the CycloneDX report to output_file.'''
    path = Path(output_file)
    try:
        output = make_outputter(_build_bom(data), OutputFormat.JSON, SchemaVersion.V1_7)
        path.write_text(output.output_as_string(indent=2), encoding='utf-8')
    except (CycloneDxException, ValueError, OSError) as ex:
        raise SbomException(f'Cannot write CycloneDX report "{path}": {ex}') from ex
    log_output_written(path)
