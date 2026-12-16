#!/bin/zsh
# Gera "Relógio Avisos.app" (Apple Silicon e Intel) e um .zip para mandar a outras pessoas.
# Precisa só das Ferramentas de Linha de Comando do Xcode:  xcode-select --install
set -e
cd "$(dirname "$0")"
APP="build/Relógio Avisos.app"
rm -rf build && mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
for arch in arm64 x86_64; do
  swiftc -O -target $arch-apple-macos13.0 -o build/RelogioAvisos-$arch RelogioAvisos.swift -framework AppKit -framework ServiceManagement -framework WebKit -lsqlite3
done
lipo -create build/RelogioAvisos-arm64 build/RelogioAvisos-x86_64 -output "$APP/Contents/MacOS/RelogioAvisos"
cp Info.plist "$APP/Contents/Info.plist"
if [ -f icon.png ]; then
  mkdir -p build/AppIcon.iconset
  for s in 16 32 128 256 512; do
    sips -z $s $s icon.png --out build/AppIcon.iconset/icon_${s}x${s}.png >/dev/null
    sips -z $((s*2)) $((s*2)) icon.png --out build/AppIcon.iconset/icon_${s}x${s}@2x.png >/dev/null
  done
  iconutil -c icns build/AppIcon.iconset -o "$APP/Contents/Resources/AppIcon.icns"
fi
# Assinatura: usa o certificado fixo "Relogio Avisos Dev" se existir no Mac (as permissões continuam valendo
# entre versões); senão assina ad-hoc (cada build nova precisa liberar o Acesso Total ao Disco de novo).
# Para criar o certificado uma vez:  zsh criar-certificado.sh
ID="Relogio Avisos Dev"
if security find-certificate -c "$ID" >/dev/null 2>&1; then
  codesign --force --deep --sign "$ID" "$APP"
  echo "assinado com: $ID"
else
  codesign --force --deep --sign - "$APP"
  echo "assinado ad-hoc (sem certificado fixo)"
fi
(cd build && ditto -c -k --keepParent "Relógio Avisos.app" "Relogio-Avisos.zip")
echo "pronto: $APP e build/Relogio-Avisos.zip"
