#!/bin/zsh
# Cria (uma vez) um certificado de assinatura de código só deste Mac, "Relogio Avisos Dev",
# e guarda no Chaveiro de sessão. Grátis, sem conta Apple. Não precisa de administrador.
set -e
ID="Relogio Avisos Dev"
if security find-certificate -c "$ID" >/dev/null 2>&1; then echo "já existe: $ID"; exit 0; fi
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
cat > "$T/cfg" <<CFG
[req]
distinguished_name=dn
prompt=no
x509_extensions=ext
[dn]
CN=$ID
[ext]
basicConstraints=critical,CA:false
keyUsage=critical,digitalSignature
extendedKeyUsage=critical,codeSigning
CFG
openssl req -x509 -newkey rsa:2048 -nodes -days 3650 -keyout "$T/k.pem" -out "$T/c.pem" -config "$T/cfg" 2>/dev/null
PW=$(openssl rand -hex 16)
LEG=""; openssl version | grep -q "OpenSSL 3" && LEG="-legacy"
openssl pkcs12 -export $LEG -inkey "$T/k.pem" -in "$T/c.pem" -name "$ID" -out "$T/id.p12" -passout pass:$PW
security import "$T/id.p12" -k ~/Library/Keychains/login.keychain-db -P "$PW" -T /usr/bin/codesign
echo "criado: $ID"
