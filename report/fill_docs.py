#!/usr/bin/env python3
"""Update the generated tables in docs/results.md from docs/results_tables.md.

Tables are delimited by markers BEGIN_* / END_* in docs/results.md.
Also falls back to the original placeholder tokens if markers are absent.
"""
import re, sys
from pathlib import Path

doc_path = Path('docs/results.md')
tab_path = Path('docs/results_tables.md')
if not tab_path.exists():
    sys.exit('missing docs/results_tables.md; run report/make_tables.py first')

tables = tab_path.read_text()
sections = {}
for p in re.split(r'\n## ', tables):
    if not p.strip():
        continue
    title, _, body = p.partition('\n')
    sections[title.lstrip('#').strip()] = body.strip()

energy = sections.get('Energy peaks and calibration residuals', '')
raw = sections.get('Raw position resolution (energy-weighted centroid; half68 and RMS)', '')
scal = sections.get('S-curve + L(E) position calibration', '')
ps = sections.get('PS inclusion', '')
pi0 = sections.get('pi0 summary', '')
if not energy or not raw or not scal or not ps or not pi0:
    sys.exit('missing expected section in results_tables.md')

doc = doc_path.read_text()

def insert_between(text, begin, end, body):
    pat = re.compile(re.escape(begin) + r'.*?' + re.escape(end), re.S)
    if not pat.search(text):
        return text, False
    return pat.sub(begin + '\n' + body.strip() + '\n' + end, text, count=1), True

doc, ok1 = insert_between(doc, '<!-- BEGIN_ENERGY_TABLES -->', '<!-- END_ENERGY_TABLES -->', energy)
doc, ok2 = insert_between(doc, '<!-- BEGIN_POSITION_TABLES -->', '<!-- END_POSITION_TABLES -->', raw + '\n\n' + scal)
doc, ok3 = insert_between(doc, '<!-- BEGIN_PS_TABLE -->', '<!-- END_PS_TABLE -->', ps)
doc, ok4 = insert_between(doc, '<!-- BEGIN_PI0_TABLE -->', '<!-- END_PI0_TABLE -->', pi0)

# legacy placeholder fallback
if not ok1:
    doc = doc.replace('<!--ENERGY_TABLES-->', energy)
if not ok2:
    doc = doc.replace('<!--POSITION_TABLES-->', raw + '\n\n' + scal)
if not ok4:
    doc = doc.replace('<!--PI0_TABLE-->', pi0)

doc_path.write_text(doc)
print('filled docs/results.md:', ok1, ok2, ok3, ok4)
