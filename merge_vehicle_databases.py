"""Merge and audit two ESP32 events SQLite databases without modifying originals.
Usage: py merge_vehicle_databases.py first.sqlite second.sqlite
"""
import argparse
import hashlib
import json
import math
import sqlite3
from collections import Counter
from datetime import datetime
from pathlib import Path

OUTPUT = 'vehicle_events_final.sqlite'
VALID_LABELS = {'Motor', 'Car', 'Pickup', 'Van', 'Bus', 'TruckS',
                'Truck2', 'Truck3', 'Truck4+'}
# Add known laboratory capture periods here, inclusive endpoints:
# ('2026-09-02 18:00:00', '2026-09-02 19:00:00'),
LAB_PERIODS = []
# Each event's original label is still an ESP32-generated prediction.
# Only use training_events as provisional labels until manually reviewed.
TRAINING_REQUIRED = ('duration_ms', 'peak_dev', 'energy', 'area')
NUMERIC_CHECKS = ('duration_ms', 'peak_dev', 'energy', 'area', 'width_half_max',
                  'rise_ms', 'decay_ms', 'num_samples')


def quote(name):
    return '"' + name.replace('"', '""') + '"'


def normalize_label(value):
    raw = str(value or '').strip()
    compact = raw.lower().replace('-', '').replace('_', '').replace(' ', '')
    mapping = {v.lower().replace('-', '').replace('_', '').replace(' ', ''): v
               for v in VALID_LABELS}
    mapping.update({'unknown': 'Unknown', 'truck4plus': 'Truck4+',
                    'trucksmall': 'TruckS', 'motorcycle': 'Motor'})
    return mapping.get(compact, raw or 'Unknown')


def number(value):
    if value is None or value == '':
        return None
    try:
        val = float(value)
        return val if math.isfinite(val) else None
    except (ValueError, TypeError, OverflowError):
        return None


def inside_lab_period(timestamp):
    if not timestamp:
        return False
    try:
        stamp = datetime.fromisoformat(str(timestamp).replace('Z', '+00:00'))
        for start, end in LAB_PERIODS:
            a, b = datetime.fromisoformat(start), datetime.fromisoformat(end)
            if a <= stamp <= b:
                return True
    except (ValueError, TypeError):
        return False
    return False


def fingerprint(record):
    # Exclude per-database surrogate IDs and ingestion timestamps.
    # Include label/source and all signal features to avoid merging distinct events.
    omitted = {'id', 'created_at'}
    payload = {k: (v.hex() if isinstance(v, bytes) else v)
               for k, v in record.items() if k not in omitted}
    return hashlib.sha256(json.dumps(payload, sort_keys=True, default=str,
                                     ensure_ascii=False).encode('utf-8')).hexdigest()


def reasons_for_rejection(record):
    problems = []
    duration = number(record.get('duration_ms'))
    if duration is None or duration <= 0:
        problems.append('invalid_duration_ms')
    for field in NUMERIC_CHECKS:
        val = record.get(field)
        if val is not None and str(val).strip() != '' and number(val) is None:
            problems.append('invalid_numeric_' + field)
    if inside_lab_period(record.get('timestamp')):
        problems.append('laboratory_period')
    return problems


def create_table(conn, table_name, columns, extras):
    declarations = [f'{quote(k)} {t or "TEXT"}' for k, t in columns.items()]
    declarations.extend(f'{quote(k)} {t}' for k, t in extras.items())
    conn.execute(f'CREATE TABLE {quote(table_name)} ({", ".join(declarations)})')


def insert(conn, table, record):
    fields = list(record)
    conn.execute(f'INSERT INTO {quote(table)} '
                 f'({", ".join(map(quote, fields))}) VALUES '
                 f'({", ".join("?" for _ in fields)})',
                 [record[k] for k in fields])


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('databases', nargs='+', help='Two or more existing .sqlite files')
    ap.add_argument('--output', default=OUTPUT)
    args = ap.parse_args()
    inputs = [Path(p).resolve() for p in args.databases]
    output = Path(args.output).resolve()
    if len(set(inputs)) != len(inputs):
        ap.error('Input database paths must be different')
    if output in inputs:
        ap.error('Output must not overwrite an input database')
    for path in inputs:
        if not path.is_file():
            ap.error(f'Missing input: {path}')
    if output.exists():
        ap.error(f'Output already exists: {output}. Rename or move it first.')

    columns = {}
    metadata = []
    for path in inputs:
        with sqlite3.connect(path.as_uri() + '?mode=ro', uri=True) as con:
            con.row_factory = sqlite3.Row
            specs = con.execute('PRAGMA table_info(events)').fetchall()
            if not specs:
                ap.error(f'Missing events table in {path}')
            cols = [x['name'] for x in specs]
            for spec in specs:
                columns.setdefault(spec['name'], spec['type'] or 'TEXT')
            metadata.append((path, cols))

    extras = {'original_file': 'TEXT', 'original_event_id': 'TEXT',
              'normalized_label': 'TEXT', 'record_hash': 'TEXT'}
    if set(columns) & set(extras):
        ap.error('Unexpected input field conflicts with provenance columns')
    rejected_extras = {**extras, 'rejection_reason': 'TEXT'}
    counters = Counter()
    by_file = Counter()
    seen = set()
    try:
        with sqlite3.connect(output) as out:
            create_table(out, 'clean_events', columns, extras)
            create_table(out, 'training_events', columns, extras)
            create_table(out, 'rejected_events', columns, rejected_extras)
            out.execute('CREATE TABLE merge_report (source_file TEXT, category TEXT, total INTEGER)')
            for path, cols in metadata:
                with sqlite3.connect(path.as_uri() + '?mode=ro', uri=True) as src:
                    src.row_factory = sqlite3.Row
                    for row in src.execute('SELECT * FROM events'):
                        rec = dict(row)
                        name = path.name
                        label = normalize_label(rec.get('label'))
                        digest = fingerprint(rec)
                        enriched = {**{c: rec.get(c) for c in columns},
                                    'original_file': name,
                                    'original_event_id': str(rec.get('id', '')),
                                    'normalized_label': label,
                                    'record_hash': digest}
                        by_file[(name, 'input')] += 1
                        problems = reasons_for_rejection(rec)
                        if digest in seen:
                            problems.append('exact_duplicate')
                        seen.add(digest)
                        if problems:
                            insert(out, 'rejected_events',
                                   {**enriched, 'rejection_reason': ','.join(problems)})
                            by_file[(name, 'rejected')] += 1
                            for reason in problems:
                                counters[reason] += 1
                            continue
                        insert(out, 'clean_events', enriched)
                        by_file[(name, 'clean')] += 1
                        if label not in VALID_LABELS:
                            counters['unknown_or_unrecognized_label'] += 1
                            by_file[(name, 'not_for_training_label')] += 1
                            continue
                        if any(number(rec.get(k)) is None for k in TRAINING_REQUIRED):
                            counters['missing_training_feature'] += 1
                            by_file[(name, 'not_for_training_features')] += 1
                            continue
                        insert(out, 'training_events', enriched)
                        by_file[(name, 'training')] += 1
            for (filename, cat), amount in sorted(by_file.items()):
                out.execute('INSERT INTO merge_report VALUES (?,?,?)',
                            (filename, cat, amount))
            out.execute('CREATE INDEX idx_clean_timestamp ON clean_events(timestamp)') if 'timestamp' in columns else None
            out.execute('CREATE INDEX idx_training_label ON training_events(normalized_label)')
    except Exception:
        if output.exists():
            output.unlink()
        raise
    print('\nCreated:', output)
    print('\nPer input:')
    for key, amount in sorted(by_file.items()):
        print(' ', key[0], '/', key[1], '=', amount)
    print('\nReasons / informational counts:')
    for key, amount in counters.most_common():
        print(' ', key, '=', amount)
    print('\nIMPORTANT: training labels are ESP32 predictions, not verified ground truth.')


if __name__ == '__main__':
    main()
