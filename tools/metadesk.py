#!/usr/bin/env python3
"""metadesk.py - Simplified Python metadesk code generator.

Parses .mdesk files and emits .meta.h / .meta.c C code.
Covers: @table, @enum, @flags, @struct, @data, @gen, @expand, @embed_string, @xlist.
Expression language: $(a.field), $(=>N), $(expr ?? expr), $(expr .. expr), $(a._it).
"""

import sys
import os
import re
import argparse
from dataclasses import dataclass, field
from typing import List, Dict, Optional

# --- Data Structures ---

@dataclass
class MDeskRow:
    cells: List[str]

@dataclass
class MDeskTable:
    name: str
    columns: List[str]
    rows: List['MDeskRow']

@dataclass
class MDeskEnum:
    name: str
    base_type: Optional[str]
    entries: List[str]

@dataclass
class MDeskFlags:
    name: str
    base_type: Optional[str]
    entries: List[str]

@dataclass
class MDeskStruct:
    name: str
    entries: List[str]

@dataclass
class MDeskGen:
    variant: Optional[str]
    to_c: bool
    lines: List[str]

@dataclass
class MDeskData:
    type_name: str
    is_core: bool
    to_c: bool
    var_name: str
    lines: List[str]

@dataclass
class MDeskEmbedString:
    to_c: bool
    var_name: str
    content: str

@dataclass
class MDeskXList:
    name: str
    lines: List[str]

@dataclass
class MDeskFile:
    tables: Dict[str, MDeskTable] = field(default_factory=dict)
    enums: List[MDeskEnum] = field(default_factory=list)
    flags: List[MDeskFlags] = field(default_factory=list)
    structs: List[MDeskStruct] = field(default_factory=list)
    gens: List[MDeskGen] = field(default_factory=list)
    data_blocks: List[MDeskData] = field(default_factory=list)
    embed_strings: List[MDeskEmbedString] = field(default_factory=list)
    xlists: List[MDeskXList] = field(default_factory=list)


# --- Parser ---

class MDeskParser:
    def __init__(self, text: str):
        self.text = text
        self.lines = text.split('\n')
        self.pos = 0
        self.result = MDeskFile()

    def parse(self):
        while self.pos < len(self.lines):
            line = self.lines[self.pos].strip()
            if not line or line.startswith('//'):
                self.pos += 1
                continue
            if line.startswith('@'):
                self.parse_directive(line)
            else:
                self.pos += 1

    def parse_directive(self, line):
        if line.startswith('@table'):
            self.parse_table(line)
        elif line.startswith('@enum'):
            self.parse_enum(line)
        elif line.startswith('@flags'):
            self.parse_flags(line)
        elif line.startswith('@struct'):
            self.parse_struct(line)
        elif line.startswith('@data'):
            self.parse_data(line)
        elif line.startswith('@gen'):
            self.parse_gen(line)
        elif line.startswith('@embed_string'):
            self.parse_embed_string(line)
        elif line.startswith('@xlist'):
            self.parse_xlist(line)
        else:
            self.pos += 1

    # --- @table ---

    def parse_table(self, first_line):
        match = re.match(r'@table\(([^)]+)\)', first_line)
        if not match:
            self.pos += 1
            return
        columns = [c for c in re.split(r'[,\s]+', match.group(1).strip()) if c]
        # table name is on the NEXT non-comment line: "TableName:"
        self.pos += 1
        table_name = ''
        while self.pos < len(self.lines):
            line = self.lines[self.pos].strip()
            if line and not line.startswith('//'):
                nm = re.match(r'(\w+):', line)
                if nm:
                    table_name = nm.group(1)
                self.pos += 1
                break
            self.pos += 1
        self._skip_to('{')
        rows = []
        while self.pos < len(self.lines):
            line = self.lines[self.pos].strip()
            if line == '}':
                self.pos += 1
                break
            m = re.match(r'\{(.+)\}', line)
            if m:
                rows.append(MDeskRow(self._tokenize_row(m.group(1))))
            self.pos += 1
        self.result.tables[table_name] = MDeskTable(table_name, columns, rows)

    def _tokenize_row(self, content):
        cells, current, in_bt, in_dq = [], [], False, False
        for ch in content:
            if ch == '`':
                in_bt = not in_bt
                # don't include backticks in output
            elif ch == '"':
                in_dq = not in_dq
                # don't include the quotes in output
            elif ch.isspace() and not in_bt and not in_dq:
                if current:
                    cell = ''.join(current).strip()
                    if cell:
                        cells.append(cell)
                    current = []
            else:
                current.append(ch)
        if current:
            cell = ''.join(current).strip()
            if cell:
                cells.append(cell)
        return cells

    # --- @enum ---

    def parse_enum(self, first_line):
        m = re.match(r'@enum\((\w+)\)\s+(\w+):', first_line)
        if m:
            base_type, enum_name = m.group(1), m.group(2)
        else:
            m = re.match(r'@enum\s+(\w+):', first_line)
            if not m:
                self.pos += 1
                return
            base_type, enum_name = None, m.group(1)
        self.pos += 1
        self._skip_to('{')
        entries = self._read_until('}')
        self.result.enums.append(MDeskEnum(enum_name, base_type, entries))

    # --- @flags ---

    def parse_flags(self, first_line):
        m = re.match(r'@flags\((\w+)\)\s+(\w+):', first_line)
        if not m:
            self.pos += 1
            return
        base_type, flags_name = m.group(1), m.group(2)
        self.pos += 1
        self._skip_to('{')
        entries = self._read_until('}')
        self.result.flags.append(MDeskFlags(flags_name, base_type, entries))

    # --- @struct ---

    def parse_struct(self, first_line):
        m = re.match(r'@struct\s+(\w+):', first_line)
        if not m:
            self.pos += 1
            return
        struct_name = m.group(1)
        self.pos += 1
        self._skip_to('{')
        entries = self._read_until('}')
        self.result.structs.append(MDeskStruct(struct_name, entries))

    # --- @data ---

    def parse_data(self, first_line):
        m = re.match(r'@data\((.+?)\)(.*)', first_line)
        if not m:
            self.pos += 1
            return
        type_name = m.group(1).strip()
        mods = m.group(2).strip()
        is_core = '@core' in mods
        to_c = bool(re.search(r'@c\b', mods))
        # next non-comment line = varname:
        self.pos += 1
        var_name = ''
        while self.pos < len(self.lines):
            line = self.lines[self.pos].strip()
            if line and not line.startswith('//'):
                vm = re.match(r'(\w+):?', line)
                if vm:
                    var_name = vm.group(1)
                self.pos += 1
                break
            self.pos += 1
        self._skip_to('{')
        lines = self._read_until('}')
        self.result.data_blocks.append(MDeskData(type_name, is_core, to_c, var_name, lines))

    # --- @gen ---

    def parse_gen(self, first_line):
        variant, to_c = None, False
        m = re.match(r'@gen\((\w+)\)(.*)', first_line)
        if m:
            variant = m.group(1)
            rest = m.group(2).strip()
        else:
            rest = first_line[4:].strip()
        if '@c' in rest:
            to_c = True
        self._skip_to('{')
        lines = self._read_until('}')
        self.result.gens.append(MDeskGen(variant, to_c, lines))

    # --- @embed_string ---

    def parse_embed_string(self, first_line):
        to_c = '@c' in first_line
        m = re.search(r'(\w+):', first_line)
        if not m:
            self.pos += 1
            return
        var_name = m.group(1)
        # skip to """
        self.pos += 1
        while self.pos < len(self.lines):
            if self.lines[self.pos].strip() == '"""':
                self.pos += 1
                break
            self.pos += 1
        content_lines = []
        while self.pos < len(self.lines):
            if self.lines[self.pos].strip() == '"""':
                self.pos += 1
                break
            content_lines.append(self.lines[self.pos])
            self.pos += 1
        self.result.embed_strings.append(MDeskEmbedString(to_c, var_name, '\n'.join(content_lines)))

    # --- @xlist ---

    def parse_xlist(self, first_line):
        m = re.match(r'@xlist\s+(\w+):', first_line)
        if not m:
            self.pos += 1
            return
        xlist_name = m.group(1)
        self.pos += 1
        self._skip_to('{')
        lines = self._read_until('}')
        self.result.xlists.append(MDeskXList(xlist_name, lines))

    # --- helpers ---

    def _skip_to(self, char):
        while self.pos < len(self.lines):
            if self.lines[self.pos].strip() == char:
                self.pos += 1
                return
            self.pos += 1

    def _read_until(self, char):
        lines = []
        while self.pos < len(self.lines):
            line = self.lines[self.pos].strip()
            if line == char:
                self.pos += 1
                break
            lines.append(line)
            self.pos += 1
        return lines


# --- Expression Evaluator ---

def _find_op_outside_quotes(s, op):
    in_q = False
    i = 0
    while i < len(s):
        if s[i] == '"':
            in_q = not in_q
        elif not in_q and s[i:i+len(op)] == op:
            return i
        i += 1
    return None


def _split_by_op(s, op):
    parts, cur, in_q = [], [], False
    i = 0
    while i < len(s):
        if s[i] == '"':
            in_q = not in_q
            cur.append(s[i])
        elif not in_q and s[i:i+len(op)] == op:
            parts.append(''.join(cur))
            cur = []
            i += len(op) - 1
        else:
            cur.append(s[i])
        i += 1
    parts.append(''.join(cur))
    return parts


def eval_atom(s, row, idx):
    s = s.strip()
    if s.startswith('"') and s.endswith('"'):
        return s[1:-1]
    if '.' in s:
        obj, fld = s.split('.', 1)
        if fld == '_it':
            return str(idx)
        return row.get(fld, '')
    return s


def eval_condition(s, row, idx):
    for op in ['!=', '==']:
        pos = _find_op_outside_quotes(s, op)
        if pos is not None:
            lv = eval_atom(s[:pos], row, idx)
            rv = eval_atom(s[pos+len(op):], row, idx)
            return (lv != rv) if op == '!=' else (lv == rv)
    return bool(eval_atom(s, row, idx))


def eval_concat(s, row, idx):
    result = ''
    for part in _split_by_op(s, '..'):
        part = part.strip()
        if part.startswith('=>'):
            n = int(part[2:])
            result += ' ' * max(0, n - len(result))
        else:
            result += eval_atom(part, row, idx)
    return result


def eval_expr(s, row, idx):
    s = s.strip()
    # ternary: cond ?? true_expr
    qpos = _find_op_outside_quotes(s, '??')
    if qpos is not None:
        cond = s[:qpos].strip()
        true_s = s[qpos+2:].strip()
        return eval_concat(true_s, row, idx) if eval_condition(cond, row, idx) else ''
    # standalone padding
    if s.startswith('=>'):
        return ''  # caller tracks line length; handled in expand_template
    return eval_concat(s, row, idx)


# --- Template Expander ---

def expand_template(template, tables, row, idx):
    # extract only backtick-quoted parts (strip trailing ; outside backticks)
    has_backtick = '`' in template
    tmpl = ''
    in_bt = False
    for ch in template:
        if ch == '`':
            in_bt = not in_bt
        elif in_bt:
            tmpl += ch
    # if no backticks at all, use full template
    if not has_backtick:
        tmpl = template
    # unescape \\ -> \
    tmpl = tmpl.replace('\\\\', '\\')
    # first pass: expand all $(...) expressions except $(=>N)
    # use manual parser to handle nested parentheses
    result = []
    i = 0
    while i < len(tmpl):
        if tmpl[i:i+2] == '$(':
            # find matching close paren
            depth = 1
            j = i + 2
            while j < len(tmpl) and depth > 0:
                if tmpl[j] == '(':
                    depth += 1
                elif tmpl[j] == ')':
                    depth -= 1
                j += 1
            if depth == 0:
                expr = tmpl[i+2:j-1]
                if expr.startswith('=>'):
                    result.append(tmpl[i:j])
                else:
                    result.append(eval_expr(expr, row, idx))
                i = j
            else:
                result.append(tmpl[i])
                i += 1
        else:
            result.append(tmpl[i])
            i += 1
    tmpl = ''.join(result)
    # second pass: handle $(=>N) padding
    def pad_repl(m):
        n = int(m.group(1))
        # count current line length (from last newline)
        last_nl = tmpl.rfind('\n', 0, m.start())
        col = m.start() - (last_nl + 1) if last_nl >= 0 else m.start()
        spaces = max(0, n - col)
        return ' ' * spaces
    tmpl = re.sub(r'\$\(=>(\d+)\)', pad_repl, tmpl)
    return tmpl


def expand_enum_entry(line, tables):
    """Expand a single enum/flags/struct entry line, returning list of strings."""
    line = line.strip()
    if not line or line.startswith('//'):
        return []
    m = re.match(r'@expand\((\w+)\s+(\w+)\)\s*(.*)', line)
    if m:
        tbl_name, iter_name, tmpl = m.group(1), m.group(2), m.group(3)
        if tbl_name in tables:
            tbl = tables[tbl_name]
            out = []
            for i, row in enumerate(tbl.rows):
                rd = dict(zip(tbl.columns, row.cells))
                out.append(expand_template(tmpl, tables, rd, i))
            return out
        return []
    # literal
    if line.startswith('`') and line.endswith('`'):
        line = line[1:-1]
    elif line.startswith('`'):
        # strip leading backtick
        line = line[1:]
        # strip trailing backtick if present (before ; or ,)
        if line.endswith('`'):
            line = line[:-1]
    elif line.endswith('`'):
        line = line[:-1]
    # strip trailing semicolons, commas, and backticks from literals
    line = line.rstrip(';,`')
    return [line]


def expand_block(lines, tables):
    """Expand a @gen block, returning list of output lines."""
    result = []
    i = 0
    while i < len(lines):
        stripped = lines[i].strip()
        if not stripped:
            i += 1
            continue
        m = re.match(r'@expand\((\w+)\s+(\w+)\)\s*(.*)', stripped)
        if m:
            tbl_name, iter_name, tmpl = m.group(1), m.group(2), m.group(3)
            # if no template on this line, next line is the template
            if not tmpl.strip() and i + 1 < len(lines):
                tmpl = lines[i + 1].strip()
                i += 1
            if tbl_name in tables:
                tbl = tables[tbl_name]
                for j, row in enumerate(tbl.rows):
                    rd = dict(zip(tbl.columns, row.cells))
                    result.append(expand_template(tmpl, tables, rd, j))
        else:
            result.append(expand_template(stripped, tables, {}, 0))
        i += 1
    return result


# --- Code Generator ---

class MDeskCodegen:
    def __init__(self, mdesk: MDeskFile, layer_name: str):
        self.mdesk = mdesk
        self.layer_name = layer_name
        self.h_lines: List[str] = []
        self.c_lines: List[str] = []

    def generate(self):
        guard = f'GENERATED_{self.layer_name.upper()}_META_H'
        self.h_lines += [
            f'#ifndef {guard}',
            f'#define {guard}',
            '',
        ]
        self.c_lines += []

        for e in self.mdesk.enums:
            self._gen_enum(e)
        for f in self.mdesk.flags:
            self._gen_flags(f)
        for s in self.mdesk.structs:
            self._gen_struct(s)
        for g in self.mdesk.gens:
            self._gen_gen(g)
        for d in self.mdesk.data_blocks:
            self._gen_data(d)
        for es in self.mdesk.embed_strings:
            self._gen_embed(es)
        for xl in self.mdesk.xlists:
            self._gen_xlist(xl)

        self.h_lines += ['', f'#endif // {guard}']

    # --- enum ---

    def _gen_enum(self, e):
        prefix = e.name + '_'
        entries = []
        for raw in e.entries:
            for exp in expand_enum_entry(raw, self.mdesk.tables):
                if exp and not exp.startswith(prefix):
                    exp = prefix + exp
                # ensure trailing comma
                if exp and not exp.endswith(','):
                    exp += ','
                entries.append(exp)
        kw = f'typedef enum({e.base_type})' if e.base_type else 'typedef enum'
        self.h_lines += [f'{kw} {e.name}', '{'] + entries + ['}', f'{e.name};', '']

    # --- flags ---

    def _gen_flags(self, f):
        prefix = f.name + '_'
        entries = []
        for raw in f.entries:
            for exp in expand_enum_entry(raw, self.mdesk.tables):
                if exp and not exp.startswith(prefix):
                    exp = prefix + exp
                if exp and not exp.endswith(','):
                    exp += ','
                entries.append(exp)
        kw = f'typedef enum({f.base_type})' if f.base_type else 'typedef enum'
        self.h_lines += [f'{kw} {f.name}', '{'] + entries + ['}', f'{f.name};', '']

    # --- struct ---

    def _gen_struct(self, s):
        entries = []
        for raw in s.entries:
            entries.extend(expand_enum_entry(raw, self.mdesk.tables))
        # handle backslash continuations
        entries = [e.replace('\\\n', '') for e in entries]
        self.h_lines += [
            f'typedef struct {s.name} {s.name};',
            f'struct {s.name}',
            '{',
        ] + entries + ['};', '']

    # --- data ---

    def _gen_data(self, d):
        entries = []
        for raw in d.lines:
            entries.extend(expand_enum_entry(raw, self.mdesk.tables))
        entries = [e.replace('\\\n', '') for e in entries]
        # add trailing commas to entries
        entries = [e + ',' if e and not e.endswith(',') else e for e in entries]
        count = len(entries)

        if d.to_c:
            pass  # @c -> .c only
        elif d.is_core:
            self.h_lines.append(f'root_global {d.type_name} {d.var_name}[{count}];')
            self.h_lines.append('')
        else:
            self.h_lines.append(f'extern {d.type_name} {d.var_name}[{count}];')
            self.h_lines.append('')

        if d.is_core:
            self.c_lines.append('#if !BUILD_SUPPLEMENTARY_UNIT')

        self.c_lines += [f'{d.type_name} {d.var_name}[{count}] =', '{'] + entries + ['};', '']

        if d.is_core:
            self.c_lines += ['#endif // !BUILD_SUPPLEMENTARY_UNIT', '']

    # --- gen ---

    def _gen_gen(self, g):
        out = expand_block(g.lines, self.mdesk.tables)
        out = [l.replace('\\\n', '') for l in out]
        target = self.c_lines if g.to_c else self.h_lines
        target += out

    # --- embed_string ---

    def _gen_embed(self, es):
        self.h_lines.append(f'extern String8 {es.var_name};')

        self.c_lines.append(f'read_only String8 {es.var_name} =')
        self.c_lines.append('Str8LitComp(""')
        self.c_lines.append('"\\n"')
        src_lines = es.content.split('\n')
        for sl in src_lines:
            escaped = sl.replace('\\', '\\\\').replace('"', '\\"')
            self.c_lines.append(f'"{escaped}\\n"')
        self.c_lines.append('""')
        self.c_lines += [');', '']

    # --- xlist ---

    def _gen_xlist(self, xl):
        out = expand_block(xl.lines, self.mdesk.tables)
        self.c_lines += out + ['']

    # --- write ---

    def write(self, output_dir):
        os.makedirs(output_dir, exist_ok=True)
        h_path = os.path.join(output_dir, f'{self.layer_name}.meta.h')
        c_path = os.path.join(output_dir, f'{self.layer_name}.meta.c')
        with open(h_path, 'w') as f:
            f.write('\n'.join(self.h_lines) + '\n')
        with open(c_path, 'w') as f:
            f.write('\n'.join(self.c_lines) + '\n')


# --- Main ---

def main():
    ap = argparse.ArgumentParser(description='Simplified metadesk code generator')
    ap.add_argument('src_dir', help='Source directory to scan for .mdesk files', nargs='?', default='src')
    args = ap.parse_args()

    src_dir = args.src_dir
    mdesk_files = []
    for root, dirs, files in os.walk(src_dir):
        for f in files:
            if f.endswith('.mdesk'):
                mdesk_files.append(os.path.join(root, f))

    mdesk_files.sort()
    if not mdesk_files:
        print(f'No .mdesk files found in {src_dir}')
        return

    for mdesk_path in mdesk_files:
        with open(mdesk_path, 'r') as f:
            text = f.read()

        parser = MDeskParser(text)
        parser.parse()

        layer_name = os.path.splitext(os.path.basename(mdesk_path))[0]
        output_dir = os.path.join(os.path.dirname(mdesk_path), 'generated')

        gen = MDeskCodegen(parser.result, layer_name)
        gen.generate()
        gen.write(output_dir)
        print(f'Generated {layer_name}.meta.h and {layer_name}.meta.c in {output_dir}')


if __name__ == '__main__':
    main()
