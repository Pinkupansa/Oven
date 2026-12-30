#!/usr/bin/env python3
"""Generates the type registry and the DescribeFields methods of a target from the macros found in its headers.

    OVEN_COMPONENT   inside a class: registers a Component
    OVEN_SCRIPT      inside a class: registers a NativeScript
    OVEN_SERIALIZE   before a field: visited by DescribeFields
    OVEN_SERIALIZE_AS(Name)   the same, with another name than the one of the variable

A class that has fields but must not be registered (a common base, a nested object) declares DescribeFields itself.

This reads text, it is not a C++ parser: templates, #if blocks and classes built by macros are not understood.
"""

import argparse
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

IGNORED = re.compile(
    r"//[^\n]*"
    r"|/\*.*?\*/"
    r'|"(?:\\.|[^"\\\n])*"'
    r"|(?<![0-9a-fA-F])'(?:\\.|[^'\\\n])+'"
    r"|^[ \t]*#(?:\\\n|[^\n])*",
    re.DOTALL | re.MULTILINE,
)
CLASS = r"\b(?:class|struct)\s+(?:\w+\s+)?(?P<name>(?!final\b)\w+)(?:\s+final)?\s*(?::(?!:)(?P<bases>[^;{]*))?\{"
TOKEN = re.compile(
    r"\bOVEN_(?P<macro>COMPONENT|SCRIPT|SERIALIZE_AS|SERIALIZE)\b"
    r"|\bnamespace\s*(?P<namespace>[\w:]*)\s*\{"
    rf"|{CLASS}"
    r"|\b(?P<method>DescribeFields)\s*\([^(){};]*\)[^{};]*(?P<end>[;{])"
    r"|[{}]"
)
ROOTS = {"Component": "COMPONENT", "NativeScript": "SCRIPT"}


class HeaderError(Exception):
    pass


@dataclass
class Field:
    name: str
    line: int
    saved_name: str = ""

    @property
    def label(self):
        return self.saved_name or self.name.removeprefix("m_")


@dataclass
class Class:
    name: str
    scope: str
    bases: list
    header: Path
    line: int
    kind: str = ""
    declares_fields: bool = False
    fields: list = field(default_factory=list)

    @property
    def qualified(self):
        return f"{self.scope}::{self.name}" if self.scope else self.name


def split_top_level(text, separator):
    parts, depth = [""], 0
    for char in text:
        depth += (char in "<([{") - (char in ">)]}")
        if char == separator and depth == 0:
            parts.append("")
        else:
            parts[-1] += char
    return parts


def parse_bases(text):
    bases = [re.sub(r"\b(?:public|protected|private|virtual)\b", "", base) for base in split_top_level(text or "", ",")]
    return [" ".join(base.split()) for base in bases if base.strip()]


def parse_saved_name(text, start):
    """Returns the argument of the macro that ends at `start` and the position after it."""
    match = re.compile(r"\s*\(\s*(\w+)\s*\)").match(text, start)
    if not match:
        raise HeaderError("OVEN_SERIALIZE_AS needs a name without quotes, like: OVEN_SERIALIZE_AS(Speed) float m_S;")
    return match[1], match.end()


def parse_field(text, start):
    """Returns the name of the field declared at `start` and the position after its semicolon."""
    if text[start:].lstrip().startswith("("):
        raise HeaderError("OVEN_SERIALIZE takes no name, use OVEN_SERIALIZE_AS(Name)")
    end = start + len(split_top_level(text[start:], ";")[0])
    declaration = text[start:end]
    if len(split_top_level(declaration, ",")) > 1:
        raise HeaderError("declare one field per OVEN_SERIALIZE")

    declarator = re.split(r"=|\{", declaration, maxsplit=1)[0].strip()
    match = re.fullmatch(r"(?P<type>.*[\s>&*])(?P<name>\w+)", declarator, re.DOTALL)
    if not match or re.search(r"[()\[\]]|\b(?:static|const|constexpr|using|class|struct|enum)\b", declarator):
        raise HeaderError("OVEN_SERIALIZE must be followed by a simple field, like: OVEN_SERIALIZE float Speed = 1.0f;")
    return match["name"], end + 1


def parse_header(path):
    source = path.read_text(encoding="utf-8")
    if not any(word in source for word in ("OVEN_", *ROOTS)):
        return []

    text = IGNORED.sub(lambda match: re.sub(r"[^\n]", " ", match[0]), source)
    classes, scopes = [], []
    position = 0

    def line_of(index):
        return text.count("\n", 0, index) + 1

    def fail(index, message):
        sys.exit(f"{path}:{line_of(index)}: error: {message}")

    while token := TOKEN.search(text, position):
        start, position = token.start(), token.end()
        inside = scopes[-1] if scopes else None

        if token["macro"]:
            if not isinstance(inside, Class):
                fail(start, f"{token[0]} must be inside a class")
            if token["macro"].startswith("SERIALIZE"):
                saved_name = ""
                try:
                    if token["macro"] == "SERIALIZE_AS":
                        saved_name, position = parse_saved_name(text, position)
                    name, position = parse_field(text, position)
                except HeaderError as error:
                    fail(start, str(error))
                inside.fields.append(Field(name, line_of(start), saved_name))
            else:
                inside.kind = token["macro"]
                inside.line = line_of(start)
                inside.declares_fields = True

        elif token["method"]:
            position = token.start("end")
            is_pure = re.search(r"=\s*0", token[0])
            if isinstance(inside, Class) and not is_pure:
                inside.declares_fields = True
                if token["end"] == "{" and (inside.kind or inside.fields):
                    fail(start, "DescribeFields is generated: remove this one")

        elif token["name"]:
            names = [scope.name if isinstance(scope, Class) else scope for scope in scopes]
            scopes.append(
                Class(
                    name=token["name"],
                    scope="::".join(name for name in names if name),
                    bases=parse_bases(token["bases"]),
                    header=path,
                    line=line_of(start),
                )
            )

        elif token["namespace"] is not None:
            scopes.append(token["namespace"])

        elif token[0] == "{":
            scopes.append(None)

        elif scopes:
            closed = scopes.pop()
            if isinstance(closed, Class):
                if closed.fields and not closed.declares_fields:
                    sys.exit(
                        f"{path}:{closed.line}: error: {closed.name} has OVEN_SERIALIZE fields but no OVEN_COMPONENT or "
                        "OVEN_SCRIPT. If it must not be registered, declare DescribeFields in its public part"
                    )
                classes.append(closed)
    return classes


def find_base(base, derived, classes):
    base = re.sub(r"<.*", "", base).removeprefix("::")
    scope = derived.scope
    while True:
        found = classes.get(f"{scope}::{base}" if scope else base)
        if found or not scope:
            return found
        scope = scope.rpartition("::")[0]


def ancestors(derived, classes):
    result = []
    for base in derived.bases:
        if found := find_base(base, derived, classes):
            result += [*ancestors(found, classes), found]
    return result


def check_unique(items, name_of, place_of, what):
    seen = {}
    for item in items:
        name = name_of(item)
        if name in seen:
            sys.exit(f"{place_of(item)}: error: {what} '{name}' is already declared at {place_of(seen[name])}")
        seen[name] = item


def generate(module, output, headers, self_register):
    parsed = [found for header in headers for found in parse_header(header)]
    classes = {found.qualified: found for found in parsed}
    marked = [found for found in parsed if found.kind]
    for kind in ("COMPONENT", "SCRIPT"):
        check_unique(
            [found for found in marked if found.kind == kind],
            lambda found: found.name,
            lambda found: f"{found.header}:{found.line}",
            kind.lower(),
        )

    for found in parsed:
        parents = ancestors(found, classes)
        check_unique(
            [(owner, item) for owner in [*parents, found] for item in owner.fields],
            lambda entry: entry[1].label,
            lambda entry: f"{entry[0].header}:{entry[1].line}",
            f"in {found.name}, field",
        )
        kinds = {parent.name: parent.kind for parent in parents if parent.kind}
        if not found.declares_fields:
            kinds |= {base: ROOTS[base] for base in (base.split("::")[-1] for base in found.bases) if base in ROOTS}
        if kinds and not found.kind:
            parent, kind = next(iter(kinds.items()))
            print(
                f"{found.header}:{found.line}: warning: {found.name} inherits from {parent} but has no OVEN_{kind}: "
                "it is not registered",
                file=sys.stderr,
            )

    lines = ["// Generated by generate_types.py from the OVEN_ macros. Do not edit."]
    described = [found for found in parsed if found.kind or found.fields]
    if not described:
        return "\n".join(lines) + "\n"

    def quote(path):
        return '"' + str(path).replace("\\", "/") + '"'

    def in_header(header, line, code):
        # Compilation errors then point at the header instead of the generated file.
        lines.append(f"#line {line} {quote(header)}")
        lines.append(code)
        lines.append(f"#line {len(lines) + 2} {quote(output)}")

    lines += [
        '#include "Oven/ovenpch.h"',
        '#include "Oven/Scene/Entity.h"',
        '#include "Oven/Scene/NativeScript.h"',
        '#include "Oven/Scene/TypeRegistry.h"',
        *(f"#include {quote(header)}" for header in sorted({found.header for found in described})),
    ]

    for found in described:
        lines += ["", f"void ::{found.qualified}::DescribeFields(const ::Oven::FieldCallback& visitField)", "{"]
        for base in found.bases:
            parent = find_base(base, found, classes)
            if parent and any(owner.declares_fields for owner in [*ancestors(parent, classes), parent]):
                in_header(found.header, found.line, f"    {base}::DescribeFields(visitField);")
        for item in found.fields:
            in_header(found.header, item.line, f'    visitField("{item.label}", &this->{item.name});')
        lines.append("}")

    lines += ["", "namespace Oven", "{", f"void Register{module}Types(TypeRegistry& registry)", "{"]
    for found in marked:
        name = f"::{found.qualified}"
        if found.kind == "COMPONENT":
            add = f"[](Entity entity) -> Component& {{ return entity.AddComponent<{name}>(); }}"
            type_id = f"entt::type_hash<{name}>::value()"
            in_header(found.header, found.line, f'    registry.Components.push_back({{{type_id}, "{found.name}", {add}}});')
        else:
            code = f"[]() -> NativeScript* {{ return new {name}(); }}"
            in_header(found.header, found.line, f'    registry.Scripts["{found.name}"] = {code};')
    lines.append("}")
    if self_register:
        lines.append(f"static const bool s_Registered = (Register{module}Types(TypeRegistry::Get()), true);")
    lines.append("} // namespace Oven")
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("module", help="name of the target, used in Register<module>Types")
    parser.add_argument("output", type=Path)
    parser.add_argument("directories", type=Path, nargs="+")
    parser.add_argument("--self-register", action="store_true", help="fill the registry when the program starts")
    arguments = parser.parse_args()

    headers = sorted({path.resolve() for directory in arguments.directories for path in directory.rglob("*.h")})
    result = generate(arguments.module, arguments.output.resolve(), headers, arguments.self_register)

    # Rewriting an identical file would recompile it at every build.
    if not arguments.output.exists() or arguments.output.read_text(encoding="utf-8") != result:
        arguments.output.parent.mkdir(parents=True, exist_ok=True)
        arguments.output.write_text(result, encoding="utf-8")


if __name__ == "__main__":
    main()
