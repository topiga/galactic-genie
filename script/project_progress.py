#!/usr/bin/env python3
"""Refresh Galactic Genie's offline dashboard from local comparison evidence."""
import argparse
import csv
from datetime import datetime
import fcntl
import hashlib
from html import escape
import json
import os
import re
import shutil
from pathlib import Path
import subprocess
from tempfile import NamedTemporaryFile
import time
from urllib.parse import quote

REPO = Path(__file__).resolve().parents[1]
RESEARCH = Path.home() / 'Library/Application Support/Galactic Genie/Research'
CHECKS = Path(__file__).with_name('progress_checks.tsv')
TEMPLATE = Path(__file__).with_name('progress_template.html')
EF = 'Expanding Fronts'
PASS, DIFFER, UNKNOWN = 'Verified', 'Differs', 'Unverified'


def newest(paths):
    return max((p for p in paths if p.is_file()), key=lambda p: (p.stat().st_mtime_ns, str(p)), default=None)


def table(path, delimiter=','):
    with path.open(newline='') as stream:
        return list(csv.DictReader(stream, delimiter=delimiter))


def observed(path, passed, total, detail, revision='', timestamp=None):
    if not (type(passed) is int and type(total) is int and 0 <= passed <= total and total > 0):
        raise ValueError(f'Invalid measurement in {path}')
    return dict(status=PASS if passed == total else DIFFER, detail=detail,
                revision=revision, timestamp=timestamp or int(path.stat().st_mtime), file=str(path))


def revision_for(path):
    if path:
        for name in ('gameplay-revision', 'revision', 'commit', 'commit.txt', 'pickup-commit', 'base-revision'):
            candidate = path.parent / name
            if candidate.is_file():
                return candidate.read_text().strip()[:12]
    return ''


def relative_link(path, output):
    return quote(os.path.relpath(path, output), safe='/')


def reference_results(ref):
    results = {}
    path = newest([*ref.glob('mobile-projectile-path-budget-*/summary.csv'), *ref.glob('mobile-projectile-facing-*/summary.csv')])
    if path:
        rows = table(path)
        fields = {r['case'] for r in rows}
        if len(rows) == len(fields) == 86 and all(r['same_hp'] in ('True', 'False') for r in rows):
            n = sum(r['same_hp'] == 'True' for r in rows)
            results['impact'] = observed(path, n, 86, f'{n}/86 HP timelines agree through 36 updates.', revision_for(path))
    path = newest(ref.glob('moving-target-conversion-*/summary.csv'))
    if path:
        rows = table(path)
        if len(rows) == len({(r['civ'], r['actor'], r['mode']) for r in rows}) == 48:
            n = sum((r['fixed_same_pulses'], r['fixed_same_transfer']) == ('True', 'True') for r in rows)
            results['conversion'] = observed(path, n, 48, f'{n}/48 trials match pulse and ownership ticks.', revision_for(path))
    # Each CSV summarizes 151 pose comparisons per independent route.
    flight = newest(ref.glob('independent-flight-*/owner-budget/ready-player.csv'))
    if flight:
        files = [flight.with_name(f'{slots}-{order}.csv') for slots in ('ready','crowded') for order in ('player','scenario')]
        if all(p.is_file() for p in files):
            groups = [table(p) for p in files]
            keys = [{(r['civ'], r['unit'], r['dx'], r['dy']) for r in rows} for rows in groups]
            if all(len(rows) == 483 and k == keys[0] and len(k) == 483 for rows, k in zip(groups, keys)):
                count = sum(r['matched_poses'] == '151' and float(r['max_error']) < 0.000004
                            and r['stock_first'] == r['native_first'] and r['stock_last'] == r['native_last']
                            for rows in groups for r in rows)
                results['air'] = observed(flight, count, 1932, f'{count:,}/1,932 routes across two order types and two path budgets.',
                                          '559c845' if flight.parent.parent.name == 'independent-flight-2026-12-04' else '')
    for seed, path, revision, end, finish, winner in paired_results(ref):
        if seed != 2:
            continue
        detail = (f'P{winner} won at {elapsed(finish)} on native.' if finish is not None
                  else 'The native match was still in progress at the Windows finish.')
        extension = native_continuation(path, revision, end) if finish is None else None
        if extension:
            time_ms, native_winner, _ = extension
            if native_winner:
                detail += f' With the native clock afterward, P{native_winner} won at {elapsed(time_ms)}.'
            else:
                detail += f' Both Command Centers were still standing at {elapsed(time_ms)} on the native clock.'
        results['seed2'] = observed(path, int(finish == end and winner == 3), 1,
                                    f'P3 won at {elapsed(end)} on Windows. {detail}', revision)
    return results


def collect(research, output):
    checks = table(CHECKS, '\t')
    ids = {c['id'] for c in checks}
    assert len(ids) == len(checks)
    ref = research / 'windows-reference'
    candidates = {
        'suite': [*ref.glob('*/gameplay-suite.log'), *ref.glob('*/exact-standard.log'),
                  *ref.glob('*/exact-full.log'), *ref.glob('*/standard-suite.log'), output/'inputs/gameplay-suite.log',
                  output/'inputs/gameplay-suite-failed.log'],
        'smoke': [*ref.glob('*/desktop-smoke.log'), *ref.glob('*/owner-budget/desktop-*.log'),
                  output/'inputs/desktop-smoke.log', output/'inputs/desktop-smoke-failed.log']
    }
    logs = {kind: newest(paths) for kind, paths in candidates.items()}
    observations = reference_results(ref)
    for kind, paths in candidates.items():
        pending = [check for check in checks if check['source'] == kind]
        for path in sorted((p for p in paths if p.is_file()), key=lambda p: (p.stat().st_mtime_ns, str(p)), reverse=True):
            lines = path.read_text(errors='replace').splitlines()
            rev = next((l.removeprefix('GG_CHECKOUT ') for l in lines if l.startswith('GG_CHECKOUT ')), revision_for(path))
            if kind == 'smoke' and path.stem == 'desktop-559':
                rev = '559c845'
            for check in pending.copy():
                marker = check['marker']
                failure = next((l for l in lines if marker in l and 'FAIL' in l[:20]), None)
                match = next((l for l in lines if marker in l and
                              (l.startswith('PASS') if kind == 'suite' else ' PASS:' in l)), None)
                if failure or match:
                    observations[check['id']] = observed(path, int(not failure), 1, failure or match, rev)
                    pending.remove(check)
            if not pending:
                break
    series = {key: {} for key in ids}
    for path in sorted([*(output/'observations').glob('*.json'), *ref.glob('*/progress/*.json')]):
        obj = json.loads(path.read_text())
        key = obj['check']
        if key not in ids:
            raise ValueError(f'Unknown acceptance check in {path}')
        evidence = (research / obj['evidence']).resolve()
        evidence.relative_to(research.resolve())
        if not evidence.is_file():
            continue
        timestamp = datetime.fromisoformat(obj['recorded_at']).timestamp()
        measurement = observed(evidence, obj['passed'], obj['total'], obj['detail'], obj.get('revision',''), timestamp)
        tested = obj.get('tested', obj['total'])
        if type(tested) is not int or not obj['passed'] <= tested <= obj['total']:
            raise ValueError(f'Invalid tested count in {path}')
        if tested < obj['total'] and obj['passed'] == tested:
            measurement['status'] = UNKNOWN
        if 'series' in obj:
            name = obj['series']
            if not isinstance(name, str) or not name.strip():
                raise ValueError(f'Empty comparison series in {path}')
            if timestamp > series[key].get(name, {}).get('timestamp', 0):
                series[key][name] = dict(measurement, passed=obj['passed'], total=obj['total'], tested=tested)
            continue
        if timestamp <= observations.get(key, {}).get('timestamp', 0):
            continue
        if obj.get('partial') and measurement['status'] == PASS:
            measurement['status'] = UNKNOWN
        observations[key] = measurement
    for check in checks:
        check.update(observations.get(check['id'], dict(status=UNKNOWN, detail='No qualifying result recorded.', timestamp=0, revision='', file='')))
        if check['source'] in logs and check['status'] == UNKNOWN and logs[check['source']]:
            check['detail'] = 'The latest registered run has no passing result for this check.'
            check['file'] = str(logs[check['source']])
            check['timestamp'] = int(logs[check['source']].stat().st_mtime)
        check['series'] = dict(sorted(series[check['id']].items()))
        if check['series'] and not check['file']:
            check['detail'] = 'The recorded comparisons cover part of this check.'
        check['latest'] = max([check['timestamp'], *(r['timestamp'] for r in check['series'].values())])
        failures = [r for r in check['series'].values() if r['status'] == DIFFER]
        if failures:
            latest_failure = max(failures, key=lambda r: r['timestamp'])
            if check['status'] == PASS:
                if latest_failure['timestamp'] <= check['timestamp']:
                    continue
                check['detail'] = (f"Newer comparison · {latest_failure['detail']} "
                                   f"Earlier evidence · {check['detail']}")
            check['status'] = DIFFER
    return checks


def counts(rows):
    return [sum(r['status'] == status for r in rows) for status in (PASS, DIFFER, UNKNOWN)]


def bar(values):
    return '<span class="bar" aria-hidden="true">' + ''.join(
        f'<i class="c{i}" style="width:{100*n/sum(values):.4f}%"></i>' for i,n in enumerate(values)) + '</span>'


def date_label(ts):
    return datetime.fromtimestamp(ts).astimezone().strftime('%d %b %Y %H:%M %Z')


def coverage_areas(rows):
    areas = ('Features', 'Compatibility', 'Design')
    if any(row['area'] not in areas for row in rows):
        raise ValueError('Each base game check needs a coverage area')
    cards = []
    for area in areas:
        group = [r for r in rows if r['area'] == area]
        values = counts(group)
        pending = ''.join(
            f'<li><a href="#check-{r["id"]}">{escape(r["acceptance"])}</a>'
            f'<small>{r["status"]} · {escape(r["subsystem"])}</small></li>'
            for r in group if r['status'] != PASS)
        cards.append(f'<details id="area-{area.lower()}"><summary><b>{area}</b>'
                     f'<strong>{values[0] / len(group):.0%}</strong>{bar(values)}'
                     f'<small>{values[0]}/{len(group)} verified · {values[1]} differ · {values[2]} unverified</small>'
                     f'</summary><ul>{pending or "<li>All listed checks verified.</li>"}</ul></details>')
    return '<div class="areas">' + ''.join(cards) + '</div>'


def trial_bar(result):
    matched, tested, total = result['passed'], result['tested'], result['total']
    return bar([matched, tested-matched, total-tested])


CAMPAIGN_SERIES = {
    'Native campaign victories across builds': 'Native victories across builds',
    'Original missions completed in paired playthroughs': 'Completed on both macOS and Windows',
}


# Only full campaign scopes can contribute to the cross-restart count.
CAMPAIGN_LENGTHS = {
    'Tutorial': 7, 'OOM-9': 7, 'Boss Nass': 7, 'Galactic Empire': 7,
    'Rebel Alliance': 8, 'Chewbacca': 7, 'Confederacy': 7, 'Republic': 7,
}


def campaign_coverage(rows, out):
    series = next(row['series'] for row in rows if row['id'] == 'campaign')
    cards = []
    for key, title in CAMPAIGN_SERIES.items():
        sample = series.get(key)
        if not sample:
            continue
        cards.append(f'<article><a href="{relative_link(sample["file"], out)}">{title}</a>'
                     f'<strong>{sample["passed"]} / {sample["total"]}</strong>{trial_bar(sample)}'
                     f'<small>{date_label(sample["timestamp"])}</small></article>')
    profiles = []
    breakdown = ''
    passed = tested = complete = 0
    for name, length in CAMPAIGN_LENGTHS.items():
        sample = series.get(f'{name} victories on one persistent profile')
        if not sample or sample['total'] != length:
            profiles.append(f'<div><span>{name} 0/{length}</span><small>No sequence verified</small>'
                            f'{bar([0, 0, length])}</div>')
            continue
        passed += sample['passed']
        tested += sample['tested']
        complete += sample['passed'] == length
        retry = sample['tested'] - sample['passed']
        untested = length - sample['tested']
        note = ''
        if retry:
            note = (f'<small class="retry-note">{escape(sample["detail"])} '
                    f'· {date_label(sample["timestamp"])}</small>')
            status = f'{retry} to retry'
            if untested:
                status += f' · {untested} untested'
        else:
            status = f'{untested} left to verify' if untested else 'Complete'
        profiles.append(f'<div><a href="{relative_link(sample["file"], out)}">'
                        f'{name} {sample["passed"]}/{length}</a><small>{status}</small>'
                        f'{trial_bar(sample)}{note}</div>')
    if tested:
        total = sum(CAMPAIGN_LENGTHS.values())
        cards.append('<article><b>Campaign progress across restarts</b>'
                     '<small>Native missions played in order on one profile per campaign</small>'
                     f'<strong>{passed} / {total}</strong>{bar([passed, tested-passed, total-tested])}'
                     f'<small>{complete} of {len(CAMPAIGN_LENGTHS)} campaigns complete</small>'
                     f'<small>{tested-passed} to retry · {total-tested} untested</small></article>')
        breakdown = ('<h3>Verified across restarts by campaign</h3>'
                     '<div class="sequences">' + ''.join(profiles) + '</div>')
    if not cards:
        return ''
    return ('<h2>Campaign missions</h2>'
            '<p>Each mission counts once per series. Finishing on both platforms does not establish '
            'that the timing or gameplay matched.</p>'
            '<div class="measurements">' + ''.join(cards) + '</div>' + breakdown)


def milestones(rows, history, out):
    # Compare like-sized trials only. New evidence and scope changes are distinct
    # from additional successes, even when the checklist stays flat.
    snapshots = history[-1]['counts']
    since = history[-1]['time']
    for entry in reversed(history):
        if entry['counts'][0] != snapshots[0] or sum(entry['counts']) != sum(snapshots):
            break
        since = entry['time']
    cards = []
    for row in rows:
        for name, result in row['series'].items():
            if row['id'] == 'campaign' and name in CAMPAIGN_SERIES:
                continue
            key = f'{row["subsystem"]} · {name}'
            n, total = result['passed'], result['total']
            previous = next((h['trials'][key] for h in reversed(history[:-1])
                             if key in h.get('trials', {}) and h['trials'][key] != [n, total]), None)
            label = 'First measurement'
            if previous:
                label = (f'{n-previous[0]:+,} matched' if previous[1] == total
                         else f'Scope changed from {previous[1]:,} trials')
            cards.append((result['timestamp'], f'<article><small>{escape(row["subsystem"])}</small>'
                          f'<a href="{relative_link(result["file"], out)}">{escape(name)}</a>'
                          f'<strong>{n:,} / {total:,}</strong>{trial_bar(result)}'
                          f'<small>{label} · {result["tested"]-n:,} differ · {total-result["tested"]:,} untested</small>'
                          f'<small>{date_label(result["timestamp"])}</small></article>'))
    if not cards:
        return ''
    latest = ''.join(card for _, card in sorted(cards, reverse=True)[:6])
    return (f'<h2>Latest measurements</h2><p>The verified count has held at {snapshots[0]}/{sum(snapshots)} '
            f'since {date_label(since)}. Each bar tracks one test series. Changes compare the last distinct '
            'result. Partial results earn no extra checklist credit.</p>'
            f'<div class="measurements">{latest}</div>')


def section(subsystem, rows, out):
    values = counts(rows)
    latest = max(r['latest'] for r in rows)
    details = []
    for r in rows:
        meta = ''
        if r['file']:
            link = relative_link(r['file'], out)
            rev = ' · ' + escape(r['revision']) if r['revision'] else ''
            meta = f' <a href="{link}">Evidence</a> · {date_label(r["timestamp"])}{rev}'
        # Keep the check-level verdict independent of individual trial results.
        evidence = [(r['timestamp'], f'<small>{escape(r["detail"])}{meta}</small>')]
        for name, result in r['series'].items():
            link = relative_link(result['file'], out)
            rev = ' · ' + escape(result['revision']) if result['revision'] else ''
            remaining = result['total'] - result['tested']
            coverage = f' {remaining:,} untested.' if remaining else ''
            evidence.append((result['timestamp'],
                             f'<small><a href="{link}">{escape(name)}</a> · {result["passed"]:,}/{result["total"]:,}.{coverage} '
                             f'{trial_bar(result)}{escape(result["detail"])} · {date_label(result["timestamp"])}{rev}</small>'))
        evidence.sort(key=lambda item: item[0], reverse=True)
        timeline = ''.join(html for _, html in evidence)
        details.append(f'<li id="check-{r["id"]}"><div><b>{escape(r["acceptance"])}</b>'
                       f'{timeline}</div><em>{r["status"]}</em></li>')
    label = f'{values[0]} verified · {values[1]} differ · {values[2]} unverified'
    return f'''<details id="{rows[0]['id']}"><summary><span class="name">{escape(subsystem)}</span>
<span class="plot">{bar(values)}<small>{label}</small></span><strong>{round(100*values[0]/len(rows))}%</strong></summary>
<p>Latest evidence · {date_label(latest) if latest else 'none recorded'}.</p><ul>{''.join(details)}</ul></details>'''


def character_trials(research):
    path = research/'Character comparisons/characters.csv'
    if not path.is_file():
        return {}, ''
    rows = table(path)
    totals = {}
    for field in ('Initial orders matching', 'Mutual encounters matching', 'Ranged release timeline',
                  'Fixed-seed volleys matching', 'Move-to-attack trials matching', 'Independent aircraft routes matching',
                  'Open ground routes matching', 'Ground routes with verified graphics', 'Open water routes matching'):
        passed = total = 0
        for row in rows:
            value = row.get(field, '')
            if value in ('Match', 'Differs'):
                passed += value == 'Match'
                total += 1
            elif '/' in value:
                numerator, denominator = value.split('/')
                if numerator.isdigit() and denominator.isdigit() and int(numerator) <= int(denominator):
                    passed += int(numerator)
                    total += int(denominator)
        if total:
            totals[field] = [passed, total]
    items = ''.join(f'<li><span>{escape(k)}</span><b>{n:,} / {d:,}</b></li>' for k,(n,d) in totals.items())
    html = (f'<h2>Character trial results</h2><p>Matching / recorded trials across {len(rows):,} civilization and unit entries. '
            f'Rows count each tested unit’s side of an encounter. Updated {date_label(int(path.stat().st_mtime))}.</p>'
            f'<ul class="trials">{items}</ul>')
    return totals, html


def skirmish_results(research, out):
    pattern = re.compile(r'^(PASS|FAIL): original RandomGame Arid Conquest seed([1-4]) at (\d+)\.\d+s result(-?\d+) attacks\d+$', re.M)
    logs = [*(research/'windows-reference').glob('*/original-ai.log'),
            out/'inputs/original-ai.log', out/'inputs/original-ai-failed.log']
    for path in sorted((p for p in logs if p.is_file()), key=lambda p: p.stat().st_mtime_ns, reverse=True):
        log = path.read_text(errors='replace')
        if not path.with_suffix('.exit').is_file() and not re.search(r'^GG_EXIT -?\d+\s*\Z', log, re.M):
            continue
        rows = sorted(pattern.findall(log), key=lambda row: row[1])
        if [row[1] for row in rows] != ['1', '2', '3', '4']:
            continue
        wins = sum(status == 'PASS' for status, *_ in rows)
        items = []
        for status, seed, seconds, result in rows:
            minutes, sec = divmod(int(seconds), 60)
            outcome = 'AI victory' if status == 'PASS' else 'No winner' if result == '-1' else 'Failed check'
            items.append(f'<li><span>Seed {seed} · {minutes}:{sec:02}</span><b>{outcome}</b></li>')
        title = 'Packaged AI skirmish victories'
        link = relative_link(path, out)
        checkout = re.search(r'^GG_CHECKOUT (.+)$', log, re.M)
        rev = escape(checkout[1] if checkout else revision_for(path))
        return {title: [wins, 4]}, (f'<h2>Native skirmish results</h2><p>The packaged AI plays Arid Conquest '
            f'against an idle player. It won {wins} of 4 seeds. Times are minutes of simulation. '
            f'<a href="{link}">Match log</a> · {date_label(path.stat().st_mtime)} {rev}</p>'
            f'<ul class="trials">{"".join(items)}</ul>')
    return {}, ''


def elapsed(ms):
    minutes, rest = divmod(ms, 60000)
    hours, minute = divmod(minutes, 60)
    prefix = f'{hours}:{minute:02}' if hours else str(minute)
    return f'{prefix}:{rest//1000:02}.{rest%1000:03}'


def paired_results(ref):
    for seed, folder, end, steps in [(2, 'full-seed2-474-a-2026-12-01', 3910134, 52068),
                                     (4, 'full-seed4-607-a-2026-12-02', 3743103, 49843)]:
        reports = sorted((ref/folder).glob('comparison-*.txt'), key=lambda p: p.stat().st_mtime_ns, reverse=True)
        for path in reports:
            name = re.fullmatch(r'comparison-([0-9a-f]{7,40})(?:-repeat-\d+)?', path.stem)
            if not name:
                continue
            report = path.read_text(errors='replace')
            if seed == 2:
                counts = re.search(rf'^Original steps {steps} native steps (\d+) compared \d+ native end (\d+)$', report, re.M)
                result = re.search(rf'^FINISH original \[\({end}, 2, 1\)\] native (.+)$', report, re.M)
            else:
                counts = re.search(rf' steps {steps} (\d+)$', report, re.M)
                result = re.search(rf"^original finish \['WIN', '{end}', '2', '1'\] native (.+?) steps ", report, re.M)
            if not (counts and result):
                continue
            outcome = re.fullmatch(r"\[\[?(?:'RESULT', )?'(\d+)', '-?\d+', 'P2=([01])', 'P3=([01])', 'pop=\d+/\d+'\]\]?", result[1])
            if outcome and outcome[2] != outcome[3] and int(outcome[1]) > 0:
                finish = int(outcome[1])
                winner = 2 if outcome[2] == '1' else 3
            elif result[1] == '[]' and int(counts[1]) >= steps and (seed != 2 or int(counts[2]) >= end):
                finish, winner = None, None
            else:
                continue
            yield seed, path, name[1], end, finish, winner
            break


def native_continuation(path, revision, cutoff):
    log = path.with_name(f'continuation-{revision}.log')
    if not log.is_file():
        return None
    data = log.read_text()
    if not data.startswith(f'WINDOWS_END {cutoff} {revision}\n'):
        return None
    last = re.search(r'^LAST (\d+)\s*\Z', data, re.M)
    result = re.search(r'^RESULT (\d+) -?\d+ P2=([01]) P3=([01]) pop=\d+/\d+$', data, re.M)
    if last and result and last[1] == result[1] and int(last[1]) > cutoff and result[2] != result[3]:
        return int(last[1]), 2 if result[2] == '1' else 3, log
    observation = re.search(r'^MATCH_STATE (\d+) attacks=\d+ centers=1/1 workers=\d+/\d+ population=\d+/\d+\nOBSERVED_TO \1\s*\Z', data, re.M)
    if observation and not result and int(observation[1]) > cutoff:
        return int(observation[1]), None, log
    return None


def paired_matches(research, out):
    rows = []
    for seed, path, revision, end, finish, winner in paired_results(research/'windows-reference'):
        extended = native_continuation(path, revision, end) if finish is None else None
        if extended:
            finish, winner, log = extended
        if finish is None:
            native, delta = 'No winner by Windows finish', '—'
        elif winner is None:
            native, delta = f'Both Command Centers standing at {elapsed(finish)}', '—'
        else:
            native = f'P{winner} · {elapsed(finish)}'
            gap = abs(end - finish)
            delta = (f'{elapsed(gap)} {"earlier" if finish < end else "later"}' if gap else 'Same time')
        if extended:
            native += f'<small><a href="{relative_link(log, out)}">Native clock after Windows finish</a></small>'
        rows.append(f'<tr><th scope="row"><a href="{relative_link(path, out)}">{seed}</a>'
                    f'<small>{revision}</small></th><td>P3 · {elapsed(end)}</td><td>{native}</td><td>{delta}</td></tr>')
    if not rows:
        return ''
    return ('<h2>Two-AI match outcomes</h2><p>Latest completed comparison for each seed. Both engines use the '
            'same scenario and recorded Windows AI work budgets. Times use the simulation clock.</p>'
            '<table class="outcomes"><thead><tr><th>Seed</th><th>Clone Campaigns</th><th>Galactic Genie</th>'
            '<th>Finish gap</th></tr></thead><tbody>' + ''.join(rows) + '</tbody></table>')


def seed2_chart(research, out):
    folder = research/'windows-reference/full-seed2-474-a-2026-12-01'
    finish = 3_910_134
    runs = []
    for path in folder.glob('comparison-*.txt'):
        name = re.fullmatch(r'comparison-([0-9a-f]{7,40})(?:-repeat-\d+)?', path.stem)
        if not name:
            continue
        report = path.read_text(errors='replace')
        header = re.search(r'^Original steps 52068 native steps \d+ compared (\d+) native end \d+$', report, re.M)
        rng = re.search(r'^Paired RNG exact (\d+) first miss (\d+|None) work exact ', report, re.M)
        if not header or not rng or 'FINISH original [(3910134, 2, 1)]' not in report:
            continue
        complete = rng[2] == 'None'
        if complete and (int(header[1]) != 52068 or int(rng[1]) != 52068):
            continue
        ms = finish if complete else int(rng[2])
        if 0 < ms <= finish:
            runs.append((path.stat().st_mtime, name[1], ms, complete, path))
    if not runs:
        return ''
    runs.sort()
    last_time, revision, latest, complete, path = runs[-1]
    result = ('Both random-number states matched through the Windows finish' if complete else
              f'The first recorded difference was at <b>{elapsed(latest)}</b>')
    top = ((max(row[2] for row in runs) + 119999)//120000)*120000
    points = []
    dots = []
    records = []
    for i, (stamp, rev, ms, matched, report) in enumerate(runs):
        x, y = 2+596*i/max(1,len(runs)-1), 102-100*ms/top
        points.append(f'{x:.2f},{y:.2f}')
        label = f'{rev} · {elapsed(ms)} · ' + ('matched through finish' if matched else 'first difference')
        records.append(f'<li><span>{date_label(stamp)} · <a href="{relative_link(report,out)}">{rev}</a></span> <b>{elapsed(ms)}</b></li>')
        dots.append(f'<a href="{relative_link(report,out)}"><title>{label}</title><circle cx="{x:.2f}" cy="{y:.2f}" r="2.6"/></a>')
    return f'''<h2>Seed 2 replay agreement</h2><p>{result} on <a href="{relative_link(path,out)}">{revision}</a>.
That reaches {100*latest/finish:.1f}% of the Windows match clock ({elapsed(finish)}).</p>
<figure class="trend"><figcaption>Time of first RNG difference across {len(runs)} recorded {"comparison" if len(runs)==1 else "comparisons"}, in run order</figcaption>
<div class="trend-row"><div class="axis"><span>{top//60000}:00</span><span>{top//120000}:00</span><span>0:00</span></div>
<svg viewBox="0 0 600 104" preserveAspectRatio="none" role="img" aria-label="Game time until the first observed difference in world or CRT random state">
<path class="grid" d="M0 2H600 M0 52H600 M0 102H600"/><path class="step" d="M{' L'.join(points)}"/>{''.join(dots)}</svg></div>
<div class="dates"><small>{date_label(runs[0][0])}</small><small>{date_label(last_time)}</small></div></figure>
<p>The comparison uses the same scenario, session seed 474 and recorded Windows AI work budgets. Matching RNG checks can coexist with differences in unit positions or orders.</p>
<details id="replay-revisions"><summary>Recorded revisions</summary><ul class="match-list">{''.join(reversed(records))}</ul></details>'''


def history_chart(history):
    if len(history) < 2:
        return ''
    first, last = history[0]['time'], history[-1]['time']
    duration = max(1, last-first)
    line = []
    dots = []
    for entry in history:
        n, total = entry['counts'][0], sum(entry['counts'])
        percent = 100*n/total
        x, y = 2+596*(entry['time']-first)/duration, 102-percent
        line.append(f'M{x:.2f} {y:.2f}' if not line else f'H{x:.2f} V{y:.2f}')
        dots.append(f'<circle cx="{x:.2f}" cy="{y:.2f}" r="2.3"><title>{date_label(entry["time"])} · {n}/{total} ({percent:g}%)</title></circle>')
    return f'''<figure class="trend"><figcaption>Clone Campaigns checks verified over time</figcaption>
<div class="trend-row"><div class="axis"><span>100%</span><span>50%</span><span>0%</span></div>
<svg viewBox="0 0 600 104" preserveAspectRatio="none" role="img" aria-label="Verified checks over time, on a scale from zero to one hundred percent">
<path class="grid" d="M0 2H600 M0 52H600 M0 102H600"/><path class="step" d="{' '.join(line)}"/>{''.join(dots)}</svg></div>
<div class="dates"><small>{date_label(first)}</small><small>{date_label(last)}</small></div></figure>'''


def export_chart(grouped, totals, latest, revision):
    colors = ('#21735c', '#ba5d35', '#d2d7d4')
    width, chart_x, chart_width = 800, 303, 334
    height = 172 + 40*len(grouped)
    parts = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}" role="img" aria-labelledby="title description">',
             '<title id="title">Galactic Genie project progress</title>',
             '<desc id="description">Verified Clone Campaigns acceptance checks by subsystem. Expanding Fronts is tracked separately.</desc>',
             '<style>text{font-family:Arial,Helvetica,sans-serif;fill:#172f28}</style>',
             f'<rect width="{width}" height="{height}" fill="#f7f8f4"/>',
             '<text x="24" y="46" font-size="30" font-weight="700">Galactic Genie</text>',
             f'<text x="24" y="79" font-size="18">{totals[0]}/{sum(totals)} Clone Campaigns checks verified · {100*totals[0]/sum(totals):g}%</text>']
    for (x, label), color in zip([(24,'Verified'), (152,'Differs'), (265,'Unverified')],colors):
        parts += [f'<rect x="{x}" y="104" width="13" height="13" rx="2" fill="{color}"/>',
                  f'<text x="{x+20}" y="116" font-size="14">{label}</text>']
    for index,(name, checks) in enumerate(grouped.items()):
        y = 154+40*index
        values = counts(checks)
        total = len(checks)
        label = f'{name} (separate)' if name == EF else name
        parts += [f'<g><title>{escape(label)}. {values[0]} verified, {values[1]} differ, {values[2]} unverified.</title>',
                  f'<text x="24" y="{y}" font-size="16">{escape(label)}</text>']
        x = float(chart_x)
        for n,color in zip(values,colors):
            length = chart_width*n/total
            if n:
                parts.append(f'<rect x="{x:g}" y="{y-13}" width="{length:g}" height="15" fill="{color}"/>')
            x += length
        ratio = f'{values[0]}/{total} · {round(100*values[0]/total)}%'
        parts.append(f'<text x="775" y="{y}" text-anchor="end" font-size="16">{ratio}</text></g>')
    date = date_label(latest) if latest else 'No results recorded'
    parts.append(f'<text x="24" y="{height-14}" font-size="13">Latest evidence {escape(date)} · Checkout {escape(revision)}</text></svg>')
    return '\n'.join(parts)


def write_if_changed(path, body):
    if path.is_file() and path.read_text() == body:
        return
    with NamedTemporaryFile('w', dir=path.parent, delete=False) as temp:
        temp.write(body)
    os.replace(temp.name, path)


def update_chart_png(svg):
    """Keep the optional local PNG export in sync without blocking HTML on a failed renderer."""
    png = svg.with_name('progress-chart.png')
    if png.is_file() and png.stat().st_mtime_ns >= svg.stat().st_mtime_ns:
        return True
    renderer = shutil.which('rsvg-convert')
    if not renderer:
        return False
    try:
        result = subprocess.run([renderer, str(svg)], capture_output=True, timeout=10, check=True)
    except (OSError, subprocess.SubprocessError):
        return False
    if not result.stdout.startswith(b'\x89PNG\r\n\x1a\n'):
        return False
    with NamedTemporaryFile(dir=svg.parent, delete=False) as temp:
        temp.write(result.stdout)
    os.replace(temp.name, png)
    return True


def refresh(research):
    out = research/'Project progress'
    (out/'inputs').mkdir(parents=True, exist_ok=True)
    with (out/'.refresh.lock').open('a') as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        rows = collect(research, out)
        grouped = {s: [r for r in rows if r['subsystem'] == s] for s in dict.fromkeys(r['subsystem'] for r in rows)}
        cc = [r for r in rows if r['subsystem'] != EF]
        values = counts(cc)
        history_path = out/'history.json'
        history = json.loads(history_path.read_text()) if history_path.exists() else []
        # Store real observed changes, including regressions and changes of scope.
        results = {r['id']: [r['status'], r['detail']] for r in rows}
        trials, trial_html = character_trials(research)
        match_trials, match_html = skirmish_results(research, out)
        trials.update(match_trials)
        for row in rows:
            for name, sample in row['series'].items():
                trials[f'{row["subsystem"]} · {name}'] = [sample['passed'], sample['total']]
        if not history or results != history[-1]['results'] or trials != history[-1].get('trials', {}):
            history.append(dict(time=int(time.time()), counts=values, results=results, trials=trials))
            write_if_changed(history_path, json.dumps(history, ensure_ascii=False))
        try:
            head = subprocess.check_output(['git', '-C', str(REPO), 'rev-parse', '--short', 'HEAD'],
                                           stderr=subprocess.DEVNULL, text=True).strip()
        except (OSError, subprocess.SubprocessError):
            head = 'unavailable'
        latest = max((r['latest'] for r in rows), default=0)
        changes = []
        for i in range(len(history)-1, max(-1,len(history)-11), -1):
            entry = history[i]
            prior = history[i-1]['results'] if i else {}
            changed = []
            if i:
                for r in rows:
                    old, new = prior.get(r['id']), entry['results'].get(r['id'])
                    if old != new and new:
                        change = (f'{old[1]} → {new[1]}' if old and old[0] == new[0]
                                  else f'{old[0] if old else "Added"} → {new[0]}')
                        changed.append(f'{r["acceptance"]} · {change}')
                for k, v in entry.get('trials', {}).items():
                    old = history[i-1].get('trials', {}).get(k)
                    if old != v:
                        was = f'{old[0]:,}/{old[1]:,} → ' if old else ''
                        changed.append(f'{k} · {was}{v[0]:,}/{v[1]:,}')
            title = '<br>'.join(escape(s) for s in changed) if i else 'First recorded snapshot'
            h = entry['counts']
            changes.append(f'<li><time>{date_label(entry["time"])}</time><b>{h[0]}/{sum(h)} verified</b><span>{title}</span></li>')
        page = TEMPLATE.read_text()
        attempts = []
        for name, title in [('gameplay-suite', 'gameplay suite'), ('desktop-smoke', 'desktop smoke test')]:
            path = newest([out/'inputs'/f'{name}.log', out/'inputs'/f'{name}-failed.log'])
            if path:
                ending = path.read_text(errors='replace').splitlines()[-1:]
                code = ending[0].removeprefix('GG_EXIT ') if ending else ''
                if ending and ending[0].startswith('GG_EXIT ') and code != '0' and code.lstrip('-').isdigit():
                    reason = 'reached its time limit' if code == '124' else f'exited with status {code}'
                    attempts.append(f'<p>Local {title} {reason} on {date_label(path.stat().st_mtime)}. '
                                    f'Each check shows its latest measured result. <a href="{relative_link(path, out)}">Run log</a></p>')
        farms = newest(p.parent/'index.html' for p in research.glob('native-reliability-*/Windows-*/farm-sites.csv')
                       if p.is_file())
        links = [(research/'Character comparisons/index.html', 'Character comparisons'),
                 (farms, 'Farm assignments')]
        replacements = dict(SCORE=f'{100*values[0]/len(cc):g}%', TOTAL=len(cc), PASSED=values[0], DIFFER=values[1], UNKNOWN=values[2],
                            STAMP=date_label(latest) if latest else 'No evidence', REV=head,
                            AREAS=coverage_areas(cc), CAMPAIGNS=campaign_coverage(cc, out),
                            MILESTONES=milestones(cc, history, out), ATTEMPTS=''.join(attempts), ROWS=''.join(section(s, group, out) for s,group in grouped.items() if s!=EF),
                            EF=section(EF, grouped[EF], out), HISTORY=''.join(changes), TREND=history_chart(history), TRIALS=trial_html, MATCHES=match_html, PAIRED=paired_matches(research, out), REPLAY=seed2_chart(research,out),
                            REPORTS=' · '.join(f'<a href="{relative_link(path, out)}">{label} ↗</a>'
                                               for path,label in links if path and path.is_file()))
        for key,value in replacements.items():
            page = page.replace('{{'+key+'}}', str(value))
        write_if_changed(out/'progress.svg', export_chart(grouped, values, latest, head))
        png = update_chart_png(out/'progress.svg')
        page = page.replace('{{PNG}}', ' · <a href="progress-chart.png">PNG snapshot</a>' if png else '')
        version = hashlib.sha256(page.encode()).hexdigest()[:16]
        write_if_changed(out/'index.html', page.replace('{{VERSION}}', version))
        write_if_changed(out/'version.js', f'window.ggProgressVersion="{version}";window.ggCheckedAt={int(time.time())};')
    return out/'index.html'


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--research', type=Path, default=RESEARCH)
    parser.add_argument('--watch', action='store_true', help='open the dashboard and refresh every minute while running')
    args = parser.parse_args()
    page = refresh(args.research)
    print(page, flush=True)
    if args.watch:
        subprocess.run(['open', str(page)], check=True)
        try:
            while True:
                time.sleep(60)
                refresh(args.research)
        except KeyboardInterrupt:
            pass
