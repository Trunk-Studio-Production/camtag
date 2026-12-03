#!/bin/bash
# Prepara il sito pubblicato su GitHub Pages: lo usa il workflow (pages.yml) e
# serve uguale in locale, per provare l'app iOS con una copia vera del sito.
#
#   scripts/build-site.sh <cartella> <commit> <firmware.bin> <firmware.factory.bin>
#
# Il contenuto di companion/ va nella radice e data/ in data/ (nel repo la pagina
# legge ../data/*.json, qui data/*.json), il firmware in firmware/camtag.bin
# ("Aggiorna firmware") e l'immagine completa in firmware/camtag-factory.bin
# (install/). manifest.json elenca i file che l'app iOS tiene per usarli offline,
# con l'impronta SHA-256 di ognuno. I vecchi indirizzi sotto companion/ rimandano
# ai nuovi.
set -euo pipefail
out=$1 sha=$2 fw=$3 factory=$4
root=$(cd "$(dirname "$0")/.." && pwd)

rm -rf "$out"
mkdir -p "$out/firmware"
cp -R "$root/companion/." "$out/"
cp -R "$root/data" "$out/"
cp "$fw" "$out/firmware/camtag.bin"
cp "$factory" "$out/firmware/camtag-factory.bin"

# Il commit nella pagina (BUILD) e in build.txt, che la pagina rilegge senza cache
# per sapere se ne esiste una più nuova; i18n.js con lo stesso ?v. I dati stanno
# accanto alla pagina, non più un livello sopra. (sed -i.bak va bene su Linux e Mac.)
sed -i.bak "s/__BUILD__/$sha/; s/src=\"i18n.js\"/src=\"i18n.js?v=$sha\"/; s#\`\.\./data/#\`data/#g" "$out/index.html"
rm "$out/index.html.bak"
grep -q "const BUILD = '$sha'" "$out/index.html"
if grep -q '`\.\./data/' "$out/index.html"; then echo "restano indirizzi ../data/" >&2; exit 1; fi
echo "$sha" > "$out/build.txt"

# Copia offline dell'app iOS: tutto, salvo quello che dal telefono non serve
# (install/ e la sua immagine completa, gli script di chi rifà le schermate del
# manuale). L'app scarica solo i file con un'impronta che non ha già.
python3 - "$out" "$sha" <<'PY'
import hashlib, json, os, sys
out, sha = sys.argv[1], sys.argv[2]
skip_dirs = {'install', 'companion'}
skip_files = {'firmware/camtag-factory.bin', 'manifest.json', '.nojekyll'}
files = {}
for d, dirs, names in os.walk(out):
    rel = os.path.relpath(d, out)
    if rel == '.':
        dirs[:] = [x for x in dirs if x not in skip_dirs]
    for n in names:
        p = n if rel == '.' else f'{rel}/{n}'
        if p in skip_files or n == '.DS_Store' or n.endswith(('.mjs', '.js')) and p.startswith('manual'):
            continue
        with open(os.path.join(d, n), 'rb') as f:
            files[p] = hashlib.sha256(f.read()).hexdigest()
with open(os.path.join(out, 'manifest.json'), 'w') as f:
    json.dump({'build': sha, 'files': dict(sorted(files.items()))}, f, indent=0)
print(f'manifest.json: {len(files)} file')
PY

# Vecchi indirizzi (fino a novembre 2026 il sito stava sotto companion/): rimandano
# allo stesso posto un livello sopra, con ?… e #… intatti. build.txt anche lì: una
# pagina vecchia rimasta aperta (Bluefy) vede la versione nuova, si ricarica e
# passa dal rimando.
mkdir -p "$out/companion" && cp "$out/build.txt" "$out/companion/build.txt"
for d in "" manual/ manuale/ install/; do
  mkdir -p "$out/companion/$d"
  up=$(echo "companion/$d" | sed 's#[^/]*/#../#g')
  cat > "$out/companion/${d}index.html" <<HTML
<!doctype html>
<meta charset="utf-8">
<title>CamTag</title>
<link rel="canonical" href="${up}${d}">
<script>location.replace('${up}${d}' + location.search + location.hash)</script>
<noscript><meta http-equiv="refresh" content="0; url=${up}${d}"></noscript>
<a href="${up}${d}">CamTag</a>
HTML
done
touch "$out/.nojekyll"
