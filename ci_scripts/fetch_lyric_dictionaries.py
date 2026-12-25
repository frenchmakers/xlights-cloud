#!/usr/bin/env python3
"""Put the lyric dictionaries of other languages into the xLights Cloud build.

Usage: python ci_scripts/fetch_lyric_dictionaries.py [source folder]

They come from the latest release of frenchmakers/xlights-lyric-dictionaries. The Windows
installer takes everything in resources/dictionaries; the Linux install reads the list in
the Makefile. Fails, and so stops the build, rather than ship without them.
"""
import io
import re
import sys
import time
import urllib.request
import zipfile
from pathlib import Path

LANGUAGES = ['french']
URL = 'https://github.com/frenchmakers/xlights-lyric-dictionaries/releases/latest/download/{}.zip'
WAITS = [10, 30, 60, 120, 0]  # seconds after each failed attempt: GitHub downloads sometimes answer 504


def download(url):
    for attempt, wait in enumerate(WAITS, 1):
        try:
            with urllib.request.urlopen(url, timeout=60) as answer:
                return answer.read()
        except OSError as error:
            print(f'{url}: attempt {attempt} of {len(WAITS)} failed: {error}', flush=True)
            time.sleep(wait)
    sys.exit(f'{url}: not downloaded')


def files_of(language, archive):
    dictionary, mapping = f'{language}_dictionary', f'{language}_phoneme_mapping'
    names = [dictionary, mapping, f'{language}_LICENSE.txt']
    with zipfile.ZipFile(io.BytesIO(archive)) as z:
        if sorted(z.namelist()) != sorted(names):
            sys.exit(f'{language}.zip: expected {names}, found {z.namelist()}')
        files = {name: z.read(name) for name in names}
    text = {name: files[name].decode('utf-8').splitlines() for name in (dictionary, mapping)}
    if not any(line.startswith('## name:') for line in text[dictionary]):
        sys.exit(f'{dictionary}: no "## name:" line')
    words = [line.split() for line in text[dictionary] if line and not line.startswith('#')]
    sounds = {line.split()[0] for line in text[mapping] if line and not line.startswith('#')}
    if len(words) < 1000 or not {sound for word in words for sound in word[1:]} <= sounds:
        sys.exit(f'{language}.zip: too few words, or sounds without a mouth shape')
    print(f'{language}: {len(words)} words, {len(sounds)} sounds')
    return files


def main():
    root = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent
    makefile = root / 'Makefile'
    listed = makefile.read_bytes()
    for language in LANGUAGES:
        for name, content in files_of(language, download(URL.format(language))).items():
            (root / 'resources' / 'dictionaries' / name).write_bytes(content)
            if not re.search(rb'^DICT_FILES[^\r\n]*\b' + name.encode() + rb'(?![\w.])', listed, re.M):
                listed, found = re.subn(rb'^(DICT_FILES[^\r\n]*)', rb'\1 ' + name.encode(), listed, count=1, flags=re.M)
                if not found:
                    sys.exit('Makefile: no DICT_FILES line')
    makefile.write_bytes(listed)


main()
