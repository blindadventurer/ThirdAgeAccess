r"""guidefetch.py: save the IGN walkthrough chapters of The Third Age as plain text in research\guide\ (read-only use).

  python -I tools\guidefetch.py
"""
import html
import os
import re
import urllib.request

BASE = 'https://www.ign.com/wikis/the-lord-of-the-rings-the-third-age/'
PAGES = ['Walkthrough:_Eregion', 'Walkthrough:_West_Moria', 'Walkthrough:_East_Moria',
         'Walkthrough:_East_Emnet_Gullies', 'Walkthrough:_Plains_of_Rohan', "Walkthrough:_Helm%27s_Deep",
         'Walkthrough:_Osgiliath', 'Walkthrough:_Minas_Tirith', 'Walkthrough:_Pelennor_Fields']
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'research', 'guide')


def text_of(page):
    m = re.search(r'<main[\s\S]*?</main>', page)
    body = m.group(0) if m else page
    body = re.sub(r'<(script|style)[\s\S]*?</\1>', ' ', body)
    body = re.sub(r'<br\s*/?>|</p>|</h\d>|</li>|</tr>', '\n', body)
    body = re.sub(r'<[^>]+>', ' ', body)
    body = html.unescape(body)
    lines = [re.sub(r'[ \t]+', ' ', ln).strip() for ln in body.split('\n')]
    return '\n'.join(ln for ln in lines if ln)


os.makedirs(OUT, exist_ok=True)
for p in PAGES:
    req = urllib.request.Request(BASE + p, headers={'User-Agent': 'Mozilla/5.0'})
    try:
        page = urllib.request.urlopen(req, timeout=30).read().decode('utf-8', 'replace')
        t = text_of(page)
        name = re.sub(r'[^A-Za-z_]', '', p.replace('Walkthrough:_', '').replace('%27', ''))
        open(os.path.join(OUT, name + '.txt'), 'w', encoding='utf-8').write(t)
        print(p, len(t))
    except Exception as e:  # noqa: BLE001
        print(p, 'FAILED', e)
