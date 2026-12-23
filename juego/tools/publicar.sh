#!/usr/bin/env bash
# Publica una versión desde CI: prueba, compila, valida y crea la versión con el APK
# y la lista de cambios en la forja (y, si está configurado, en su espejo de GitHub).
#
#   juego/tools/publicar.sh v2.4.1    publica la etiqueta v2.4.1
#   juego/tools/publicar.sh ensayo    hace todo con una clave desechable y no publica
#
# Variables al publicar:
#   ISLA_FIRMA_P12, ISLA_FIRMA_CLAVE  clave de firma (isla.p12 en base64 y su contraseña)
#   FORJA_API, FORJA_TOKEN            API de Forgejo (…/api/v1) y token con permiso de escritura
#   GITHUB_REPOSITORY                 «usuario/repositorio» en la forja
#   ESPEJO_GITHUB_REPO, ESPEJO_GITHUB_TOKEN   opcionales: repite la versión en GitHub
set -euo pipefail
source "$(dirname "$0")/env.sh"
etiqueta="${1:?Indica la etiqueta (vX.Y.Z) o «ensayo»}"
version="$(python3 - <<'PY'
import xml.etree.ElementTree as ET
print(ET.parse('juego/android/AndroidManifest.xml').getroot().get('{http://schemas.android.com/apk/res/android}versionName'))
PY
)"

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
export ISLA_FIRMA="$tmp/firma"
(umask 077; mkdir -p "$ISLA_FIRMA")
if [[ "$etiqueta" == ensayo ]]; then
    # El ensayo deja en la raíz un APK firmado con otra clave: solo en CI o en un clon limpio.
    [[ ! -e .firma ]] || { echo "El ensayo no se hace en la carpeta de trabajo (existe .firma)." >&2; exit 1; }
    echo "Ensayo de la versión $version: clave desechable, no se publica nada."
else
    if [[ "$etiqueta" != "v$version" ]]; then
        echo "La etiqueta $etiqueta no coincide con la versión $version del manifiesto." >&2
        exit 1
    fi
    for nombre in ISLA_FIRMA_P12 ISLA_FIRMA_CLAVE FORJA_API FORJA_TOKEN GITHUB_REPOSITORY; do
        [[ -n "${!nombre:-}" ]] || { echo "Falta $nombre" >&2; exit 1; }
    done
    # Sin la clave de siempre no se publica: un APK con otra firma no actualiza las instalaciones.
    (umask 077
     printf '%s' "$ISLA_FIRMA_P12" | base64 -d > "$ISLA_FIRMA/isla.p12"
     printf '%s\n' "$ISLA_FIRMA_CLAVE" > "$ISLA_FIRMA/clave")
fi
unset ISLA_FIRMA_P12 ISLA_FIRMA_CLAVE

juego/tools/host.sh prueba
build/host/prueba
juego/tools/compilar.sh
juego/tools/validar.sh > "$tmp/validar.txt" || { cat "$tmp/validar.txt"; exit 1; }
tail -6 "$tmp/validar.txt"
rm -rf "$ISLA_FIRMA"

huella="$(grep -i 'certificate SHA-256 digest' "$tmp/validar.txt" | head -1 | awk '{print $NF}')"
if [[ "$etiqueta" == ensayo ]]; then
    echo "Ensayo correcto. No se ha publicado nada."
    exit 0
fi
if [[ "$huella" != "$(tr -d '[:space:]' < juego/tools/firma.sha256)" ]]; then
    echo "El APK no está firmado con la clave de Isla Turbo (huella $huella)." >&2
    exit 1
fi

# Lista de cambios: los commits desde la etiqueta anterior. En la primera versión
# etiquetada, desde el commit «Isla Turbo X.Y.Z: …» de esta versión.
anterior="$(git describe --tags --abbrev=0 --match 'v*' "$etiqueta^" 2>/dev/null || true)"
if [[ -n "$anterior" ]]; then
    rango="$anterior..$etiqueta"
else
    inicio="$(git log -1 --format=%H --fixed-strings --grep="Isla Turbo $version:" "$etiqueta" || true)"
    if [[ -n "$inicio" ]] && git rev-parse -q --verify "$inicio^" > /dev/null; then
        rango="$inicio^..$etiqueta"
    else
        rango="$etiqueta"
    fi
fi
git log --reverse --format='%x1e%s%x1f%b' "$rango" > "$tmp/commits.txt"

ETIQUETA="$etiqueta" VERSION="$version" ANTERIOR="$anterior" TMP="$tmp" \
COMMIT="$(git rev-parse "$etiqueta^{commit}")" python3 - <<'PY'
import hashlib, json, os, sys, urllib.error, urllib.request, uuid
from pathlib import Path

etiqueta, version, tmp = os.environ['ETIQUETA'], os.environ['VERSION'], Path(os.environ['TMP'])
apk = Path('IslaTurbo.apk').read_bytes()

# --- Lista de cambios -------------------------------------------------------
versiones, otros = [], []
for bloque in (tmp / 'commits.txt').read_text(encoding='utf-8').split('\x1e'):
    if not bloque.strip():
        continue
    asunto, _, cuerpo = bloque.partition('\x1f')
    lineas = [l.rstrip() for l in cuerpo.strip().splitlines() if not l.lower().startswith('co-authored-by:')]
    cuerpo = '\n'.join(lineas).strip()
    if asunto.startswith('Isla Turbo '):
        versiones.append('### ' + asunto.strip() + ('\n\n' + cuerpo if cuerpo else ''))
    else:
        otros.append('- ' + asunto.strip())
partes = versiones[:]
if otros:
    partes.append(('### Otros cambios\n\n' if versiones else '') + '\n'.join(otros))
if not partes:
    partes.append('Sin cambios registrados.')
partes.append(
    '### Instalación\n\n'
    'Descarga **IslaTurbo.apk** y ábrelo en el móvil (Android 6.0 o posterior). '
    'Si ya tienes una versión anterior, elige **Actualizar**: el progreso se conserva.\n\n'
    f'SHA-256: `{hashlib.sha256(apk).hexdigest()}`')
notas = '\n\n'.join(partes) + '\n'
print(notas)

# --- Publicación ------------------------------------------------------------
def pedir(metodo, url, cabeceras, datos=None, tipo='application/json'):
    cuerpo = json.dumps(datos).encode() if tipo == 'application/json' and datos is not None else datos
    peticion = urllib.request.Request(url, data=cuerpo, method=metodo, headers={
        'User-Agent': 'publicar-ci', 'Accept': 'application/json', **cabeceras,
        **({'Content-Type': tipo} if cuerpo is not None else {})})
    try:
        with urllib.request.urlopen(peticion, timeout=300) as respuesta:
            texto = respuesta.read()
            return respuesta.status, json.loads(texto) if texto else None
    except urllib.error.HTTPError as error:
        if error.code == 404 and metodo == 'GET':
            return 404, None
        sys.exit(f'{metodo} {url.split("?")[0]}: HTTP {error.code} {error.read()[:300]!r}')

def publicar(nombre, base, cabeceras, subir):
    """Crea la versión si no existe y le adjunta el APK si no lo tiene (se puede repetir)."""
    estado, version_publicada = pedir('GET', f'{base}/releases/tags/{etiqueta}', cabeceras)
    if estado == 404:
        _, version_publicada = pedir('POST', f'{base}/releases', cabeceras, {
            'tag_name': etiqueta, 'target_commitish': os.environ['COMMIT'],
            'name': f'Isla Turbo {version}', 'body': notas})
    if any(a['name'] == 'IslaTurbo.apk' for a in version_publicada.get('assets') or []):
        print(f'{nombre}: la versión {etiqueta} ya tenía el APK.')
    else:
        subir(version_publicada)
        print(f'{nombre}: publicada la versión {etiqueta} con el APK.')

def subir_forja(v):
    limite = uuid.uuid4().hex
    cuerpo = (f'--{limite}\r\nContent-Disposition: form-data; name="attachment"; filename="IslaTurbo.apk"\r\n'
              'Content-Type: application/vnd.android.package-archive\r\n\r\n').encode() + apk + f'\r\n--{limite}--\r\n'.encode()
    pedir('POST', f'{forja}/releases/{v["id"]}/assets?name=IslaTurbo.apk', cabeceras_forja, cuerpo,
          f'multipart/form-data; boundary={limite}')

forja = f'{os.environ["FORJA_API"].rstrip("/")}/repos/{os.environ["GITHUB_REPOSITORY"]}'
cabeceras_forja = {'Authorization': 'token ' + os.environ['FORJA_TOKEN']}
publicar('Forja', forja, cabeceras_forja, subir_forja)

espejo, token = os.environ.get('ESPEJO_GITHUB_REPO', ''), os.environ.get('ESPEJO_GITHUB_TOKEN', '')
if espejo and token:
    cabeceras_gh = {'Authorization': 'Bearer ' + token, 'Accept': 'application/vnd.github+json',
                    'X-GitHub-Api-Version': '2022-11-28'}
    def subir_github(v):
        pedir('POST', f'https://uploads.github.com/repos/{espejo}/releases/{v["id"]}/assets?name=IslaTurbo.apk',
              cabeceras_gh, apk, 'application/vnd.android.package-archive')
    publicar('GitHub', f'https://api.github.com/repos/{espejo}', cabeceras_gh, subir_github)
else:
    print('GitHub: espejo sin configurar (ESPEJO_GITHUB_REPO y ESPEJO_GITHUB_TOKEN); se omite.')
PY
