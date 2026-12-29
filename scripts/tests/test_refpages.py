# SPDX-License-Identifier: MIT
"""The reference pages list the labels and categories that the code gives Max."""
import re
import xml.etree.ElementTree as ET
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
BOX = (ROOT / "source/projects/mxcode/max/box.cpp").read_text()
PALETTE = (ROOT / "source/projects/mxcode/core/palette.h").read_text()


def strings(function):
    """The string literals that a function in box.cpp returns."""
    return re.findall(r'"([^"]+)"', re.search(function + r"\(\) \{(.*?)\n\}", BOX, re.S)[1])


def expected(name):
    """{attribute: (category, label)} from the source of one external."""
    attrs = {n: (c, label) for n, c, label in re.findall(r'\{"(\w+)", "(\w+)", "([^"]+)"\}', BOX)}
    source = (ROOT / f"source/projects/{name}/{name}.cpp").read_text()
    names, labels = strings("default_color_attrs"), strings("default_color_labels")
    roles = re.findall(r"\bRole(\w+),", re.search(r"enum Role \{(.*?)RoleCount", PALETTE, re.S)[1])
    for role, attr in re.findall(r'color_attrs\[mxc::Role(\w+)\] = "(\w+)"', source):
        names[roles.index(role)] = attr
    for role, label in re.findall(r'color_labels\[mxc::Role(\w+)\] = "([^"]+)"', source):
        labels[roles.index(role)] = label
    own = dict(re.findall(r'CLASS_ATTR_LABEL\(c, "(\w+)", 0, "([^"]+)"', source))
    for attr, category in re.findall(r'CLASS_ATTR_CATEGORY\(c, "(\w+)", 0, "(\w+)"', source):
        attrs[attr] = (category, own[attr])
    assert len(names) == len(labels)
    attrs.update({n: ("Color", label) for n, label in zip(names, labels)})
    return attrs


@pytest.mark.parametrize("name", ["mx.code", "mx.markdown"])
def test_attributes(name):
    page = ET.parse(ROOT / f"docs/refpages/mx-code/{name}.maxref.xml")
    want = expected(name)
    listed = page.findall("./attributelist/attribute")
    assert len(listed) > 30
    for attr in listed:
        meta = {a.get("name"): a.get("value") for a in attr.findall("./attributelist/attribute")}
        assert (meta["category"], meta["label"]) == want[attr.get("name")], attr.get("name")
        text = "".join(attr.find("description").itertext())
        assert not re.match(r"(Default|RGBA|[\d.]+ to)\b", text), f"{attr.get('name')}: says only its range or default"


@pytest.mark.parametrize("name", ["mx.code", "mx.markdown"])
def test_order(name):
    """Max lists the attributes in file order: by category, the ones without effect last."""
    source = (ROOT / f"source/projects/{name}/{name}.cpp").read_text()
    unused = re.findall(r'"(\w+)"', re.search(r"for \(const char \*unused\s*:(.*?)\}\)", source, re.S)[1])
    page = ET.parse(ROOT / f"docs/refpages/mx-code/{name}.maxref.xml")
    keys = []
    for attr in page.findall("./attributelist/attribute"):
        category = attr.find("./attributelist/attribute[@name='category']").get("value")
        keys.append((attr.get("name") in unused, ["Appearance", "Behavior", "File", "Color"].index(category)))
    assert keys == sorted(keys)
